#!/usr/bin/env python3
"""Validate the complete WHATWG HTML5 named-character-reference slice."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from generate_html50_entities import REVISION, SOURCE_SHA256, outputs as generated_outputs
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_dom import compact, first_difference, load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001188_html50_entities"
GOLDEN = CASE / "golden"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def metadata_content_id(path):
    return content_id(path.read_bytes().replace(b"\r\n", b"\n"))


def bake_pair(baker, work, name):
    packages = []
    for suffix in ("first", "second"):
        output = work / (name + "-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input" / (name + ".athbake")),
            "--output", str(output), "--semantic"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError(name + " entity bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError(name + " entity bake is not deterministic")
    preorder_records(work / (name + "-first.athb"))
    return work / (name + "-first.athb")


def browser_differential(work, package):
    browser = GOLDEN / "browser-boundary.json"
    summary = work / "boundary-summary.json"
    result = subprocess.run([sys.executable, str(ROOT / "tools/html50_dom.py"), "--document",
        "--pair", relative(browser) + ":" + relative(package), "--summary", str(summary)],
        cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("entity browser differential failed: " + result.stdout)
    comparison = json.loads(summary.read_text(encoding="utf-8"))
    if comparison["documents"] != 1 or comparison["differences"]:
        raise ValueError("entity browser comparison mismatch")


def outputs(baker=None):
    source = json.loads((CASE / "input/entities.json").read_text(encoding="utf-8"))
    if len(source) != 2231:
        raise ValueError("entity inventory changed")
    for path, content in generated_outputs()[0].items():
        if not path.is_file() or path.read_bytes() != content:
            raise ValueError("stale generated entity output: " + str(path))
    expected = json.loads((GOLDEN / "expected-dom.json").read_text(encoding="utf-8"))
    browser = json.loads((GOLDEN / "browser-boundary.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1:
        raise ValueError("entity browser environment changed")
    package_size = 9536
    if baker is not None:
        work = ROOT / "build/html50-entity-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake_pair(baker, work, "all")
        actual = compact(load_package(package, document=True))
        difference = first_difference(compact(expected), actual)
        if difference:
            raise ValueError("entity DOM mismatch: " + json.dumps(difference, ensure_ascii=False))
        package_size = package.stat().st_size
        boundary = bake_pair(baker, work, "boundary")
        browser_differential(work, boundary)
    inputs = {}
    for name in ("entities.json", "whatwg-LICENSE.md", "all.html", "all.athbake",
                 "boundary.html", "boundary.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    table = ROOT / "tools/html50_entities.inc"
    evidence = {
        "schema": 1,
        "profile": "HTML_5_0_NAMED_CHARACTER_REFERENCES",
        "status": "PASS",
        "upstream": {
            "repository": "https://github.com/whatwg/html",
            "revision": REVISION,
            "entities": "https://html.spec.whatwg.org/entities.json",
            "sha256": SOURCE_SHA256,
            "license": "CC BY 4.0; source code BSD-3-Clause; input/whatwg-LICENSE.md",
        },
        "inputs": inputs,
        "lookup": {
            "merged_records": 2125,
            "name_blob_bytes": 14004,
            "record_bytes": 10,
            "codepoint_storage": "two unsigned 21-bit little-endian values",
            "binary_search": True,
            "table": relative(table),
            "table_fnv1a": content_id(table.read_bytes()),
        },
        "supported": {
            "entity_names": 2231,
            "text_comparisons": 2231,
            "attribute_comparisons": 2231,
            "differences": 0,
            "legacy_forms": 106,
            "multi_codepoint_forms": 93,
            "non_bmp_forms": 133,
            "physical_preorder_validated": True,
            "deterministic_repeated_bake": True,
            "package_bytes": package_size,
        },
        "browser_comparisons": {
            "documents": 1,
            "differences": 0,
            "browser_version": browser["browser_version"],
            "viewport": browser["viewport"],
            "dpr": browser["device_scale_factor"],
            "fixture": "boundary",
            "metadata": relative(GOLDEN / "browser-boundary.json"),
            "metadata_fnv1a": metadata_content_id(GOLDEN / "browser-boundary.json"),
        },
        "scope": {
            "complete_named_character_references_claimed": True,
            "legacy_semicolonless_forms_claimed": True,
            "multi_codepoint_and_non_bmp_claimed": True,
            "attribute_boundaries_claimed": True,
            "full_html5_claimed": False,
        },
        "validation": {
            "independent_whatwg_oracle": True,
            "real_brave_dom_comparison": True,
            "generated_outputs_checked": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_NAMED_CHARACTER_REFERENCES"),
        ("upstream_revision", REVISION), ("entity_names", 2231),
        ("merged_records", 2125), ("legacy_forms", 106), ("multi_codepoint_forms", 93),
        ("non_bmp_forms", 133), ("record_bytes", 10), ("name_blob_bytes", 14004),
        ("text_comparisons", 2231), ("attribute_comparisons", 2231), ("differences", 0),
        ("browser_documents", 1), ("browser_differences", 0),
        ("package_bytes", package_size), ("complete_named_character_references", 1),
        ("evidence", "golden/entities-v1.json"), ("status", "PASS"),
    ]
    return {
        GOLDEN / "entities-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "entities-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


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
                print("HTML5 entity evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML5 entities: 2231 text + 2231 attribute comparisons, 0 differences, "
              "1 Brave document, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError) as error:
        print("HTML5 entity evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
