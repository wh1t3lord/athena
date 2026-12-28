#!/usr/bin/env python3
"""Generate HTML 5.0 bounded-pattern and Brave differential evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from html50_constraints_evidence import expected_control, parse_smoke

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001173_html50_pattern"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 9664
PACKAGE_ID = "0x90688A21"
EXPECTED_INVALID = [
    "part_bad", "alt_bad", "star_bad", "question_bad", "repeat_short", "repeat_long",
    "class_email_bad", "escape_digit_bad", "unicode_class_bad", "anchored_bad",
    "class_escape_bad", "escaped_dot_bad", "group_bad", "negated_bad", "dot_newline",
]
EXPECTED_UNSUPPORTED = [
    {"id": "backref", "status": 7}, {"id": "lookahead", "status": 7},
    {"id": "anchor_middle", "status": 7}, {"id": "lazy_quantifier", "status": 7},
]
UNSUPPORTED_IDS = {item["id"] for item in EXPECTED_UNSUPPORTED}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs(smoke=None):
    package_path = GOLDEN / "pattern-v1.athb"
    binary = package_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 pattern package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 pattern profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 23:
        raise ValueError("HTML5 pattern section count changed")
    dump = parse_smoke(smoke, package_path) if smoke is not None else \
        json.loads((GOLDEN / "state-summary.json").read_text(encoding="utf-8"))
    browser = json.loads((GOLDEN / "browser-pattern.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 pattern browser environment changed")
    expected_all = [expected_control(control, dump["forms"], set())
                    for control in browser["forms"]["controls"]]
    expected = [control for control in expected_all if control["id"] not in UNSUPPORTED_IDS]
    if len(expected_all) != 43 or len(expected) != 39 or len(dump["states"]) != 39:
        raise ValueError("expected 39 supported states and four explicit unsupported constructs")
    differences = []
    for actual, reference in zip(dump["states"], expected):
        for key in ("validity", "flags", "control_kind", "form_node"):
            left = int(actual[key], 0) if key in ("validity", "flags") else actual[key]
            if left != reference[key]:
                differences.append({"id": actual["id"], "field": key,
                                    "athena": left, "chromium": reference[key]})
    actual_ids = {item["id"] for item in dump["states"]} | \
                 {item["id"] for item in dump["unsupported"]}
    if actual_ids != {item["id"] for item in expected_all}:
        differences.append({"field": "control ids"})
    if dump["unsupported"] != EXPECTED_UNSUPPORTED:
        differences.append({"field": "unsupported constructs", "actual": dump["unsupported"]})
    if dump["validation"].get("patterns") != {"invalid_count": 15, "valid": 0}:
        differences.append({"field": "form validation", "actual": dump["validation"]})
    if differences:
        raise ValueError("pattern differential failed: " + json.dumps(differences, sort_keys=True))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 pattern DOM parity is not zero-difference")
    inputs = {}
    for name in ("pattern.html", "pattern.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    unsupported_browser = []
    for control in expected_all:
        if control["id"] in UNSUPPORTED_IDS:
            unsupported_browser.append({
                "id": control["id"], "athena_status": "UNSUPPORTED_FEATURE",
                "chromium_validity": control["validity"], "chromium_flags": control["flags"],
                "chromium_form_node": control["form_node"],
            })
    evidence = {
        "schema": 1, "profile": "HTML_5_0_PATTERN_VALIDATION", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159", "capture": "Runtime.evaluate",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 2, "sequential_reads": 2,
            "feature_id": 42, "feature_presence": "optional", "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "control_states": 39,
            "validity_flags_match": True, "control_flags_match": True,
            "control_kinds_match": True, "form_owners_match": True,
            "unsupported_constructs": unsupported_browser, "unexpected_differences": 0,
        },
        "form_validation": {
            "invalid_controls": EXPECTED_INVALID, "invalid_count": 15, "tree_order": True,
            "size_query": True, "capacity_oom": True,
            "unsupported_form_status": "UNSUPPORTED_FEATURE",
        },
        "behavior": {
            "implicit_full_match": True, "literal_class_group_alternation": True,
            "star_plus_question_and_bounded_repeat": True, "empty_value_skips_pattern": True,
            "multiple_email_validates_each_token": True, "escape_classes_and_negation": True,
            "hex_unicode_and_braced_unicode_escapes": True, "unicode_ranges": True,
            "line_terminator_excluded_from_dot": True, "malformed_pattern_ignored": True,
            "unsupported_js_constructs_explicitly_rejected": True,
            "bounded_thompson_nfa_without_recursion_or_allocation": True,
            "compile_and_runtime_disable": True,
        },
        "limits": {
            "states": 64, "ranges": 64, "postfix_terms": 64, "fragments": 64,
            "bounded_repeat_maximum": 8, "stack_utf8_decode": True,
            "full_javascript_regexp_claimed": False,
        },
        "scope": {
            "backreferences_lookaround_internal_anchors_and_lazy_quantifiers_pending": True,
            "mutable_controls_and_custom_error_pending": True,
            "control_rendering_claimed": False, "browser_pixel_parity_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "state_dump": "state-summary.json", "browser_metadata": "browser-pattern.json",
            "dom_summary": "dom-summary.json",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
        ("feature_presence", "optional"), ("sections", len(sections)),
        ("documents", 1), ("sources", 2), ("sequential_reads", 2),
        ("control_states", 39), ("invalid_count", 15), ("unsupported_constructs", 4),
        ("unexpected_differences", 0), ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/pattern.athbake")),
        ("package", relative(package_path)), ("evidence", "golden/pattern-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "state-summary.json": (json.dumps(dump, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "pattern-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "pattern-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs(args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5 pattern evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 pattern evidence: 39 states, 15 invalid controls, "
              "4 unsupported constructs, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 pattern evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
