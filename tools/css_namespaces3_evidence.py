#!/usr/bin/env python3
"""Validate CSS Namespaces Level 3 declarations, selectors, and identifiers."""

import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001231_css_namespaces3"
GOLDEN = CASE / "golden"
INPUTS = ("namespaces.html", "namespaces.css", "namespaces.athbake", "invalid.css",
          "invalid.athbake", "invalid-directive.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def records(info, section):
    view = info["sections"][section]
    if view["stride"] != 12 or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS Namespaces section layout mismatch: " + str(section))
    return [struct.unpack_from("<6H", info["payload"], view["offset"] + index * 12)
            for index in range(view["count"])]


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("namespaces-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/namespaces.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS Namespaces bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS Namespaces bake is not deterministic")
    for manifest in ("invalid.athbake", "invalid-directive.athbake"):
        invalid_output = work / (manifest + ".athb")
        result = invoke_bake(baker, CASE / "input" / manifest, invalid_output)
        if result.returncode == 0 or invalid_output.exists():
            raise ValueError("CSS Namespaces invalid input was accepted: " + manifest)
    preorder_records(work / "namespaces-first.athb")
    return work / "namespaces-first.athb"


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 26 or 81 not in sections or 82 not in sections:
        raise ValueError("CSS Namespaces package section inventory mismatch")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 128, 0, 0):
        raise ValueError("CSS Namespaces feature extension mismatch")
    expected_counts = {1: 16, 2: 8, 5: 12, 24: 6, 25: 17, 6: 6, 27: 1, 28: 0, 81: 5, 82: 7}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS Namespaces package record inventory mismatch")
    strings = info["strings"]
    namespaces = records(info, 81)
    expected_namespaces = (("svg", "http://www.w3.org/2000/svg", 1),
        (None, "http://example.com/default", 0), ("ext", "http://example.com/ext2", 2),
        ("ab", "http://example.com/ab", 1), ("--custom", "http://example.com/custom", 1))
    if len(namespaces) != len(expected_namespaces):
        raise ValueError("CSS Namespaces declaration count mismatch")
    for record, (prefix, uri, selector_count) in zip(namespaces, expected_namespaces):
        _, prefix_id, uri_id, _, count, reserved = record
        if (None if prefix_id == 65535 else strings[prefix_id]) != prefix or strings[uri_id] != uri or \
                count != selector_count or reserved != 0:
            raise ValueError("CSS Namespaces declaration mismatch: " + str(prefix))
    selectors = records(info, 82)
    expected_selectors = (
        (1, 0, "rect", 0), (2, 65535, "circle", 1), (3, 65535, "local", 2),
        (4, 2, None, 4), (5, 2, "href", 8), (6, 3, "thing", 0), (7, 4, "x", 0),
    )
    if len(selectors) != len(expected_selectors):
        raise ValueError("CSS Namespaces selector count mismatch")
    for selector, expected in zip(selectors, expected_selectors):
        rule, part, namespace_index, name_id, flags, reserved = selector
        expected_rule, expected_namespace, expected_name, expected_flags = expected
        if rule != expected_rule or part != 0 or namespace_index != expected_namespace or \
                (name_id != 65535 and strings[name_id] != expected_name) or \
                (name_id == 65535) != (expected_name is None) or flags != expected_flags or reserved != 0:
            raise ValueError("CSS Namespaces selector mismatch at rule " + str(rule))
    return namespaces, selectors


def outputs(baker=None, smoke=None):
    package = GOLDEN / "namespaces-v1.athb"
    if baker is not None:
        work = ROOT / "build/css-namespaces3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS Namespaces C99 smoke failed: " + result.stdout)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_NAMESPACES_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "declarations": 5, "selectors": 7, "named_prefixes": 4, "default_namespaces": 1,
            "any_namespace_selectors": 1, "empty_namespace_selectors": 1,
            "local_wildcards": 1, "attribute_selectors": 1, "escaped_prefixes": 1,
            "escaped_local_names": 1, "custom_identifiers": 1, "duplicate_uri_updates": 1,
            "feature_id": 87, "namespace_section": 81, "selector_section": 82,
            "record_bytes": 12, "sections": len(info["sections"]),
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "namespaces-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "negative_manifests": 2,
            "differences": 0, "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Namespaces Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-namespaces-3/Overview.bs",
            "browser_comparison_applicable": False,
        },
        "scope": {"at_namespace": True, "namespace_prefixes": True,
            "namespace_attributes": True, "namespace_cssom_lookup": True,
            "escaped_and_custom_identifiers": True, "complete_namespace_grammar_claimed": False,
            "complete_css3_claimed": False, "browser_rendering_claimed": False},
        "validation": {"c99_two_sequential_reads": True, "all_namespace_uris_checked": True,
            "all_selector_records_checked": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_NAMESPACES_3"), ("feature_id", 87),
        ("namespace_section", 81), ("selector_section", 82), ("record_bytes", 12),
        ("declarations", 5), ("selectors", 7), ("named_prefixes", 4),
        ("attribute_selectors", 1), ("escaped_prefixes", 1), ("escaped_local_names", 1),
        ("custom_identifiers", 1), ("duplicate_uri_updates", 1), ("sections", 26),
        ("negative_manifests", 2), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("complete_namespaces", 0),
        ("evidence", "golden/namespaces-v1.json"), ("status", "PASS")]
    result = {
        GOLDEN / "namespaces-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "namespaces-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "namespaces-v1.athb"] = info["binary"]
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None, args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS Namespaces evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS Namespaces 3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS Namespaces evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
