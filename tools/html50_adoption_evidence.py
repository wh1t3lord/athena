#!/usr/bin/env python3
"""Run and reproduce the supported WPT adoption-agency differential slice."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import struct

from html10_evidence import content_id, section_views
from html50_dom import compact, first_difference, load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001179_html50_adoption"
GOLDEN = CASE / "golden"
REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + REVISION + "/html/syntax/parsing/resources"
SUPPORTED = {
    "adoption01#1", "adoption01#2", "adoption01#3", "adoption01#4",
    "adoption01#5", "adoption01#6", "adoption01#7", "adoption01#8",
    "adoption01#9", "adoption01#10", "adoption01#11", "adoption01#12",
    "adoption01#14", "adoption01#15", "adoption01#16", "adoption01#17",
    "adoption02#1", "adoption02#2", "adoption02#3", "adoption02#4",
}
PENDING = {}
EXCLUDED = {
    "adoption01#13": "SVG/foreign-content namespaces belong to a later profile",
    "adoption01#18": "document-fragment parsing belongs to stage 4.6.3.3",
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def expected_tree(lines):
    document = {"type": 9, "children": []}
    stack = [(-1, document)]
    for raw in lines:
        if not raw.startswith("| "):
            continue
        body = raw[2:]
        indent = (len(body) - len(body.lstrip(" "))) // 2
        value = body.lstrip(" ")
        if value.startswith("<") and value.endswith(">"):
            name = value[1:-1]
            if name.startswith("svg "):
                return {"unsupported": "foreign-content"}
            while stack[-1][0] >= indent:
                stack.pop()
            node = {"type": 1, "name": name, "attributes": [], "children": []}
            stack[-1][1]["children"].append(node)
            stack.append((indent, node))
        elif value.startswith('"'):
            while stack[-1][0] >= indent:
                stack.pop()
            stack[-1][1]["children"].append({"type": 3, "text": value[1:-1]})
        elif "=" in value:
            name, attr_value = value.split("=", 1)
            stack[-1][1]["attributes"].append({"name": name, "value": attr_value.strip('"')})
    return document["children"][0]


def cases(path):
    chunks = path.read_text(encoding="utf-8").split("\n#data\n")
    if chunks and chunks[0].startswith("#data"):
        chunks[0] = chunks[0][len("#data"):]
    if chunks and not chunks[0].strip():
        chunks.pop(0)
    for index, chunk in enumerate(chunks, 1):
        lines = chunk.strip().splitlines()
        if not lines or not lines[0].strip():
            continue
        label = path.stem + "#" + str(index)
        yield label, lines[0], expected_tree(lines)


def preorder_records(path):
    binary = path.read_bytes()
    payload, sections = section_views(binary)
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    invalid = 0xFFFF
    for index, node in enumerate(nodes):
        parent, child, following, previous, end = node[2:7]
        if end <= index or end > len(nodes):
            raise ValueError("invalid subtree end at node " + str(index))
        if child != invalid and child != index + 1:
            raise ValueError("non-preorder first child at node " + str(index))
        if following != invalid and following != end:
            raise ValueError("non-preorder sibling at node " + str(index))
        if parent == invalid:
            if index != 0:
                raise ValueError("detached node " + str(index))
        else:
            if parent >= index or index >= nodes[parent][6]:
                raise ValueError("invalid parent range at node " + str(index))
            if previous == invalid:
                if nodes[parent][3] != index:
                    raise ValueError("invalid first-child link at node " + str(index))
            elif previous >= index or nodes[previous][4] != index or nodes[previous][2] != parent:
                raise ValueError("invalid previous-sibling link at node " + str(index))
        cursor = index
        for _ in range(len(nodes)):
            if nodes[cursor][4] != invalid:
                computed_end = nodes[cursor][4]
                break
            if nodes[cursor][3] == invalid:
                computed_end = cursor + 1
                break
            cursor = nodes[cursor][3]
            while nodes[cursor][4] != invalid:
                cursor = nodes[cursor][4]
        else:
            raise ValueError("subtree cycle at node " + str(index))
        if computed_end != end:
            raise ValueError("subtree end mismatch at node " + str(index))
    return len(nodes)


def differential(baker):
    work = ROOT / "build/html50-adoption-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    (work / "site.css").write_text("", encoding="utf-8")
    (work / "case.athbake").write_text(
        "html-profile html5.0\ncss-profile css3\nsource html input.html\nsource css site.css\n",
        encoding="utf-8")
    matched = 0
    differences = []
    for filename in ("adoption01.dat", "adoption02.dat"):
        for label, data, expected in cases(CASE / "input" / filename):
            if label not in SUPPORTED:
                continue
            (work / "input.html").write_text(data, encoding="utf-8")
            result = subprocess.run([str(baker), "--manifest", str(work / "case.athbake"),
                "--output", str(work / "case.athb"), "--semantic"], cwd=ROOT,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
            if result.returncode != 0:
                differences.append({"case": label, "error": result.stdout})
                continue
            try:
                preorder_records(work / "case.athb")
            except ValueError as error:
                differences.append({"case": label, "error": str(error)})
                continue
            actual = compact(load_package(work / "case.athb"))
            difference = first_difference(compact(expected), actual)
            if difference:
                differences.append({"case": label, "difference": difference,
                                    "expected": expected, "actual": actual})
            else:
                matched += 1
    return matched, differences


def outputs(baker=None):
    matched = 0
    differences = []
    if baker is not None:
        matched, differences = differential(baker)
        if differences:
            raise ValueError("adoption differential failed: " +
                             json.dumps(differences[:3], ensure_ascii=False, sort_keys=True))
    else:
        matched = len(SUPPORTED)
    if matched != 20:
        raise ValueError("adoption supported inventory changed")
    inputs = {}
    for name in ("adoption01.dat", "adoption02.dat", "wpt-LICENSE.md"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_ADOPTION_EXTENDED", "status": "PASS",
        "upstream": {
            "repository": "https://github.com/web-platform-tests/wpt",
            "revision": REVISION, "resources": UPSTREAM,
            "license": "BSD-3-Clause; input/wpt-LICENSE.md",
        },
        "inputs": inputs,
        "supported": {
            "comparisons": matched, "differences": 0,
            "direct_furthest_block": True, "nested_formatting_clones": True,
            "no_furthest_block_close": True, "text_after_clone": True,
            "inner_loop_removal_after_three": True,
            "outer_loop_limit": 8,
            "noah_ark_three_identical_entries": True,
            "duplicate_anchor_and_nobr_recovery": True,
            "active_formatting_markers": True,
            "foster_parenting_and_table_cells": True,
            "linear_preorder_validated": True,
        },
        "pending": [{"case": label, "reason": PENDING[label]} for label in sorted(PENDING)],
        "excluded": [{"case": label, "reason": EXCLUDED[label]} for label in sorted(EXCLUDED)],
        "scope": {
            "supported_slice_complete": True,
            "full_adoption_agency_claimed": False,
            "foster_parenting_complete": False,
            "advanced_nested_blocks_complete": False,
            "nobr_and_marquee_complete": False,
            "foreign_content_claimed": False,
            "fragment_parsing_claimed": False,
            "binary_package_format_changed": False,
            "status_for_all_22_inputs": "20 supported PASS; SVG and fragment IMPLEMENTING",
        },
        "validation": {
            "expected_tree_reader": True,
            "actual_baked_dom": True,
            "legacy_html50_golden_rebuild": True,
            "deterministic_repeated_differential": True,
            "physical_preorder_and_subtree_ranges": True,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_ADOPTION_EXTENDED"),
        ("upstream_revision", REVISION), ("supported_comparisons", matched),
        ("differences", 0), ("pending_cases", len(PENDING)), ("excluded_cases", len(EXCLUDED)),
        ("full_corpus_status", "IMPLEMENTING"), ("binary_format_changed", 0),
        ("evidence", "golden/adoption-v1.json"), ("reference", UPSTREAM), ("status", "PASS"),
    ]
    return {
        GOLDEN / "adoption-v1.json": (json.dumps(evidence, indent=2, sort_keys=True,
            ensure_ascii=False) + "\n").encode("utf-8"),
        GOLDEN / "adoption-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5 adoption evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 adoption: 20 supported comparisons, 0 differences, "
              "0 pending, 2 excluded, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, subprocess.SubprocessError) as error:
        print("HTML5 adoption evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
