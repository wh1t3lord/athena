#!/usr/bin/env python3
"""Generate and validate HTML 5.2 dialog and removed-keygen evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys
import urllib.parse

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001182_html52_delta"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2017/REC-html52-20171214/"
EXPECTED_BODY = "visible=present"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def support_outputs():
    document = """<!DOCTYPE html>
<html><head><title>HTML 5.2 delta</title><link rel="stylesheet" href="site.css">
<style nonce="N0nce">dialog { margin: 0; padding: 0; }</style>
<script type="module" nonce="N0nce"></script></head><body>
<form id="delta" action="delta">
<input id="visible" name="visible" value="present" inputmode="text">
<keygen id="legacy" name="legacy">
<menu><menuitem label="Legacy menu item"></menuitem></menu>
</form>
<dialog id="opened" open>Open dialog</dialog>
<dialog id="closed">Hidden dialog</dialog>
<p>After dialog</p>
<iframe allowpaymentrequest srcdoc=""></iframe>
</body></html>
"""
    return {
        CASE / "input/delta.html": document.encode("utf-8"),
        CASE / "input/delta.athbake": (
            "html-profile html5.2\ncss-profile css3\nsource html delta.html\n"
            "source css site.css\n").encode("ascii"),
        CASE / "input/site.css": b"form { margin: 0; }\n",
        CASE / "expected-body.h": (
            "static const char expected_body[] = \"" + EXPECTED_BODY + "\";\n").encode("ascii"),
    }


def outputs():
    binary = (GOLDEN / "delta-v1.athb").read_bytes()
    if binary[:4] != b"ATHB" or struct.unpack_from("<H", binary, 24)[0] != 9 or \
            struct.unpack_from("<H", binary, 26)[0] != 4:
        raise ValueError("HTML5.2 delta profile mismatch")
    optional = struct.unpack_from("<H", binary, 40)[0]
    for feature in (42, 45, 46):
        if optional & (1 << (feature - 32)) == 0:
            raise ValueError("HTML5.2 optional feature mismatch: " + str(feature))
    _, sections = section_views(binary)
    browser = json.loads((GOLDEN / "browser-delta.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1 or \
            len(browser["form_submissions"]) != 1 or len(browser["dialogs"]) != 2:
        raise ValueError("HTML5.2 browser environment changed")
    query = browser["form_submissions"][0]["url"].split("?", 1)[1]
    if query != EXPECTED_BODY:
        raise ValueError("HTML5.2 keygen leaked into GET: " + query)
    dialogs = {item["id"]: item for item in browser["dialogs"]}
    for name, opened in (("opened", True), ("closed", False)):
        item = dialogs[name]
        if item["open"] != opened:
            raise ValueError("HTML5.2 dialog open state mismatch: " + name)
        if opened and (item["display"] == "none" or item["rect"][2] <= 0 or item["rect"][3] <= 0):
            raise ValueError("HTML5.2 open dialog is not rendered")
        if not opened and (item["display"] != "none" or any(value != 0 for value in item["rect"])):
            raise ValueError("HTML5.2 closed dialog is rendered")
    controls = {item["id"]: item for item in browser["forms"]["controls"]}
    if controls["legacy"]["form"] is not None:
        raise ValueError("HTML5.2 keygen remains form-associated in Brave")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5.2 DOM parity is not zero-difference")
    inputs = {}
    for name in ("delta.html", "delta.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_2_DIALOG_AND_REMOVED_KEYGEN", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.2; 14 December 2017",
            "kind": "BRAVE_LOCAL_HTML52", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate, dialog rects, FormData and Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "delta-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 9, "css_profile": 4,
            "base_feature_id": 42, "temporal_feature_id": 45, "delta_feature_id": 46,
            "feature_presence": "optional",
        },
        "request": {
            "target": "delta", "body": EXPECTED_BODY,
            "body_fnv1a": content_id(EXPECTED_BODY.encode("ascii")), "field_count": 1,
            "content_type": "application/x-www-form-urlencoded", "keygen_fields": 0,
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "real_get_submissions": 1,
            "exact_matches": 1, "unexpected_differences": 0,
            "open_dialogs_rendered": 1, "closed_dialogs_hidden": 1,
            "keygen_form_owner": None,
        },
        "behavior": {
            "dialog_open_attribute_visibility": True, "closed_dialog_display_none": True,
            "keygen_not_form_associated": True, "menu_and_menuitem_not_form_associated": True,
            "metadata_attributes_preserved": True, "compile_and_runtime_disable": True,
        },
        "scope": {
            "full_html52_conformance_claimed": False,
            "show_showmodal_close_scripting_claimed": False,
            "modal_top_layer_alignment_claimed": False,
            "javascript_modules_execution_claimed": False,
            "csp_nonce_enforcement_claimed": False,
            "payment_request_api_claimed": False,
            "browser_pixel_parity_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "compile_disabled_variant": True, "dom_comparison": "html50_dom.py",
            "browser_metadata": "browser-delta.json",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 9), ("css_profile", 4), ("base_feature_id", 42),
        ("temporal_feature_id", 45), ("delta_feature_id", 46), ("feature_presence", "optional"),
        ("sections", len(sections)), ("documents", 1), ("sources", 2),
        ("sequential_reads", 2), ("field_count", 1), ("keygen_fields", 0),
        ("exact_matches", 1), ("unexpected_differences", 0), ("real_get_submissions", 1),
        ("open_dialogs_rendered", 1), ("closed_dialogs_hidden", 1),
        ("post_body_fnv1a", content_id(EXPECTED_BODY.encode("ascii"))),
        ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/delta.athbake")),
        ("package", relative(GOLDEN / "delta-v1.athb")),
        ("evidence", "golden/delta-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML52 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "delta-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "delta-manifest.txt": "".join(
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
        if (GOLDEN / "delta-v1.athb").is_file() and \
                (GOLDEN / "browser-delta.json").is_file() and \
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
                print("HTML5.2 delta evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.2 delta: dialog visibility, removed keygen, exact Brave comparison, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5.2 delta evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
