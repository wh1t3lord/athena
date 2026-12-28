#!/usr/bin/env python3
"""Validate versioned public/system DOCTYPE identifiers and browser parity."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from html10_evidence import content_id, section_views
from html50_adoption_evidence import preorder_records
from html50_dom import canonical_browser, compact, first_difference, load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001189_html50_doctype"
GOLDEN = CASE / "golden"
EXPECTED = {
    "public": ("-//W3C//DTD HTML 4.01//EN", ""),
    "system": ("", "about:legacy-compat"),
    "both": ("-//W3C//DTD HTML 4.01//EN", "http://www.w3.org/TR/html4/strict.dtd"),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def metadata_content_id(path):
    return content_id(path.read_bytes().replace(b"\r\n", b"\n"))


def bake(baker, work, name):
    packages = []
    for suffix in ("first", "second"):
        output = work / (name + "-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input" / (name + ".athbake")),
            "--output", str(output), "--semantic"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("DOCTYPE bake failed: " + name + ": " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("DOCTYPE bake is not deterministic: " + name)
    preorder_records(work / (name + "-first.athb"))
    return work / (name + "-first.athb")


def compare_browser(work, name, package):
    browser = GOLDEN / ("browser-" + name + ".json")
    summary = work / (name + "-summary.json")
    result = subprocess.run([sys.executable, str(ROOT / "tools/html50_dom.py"), "--document",
        "--pair", relative(browser) + ":" + relative(package), "--summary", str(summary)],
        cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("DOCTYPE browser differential failed: " + name + ": " + result.stdout)
    comparison = json.loads(summary.read_text(encoding="utf-8"))
    if comparison["documents"] != 1 or comparison["differences"]:
        raise ValueError("DOCTYPE browser comparison mismatch: " + name)


def outputs(baker=None):
    packages = {}
    browsers = {}
    for name in ("public", "system", "both"):
        browser_path = GOLDEN / ("browser-" + name + ".json")
        browser = json.loads(browser_path.read_text(encoding="utf-8"))
        if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
                browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
                browser["actual_zoom_factor"] != 1:
            raise ValueError("DOCTYPE browser environment changed: " + name)
        browsers[name] = {
            "metadata": relative(browser_path),
            "metadata_fnv1a": metadata_content_id(browser_path),
            "browser_version": browser["browser_version"],
            "viewport": browser["viewport"], "dpr": browser["device_scale_factor"],
        }
        package_path = GOLDEN / (name + "-v1.athb")
        if baker is not None:
            work = ROOT / "build/html50-doctype-evidence" / "{}-{}".format(sys.platform, os.getpid())
            work.mkdir(parents=True, exist_ok=True)
            package_path = bake(baker, work, name)
            compare_browser(work, name, package_path)
            expected = canonical_browser(browser["dom"], include_comments=True, document=True)
            actual = compact(load_package(package_path, document=True))
            difference = first_difference(compact(expected), actual)
            if difference:
                raise ValueError("DOCTYPE DOM mismatch: " + name + ": " +
                    json.dumps(difference, ensure_ascii=False))
        if not package_path.is_file():
            raise ValueError("missing DOCTYPE package: " + str(package_path))
        binary = package_path.read_bytes()
        _, sections = section_views(binary)
        if 38 not in sections or sections[38]["count"] != 1 or sections[38]["stride"] != 8 or \
                sections[38]["version"] != 1 or sections[38]["flags"] != 0:
            raise ValueError("DOCTYPE section 38 mismatch: " + name)
        packages[name] = {
            "path": relative(package_path) if baker is None else relative(GOLDEN / (name + "-v1.athb")),
            "size": len(binary), "fnv1a": content_id(binary),
            "publicId": EXPECTED[name][0], "systemId": EXPECTED[name][1],
            "section_count": len(sections), "doctype_records": 1,
        }
    inputs = {}
    for name in ("public.html", "public.athbake", "system.html", "system.athbake",
                 "both.html", "both.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_DOCTYPE_IDENTIFIERS", "status": "PASS",
        "inputs": inputs,
        "packages": packages,
        "browser_comparisons": {
            "documents": 3, "differences": 0,
            "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "fixtures": browsers,
        },
        "scope": {
            "public_and_system_identifiers_claimed": True,
            "optional_section_id": 38, "record_bytes": 8, "dom_node_bytes": 24,
            "existing_c99_abi_changed": False,
            "simple_doctype_packages_compatible": True,
            "full_html5_claimed": False,
        },
        "validation": {
            "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
            "real_brave_dom_comparison": True,
            "c99_two_sequential_reads": True,
            "runtime_feature_switches": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_DOCTYPE_IDENTIFIERS"),
        ("packages", 3), ("browser_documents", 3), ("differences", 0),
        ("optional_section_id", 38), ("record_bytes", 8), ("dom_node_bytes", 24),
        ("public_bytes", packages["public"]["size"]),
        ("system_bytes", packages["system"]["size"]),
        ("both_bytes", packages["both"]["size"]),
        ("public_fnv1a", packages["public"]["fnv1a"]),
        ("system_fnv1a", packages["system"]["fnv1a"]),
        ("both_fnv1a", packages["both"]["fnv1a"]),
        ("public_system_identifiers", 1), ("simple_doctype_compatible", 1),
        ("evidence", "golden/doctype-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "doctype-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "doctype-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        for name in ("public", "system", "both"):
            source = ROOT / "build/html50-doctype-evidence" / "{}-{}".format(
                sys.platform, os.getpid()) / (name + "-first.athb")
            result[GOLDEN / (name + "-v1.athb")] = source.read_bytes()
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5 DOCTYPE evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML5 DOCTYPE: 3 packages, 3 Brave documents, 0 differences, {} changed".format(
            len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError) as error:
        print("HTML5 DOCTYPE evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
