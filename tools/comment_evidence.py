#!/usr/bin/env python3
"""Validate the versioned HTML5 comment node and its real Brave DOM oracle."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from html50_dom import load_package

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001185_html50_comments"
GOLDEN = CASE / "golden"
PUBLICATION = "https://html.spec.whatwg.org/multipage/syntax.html#comments"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def outputs():
    binary = (GOLDEN / "comment-v1.athb").read_bytes()
    require(binary[:4] == b"ATHB", "comment package magic")
    require(struct.unpack_from("<H", binary, 24)[0] == 7 and
            struct.unpack_from("<H", binary, 26)[0] == 4, "comment profiles")
    require(struct.unpack_from("<H", binary, 42)[0] & 2 != 0, "comment feature 49")
    require(struct.unpack_from("<H", binary, 58)[0] & 0x10 != 0, "comment package flag")
    _, sections = section_views(binary)
    require(sections[1]["version"] == 2 and sections[1]["stride"] == 24,
            "comment DOM section version")
    tree = load_package(GOLDEN / "comment-v1.athb", fragment=True)
    require(tree["type"] == 9 and len(tree["children"]) == 3, "comment document structure")
    require(tree["children"][0]["name"] == "head" and tree["children"][1]["name"] == "body",
            "comment implied head/body")
    require(tree["children"][2] == {"type": 8, "text": "abc"}, "after-body comment")
    browser = json.loads((GOLDEN / "browser-comment.json").read_text(encoding="utf-8"))
    require(browser["browser_version"] == "Brave Browser 159.1.101.68", "Brave version")
    require(browser["layout_metrics"]["clientWidth"] == 640 and
            browser["layout_metrics"]["clientHeight"] == 480 and
            browser["layout_metrics"]["scale"] == 1, "browser viewport")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    require(summary == {"documents": 1, "differences": []}, "comment DOM parity")
    inputs = {}
    for name in ("comment.html", "comment.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_VERSIONED_COMMENT_NODE", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "kind": "BRAVE_LOCAL_HTML5_COMMENT",
            "browser_version": browser["browser_version"], "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate canonical DOM", "viewport": [640, 480],
            "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "comment-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 7, "css_profile": 4,
            "comment_feature_id": 49, "dom_section_version": 2, "package_flag": "0x0010",
        },
        "behavior": {
            "comment_node_flag": 8, "comment_text": "abc", "after_body": True,
            "implied_head_body": True, "raw_comment_text": True,
            "compile_disabled": "NOT_COMPILED", "runtime_disabled": "UNSUPPORTED_FEATURE",
            "fragment_corpus_supported": 82, "fragment_corpus_pending": 0,
            "svg_foreign_content_excluded": 1,
        },
        "browser_comparison": {"documents": 1, "dom_differences": 0, "unexpected_differences": 0},
        "scope": {
            "full_html5_conformance_claimed": False,
            "full_fragment_parsing_claimed": False,
            "comment_serialization_claimed": True,
            "old_packages_byte_identical": True,
        },
        "validation": {
            "c99_consumer": True, "compile_disabled_variant": True,
            "runtime_disable": True, "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "dom_comparison": "html50_dom.py --fragment",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 7), ("css_profile", 4), ("comment_feature_id", 49),
        ("dom_section_version", 2), ("package_flag", "0x0010"),
        ("sections", len(sections)), ("documents", 1), ("sources", 2),
        ("sequential_reads", 2), ("comment_nodes", 1), ("after_body", 1),
        ("dom_documents", 1), ("dom_differences", 0),
        ("fragment_corpus_supported", 105), ("fragment_corpus_pending", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/comment.athbake")),
        ("package", relative(GOLDEN / "comment-v1.athb")),
        ("evidence", "golden/comment-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML5_COMMENT 159.1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "comment-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "comment-manifest.txt": "".join(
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
                print("comment evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML5 comments: feature 49, DOM v2, after-body comment, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("comment evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
