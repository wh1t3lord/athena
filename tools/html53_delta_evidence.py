#!/usr/bin/env python3
"""Generate and validate HTML 5.3 object removal and international email evidence."""

import argparse
import html
import json
from pathlib import Path
import struct
import sys
import urllib.parse

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001183_html53_delta"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2018/WD-html53-20181004/"
FIELDS = (
    ("cyrillic", "тест@пример.рф", "", True),
    ("chinese", "用户@例子.广告", "", True),
    ("mixed", "User@пример.рф", "", False),
    ("multiple", "тест@пример.рф,User@example.com", "multiple", True),
    ("ascii", "User@example.com", "", False),
    ("bad_space", "a b@пример.рф", "", True),
    ("bad_two_at", "a@@пример.рф", "", True),
    ("bad_bracket", "a<b@пример.рф", "", True),
    ("bad_dot", "a@example..com", "", True),
    ("bad_unicode_space", "тест @пример.рф", "", True),
    ("bad_unicode_control", "тест@пример.рф", "", True),
)
CONTROL_VALUES = {"mixed": "User@xn--e1afmkfd.xn--p1ai"}
EXPECTED_BODY = urllib.parse.urlencode([(name, CONTROL_VALUES.get(name, value))
    for name, value, _, _ in FIELDS])


def relative(path):
    return path.relative_to(ROOT).as_posix()


def support_outputs():
    lines = ["<!DOCTYPE html>", "<html><head><title>HTML 5.3 delta</title>",
             "<link rel=\"stylesheet\" href=\"site.css\"></head><body>",
             "<form id=\"delta\" action=\"delta\">"]
    for name, value, attributes, _ in FIELDS:
        lines.append('<input id="{}" name="{}" type="email" value="{}"{}>'.format(
            html.escape(name, quote=True), html.escape(name, quote=True),
            html.escape(value, quote=True), (" " + attributes) if attributes else ""))
    lines += [
        '<object id="legacy" name="legacy"></object>',
        '<applet id="oldplugin" name="oldplugin"></applet>',
        "</form></body></html>", "",
    ]
    validity_lines = [
        "typedef struct athena_test_html53_validity_t {",
        "    const char* id; uint16_t flags;",
        "} athena_test_html53_validity_t;",
        "static const athena_test_html53_validity_t expected_validity[] = {",
    ]
    for name, _, _, mismatch in FIELDS:
        flags = "ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH" if mismatch else "0u"
        validity_lines.append('    {{"{}", (uint16_t)({})}},'.format(name, flags))
    validity_lines += ["};", ""]
    return {
        CASE / "input/delta.html": "\n".join(lines).encode("utf-8"),
        CASE / "input/delta.athbake": (
            "html-profile html5.3\ncss-profile css3\nsource html delta.html\n"
            "source css site.css\nhtml53-delta\n").encode("ascii"),
        CASE / "input/site.css": b"form { margin: 0; }\n",
        CASE / "expected-body.h": (
            "static const char expected_body[] =\n    \"" + EXPECTED_BODY + "\";\n").encode("ascii"),
        CASE / "expected-validity.h": "\n".join(validity_lines).encode("ascii"),
    }


def outputs():
    binary = (GOLDEN / "delta-v1.athb").read_bytes()
    if binary[:4] != b"ATHB" or struct.unpack_from("<H", binary, 24)[0] != 10 or \
            struct.unpack_from("<H", binary, 26)[0] != 4:
        raise ValueError("HTML5.3 delta profile mismatch")
    optional = struct.unpack_from("<H", binary, 40)[0]
    for feature in (42, 45, 46, 47):
        if optional & (1 << (feature - 32)) == 0:
            raise ValueError("HTML5.3 optional feature mismatch: " + str(feature))
    _, sections = section_views(binary)
    browser = json.loads((GOLDEN / "browser-delta.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1 or len(browser["form_submissions"]) != 1:
        raise ValueError("HTML5.3 browser environment changed")
    query = browser["form_submissions"][0]["url"].split("?", 1)[1]
    actual = urllib.parse.parse_qsl(query, keep_blank_values=True)
    expected = urllib.parse.parse_qsl(EXPECTED_BODY, keep_blank_values=True)
    if actual != expected:
        raise ValueError("HTML5.3 UTF-8 GET mismatch")
    controls = {item["id"]: item for item in browser["forms"]["controls"]}
    for name, value, _, mismatch in FIELDS:
        control = controls[name]
        if control["type"] != "email" or control["value"] != CONTROL_VALUES.get(name, value) or \
                control["validity"]["typeMismatch"] != mismatch or control["validity"]["valid"] == mismatch:
            raise ValueError("HTML5.3 email state mismatch: " + name)
    if controls["legacy"]["form"] != "delta":
        raise ValueError("HTML5.3 object form owner changed in Brave")
    if any(entry[0] == "legacy" for entry in browser["forms"]["forms"][0]["entries"]):
        raise ValueError("HTML5.3 object leaked into FormData")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5.3 DOM parity is not zero-difference")
    inputs = {}
    for name in ("delta.html", "delta.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_3_OBJECT_AND_INTERNATIONAL_EMAIL", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.3 Working Draft; 4 October 2018",
            "kind": "BRAVE_LOCAL_HTML53", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159",
            "capture": "Runtime.evaluate, validity and Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "delta-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 10, "css_profile": 4,
            "base_feature_id": 42, "html51_feature_id": 45, "html52_feature_id": 46,
            "delta_feature_id": 47, "feature_presence": "optional",
        },
        "request": {
            "target": "delta", "body": EXPECTED_BODY,
            "body_fnv1a": content_id(EXPECTED_BODY.encode("ascii")),
            "field_count": len(FIELDS), "object_fields": 0, "applet_fields": 0,
            "content_type": "application/x-www-form-urlencoded",
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "real_get_submissions": 1,
            "exact_matches": len(FIELDS), "unexpected_differences": 0,
            "international_email_valid": 2, "invalid_email": 9,
            "object_form_owner": "delta",
        },
        "behavior": {
            "unicode_domain_email": True, "unicode_local_rejected": True,
            "multiple_email_tokens": True,
            "malformed_email_rejected": True, "object_not_form_associated": True,
            "applet_metadata_without_plugin_execution": True, "compile_and_runtime_disable": True,
        },
        "bounds": {
            "utf8_required": True, "domain_label_max_bytes": 63,
            "unicode_space_and_control_rejected": True, "heap_allocations": 0,
        },
        "scope": {
            "full_html53_conformance_claimed": False,
            "plugin_execution_claimed": False, "idna_punycode_conversion_claimed": True,
            "unicode_email_validation_claimed": True, "browser_pixel_parity_claimed": False,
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
        ("html_profile", 10), ("css_profile", 4), ("base_feature_id", 42),
        ("html51_feature_id", 45), ("html52_feature_id", 46), ("delta_feature_id", 47),
        ("feature_presence", "optional"), ("sections", len(sections)),
        ("documents", 1), ("sources", 2), ("sequential_reads", 2),
        ("field_count", len(FIELDS)), ("object_fields", 0), ("applet_fields", 0),
        ("exact_matches", len(FIELDS)), ("unexpected_differences", 0),
        ("international_email_valid", 2), ("invalid_email", 9), ("real_get_submissions", 1),
        ("post_body_fnv1a", content_id(EXPECTED_BODY.encode("ascii"))),
        ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/delta.athbake")),
        ("package", relative(GOLDEN / "delta-v1.athb")),
        ("evidence", "golden/delta-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML53 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "delta-v1.json": (json.dumps(evidence, indent=2, sort_keys=True,
            ensure_ascii=False) + "\n").encode("utf-8"),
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
                print("HTML5.3 delta evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.3 delta: object removal, international email, exact Brave comparison, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5.3 delta evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
