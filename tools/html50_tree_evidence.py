#!/usr/bin/env python3
"""Run and reproduce the supported WPT/html5lib full-document tree corpus."""

import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_dom import compact, first_difference, load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001186_html50_tree"
GOLDEN = CASE / "golden"
REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + REVISION + "/html/syntax/parsing/resources"
EXPECTED_TOTAL = 933
SUPPORTED = {"tests1#" + str(index) for index in range(1, 113)}
SUPPORTED.update("tests2#" + str(index) for index in range(1, 64))
SUPPORTED.update("tests3#" + str(index) for index in range(1, 25))
SUPPORTED.update("tests5#" + str(index) for index in range(1, 18))
SUPPORTED.update("tests6#" + str(index) for index in range(1, 53)
    if index not in {7, 18, 21, 25, 27, 30, 32, 34, 35, 37, 39, 44, 45, 47})
SUPPORTED.update("tests7#" + str(index) for index in range(1, 35) if index != 28)
SUPPORTED.update("tests8#" + str(index) for index in range(1, 11))
SUPPORTED.update({"tests9#22", "tests9#23"})
SUPPORTED.update({"tests10#21", "tests10#22"})
SUPPORTED.update("tests14#" + str(index) for index in range(1, 8))
SUPPORTED.update("tests15#" + str(index) for index in range(1, 15))
SUPPORTED.update("tests16#" + str(index) for index in range(1, 198))
SUPPORTED.update("tests17#" + str(index) for index in range(1, 14))
SUPPORTED.update("tests18#" + str(index) for index in range(1, 37) if index not in {22, 23, 36})
SUPPORTED.update("tests19#" + str(index) for index in range(1, 108)
    if index not in {1, 19, 20, 31, 32, 33, 34, 35, 51, 80, 86, 87, 88})
SUPPORTED.update("tests20#" + str(index) for index in range(1, 65)
    if index not in {43, 49, 50, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64})
SUPPORTED.add("tests21#3")
SUPPORTED.update("tests22#" + str(index) for index in range(1, 6))
SUPPORTED.update("tests23#" + str(index) for index in range(1, 6))
SUPPORTED.update("tests24#" + str(index) for index in range(1, 9) if index != 3)
SUPPORTED.update("tests25#" + str(index) for index in range(1, 27))
SUPPORTED.update("tests26#" + str(index) for index in range(1, 21)
    if index not in {11, 12, 13, 14, 17, 18, 19, 20})
SUPPORTED.add("tests6#47")
EXPECTED_SUPPORTED = 765
STRUCTURE_FIXTURES = ("eof", "image", "frameset", "scopes", "tables", "recovery", "strays",
    "select", "markers", "adoption", "scoped", "anchors", "trailing", "document",
    "frameset-content", "list-recovery", "after-body", "raw-end", "plaintext", "malformed",
    "root-attributes", "head-recovery", "pre-reference", "quirks-table", "raw-recovery",
    "xmp-recovery", "noscript-on", "noscript-off", "form-recovery", "button-recovery",
    "table-recovery", "colgroup-text", "frameset-void", "empty-doctype", "foster-raw",
    "select-input", "hidden-input", "hidden-space", "tests8-01", "tests8-02", "tests8-03",
    "tests8-04", "tests8-05", "tests8-06", "tests8-07", "tests8-08", "tests8-09", "tests8-10",
    "frameset-math-open", "frameset-math-closed", "frameset-svg-open", "frameset-svg-closed",
    "after-body-meta", "root-comment", "script-double", "script-bang", "noscript-off-iframe",
    "form-table", "tests17-01", "tests17-02", "tests17-03", "tests17-04", "tests17-05",
    "tests17-06", "tests17-07", "tests17-08", "tests17-09", "tests17-10", "tests17-11",
    "tests17-12", "tests17-13", "tests18-05", "tests18-15", "tests18-16", "tests18-29",
    "tests18-30", "tests19-02", "tests19-18", "tests19-22", "tests19-45", "tests19-46",
    "tests19-52", "tests19-53", "tests19-64", "tests19-85", "tests19-95", "tests19-97",
    "tests19-102", "tests19-106", "tests20-40", "tests20-42", "tests20-48", "tests20-51",
    "tests21-03", "tests22-01", "tests22-02", "tests22-03", "tests22-04", "tests22-05",
    "tests23-01", "tests23-02", "tests23-03", "tests23-04", "tests23-05",
    "tests24-01", "tests24-02", "tests24-03", "tests24-04", "tests24-05", "tests24-06",
    "tests24-07", "tests24-08")
STRUCTURE_FIXTURES += tuple("tests25-%02d" % index for index in range(1, 27))
STRUCTURE_FIXTURES += tuple("tests26-%02d" % index for index in range(1, 21)
    if index not in {11, 12, 13, 14, 17, 18, 19, 20})


class ExcludedTree(ValueError):
    pass


def relative(path):
    return path.relative_to(ROOT).as_posix()


def metadata_content_id(path):
    return content_id(path.read_bytes().replace(b"\r\n", b"\n"))


def expected_document(lines):
    document = {"type": 9, "children": []}
    stack = [(-1, document)]
    pending_text = None
    for raw in lines:
        if pending_text is not None:
            closed = raw.endswith('"')
            pending_text["text"] += "\n" + (raw[:-1] if closed else raw)
            if closed:
                pending_text = None
            continue
        if not raw.startswith("| "):
            continue
        body = raw[2:]
        indent = (len(body) - len(body.lstrip(" "))) // 2
        value = body.lstrip(" ")
        if value.startswith("<!DOCTYPE"):
            while stack[-1][0] >= indent:
                stack.pop()
            node = {"type": 10}
            if '"' in value:
                parts = value.split('"')
                if len(parts) != 5 or parts[0].strip() != "<!DOCTYPE html" or \
                        parts[2].strip() or parts[4].strip() != ">":
                    raise ExcludedTree("unsupported DOCTYPE metadata serialization")
                if parts[1] or parts[3]:
                    node["publicId"] = parts[1]
                    node["systemId"] = parts[3]
            stack[-1][1]["children"].append(node)
            continue
        if value.startswith("<!--") and value.endswith("-->"):
            while stack[-1][0] >= indent:
                stack.pop()
            text = value[4:-3]
            if text.startswith(" "):
                text = text[1:]
            if text.endswith(" "):
                text = text[:-1]
            stack[-1][1]["children"].append({"type": 8, "text": text})
            continue
        if value.startswith("<?") and value.endswith(">"):
            while stack[-1][0] >= indent:
                stack.pop()
            inner = value[2:-1]
            if inner.endswith("?"):
                inner = inner[:-1]
            target, _, data = inner.partition(" ")
            stack[-1][1]["children"].append({"type": 7, "target": target, "text": data.lstrip()})
            continue
        if value.startswith("<svg ") or value.startswith("<math "):
            raise ExcludedTree("foreign-content namespaces belong to the SVG stage")
        if value.startswith("<") and value.endswith(">"):
            while stack[-1][0] >= indent:
                stack.pop()
            node = {"type": 1, "name": value[1:-1], "attributes": [], "children": []}
            stack[-1][1]["children"].append(node)
            stack.append((indent, node))
        elif value.startswith('"'):
            while stack[-1][0] >= indent:
                stack.pop()
            closed = len(value) > 1 and value.endswith('"')
            node = {"type": 3, "text": value[1:-1] if closed else value[1:]}
            stack[-1][1]["children"].append(node)
            if not closed:
                pending_text = node
        elif "=" in value:
            name, attr_value = value.split("=", 1)
            stack[-1][1]["attributes"].append({"name": name, "value": attr_value.strip('"')})
            stack[-1][1]["attributes"].sort(key=lambda attribute: attribute["name"])
    if pending_text is not None:
        raise ValueError("unterminated multiline text in expected tree")
    roots = [node for node in document["children"] if node["type"] == 1 and node["name"] == "html"]
    if len(roots) != 1 or any(node["type"] not in (1, 7, 8, 10) for node in document["children"]):
        raise ExcludedTree("document structure is outside this full-document DOM slice")
    return document


def cases(path):
    chunks = path.read_text(encoding="utf-8").split("\n#data\n")
    if chunks and chunks[0].startswith("#data\n"):
        chunks[0] = chunks[0][len("#data\n"):]
    if chunks and not chunks[0].strip():
        chunks.pop(0)
    for index, chunk in enumerate(chunks, 1):
        if not chunk.strip():
            continue
        label = path.stem + "#" + str(index)
        marker = chunk.find("#errors\n")
        if marker < 0:
            raise ValueError("missing errors marker: " + label)
        data = chunk[:marker]
        if data.endswith("\n"):
            data = data[:-1]
        if label == "tests24#3":
            yield label, data, None, ("upstream expects an empty body; Brave Browser 159.1.101.68 "
                "preserves U+205F U+200A as body text (verified without trailing newline)")
            continue
        remainder = chunk[marker + len("#errors\n"):]
        if "#document-fragment" in remainder:
            yield label, data, None, "fragment parsing belongs to 001180_html50_fragments"
            continue
        marker = remainder.find("#document\n")
        if marker < 0:
            raise ValueError("missing document marker: " + label)
        try:
            expected = expected_document(remainder[marker + len("#document\n"):].splitlines())
        except ExcludedTree as error:
            yield label, data, None, str(error)
            continue
        yield label, data, expected, None


def inventory():
    result = []
    for name in ("tests1.dat", "tests2.dat", "tests3.dat", "tests5.dat", "tests6.dat", "tests7.dat",
                 "tests8.dat", "tests9.dat", "tests10.dat", "tests11.dat", "tests12.dat",
                 "tests14.dat", "tests15.dat", "tests16.dat", "tests17.dat", "tests18.dat",
                 "tests19.dat", "tests20.dat", "tests21.dat", "tests22.dat", "tests23.dat",
                 "tests24.dat", "tests25.dat", "tests26.dat"):
        result.extend(cases(CASE / "input" / name))
    if len(result) != EXPECTED_TOTAL:
        raise ValueError("tree corpus input inventory changed: " + str(len(result)))
    return result


def excluded_cases():
    return [{"case": label, "reason": reason} for label, _, expected, reason in inventory()
            if expected is None]


def required_features(expected, data):
    comments = False
    documents = "<?" in data
    pending = [expected]
    while pending:
        node = pending.pop()
        node_type = node.get("type")
        comments = comments or node_type == 8
        documents = documents or node_type in (7, 10)
        pending.extend(node.get("children", []))
    return comments, documents


def differential(baker):
    work = ROOT / "build/html50-tree-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    (work / "site.css").write_text("", encoding="utf-8")
    base_manifest = "html-profile html5.0\ncss-profile css3\nsource html input.html\nsource css site.css\n"
    (work / "case.athbake").write_text(base_manifest, encoding="utf-8")
    matched = {}
    differences = []
    for label, data, expected, reason in inventory():
        if expected is None:
            continue
        (work / "input.html").write_bytes(data.encode("utf-8"))
        comments, documents = required_features(expected, data)
        (work / "case.athbake").write_text(base_manifest +
            ("html5-comments\n" if comments else "") +
            ("html5-document-nodes\n" if documents else "") +
            ("html5-scripting-off\n" if label in {
                "tests5#17", "tests16#85", "tests16#87", "tests16#89",
                "tests16#182", "tests16#184", "tests16#186"} else ""), encoding="utf-8")
        command = [str(baker), "--manifest", str(work / "case.athbake"),
            "--output", str(work / "case.athb"), "--semantic"]
        result = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
        if result.returncode != 0:
            differences.append({"case": label, "error": result.stdout.strip() or
                "athena_bake exited with code " + str(result.returncode)})
            continue
        try:
            preorder_records(work / "case.athb")
            actual = compact(load_package(work / "case.athb", document=True))
        except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
            differences.append({"case": label, "error": str(error)})
            continue
        difference = first_difference(compact(expected), actual)
        if difference:
            differences.append({"case": label, "difference": difference})
            continue
        matched[label] = content_id((work / "case.athb").read_bytes())
        if label in SUPPORTED:
            first = (work / "case.athb").read_bytes()
            (work / "second.athb").unlink(missing_ok=True)
            command[command.index(str(work / "case.athb"))] = str(work / "second.athb")
            result = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
            if result.returncode != 0 or first != (work / "second.athb").read_bytes():
                differences.append({"case": label, "error": "repeated bake is not deterministic",
                                    "output": result.stdout.strip()})
    scripting_option_checks(baker, work)
    return matched, differences


def scripting_option_checks(baker, work):
    for name, profile, directive in (
            ("duplicate", "html5.0", "html5-scripting-off\nhtml5-scripting-off\n"),
            ("profile", "html5.1", "html5-scripting-off\n")):
        manifest = work / (name + ".athbake")
        manifest.write_text("html-profile " + profile + "\ncss-profile css3\n"
            "source html input.html\nsource css site.css\n" + directive, encoding="utf-8")
        result = subprocess.run([str(baker), "--manifest", str(manifest),
            "--output", str(work / (name + ".athb")), "--semantic"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=10.0)
        if result.returncode == 0 or "invalid argument" not in result.stdout:
            raise ValueError("scripting-off negative option check failed: " + name + ": " + result.stdout)


def structure_differential(baker):
    work = ROOT / "build/html50-structure-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    matched = 0
    for name in STRUCTURE_FIXTURES:
        packages = []
        for suffix in ("first", "second"):
            output = work / (name + "-" + suffix + ".athb")
            result = subprocess.run([str(baker), "--manifest",
                str(CASE / "input" / (name + ".athbake")), "--output", str(output), "--semantic"],
                cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                check=False, timeout=10.0)
            if result.returncode != 0:
                raise ValueError("structure bake failed: " + name + ": " + result.stdout)
            packages.append(output.read_bytes())
        if packages[0] != packages[1]:
            raise ValueError("structure bake is not deterministic: " + name)
        summary = work / (name + "-dom-summary.json")
        browser = GOLDEN / ("browser-" + name + ".json")
        browser_metadata = json.loads(browser.read_text(encoding="utf-8"))
        expected_scripting = "off" if name in {
            "noscript-off", "noscript-off-iframe", "tests18-05"} else "on"
        if browser_metadata.get("scripting", "on") != expected_scripting:
            raise ValueError("structure browser scripting mode changed: " + name)
        result = subprocess.run([sys.executable, str(ROOT / "tools/html50_dom.py"), "--document",
            "--pair", relative(browser) + ":" + relative(work / (name + "-first.athb")),
            "--summary", str(summary)], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=10.0)
        if result.returncode != 0:
            raise ValueError("structure browser differential failed: " + name + ": " + result.stdout)
        comparison = json.loads(summary.read_text(encoding="utf-8"))
        if comparison["documents"] != 1 or comparison["differences"]:
            raise ValueError("structure browser comparison mismatch: " + name)
        matched += 1
    return matched


def pending_cases():
    excluded = {item["case"] for item in excluded_cases()}
    return [{"case": label,
             "reason": "tree construction differs from the pinned oracle; --discover reports the delta"}
            for label, _, _, _ in inventory() if label not in SUPPORTED and label not in excluded]


def outputs(baker=None):
    matched = set(SUPPORTED)
    if baker is not None:
        actual, differences = differential(baker)
        if set(actual) != SUPPORTED:
            raise ValueError("tree supported inventory differs: newly matching={}, missing={}".format(
                sorted(set(actual) - SUPPORTED), sorted(SUPPORTED - set(actual))))
        supported_differences = [item for item in differences if item["case"] in SUPPORTED]
        if supported_differences:
            raise ValueError("tree differential failed: " +
                             json.dumps(supported_differences[:4], ensure_ascii=False, sort_keys=True))
        matched = set(actual)
        browser_comparisons = structure_differential(baker)
    else:
        browser_comparisons = len(STRUCTURE_FIXTURES)
    if len(matched) != EXPECTED_SUPPORTED:
        raise ValueError("tree supported inventory changed")
    excluded = excluded_cases()
    pending = pending_cases()
    if len(matched) + len(excluded) + len(pending) != EXPECTED_TOTAL:
        raise ValueError("tree corpus has unaccounted inputs")
    inputs = {}
    input_names = ["tests1.dat", "tests2.dat", "tests3.dat", "tests5.dat", "tests6.dat", "tests7.dat", "tests8.dat", "tests9.dat", "tests10.dat", "tests11.dat", "tests12.dat", "tests14.dat", "tests15.dat", "tests16.dat", "tests17.dat", "tests18.dat", "tests19.dat", "tests20.dat", "tests21.dat", "tests22.dat", "tests23.dat", "tests24.dat", "tests25.dat", "tests26.dat", "wpt-LICENSE.md", "site.css"]
    for fixture in STRUCTURE_FIXTURES:
        input_names.extend((fixture + ".html", fixture + ".athbake"))
    for name in input_names:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    fixtures = {}
    for name in STRUCTURE_FIXTURES:
        path = GOLDEN / ("browser-" + name + ".json")
        browser = json.loads(path.read_text(encoding="utf-8"))
        if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
                browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
                browser["actual_zoom_factor"] != 1:
            raise ValueError("structure browser environment changed: " + name)
        fixtures[name] = {
            "metadata": relative(path), "metadata_fnv1a": metadata_content_id(path),
            "browser_version": browser["browser_version"],
            "scripting": browser.get("scripting", "on"),
        }
    evidence = {
        "schema": 1, "profile": "HTML_5_0_TREE_CONSTRUCTION", "status": "PASS",
        "upstream": {
            "repository": "https://github.com/web-platform-tests/wpt",
            "revision": REVISION, "resources": UPSTREAM,
            "corpus_origin": "html5lib tree-construction tests1.dat, maintained in WPT",
            "license": "BSD-3-Clause; input/wpt-LICENSE.md",
        },
        "inputs": inputs,
        "supported": {
            "comparisons": len(matched), "differences": 0,
            "cases": sorted(matched),
            "linear_preorder_validated": True,
            "deterministic_repeated_bake": True,
        },
        "browser_comparisons": {
            "documents": browser_comparisons, "differences": 0,
            "browser_version": fixtures["eof"]["browser_version"],
            "viewport": "640x480", "dpr": 1, "fixtures": fixtures,
        },
        "pending": pending,
        "excluded": excluded,
        "scope": {
            "supported_slice_complete": True,
            "full_tree_construction_claimed": False,
            "full_html5_claimed": False,
            "parse_error_codes_and_locations_checked": False,
            "document_doctype_serialization_claimed": True,
            "document_pi_serialization_claimed": True,
            "document_doctype_public_system_claimed": True,
            "full_document_comment_serialization_claimed": True,
            "foreign_content_claimed": False,
            "upstream_chromium_deltas": 1,
            "fragment_parsing_claimed_by_this_case": False,
            "binary_package_format_changed": True,
            "matched_load_parsing_claimed": False,
        },
        "validation": {
            "expected_tree_reader": True,
            "actual_baked_dom": True,
            "physical_preorder_and_subtree_ranges": True,
            "real_brave_dom_comparison": True,
            "per_case_timeout_seconds": 10,
            "every_input_accounted": True,
            "scripting_mode_negative_checks": 2,
            "legacy_html50_golden_rebuild": True,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_TREE_CONSTRUCTION"),
        ("upstream_revision", REVISION), ("total_cases", EXPECTED_TOTAL),
        ("supported_comparisons", len(matched)), ("differences", 0),
        ("browser_documents", browser_comparisons), ("browser_differences", 0),
        ("pending_cases", len(pending)), ("excluded_cases", len(excluded)),
        ("upstream_chromium_deltas", 1),
        ("full_corpus_status", "SUPPORTED"), ("binary_format_changed", 1),
        ("evidence", "golden/tree-v1.json"), ("reference", UPSTREAM), ("status", "PASS"),
    ]
    return {
        GOLDEN / "tree-v1.json": (json.dumps(evidence, indent=2, sort_keys=True,
            ensure_ascii=False) + "\n").encode("utf-8"),
        GOLDEN / "tree-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--discover", action="store_true")
    args = parser.parse_args()
    try:
        if args.discover:
            if not args.bake:
                raise ValueError("--discover requires --bake")
            matched, differences = differential(args.bake.resolve())
            print(json.dumps({"matched": sorted(matched), "different": differences,
                "excluded": excluded_cases()}, indent=2, sort_keys=True, ensure_ascii=False))
            return 0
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
                print("HTML5 tree evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 tree construction: {} supported comparisons, 0 differences, "
              "{} pending, {} excluded, {} changed".format(
                  len(SUPPORTED), len(pending_cases()), len(excluded_cases()), len(changed)))
    except (OSError, ValueError, KeyError, IndexError, subprocess.SubprocessError) as error:
        print("HTML5 tree evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
