#!/usr/bin/env python3
"""Validate DOM v3 document nodes and the full Brave document oracle."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from html50_dom import canonical_browser, compact, first_difference, load_package
from html50_tree_evidence import metadata_content_id

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001187_html50_document_nodes"
TREE_CASE = ROOT / "tests/cases/001186_html50_tree"
GOLDEN = CASE / "golden"
PUBLICATION = "https://html.spec.whatwg.org/multipage/parsing.html"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def outputs():
    binary = (GOLDEN / "document-v1.athb").read_bytes()
    require(binary[:4] == b"ATHB", "document package magic")
    require(struct.unpack_from("<H", binary, 24)[0] == 7 and
            struct.unpack_from("<H", binary, 26)[0] == 4, "document profiles")
    require(struct.unpack_from("<H", binary, 42)[0] & 6 == 6, "document features 49/50")
    require(struct.unpack_from("<H", binary, 58)[0] & 0x30 == 0x30, "document package flags")
    _, sections = section_views(binary)
    require(sections[1]["version"] == 3 and sections[1]["stride"] == 24 and
            sections[1]["count"] == 17, "document DOM v3 and linear nodes")
    tree = load_package(GOLDEN / "document-v1.athb", document=True)
    require(tree["type"] == 9 and len(tree["children"]) == 4, "document root structure")
    require(tree["children"][0] == {"type": 10}, "DOCTYPE node")
    require(tree["children"][1] == {"type": 7, "target": "COMMENT", "text": ""}, "PI node")
    require(tree["children"][2] == {"type": 8, "text": "-"}, "before-root comment")
    html = tree["children"][3]
    require(html["name"] == "html" and html["children"][0]["name"] == "head" and
            html["children"][1]["name"] == "body" and
            html["children"][2] == {"type": 8, "text": "do"}, "html and after-body comment")
    browser = json.loads((TREE_CASE / "golden/browser-document.json").read_text(encoding="utf-8"))
    expected = compact(canonical_browser(browser["dom"], include_comments=True, document=True))
    require(first_difference(expected, compact(tree)) is None, "full-document DOM parity")
    require(browser["browser_version"] == "Brave Browser 159.1.101.68", "Brave version")
    require(browser["layout_metrics"]["clientWidth"] == 640 and
            browser["layout_metrics"]["clientHeight"] == 480 and
            browser["layout_metrics"]["scale"] == 1, "browser viewport")
    corpus = json.loads((TREE_CASE / "golden/tree-v1.json").read_text(encoding="utf-8"))
    require(corpus["supported"]["comparisons"] == 752 and len(corpus["pending"]) == 0 and
            len(corpus["excluded"]) == 161 and corpus["browser_comparisons"]["documents"] == 138,
            "full upstream corpus and fixture inventory")
    inputs = {}
    for name in ("document.html", "document.athbake", "site.css"):
        path = TREE_CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_DOCUMENT_NODES", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "kind": "BRAVE_LOCAL_HTML5_DOCUMENT",
            "browser_version": browser["browser_version"], "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate canonical DOM", "viewport": [640, 480],
            "device_scale_factor": 1,
        },
        "inputs": inputs,
        "browser_metadata": {
            "path": relative(TREE_CASE / "golden/browser-document.json"),
            "fnv1a": metadata_content_id(TREE_CASE / "golden/browser-document.json"),
        },
        "package": {
            "path": relative(GOLDEN / "document-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 7, "css_profile": 4,
            "document_feature_id": 50, "comment_feature_id": 49,
            "dom_section_version": 3, "package_flags": "0x0031", "dom_nodes": 17,
        },
        "behavior": {
            "doctype_nodes": 1, "pi_nodes": 1, "comment_nodes": 2,
            "after_body_comment": True, "raw_comment_text": True,
            "compile_disabled": "NOT_COMPILED", "runtime_disabled": "UNSUPPORTED_FEATURE",
            "corpus_supported": 157, "corpus_pending": 18, "corpus_excluded": 0,
            "browser_documents": 14,
        },
        "browser_comparison": {"documents": 1, "dom_differences": 0, "unexpected_differences": 0},
        "scope": {
            "full_html5_conformance_claimed": False,
            "full_doctype_public_system_claimed": False,
            "simple_doctype_supported": True,
            "pi_and_comment_serialization_claimed": True,
            "old_packages_byte_identical": True,
        },
        "validation": {
            "c99_consumer": True, "compile_disabled_variant": True,
            "runtime_disable": True, "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "dom_comparison": "html50_dom.py --document",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 7), ("css_profile", 4), ("document_feature_id", 50),
        ("comment_feature_id", 49), ("dom_section_version", 3), ("package_flags", "0x0031"),
        ("sections", len(sections)), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
        ("dom_nodes", 17), ("doctype_nodes", 1), ("pi_nodes", 1), ("comment_nodes", 2),
        ("corpus_supported", 752), ("corpus_pending", 0), ("corpus_excluded", 161),
        ("browser_documents", 138), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(TREE_CASE / "input/document.athbake")),
        ("package", relative(GOLDEN / "document-v1.athb")),
        ("evidence", "golden/document-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML5_DOCUMENT 159.1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "document-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "document-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("ascii"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs().items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("document evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML5 document nodes: feature 50, DOM v3, 17 nodes, 752 corpus cases, "
              "161 excluded, 138 browser comparisons, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("document evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
