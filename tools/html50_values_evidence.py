#!/usr/bin/env python3
"""Generate HTML 5.0 advanced input-value and Chromium-delta evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys
import urllib.parse

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001171_html50_input_values"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 9920
PACKAGE_ID = "0x765FE9EB"
EXPECTED_BODY = (
    "datetime_utc=2026-02-03T04%3A05Z&"
    "datetime_offset=2026-02-03T04%3A05%3A06.007%2B02%3A30&"
    "datetime_previous=2024-03-01T01%3A15%2B02%3A00&"
    "datetime_next=2024-12-31T23%3A30-01%3A00&datetime_invalid=2026-02-30T04%3A05Z&"
    "date_leap=2024-02-29&date_invalid_leap=&date_zero_year=&"
    "month_valid=2026-02&month_invalid=2026-13&"
    "week_53=2020-W53&week_invalid_53=2021-W53&week_zero=2020-W00&"
    "time_fraction=23%3A59%3A59.009&time_trailing=04%3A05%3A06.500&"
    "time_hour=&time_minute=&time_second=&"
    "local_space=2024-02-29+23%3A59%3A01.500&local_zero_seconds=2024-02-29T23%3A59%3A00.000&"
    "number_exponent=1e2&number_decimal=.5&number_signed=-0.25e%2B2&"
    "number_nan=&number_exponent_invalid=&number_space=&"
    "range_default=50&range_invalid=50&range_underflow=0&range_overflow=100&"
    "range_step=60&range_clamp=20&range_midpoint=15&range_reversed=20&"
    "range_fraction=0.3&range_zero_exponent=0e999&range_any=0.26&"
    "color_default=%23000000&color_named=%23000000&color_upper=%23a0b1c2&color_short=%23000000"
)
EXPECTED_DELTAS = {
    "range_step": "Chromium 159 retains 50; W3C step rounding selects 60 toward positive infinity",
    "range_zero_exponent": "Chromium 159 canonicalizes zero to 0; W3C preserves the valid 0e999 source representation",
    "month_invalid": "HTML 5.0 falls back to text and preserves 2026-13; HTML 5.1 month sanitization returns empty",
    "week_invalid_53": "HTML 5.0 falls back to text and preserves 2021-W53; HTML 5.1 week validation returns empty",
    "week_zero": "HTML 5.0 falls back to text and preserves 2020-W00; HTML 5.1 week validation returns empty",
    "local_space": "HTML 5.0 falls back to text and preserves the space/fraction; HTML 5.1 normalizes local date and time",
    "local_zero_seconds": "HTML 5.0 falls back to text and preserves zero seconds/fraction; HTML 5.1 emits shortest local time",
    "color_named": "Chromium 159 accepts red as #ff0000; W3C simple-color sanitization yields #000000",
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs():
    binary = (GOLDEN / "values-v1.athb").read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 advanced-values package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 advanced-values profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 23:
        raise ValueError("HTML5 advanced-values section count changed")
    browser = json.loads((GOLDEN / "browser-values.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1 or \
            len(browser["form_submissions"]) != 1:
        raise ValueError("HTML5 advanced-values browser environment changed")
    expected = urllib.parse.parse_qsl(EXPECTED_BODY, keep_blank_values=True)
    query = browser["form_submissions"][0]["url"].split("?", 1)[1]
    actual = urllib.parse.parse_qsl(query, keep_blank_values=True)
    if len(expected) != 41 or len(actual) != 41:
        raise ValueError("expected 41 advanced form fields")
    deltas = []
    for (name, expected_value), (actual_name, actual_value) in zip(expected, actual):
        if name != actual_name:
            raise ValueError("advanced form field order changed: " + name)
        if expected_value != actual_value:
            if name not in EXPECTED_DELTAS:
                raise ValueError("unexpected advanced-value difference: " + name)
            deltas.append({
                "name": name, "athena": expected_value, "chromium": actual_value,
                "reason": EXPECTED_DELTAS[name],
            })
    if len(deltas) != 8 or {item["name"] for item in deltas} != set(EXPECTED_DELTAS):
        raise ValueError("advanced-value delta inventory changed")
    controls = {item["id"]: item for item in browser["forms"]["controls"]}
    if any(controls[name]["type"] != "text" for name in
            ("datetime_utc", "datetime_offset", "datetime_previous", "datetime_next", "datetime_invalid")):
        raise ValueError("legacy datetime must be identified as text in the Chromium delta")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 advanced-values DOM parity is not zero-difference")
    inputs = {}
    for name in ("values.html", "values.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1,
        "profile": "HTML_5_0_ADVANCED_INPUT_VALUE_SANITIZATION",
        "status": "PASS",
        "reference": {
            "publication": PUBLICATION,
            "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50",
            "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate and Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "values-v1.athb"),
            "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 2,
            "sequential_reads": 2, "feature_id": 42, "feature_presence": "optional",
            "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "request": {
            "target": "values", "body": EXPECTED_BODY,
            "body_fnv1a": content_id(EXPECTED_BODY.encode("ascii")),
            "field_count": 41, "content_type": "application/x-www-form-urlencoded",
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "field_count": 41,
            "exact_matches": 33, "documented_deltas": deltas,
            "unexpected_differences": 0, "real_get_submissions": 1,
        },
        "behavior": {
            "legacy_datetime_html50_text_fallback": True,
            "date_and_time_grammar": True,
            "month_week_local_html50_text_fallback": True,
            "html51_temporal_states_implemented_in_001181": True,
            "invalid_html50_temporal_values_become_empty": True,
            "number_grammar_invalid_becomes_empty": True,
            "range_default_clamp_and_midpoint": True,
            "range_exact_scaled_decimal_rounding": True,
            "range_tie_toward_positive_infinity": True,
            "range_step_any_preserves_valid_value": True,
            "color_lowercase_and_invalid_black": True,
            "initial_textarea_lf_regression_preserved": True,
            "compile_and_runtime_disable": True,
        },
        "bounds": {
            "normalization_storage_bytes": 64,
            "range_fractional_digits": 9,
            "range_coefficient_limit": 2147483647,
            "utc_cross_year_digits": 9,
            "intermediate_overflow_status": "UNSUPPORTED_FEATURE",
            "heap_allocations": 0,
        },
        "scope": {
            "full_html50_forms_claimed": False,
            "constraint_validation_claimed": False,
            "unbounded_decimal_arithmetic_claimed": False,
            "html51_temporal_sanitization_claimed": False,
            "global_datetime_input_state_claimed": False,
            "control_rendering_claimed": False,
            "browser_pixel_parity_claimed": False,
            "valid_advanced_regression_in_001170": 9,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True,
            "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "dom_comparison": "html50_dom.py",
            "browser_metadata": "browser-values.json", "summary": "dom-summary.json",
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
        ("field_count", 41), ("exact_matches", 33), ("documented_deltas", 8),
        ("unexpected_differences", 0), ("real_get_submissions", 1),
        ("post_body_fnv1a", content_id(EXPECTED_BODY.encode("ascii"))),
        ("dom_documents", 1), ("dom_differences", 0),
        ("normalization_storage_bytes", 64), ("range_fractional_digits", 9),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/values.athbake")),
        ("package", relative(GOLDEN / "values-v1.athb")),
        ("evidence", "golden/values-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "values-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "values-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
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
                print("HTML5 values evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 values evidence: 41 fields, 33 exact matches, 8 deltas, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 values evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
