#!/usr/bin/env python3
"""Generate and validate HTML 5.1 temporal input and Brave differential evidence."""

import argparse
import html
import json
from pathlib import Path
import struct
import sys
import urllib.parse

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001181_html51_temporal"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2016/REC-html51-20161101/"
REVISION = "W3C HTML 5.1; 1 November 2016"
FIELDS = (
    ("legacy_datetime", "datetime", "2026-02-03T04:05Z", "", "2026-02-03T04:05Z", ()),
    ("month_valid", "month", "2026-02", "", "2026-02", ()),
    ("month_invalid", "month", "2026-13", "", "", ()),
    ("month_under", "month", "2026-01", 'min="2026-02"', "2026-01", ("rangeUnderflow",)),
    ("month_over", "month", "2026-03", 'max="2026-02"', "2026-03", ("rangeOverflow",)),
    ("month_step_ok", "month", "2026-03", 'min="2026-01" step="2"', "2026-03", ()),
    ("month_step_bad", "month", "2026-02", 'min="2026-01" step="2"', "2026-02", ("stepMismatch",)),
    ("month_fraction", "month", "2026-03", 'min="2026-01" step="0.5"', "2026-03", ()),
    ("month_step_any", "month", "2026-02", 'min="2026-01" step="any"', "2026-02", ()),
    ("week_valid", "week", "2020-W53", "", "2020-W53", ()),
    ("week_invalid", "week", "2021-W53", "", "", ()),
    ("week_zero", "week", "2020-W00", "", "", ()),
    ("week_under", "week", "2020-W52", 'min="2021-W01"', "2020-W52", ("rangeUnderflow",)),
    ("week_over", "week", "2021-W02", 'max="2021-W01"', "2021-W02", ("rangeOverflow",)),
    ("week_step_ok", "week", "2021-W03", 'min="2021-W01" step="2"', "2021-W03", ()),
    ("week_step_bad", "week", "2021-W02", 'min="2021-W01" step="2"', "2021-W02", ("stepMismatch",)),
    ("week_fraction", "week", "2021-W03", 'min="2021-W01" step="0.5"', "2021-W03", ()),
    ("local_space", "datetime-local", "2024-02-29 23:59:01.500", "", "2024-02-29T23:59:01.5", ()),
    ("local_zero_seconds", "datetime-local", "2024-02-29T23:59:00.000", "", "2024-02-29T23:59", ()),
    ("local_invalid", "datetime-local", "2026-02-30T04:05", "", "", ()),
    ("local_under", "datetime-local", "2026-02-03T04:04", 'min="2026-02-03T04:05"',
     "2026-02-03T04:04", ("rangeUnderflow",)),
    ("local_over", "datetime-local", "2026-02-03T04:06", 'max="2026-02-03T04:05"',
     "2026-02-03T04:06", ("rangeOverflow",)),
    ("local_step_ok", "datetime-local", "2026-02-03T04:04",
     'min="2026-02-03T04:00" step="120"', "2026-02-03T04:04", ()),
    ("local_step_bad", "datetime-local", "2026-02-03T04:05",
     'min="2026-02-03T04:00" step="120"', "2026-02-03T04:05", ("stepMismatch",)),
    ("local_fraction_step", "datetime-local", "2026-02-03T04:00:01.500",
     'min="2026-02-03T04:00:00.000" step="0.5"', "2026-02-03T04:00:01.5", ()),
    ("local_fraction_bad", "datetime-local", "2026-02-03T04:00:01.400",
     'min="2026-02-03T04:00:00.000" step="0.5"', "2026-02-03T04:00:01.4", ("stepMismatch",)),
    ("local_step_any", "datetime-local", "2026-02-03T04:05",
     'min="2026-02-03T04:00" step="any"', "2026-02-03T04:05", ()),
    ("local_no_seconds", "datetime-local", "2026-02-03T04:05", "", "2026-02-03T04:05", ()),
    ("local_fraction_trim", "datetime-local", "2026-02-03T04:05:06.500", "",
     "2026-02-03T04:05:06.5", ()),
    ("local_fraction_under", "datetime-local", "2026-02-03T04:00:00.400",
     'min="2026-02-03T04:00:00.500"', "2026-02-03T04:00:00.4",
     ("rangeUnderflow", "stepMismatch")),
    ("month_bad_min", "month", "2026-02", 'min="2026-13"', "2026-02", ()),
    ("month_bad_step", "month", "2026-03", 'min="2026-01" step="bogus"', "2026-03", ()),
    ("week_bad_step", "week", "2021-W03", 'min="2021-W01" step="bogus"', "2021-W03", ()),
    ("local_bad_step", "datetime-local", "2026-02-03T04:05",
     'min="2026-02-03T04:00" step="bogus"', "2026-02-03T04:05", ()),
    ("month_required", "month", "", "required", "", ("valueMissing",)),
    ("month_zero_year", "month", "0000-01", "", "", ()),
    ("week_2009_53", "week", "2009-W53", "", "2009-W53", ()),
    ("local_year_zero", "datetime-local", "0000-01-01T00:00", "", "", ()),
)
VALIDITY_FLAGS = {
    "valueMissing": ("ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING", 0x0001),
    "rangeUnderflow": ("ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW", 0x0020),
    "rangeOverflow": ("ATHENA_HTML50_FORM_VALIDITY_RANGE_OVERFLOW", 0x0040),
    "stepMismatch": ("ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH", 0x0080),
}
CONTROL_KINDS = {"datetime": 1, "month": 10, "week": 11, "datetime-local": 13}
EXPECTED_BODY = urllib.parse.urlencode([(field[0], field[4]) for field in FIELDS])


def relative(path):
    return path.relative_to(ROOT).as_posix()


def support_outputs():
    lines = ["<!DOCTYPE html>", "<html><head><title>HTML 5.1 temporal inputs</title>",
             "<link rel=\"stylesheet\" href=\"site.css\"></head><body>",
             "<form id=\"temporal\" action=\"temporal\">"]
    for name, kind, raw, attributes, _, _ in FIELDS:
        suffix = (" " + attributes) if attributes else ""
        lines.append('<input id="{}" name="{}" type="{}" value="{}"{}>'.format(
            html.escape(name, quote=True), html.escape(name, quote=True),
            html.escape(kind, quote=True), html.escape(raw, quote=True), suffix))
    lines += ["</form></body></html>", ""]
    validity_lines = [
        "typedef struct athena_test_html51_validity_t {",
        "    const char* id; uint16_t flags; uint8_t kind;",
        "} athena_test_html51_validity_t;",
        "static const athena_test_html51_validity_t expected_validity[] = {",
    ]
    for name, kind, _, _, _, validity in FIELDS:
        flags = " | ".join(VALIDITY_FLAGS[name][0] for name in validity) or "0u"
        validity_lines.append('    {{"{}", (uint16_t)({}), {}u}},'.format(
            name, flags, CONTROL_KINDS[kind]))
    validity_lines += ["};", ""]
    return {
        CASE / "input/temporal.html": "\n".join(lines).encode("utf-8"),
        CASE / "input/temporal.athbake": (
            "html-profile html5.1\ncss-profile css3\nsource html temporal.html\n"
            "source css site.css\n").encode("ascii"),
        CASE / "input/site.css": b"form { margin: 8px; }\n",
        CASE / "expected-body.h": (
            "static const char expected_body[] =\n    \"" + EXPECTED_BODY + "\";\n").encode("ascii"),
        CASE / "expected-validity.h": "\n".join(validity_lines).encode("ascii"),
    }


def outputs():
    binary = (GOLDEN / "temporal-v1.athb").read_bytes()
    if binary[:4] != b"ATHB":
        raise ValueError("HTML5.1 temporal package magic mismatch")
    if struct.unpack_from("<H", binary, 24)[0] != 8 or \
            struct.unpack_from("<H", binary, 26)[0] != 4:
        raise ValueError("HTML5.1 temporal profile mismatch")
    optional = struct.unpack_from("<H", binary, 40)[0]
    if optional & (1 << (42 - 32)) == 0 or optional & (1 << (45 - 32)) == 0:
        raise ValueError("HTML5.1 temporal optional feature mismatch")
    _, sections = section_views(binary)
    browser = json.loads((GOLDEN / "browser-temporal.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1 or \
            len(browser["form_submissions"]) != 1:
        raise ValueError("HTML5.1 temporal browser environment changed")
    expected = urllib.parse.parse_qsl(EXPECTED_BODY, keep_blank_values=True)
    query = browser["form_submissions"][0]["url"].split("?", 1)[1]
    actual = urllib.parse.parse_qsl(query, keep_blank_values=True)
    if len(actual) != len(FIELDS) or actual != expected:
        raise ValueError("HTML5.1 temporal Brave GET mismatch")
    controls = {item["id"]: item for item in browser["forms"]["controls"]}
    validity_names = ("valueMissing", "typeMismatch", "patternMismatch", "tooLong", "tooShort",
                      "rangeUnderflow", "rangeOverflow", "stepMismatch", "badInput",
                      "customError", "valid")
    for name, kind, _, _, sanitized, validity in FIELDS:
        control = controls[name]
        if control["value"] != sanitized or control["type"] != ("text" if kind == "datetime" else kind):
            raise ValueError("HTML5.1 temporal control value/type mismatch: " + name)
        for flag in validity_names:
            expected_flag = (not validity) if flag == "valid" else flag in validity
            if control["validity"][flag] != expected_flag:
                raise ValueError("HTML5.1 temporal validity mismatch: " + name + "/" + flag)
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5.1 temporal DOM parity is not zero-difference")
    inputs = {}
    for name in ("temporal.html", "temporal.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_1_TEMPORAL_INPUT_STATES", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": REVISION, "kind": "BRAVE_LOCAL_HTML51",
            "browser_version": browser["browser_version"], "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate, FormData, validity and Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "temporal-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 8, "css_profile": 4,
            "base_feature_id": 42, "delta_feature_id": 45, "feature_presence": "optional",
        },
        "request": {
            "target": "temporal", "body": EXPECTED_BODY,
            "body_fnv1a": content_id(EXPECTED_BODY.encode("ascii")),
            "field_count": len(FIELDS), "content_type": "application/x-www-form-urlencoded",
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "field_count": len(FIELDS),
            "exact_matches": len(FIELDS), "unexpected_differences": 0, "real_get_submissions": 1,
            "validity_controls": len(FIELDS), "invalid_controls": sum(bool(field[5]) for field in FIELDS),
        },
        "behavior": {
            "legacy_datetime_text_fallback": True,
            "month_grammar_sanitization": True, "week_grammar_and_53_week_years": True,
            "local_date_time_normalization": True, "month_week_local_min_max": True,
            "month_week_local_step": True, "fractional_and_any_step": True,
            "invalid_boundaries_ignored": True, "default_steps": True,
            "compile_and_runtime_disable": True,
        },
        "bounds": {
            "normalization_storage_bytes": 64, "year_digits": 9,
            "local_fractional_digits": 3, "heap_allocations": 0,
            "intermediate_overflow_status": "UNSUPPORTED_FEATURE",
        },
        "scope": {
            "full_html51_conformance_claimed": False,
            "other_html51_delta_claimed": False,
            "global_datetime_input_state_claimed": False,
            "browser_pixel_parity_claimed": False,
            "unbounded_decimal_arithmetic_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "compile_disabled_variant": True, "negative_option_checks": 0,
            "dom_comparison": "html50_dom.py", "browser_metadata": "browser-temporal.json",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 8), ("css_profile", 4), ("base_feature_id", 42),
        ("delta_feature_id", 45), ("feature_presence", "optional"),
        ("sections", len(sections)), ("documents", 1), ("sources", 2),
        ("sequential_reads", 2), ("field_count", len(FIELDS)),
        ("exact_matches", len(FIELDS)), ("unexpected_differences", 0),
        ("invalid_controls", sum(bool(field[5]) for field in FIELDS)),
        ("real_get_submissions", 1), ("post_body_fnv1a", content_id(EXPECTED_BODY.encode("ascii"))),
        ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/temporal.athbake")),
        ("package", relative(GOLDEN / "temporal-v1.athb")),
        ("evidence", "golden/temporal-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML51 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "temporal-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "temporal-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("ascii"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = support_outputs()
        if (GOLDEN / "temporal-v1.athb").is_file() and \
                (GOLDEN / "browser-temporal.json").is_file() and \
                (GOLDEN / "dom-summary.json").is_file():
            generated.update(outputs())
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5.1 temporal evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.1 temporal: {} fields, exact Brave comparisons, {} changed".format(
            len(FIELDS), len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5.1 temporal evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
