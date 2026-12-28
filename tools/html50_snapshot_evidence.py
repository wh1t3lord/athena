#!/usr/bin/env python3
"""Generate HTML 5.0 caller-snapshot and Brave differential evidence."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001175_html50_form_snapshots"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 6336
PACKAGE_ID = "0x888C3065"
EXPECTED_FIELDS = {"initial": 7, "changed": 7, "empty": 3, "initial_again": 7}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def parse_smoke(path):
    result = subprocess.run([str(path), str(GOLDEN / "snapshots-v1.athb")], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        raise ValueError("snapshot smoke failed: " + result.stdout)
    requests = []
    for line in result.stdout.splitlines():
        fields = line.split("|")
        if fields[0] != "snapshot":
            continue
        if len(fields) != 6:
            raise ValueError("malformed snapshot request record: " + line)
        requests.append({"label": fields[1], "method": fields[2], "target": fields[3],
                         "body": fields[4], "field_count": int(fields[5])})
    if len(requests) != 4:
        raise ValueError("expected four snapshot request records")
    return requests


def outputs(smoke=None):
    package_path = GOLDEN / "snapshots-v1.athb"
    binary = package_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 snapshot package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 snapshot profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 23:
        raise ValueError("HTML5 snapshot section count changed")
    requests = parse_smoke(smoke) if smoke is not None else \
        json.loads((GOLDEN / "snapshot-summary.json").read_text(encoding="utf-8"))["requests"]
    browser = json.loads((GOLDEN / "browser-snapshots.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 snapshot browser environment changed")
    submissions = browser["snapshot_submissions"]
    if len(submissions) != 3:
        raise ValueError("expected three browser snapshot submissions")
    actual = {item["label"]: item for item in requests}
    differences = []
    for reference in submissions:
        label = reference["label"]
        request = actual.get(label)
        if request is None:
            differences.append({"field": "missing request", "id": label})
            continue
        if label == "changed" and request["method"] != reference["method"]:
            differences.append({"id": label, "field": "method", "athena": request["method"],
                                "chromium": reference["method"]})
        athena_payload = request["target"].split("?", 1)[1] if "?" in request["target"] else request["body"]
        chromium_payload = reference["url"].split("?", 1)[1]
        if athena_payload != chromium_payload:
            differences.append({"id": label, "field": "payload", "athena": athena_payload,
                                "chromium": chromium_payload})
    for label, request in actual.items():
        if request["field_count"] != EXPECTED_FIELDS[label]:
            differences.append({"id": label, "field": "field_count",
                                "athena": request["field_count"], "expected": EXPECTED_FIELDS[label]})
    initial_again = actual.get("initial_again")
    initial = actual.get("initial")
    if initial_again is None or initial is None or any(
            initial_again[key] != initial[key] for key in ("method", "target", "body", "field_count")):
        differences.append({"field": "snapshot retained state", "initial": initial,
                            "initial_again": initial_again})
    if differences:
        raise ValueError("snapshot differential failed: " + json.dumps(differences, sort_keys=True))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 snapshot DOM parity is not zero-difference")
    inputs = {}
    for name in ("snapshots.html", "snapshots.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_CALLER_CONTROL_SNAPSHOTS", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate, requestSubmit and Network.requestWillBeSent",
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
        "requests": requests,
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "submissions": 3, "request_records": 4,
            "unexpected_differences": 0,
            "caller_method_independent_payload_comparison": ["initial", "empty"],
            "changed_uses_requestSubmit": True,
        },
        "behavior": {
            "sorted_unique_nodes_use_binary_lookup": True,
            "value_checkedness_and_selectedness_bit_flags": True,
            "checkbox_and_radio_overrides": True, "last_checked_radio_wins": True,
            "single_and_multiple_option_overrides": True,
            "single_select_falls_back_to_first_enabled_option": True,
            "option_value_overrides": True, "textarea_value_and_crlf": True,
            "submitter_value_override": True, "initial_state_unchanged_after_calls": True,
            "unsorted_duplicate_wrong_owner_and_bad_flags_rejected": True,
            "file_value_override_returns_unsupported_feature": True,
            "keygen_and_object_return_unsupported_feature": True,
            "descriptor_validation_precedes_output": True,
            "no_allocations_dom_mutation_or_retained_pointers": True,
            "compile_and_runtime_disable": True,
        },
        "scope": {
            "dom_mutation_api_pending_in_stage_4_10": True,
            "keygen_plugin_values_pending": True,
            "control_rendering_claimed": False, "browser_pixel_parity_claimed": False,
            "constraint_validation_uses_initial_state": True,
            "network_transport_executed_by_athena": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "request_dump": "snapshot-summary.json", "browser_metadata": "browser-snapshots.json",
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
        ("submissions", 3), ("request_records", 4), ("unexpected_differences", 0),
        ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/snapshots.athbake")),
        ("package", relative(package_path)), ("evidence", "golden/snapshots-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "snapshot-summary.json": (json.dumps({"requests": requests}, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "snapshots-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "snapshots-manifest.txt": "".join(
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
                print("HTML5 snapshot evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 snapshot evidence: 3 submissions, 4 request records, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 snapshot evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
