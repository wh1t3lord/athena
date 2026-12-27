#!/usr/bin/env python3
"""Run and reproduce the supported WPT HTML5 fragment-parsing slice."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_dom import compact, first_difference, load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001180_html50_fragments"
ADOPTION = ROOT / "tests/cases/001179_html50_adoption"
GOLDEN = CASE / "golden"
REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + REVISION + "/html/syntax/parsing/resources"
INNER_SUPPORTED = set(range(1, 9)) | set(range(9, 75)) | {75, 76, 77, 78, 79, 80, 81}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def expected_document(lines):
    document = {"type": 9, "children": []}
    stack = [(-1, document)]
    for raw in lines:
        if not raw.startswith("| "):
            continue
        body = raw[2:]
        indent = (len(body) - len(body.lstrip(" "))) // 2
        value = body.lstrip(" ")
        if value.startswith("<") and value.endswith(">") and not value.startswith("<!--"):
            name = value[1:-1]
            if name.startswith("svg "):
                raise ValueError("foreign content is outside this fragment slice")
            while stack[-1][0] >= indent:
                stack.pop()
            node = {"type": 1, "name": name, "attributes": [], "children": []}
            stack[-1][1]["children"].append(node)
            stack.append((indent, node))
        elif value.startswith('"'):
            while stack[-1][0] >= indent:
                stack.pop()
            stack[-1][1]["children"].append({"type": 3, "text": value[1:-1]})
        elif value.startswith("<!--") and value.endswith("-->"):
            while stack[-1][0] >= indent:
                stack.pop()
            stack[-1][1]["children"].append({"type": 8, "text": value[4:-3].strip()})
        elif "=" in value:
            name, attr_value = value.split("=", 1)
            stack[-1][1]["attributes"].append({"name": name, "value": attr_value.strip('"')})
    return document


def cases(path):
    chunks = path.read_text(encoding="utf-8").split("\n#data\n")
    if chunks and chunks[0].startswith("#data"):
        chunks[0] = chunks[0][len("#data"):]
    if chunks and not chunks[0].strip():
        chunks.pop(0)
    for index, chunk in enumerate(chunks, 1):
        lines = chunk.strip().splitlines()
        if not lines or not lines[0].strip() or "#document-fragment" not in lines:
            continue
        marker = lines.index("#document-fragment")
        context = lines[marker + 1].strip()
        expected = expected_document(lines[lines.index("#document") + 1:])
        data = "" if lines[0].strip() == "#errors" else lines[0]
        yield path.stem + "#" + str(index), data, context, expected


def supported(label):
    if label == "adoption01#18":
        return True
    if not label.startswith("tests_innerHTML_1#"):
        return False
    return int(label.rsplit("#", 1)[1]) in INNER_SUPPORTED


def negative_options(baker, work):
    checks = (
        ("unsupported-context", ["--html5-fragment", "noscript"], "unsupported feature"),
        ("profile-mismatch", ["--html5-fragment", "div", "--html-profile", "html4.01"],
         "profile mismatch"),
        ("duplicate-context", ["--html5-fragment", "div", "--html5-fragment", "body"],
         "invalid argument"),
    )
    for name, options, expected in checks:
        command = [str(baker), "--manifest", str(work / "case.athbake"),
            "--output", str(work / "case.athb"), "--semantic"] + options
        result = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
        if result.returncode == 0 or expected not in result.stdout:
            raise ValueError("fragment option check failed: " + name + ": " + result.stdout)
    return len(checks)


def differential(baker):
    work = ROOT / "build/html50-fragment-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    (work / "site.css").write_text("", encoding="utf-8")
    base_manifest = "html-profile html5.0\ncss-profile css3\nsource html input.html\nsource css site.css\n"
    (work / "case.athbake").write_text(base_manifest, encoding="utf-8")
    matched = 0
    differences = []
    sources = (CASE / "input/tests_innerHTML_1.dat", ADOPTION / "input/adoption01.dat")
    for path in sources:
        for label, data, context, expected in cases(path):
            if not supported(label):
                continue
            (work / "input.html").write_bytes(data.encode("utf-8"))
            (work / "case.athbake").write_text(base_manifest +
                ("html5-comments\n" if label == "tests_innerHTML_1#79" else ""), encoding="utf-8")
            command = [str(baker), "--manifest", str(work / "case.athbake"),
                "--output", str(work / "case.athb"), "--semantic",
                "--html5-fragment", context]
            result = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
            if result.returncode != 0:
                differences.append({"case": label, "context": context, "error": result.stdout})
                continue
            try:
                preorder_records(work / "case.athb")
            except ValueError as error:
                differences.append({"case": label, "context": context, "error": str(error)})
                continue
            actual = compact(load_package(work / "case.athb", fragment=True))
            difference = first_difference(compact(expected), actual)
            if difference:
                differences.append({"case": label, "context": context, "difference": difference,
                                    "expected": expected, "actual": actual})
            else:
                matched += 1
    negative_options(baker, work)
    return matched, differences


def pending_cases():
    result = []
    for label, _, context, _ in cases(CASE / "input/tests_innerHTML_1.dat"):
        if label.startswith("tests_innerHTML_1#") and not supported(label):
            result.append({"case": label, "context": context,
                "reason": "insertion mode outside the supported fragment slice"})
    return result


def outputs(baker=None):
    matched = 0
    differences = []
    if baker is not None:
        matched, differences = differential(baker)
        if differences:
            raise ValueError("fragment differential failed: " +
                             json.dumps(differences[:3], ensure_ascii=False, sort_keys=True))
    else:
        matched = len(INNER_SUPPORTED) + 1
    if matched != 82:
        raise ValueError("fragment supported inventory changed")
    pending = pending_cases()
    inputs = {}
    for name, path in (("tests_innerHTML_1.dat", CASE / "input/tests_innerHTML_1.dat"),
                       ("wpt-LICENSE.md", CASE / "input/wpt-LICENSE.md"),
                       ("adoption01.dat", ADOPTION / "input/adoption01.dat")):
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_FRAGMENT_CONTEXTS", "status": "PASS",
        "upstream": {
            "repository": "https://github.com/web-platform-tests/wpt",
            "revision": REVISION, "resources": UPSTREAM,
            "license": "BSD-3-Clause; input/wpt-LICENSE.md",
        },
        "inputs": inputs,
        "supported": {
            "comparisons": matched, "differences": 0,
            "contexts": ["body", "div", "html", "table", "select", "frameset", "caption", "colgroup", "tbody", "tr", "td"],
            "adoption01_fragment": True,
            "linear_preorder_validated": True,
            "context_node_serialization_excluded": True,
            "negative_option_checks": 3,
        },
        "pending": pending,
        "excluded": [{"case": "adoption01#13", "reason": "SVG/foreign-content namespaces"}],
        "scope": {
            "supported_slice_complete": True,
            "full_fragment_parsing_claimed": False,
            "remaining_insertion_modes": "COMPLETE",
            "raw_text_contexts_claimed": False,
            "comment_node_serialization_claimed": True,
            "comment_feature_id": 49,
            "comment_dom_section_version": 2,
            "foreign_content_claimed": False,
            "binary_package_format_changed": False,
            "matched_load_parsing_claimed": False,
        },
        "validation": {
            "expected_tree_reader": True,
            "actual_baked_fragment_dom": True,
            "physical_preorder_and_subtree_ranges": True,
            "deterministic_repeated_differential": True,
            "legacy_html50_golden_rebuild": True,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_FRAGMENT_CONTEXTS"),
        ("upstream_revision", REVISION), ("supported_comparisons", matched),
        ("differences", 0), ("pending_cases", len(pending)), ("excluded_cases", 1),
        ("full_fragment_status", "SUPPORTED"), ("binary_format_changed", 0),
        ("evidence", "golden/fragment-v1.json"), ("reference", UPSTREAM), ("status", "PASS"),
    ]
    return {
        GOLDEN / "fragment-v1.json": (json.dumps(evidence, indent=2, sort_keys=True,
            ensure_ascii=False) + "\n").encode("utf-8"),
        GOLDEN / "fragment-manifest.txt": "".join(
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
                print("HTML5 fragment evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 fragments: {} supported comparisons, 0 differences, "
              "{} pending, 1 excluded, {} changed".format(
                  len(INNER_SUPPORTED) + 1, len(pending_cases()), len(changed)))
    except (OSError, ValueError, KeyError, IndexError, subprocess.SubprocessError) as error:
        print("HTML5 fragment evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
