#!/usr/bin/env python3
"""Generate deterministic HTML 5.0 initial-form and real-submit evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001170_html50_forms"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 13440
PACKAGE_ID = "0x54EDCF7C"
EXPECTED_BODY = (
    "text=+A%26B%7E*C+&text.dir=ltr&hidden=H&search=+query+&tel=%2B7+123&"
    "url=http%3A%2F%2Fhost%2Fab&email=a%40example.com&"
    "multiple_email=first%40example.com%2Csecond%40example.com&password=secret&"
    "checkbox=on&radio=b&file=&select=b&multiple=a&multiple=b&default_select=a&"
    "area=A%26B%0D%0Anext&area.dir=ltr&legend=yes&external=outside"
)

ADVANCED_BODY = (
    "datetime=2026-02-03T04%3A05Z&date=2026-02-03&month=2026-02&week=2026-W05&"
    "time=04%3A05&datetime_local=2026-02-03T04%3A05&number=1e2&range=50&color=%23000000"
)


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs():
    binary = (GOLDEN / "forms-v1.athb").read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 forms package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 forms package profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 23 or struct.unpack_from("<H", binary, 44)[0] != 23:
        raise ValueError("HTML5 forms section count changed")
    browser = json.loads((GOLDEN / "browser-forms.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 forms browser environment changed")
    controls = {item["id"]: item for item in browser["forms"]["controls"]}
    expected_controls = {
        "text": ("value", " A&B~*C "), "url": ("value", "http://host/ab"),
        "multiple_email": ("value", "first@example.com,second@example.com"),
        "checkbox": ("value", "on"), "file": ("value", ""),
        "area": ("value", "A&B\nnext"), "external": ("form", "core"),
        "blocked": ("willValidate", False), "legend": ("willValidate", True),
        "disabled": ("disabled", True),
    }
    for name, (field, expected) in expected_controls.items():
        if controls[name][field] != expected:
            raise ValueError("Brave initial control mismatch: " + name)
    if not controls["checkbox"]["checked"] or controls["radio_none"]["checked"]:
        raise ValueError("Brave initial checkedness mismatch")
    core = next(form for form in browser["forms"]["forms"] if form["id"] == "core")
    if len(core["entries"]) != 21 or not any(
            entry[0] == "datalist_child" for entry in core["entries"]):
        raise ValueError("Brave datalist revision evidence is missing")
    submissions = browser["form_submissions"]
    if len(submissions) != 5:
        raise ValueError("expected five real GET submissions")
    query = submissions[0]["url"].split("?", 1)[1]
    if submissions[2]["url"].split("?", 1)[1] != ADVANCED_BODY:
        raise ValueError("Brave valid advanced form values mismatch")
    if submissions[3]["url"].split("?", 1)[1] != "_charset_=UTF-8":
        raise ValueError("Brave hidden _charset_ value mismatch")
    normalized = query.replace("datalist_child=no&", "")
    if normalized != EXPECTED_BODY:
        raise ValueError("real Brave GET differs from the pinned W3C form data set")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 forms DOM parity is not zero-difference")
    inputs = {}
    for name in ("forms.html", "forms.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1,
        "profile": "HTML_5_0_INITIAL_FORM_DATA_SET",
        "status": "PASS",
        "reference": {
            "publication": PUBLICATION,
            "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50",
            "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate and Network.requestWillBeSent",
            "viewport": [640, 480],
            "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "forms-v1.athb"),
            "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 2,
            "sequential_reads": 2, "feature_id": 42, "feature_presence": "optional",
            "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "requests": {
            "method": "GET and POST",
            "target": "submit",
            "body": EXPECTED_BODY,
            "body_fnv1a": content_id(EXPECTED_BODY.encode("ascii")),
            "field_count": 20,
            "advanced_body": ADVANCED_BODY,
            "advanced_field_count": 9,
            "content_type": "application/x-www-form-urlencoded",
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0,
            "browser_field_count": 21, "athena_field_count": 20,
            "excluded_fields": [{
                "name": "datalist_child",
                "reason": "W3C HTML 5.0 section 4.10.22.4 excludes datalist descendants; Chromium 159 includes this control",
            }],
            "all_other_fields_match": True,
            "empty_file_serializes_as_empty_name": True,
            "textarea_newline_is_crlf": True,
            "tilde_is_percent_encoded": True,
            "asterisk_is_preserved": True,
            "real_get_submissions": len(submissions),
        },
        "behavior": {
            "form_attribute_uses_binary_id_lookup": True,
            "external_form_owner": True,
            "disabled_fieldset_excludes_except_first_legend": True,
            "datalist_excluded_by_pinned_profile": True,
            "unchecked_choices_omitted": True,
            "checkbox_radio_default_on": True,
            "single_select_uses_last_selected": True,
            "default_select_uses_first_enabled_option": True,
            "disabled_options_omitted": True,
            "empty_file_uses_application_octet_stream_entry": True,
            "dirname_entries": True,
            "initial_textarea_lf_ignored": True,
            "get_and_post": True,
            "hidden_charset_uses_utf8": True,
            "windows_1252_accept_charset_supported": True,
            "caller_output_oom": True,
            "compile_and_runtime_disable": True,
        },
        "scope": {
            "full_html50_forms_claimed": False,
            "constraint_validation_claimed": False,
            "advanced_input_sanitization_claimed": False,
            "advanced_states_return_unsupported_feature": False,
            "valid_advanced_states_supported": True,
            "advanced_values_evidence_case": "001171_html50_input_values",
            "activated_submission_evidence_case": "001174_html50_activated_forms",
            "mutable_submission_pending": True,
            "keygen_and_plugin_values_pending": True,
            "accept_charset": "UTF-8 and windows-1252/iso-8859-1",
            "network_transport_executed_by_athena": False,
            "browser_pixel_parity_claimed": False,
            "control_rendering_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True,
            "disabled_consumer": True,
            "deterministic_rebuild": True,
            "reordered_manifest": True,
            "crlf_identical": True,
            "dom_comparison": "html50_dom.py",
            "browser_metadata": "browser-forms.json",
            "summary": "dom-summary.json",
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
        ("field_count", 20), ("advanced_field_count", 9), ("browser_field_count", 21),
        ("post_body_fnv1a", content_id(EXPECTED_BODY.encode("ascii"))),
        ("dom_documents", 1), ("dom_differences", 0),
        ("real_get_submissions", len(submissions)),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/forms.athbake")),
        ("package", relative(GOLDEN / "forms-v1.athb")),
        ("evidence", "golden/forms-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "forms-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "forms-manifest.txt": "".join(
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
                print("HTML5 forms evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 forms evidence: 20 fields, real GET oracle, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 forms evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
