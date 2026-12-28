#!/usr/bin/env python3
"""Generate HTML 5.0 basic constraint-validation and Brave differential evidence."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001172_html50_constraints"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 11200
PACKAGE_ID = "0x3283F6BA"
VALIDITY = {
    "valueMissing": 0x0001, "typeMismatch": 0x0002, "patternMismatch": 0x0004,
    "tooLong": 0x0008, "tooShort": 0x0010, "rangeUnderflow": 0x0020,
    "rangeOverflow": 0x0040, "stepMismatch": 0x0080, "badInput": 0x0100,
    "customError": 0x0200,
}
FLAGS = {
    "candidate": 0x0001, "barred": 0x0002, "disabled": 0x0004,
    "readonly": 0x0008, "required": 0x0010, "checked": 0x0020, "multiple": 0x0040,
}
KINDS = {
    "text": 1, "search": 2, "tel": 3, "url": 4, "email": 5, "password": 6,
    "hidden": 7, "datetime": 8, "date": 9, "month": 10, "week": 11, "time": 12,
    "datetime-local": 13, "number": 14, "range": 15, "color": 16, "checkbox": 17,
    "radio": 18, "file": 19, "submit": 20, "image": 21, "reset": 22, "button": 23,
    "select-one": 24, "select-multiple": 25, "textarea": 26, "button-element": 27,
    "keygen": 28, "output": 29, "object": 30, "fieldset": 31,
}
EXPECTED_INVALID = [
    "required_text", "required_checkbox", "required_radio_none_a", "required_radio_none_b",
    "required_select", "required_multiple", "required_area", "disabled_legend",
    "email_bad", "email_multiple_bad", "url_bad", "number_under", "number_over",
    "number_step", "date_under", "time_step",
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def parse_smoke(path, package=None):
    if package is None:
        package = GOLDEN / "constraints-v1.athb"
    result = subprocess.run([str(path), str(package)], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        raise ValueError("constraint smoke failed: " + result.stdout)
    forms = {}
    states = []
    unsupported = []
    validation = {}
    for line in result.stdout.splitlines():
        fields = line.split("|")
        if fields[0] == "form":
            forms[fields[1]] = int(fields[2])
        elif fields[0] == "state":
            states.append({
                "id": fields[1], "node": int(fields[2]),
                "validity": "0x" + fields[3], "flags": "0x" + fields[4],
                "control_kind": int(fields[5]), "form_node": int(fields[6]),
            })
        elif fields[0] == "unsupported":
            unsupported.append({"id": fields[1], "status": int(fields[2])})
        elif fields[0] == "validation":
            validation[fields[1]] = {"invalid_count": int(fields[2]), "valid": int(fields[3])}
    return {"forms": forms, "states": states, "unsupported": unsupported,
            "validation": validation}


def fieldset_disabled_ids(dom):
    result = set()
    stack = [(dom, False)]
    names = {"input", "select", "textarea", "button", "keygen", "output", "object", "fieldset"}
    while stack:
        node, disabled = stack.pop()
        if node.get("type") != 1:
            stack.extend((child, disabled) for child in reversed(node.get("children", [])))
            continue
        attributes = {item["name"]: item["value"] for item in node.get("attributes", [])}
        if node.get("name") in names and disabled and attributes.get("id"):
            result.add(attributes["id"])
        legend = None
        if node.get("name") == "fieldset" and "disabled" in attributes:
            legend = next((child for child in node.get("children", [])
                           if child.get("type") == 1 and child.get("name") == "legend"), None)
        for child in reversed(node.get("children", [])):
            stack.append((child, disabled or (legend is not None and child is not legend)))
    return result


def expected_control(control, forms, disabled_ids):
    validity = 0
    for name, bit in VALIDITY.items():
        if control["validity"][name]:
            validity |= bit
    flags = FLAGS["candidate"] if control["willValidate"] else FLAGS["barred"]
    if control["disabled"] or control["id"] in disabled_ids:
        flags |= FLAGS["disabled"]
    if control["readOnly"]:
        flags |= FLAGS["readonly"]
    if control["required"]:
        flags |= FLAGS["required"]
    if control["checked"]:
        flags |= FLAGS["checked"]
    if control.get("multiple", control["type"] == "select-multiple"):
        flags |= FLAGS["multiple"]
    owner = control["form"]
    if owner is not None and owner not in forms:
        raise ValueError("browser form owner is missing from state dump: " + owner)
    return {
        "id": control["id"], "validity": validity, "flags": flags,
        "control_kind": KINDS["button-element" if control["name"] == "button" else control["type"]],
        "form": owner, "form_node": forms.get(owner, 65535),
    }


def outputs(smoke=None):
    binary = (GOLDEN / "constraints-v1.athb").read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 constraints package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 constraints profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 23:
        raise ValueError("HTML5 constraints section count changed")
    if smoke is not None:
        dump = parse_smoke(smoke)
    else:
        dump = json.loads((GOLDEN / "state-summary.json").read_text(encoding="utf-8"))
    browser = json.loads((GOLDEN / "browser-constraints.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 constraints browser environment changed")
    disabled_ids = fieldset_disabled_ids(browser["dom"])
    expected = [expected_control(control, dump["forms"], disabled_ids)
                for control in browser["forms"]["controls"]]
    if len(expected) != 38 or len(dump["states"]) != 38 or len(dump["unsupported"]) != 0:
        raise ValueError("expected 38 states with no explicit unsupported pattern status")
    differences = []
    for actual, reference in zip(dump["states"], expected):
        for key in ("validity", "flags", "control_kind", "form_node"):
            left = int(actual[key], 0) if key in ("validity", "flags") else actual[key]
            if left != reference[key]:
                differences.append({"id": actual["id"], "field": key,
                                    "athena": left, "chromium": reference[key]})
    actual_ids = {item["id"] for item in dump["states"]} | {item["id"] for item in dump["unsupported"]}
    if actual_ids != {item["id"] for item in expected}:
        differences.append({"field": "control ids"})
    if dump["validation"].get("constraints") != {"invalid_count": 16, "valid": 0} or \
            dump["validation"].get("pattern") != {"invalid_count": 1, "valid": 0} or \
            dump["validation"].get("valid_empty") != {"invalid_count": 0, "valid": 1}:
        differences.append({"field": "form validation", "actual": dump["validation"]})
    if differences:
        raise ValueError("constraint differential failed: " + json.dumps(differences, sort_keys=True))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 constraints DOM parity is not zero-difference")
    inputs = {}
    for name in ("constraints.html", "constraints.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_BASIC_CONSTRAINT_VALIDATION", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159", "capture": "Runtime.evaluate",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "constraints-v1.athb"),
            "bytes": len(binary), "fnv1a": content_id(binary), "sections": len(sections),
            "documents": 1, "sources": 2, "sequential_reads": 2,
            "feature_id": 42, "feature_presence": "optional", "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "control_states": 38,
            "validity_flags_match": True, "control_flags_match": True,
            "control_kinds_match": True, "form_owners_match": True,
            "unexpected_differences": 0,
        },
        "form_validation": {
            "invalid_controls": EXPECTED_INVALID, "invalid_count": 16,
            "tree_order": True, "empty_form_valid": True,
            "size_query": True, "capacity_oom": True,
            "invalid_event_or_focus": False,
        },
        "behavior": {
            "required_text_checkbox_radio_select_textarea": True,
            "radio_group_required": True,
            "placeholder_label_option": True,
            "readonly_hidden_disabled_datalist_barred": True,
            "disabled_fieldset_first_legend_exception": True,
            "email_abnf_and_multiple_list": True,
            "absolute_url_scheme": True,
            "number_min_max_step": True,
            "range_clamped_before_validity": True,
            "date_min_max": True,
            "time_step_milliseconds": True,
            "step_base_uses_min_or_value": True,
            "initial_bad_input_and_dirty_lengths_clear": True,
            "bounded_nfa_pattern_mismatch": True,
            "compile_and_runtime_disable": True,
        },
        "scope": {
            "full_html50_form_validation_claimed": False,
            "complex_javascript_constructs_pending": True,
            "datetime_month_week_local_constraints_pending": True,
            "unbounded_decimal_arithmetic_claimed": False,
            "control_rendering_claimed": False,
            "mutable_controls_and_custom_error_pending": True,
            "browser_pixel_parity_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "state_dump": "state-summary.json", "browser_metadata": "browser-constraints.json",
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
        ("control_states", 38), ("invalid_count", 16),
        ("unexpected_differences", 0), ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/constraints.athbake")),
        ("package", relative(GOLDEN / "constraints-v1.athb")),
        ("evidence", "golden/constraints-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "state-summary.json": (json.dumps(dump, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "constraints-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "constraints-manifest.txt": "".join(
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
                print("HTML5 constraints evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 constraints evidence: 38 states, 16 invalid controls, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 constraints evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
