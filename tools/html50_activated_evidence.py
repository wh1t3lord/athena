#!/usr/bin/env python3
"""Generate HTML 5.0 activated-form and real Brave GET/POST differential evidence."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001174_html50_activated_forms"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 8064
PACKAGE_ID = "0xFC817AD5"
EXPECTED_FIELDS = {
    ("activated", "first"): 2, ("activated", "second"): 2,
    ("activated", "button"): 2, ("activated", "image"): 3,
    ("activated", "image_plain"): 3, ("activated", "external"): 2,
    ("cp1252", "-"): 3, ("cp1252", "cp_button"): 4, ("latin_alias", "-"): 1,
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def parse_smoke(path):
    result = subprocess.run([str(path), str(GOLDEN / "activated-v1.athb")], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        raise ValueError("activated smoke failed: " + result.stdout)
    requests = []
    for line in result.stdout.splitlines():
        fields = line.split("|")
        if fields[0] != "request":
            continue
        if len(fields) != 7:
            raise ValueError("malformed activated request record: " + line)
        requests.append({
            "form": fields[1], "submitter": fields[2], "method": fields[3],
            "target": fields[4], "body": fields[5], "field_count": int(fields[6]),
        })
    if len(requests) != 10:
        raise ValueError("expected ten activated request records")
    return requests


def outputs(smoke=None):
    package_path = GOLDEN / "activated-v1.athb"
    binary = package_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 activated package identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
        raise ValueError("HTML5 activated profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 25:
        raise ValueError("HTML5 activated section count changed")
    requests = parse_smoke(smoke) if smoke is not None else \
        json.loads((GOLDEN / "request-summary.json").read_text(encoding="utf-8"))["requests"]
    browser = json.loads((GOLDEN / "browser-activated.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 activated browser environment changed")
    submissions = browser["activated_submissions"]
    if len(submissions) != 9:
        raise ValueError("expected nine real activated submissions")
    actual = {(item["form"], item["submitter"]): item for item in requests}
    differences = []
    for reference in submissions:
        key = (reference["form"], reference["submitter"] or "-")
        request = actual.get(key)
        if request is None:
            differences.append({"field": "missing request", "id": key})
            continue
        if reference["submitter"] is not None and request["method"] != reference["method"]:
            differences.append({"id": key, "field": "method", "athena": request["method"],
                                "chromium": reference["method"]})
        athena_payload = request["target"].split("?", 1)[1] if "?" in request["target"] else request["body"]
        if reference["method"] == "GET":
            chromium_payload = reference["url"].split("?", 1)[1]
        else:
            chromium_payload = reference["postData"]
        if athena_payload != chromium_payload:
            differences.append({"id": key, "field": "payload", "athena": athena_payload,
                                "chromium": chromium_payload})
        if request["field_count"] != EXPECTED_FIELDS[key]:
            differences.append({"id": key, "field": "field_count",
                                "athena": request["field_count"], "expected": EXPECTED_FIELDS[key]})
    initial = actual.get(("activated", "-"))
    if initial is None or initial["method"] != "POST" or initial["target"] != "form-action" or \
            initial["body"] != "field=value" or initial["field_count"] != 1:
        differences.append({"field": "initial form without submitter", "actual": initial})
    if differences:
        raise ValueError("activated differential failed: " + json.dumps(differences, sort_keys=True))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 activated DOM parity is not zero-difference")
    inputs = {}
    for name in ("activated.html", "activated.athbake", "site.css", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_ACTIVATED_FORM_SUBMISSION", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "requestSubmit, Input.dispatchMouseEvent and Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 3, "sequential_reads": 2,
            "feature_id": 42, "feature_presence": "optional", "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "requests": requests,
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "activated_submissions": 9,
            "request_records": 10, "unexpected_differences": 0,
            "real_mouse_coordinates": [{"submitter": "image", "x": 7, "y": 9},
                                       {"submitter": "image_plain", "x": 2, "y": 3}],
            "no_submitter_payload_compared_independently_of_caller_method": True,
        },
        "behavior": {
            "old_api_remains_no_submitter_wrapper": True,
            "versioned_submission_descriptor": True,
            "input_submit_and_button_submit": True, "named_and_nameless_image_coordinates": True,
            "external_form_owner": True, "formaction_and_formmethod_overrides": True,
            "wrong_owner_disabled_and_non_submit_rejected": True,
            "descriptor_and_coordinate_validation": True,
            "utf8_output_unchanged": True, "windows_1252_lookup": True,
            "iso_8859_1_maps_to_windows_1252": True,
            "unrepresentable_codepoints_use_numeric_character_references": True,
            "hidden_charset_uses_selected_canonical_name": True,
            "unsupported_charset_returns_unsupported_feature": True,
            "unsupported_enctype_and_override_return_unsupported_feature": True,
            "bounded_utf8_runs_without_temporary_strings": True,
            "compile_and_runtime_disable": True,
        },
        "scope": {
            "mutable_control_snapshots_pending": True, "keygen_and_plugin_values_pending": True,
            "control_rendering_claimed": False, "browser_pixel_parity_claimed": False,
            "network_transport_executed_by_athena": False,
            "multipart_and_text_plain_pending": True,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "request_dump": "request-summary.json", "browser_metadata": "browser-activated.json",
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
        ("documents", 1), ("sources", 3), ("sequential_reads", 2),
        ("activated_submissions", 9), ("request_records", 10), ("unexpected_differences", 0),
        ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/activated.athbake")),
        ("package", relative(package_path)), ("evidence", "golden/activated-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "request-summary.json": (json.dumps({"requests": requests}, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "activated-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "activated-manifest.txt": "".join(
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
                print("HTML5 activated evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 activated evidence: 9 submissions, 10 request records, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 activated evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
