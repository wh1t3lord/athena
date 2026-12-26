#!/usr/bin/env python3
"""Generate deterministic HTML 2.0 FORM and reference-renderer evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from png_rgba import encode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001160_html20_forms"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.rfc-editor.org/rfc/rfc1866.txt"
SOURCE_SHA256 = "fb868a2d946c25b621ee8afaa1cbf0e4d609ffc26f88bcd188f9684e9be7152c"
MAIN_BODY = ("name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&"
             "password=secret&nickname=")
FALLBACK_BODY = ("q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&"
                 "lines=one%0D%0Atwo")
EXPECTED = {
    "forms-v1": {
        "bytes": 10240, "nodes": 65, "boxes": 26, "texts": 33,
        "glyphs": 132, "commands": 45, "batches": 21, "clips": 0, "rgba": "0x34870B45",
        "source": "forms.athbake",
    },
    "fallback-v1": {
        "bytes": 3776, "nodes": 30, "boxes": 8, "texts": 5,
        "glyphs": 22, "commands": 10, "batches": 8, "clips": 0, "rgba": "0xC8D915C5",
        "source": "fallback.athbake",
    },
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def package_metadata(name, expected):
    path = GOLDEN / (name + ".athb")
    binary = path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != expected["bytes"]:
        raise ValueError(name + ": package identity or size changed")
    payload, sections = section_views(binary)
    if len(sections) != 23 or struct.unpack_from("<H", binary, 44)[0] != 23:
        raise ValueError(name + ": expected 23 sections")
    if struct.unpack_from("<H", binary, 24)[0] != 2 or \
            struct.unpack_from("<H", binary, 26)[0] != 4:
        raise ValueError(name + ": HTML2/CSS3 profile mismatch")
    if (struct.unpack_from("<H", binary, 40)[0] & 4) == 0:
        raise ValueError(name + ": optional feature ID 34 is missing")
    if struct.unpack_from("<H", binary, 46)[0] != 1:
        raise ValueError(name + ": document count mismatch")
    version, profile, width, height, font_size = struct.unpack_from(
        "<5H", payload, sections[26]["offset"])
    if (version, profile, width, height, font_size) != (1, 1, 640, 480, 16):
        raise ValueError(name + ": layout environment mismatch")
    counts = {key: sections[section_id]["count"] for key, section_id in
              (("nodes", 1), ("boxes", 5), ("texts", 24), ("glyphs", 25),
               ("commands", 6), ("batches", 27), ("clips", 28))}
    for key, value in counts.items():
        if value != expected[key]:
            raise ValueError(name + ": unexpected " + key)
    return {
        "path": relative(path), "bytes": len(binary), "fnv1a": content_id(binary),
        "sections": 23, "documents": 1, "sources": 2, "sequential_reads": 2,
        "feature_id": 34, "feature_presence": "optional",
        "html_profile": 2, "css_profile": 4, **counts,
    }


def render_metadata(name, expected, rgba):
    if len(rgba) != 640 * 480 * 4:
        raise ValueError(name + ": RGBA8 size mismatch")
    rgba_id = content_id(rgba)
    if rgba_id != expected["rgba"]:
        raise ValueError(name + ": actual RGBA hash differs from reviewed evidence")
    png = encode_png(640, 480, rgba)
    return png, {
        "backend": "reference", "width": 640, "height": 480, "channels": 4,
        "stride": 2560, "rgba_bytes": len(rgba), "rgba_fnv1a": rgba_id,
        "png": name + ".png", "png_bytes": len(png), "png_fnv1a": content_id(png),
        "pixel_tolerance": 0,
    }


def manifest_fields(binary, package, render, source, evidence, status="PASS"):
    return [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 2), ("css_profile", 4), ("feature_id", 34),
        ("feature_presence", "optional"), ("sections", package["sections"]),
        ("documents", 1), ("sources", 2), ("sequential_reads", 2),
        *[(key, package[key]) for key in
          ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips")],
        ("width", 640), ("height", 480), ("channels", 4), ("stride", 2560),
        ("rgba_size", render["rgba_bytes"]), ("rgba_fnv1a", render["rgba_fnv1a"]),
        ("png_size", render["png_bytes"]), ("png_fnv1a", render["png_fnv1a"]),
        ("pixel_tolerance", 0), ("size", package["bytes"]), ("fnv1a", package["fnv1a"]),
        ("source", relative(CASE / "input" / source)), ("package", package["path"]),
        ("evidence", "golden/" + evidence),
        ("reference", "SPEC_GOLDEN " + PUBLICATION), ("status", status),
    ]


def outputs(forms_rgba, fallback_rgba):
    metadata = {}
    renders = {}
    generated = {}
    for name, rgba in (("forms-v1", forms_rgba), ("fallback-v1", fallback_rgba)):
        expected = EXPECTED[name]
        metadata[name] = package_metadata(name, expected)
        png, renders[name] = render_metadata(name, expected, rgba)
        generated[GOLDEN / (name + ".png")] = png
    inputs = {}
    for filename in ("index.html", "fallback.html", "site.css", "forms.athbake",
                     "fallback.athbake"):
        path = CASE / "input" / filename
        inputs[filename] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_2_0_FORMS_AND_DOCUMENT_STRUCTURE", "status": "PASS",
        "reference": {
            "revision": "RFC 1866; Hypertext Markup Language - 2.0; November 1995",
            "publication": PUBLICATION, "source_sha256": SOURCE_SHA256,
            "kind": "SPEC_GOLDEN", "sections": ["5.1-5.3", "8.1-8.2"],
        },
        "inputs": inputs, "packages": metadata, "render": renders,
        "form_submission": {
            "main": {
                "post_target": "http://www.w3.org/sample", "post_body": MAIN_BODY,
                "get_target": "http://www.w3.org/sample?" + MAIN_BODY,
                "field_count": 7, "password_glyphs": "******",
                "selected_option_text": "Peach and Orange\n",
            },
            "fallback": {
                "post_target": "http://host/base", "post_body": FALLBACK_BODY,
                "get_target": "http://host/base?" + FALLBACK_BODY, "field_count": 6,
                "hidden_included": True, "checked_checkbox_included": True,
                "multiple_option_values": ["a", "B\n"],
            },
            "content_type": "application/x-www-form-urlencoded",
            "submit_reset_omitted": True, "unchecked_choices_omitted": True,
            "line_break_encoding": "%0D%0A", "hexadecimal": "uppercase",
            "caller_output_bounded": True, "allocations": 0,
        },
        "validation": {
            "rejection_inputs": 26, "malformed_utf8_rejected": True,
            "deterministic_rebuild": True, "reordered_manifest": True,
            "crlf_identical": True, "raw_end_whitespace": True,
            "doctype_variants": ["default", "Level 1", "Strict", "Strict Level 1"],
            "unknown_doctype_rejected": True,
            "nested_first_radio_selected": True, "later_radio_unchecked": True,
            "empty_text_has_no_value_run": True, "radio_has_no_value_run": True,
            "select_visual_glyphs": 16, "textarea_visual_runs": 2,
            "hidden_has_no_layout_box": True, "disabled_feature_status": "NOT_COMPILED",
            "targets": ["athena_html20_smoke", "athena_html20_cpp11_smoke",
                        "athena_html20_cpp20_smoke", "athena_html20_bake_smoke",
                        "athena_html20_disabled_smoke"],
        },
        "scope": {
            "historical_spec_golden": True, "brave_html2_emulation_claimed": False,
            "network_submission": False, "mutable_form_editing": False,
            "general_sgml_parser": False,
        },
    }
    generated[GOLDEN / "forms-v1.json"] = (
        json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8")
    for name, manifest_name in (("forms-v1", "manifest.txt"),
                                ("fallback-v1", "fallback-manifest.txt")):
        fields = manifest_fields((GOLDEN / (name + ".athb")).read_bytes(), metadata[name],
            renders[name], EXPECTED[name]["source"], "forms-v1.json")
        generated[GOLDEN / manifest_name] = "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8")
    return generated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--forms-rgba", required=True, type=Path)
    parser.add_argument("--fallback-rgba", required=True, type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        generated = outputs(args.forms_rgba.read_bytes(), args.fallback_rgba.read_bytes())
        changed = []
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML 2.0 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 2.0 evidence: two packages and two RGBA8 renders, {} changed".format(
            len(changed)))
    except (OSError, ValueError, KeyError, struct.error) as error:
        print("HTML 2.0 evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
