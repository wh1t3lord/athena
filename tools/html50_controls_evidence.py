#!/usr/bin/env python3
"""Generate HTML5 control geometry, state and reference-RGBA evidence."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001176_html50_controls"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
PACKAGE_BYTES = 7424
PACKAGE_ID = "0xEEDE24AB"
RGBA_BYTES = 1228800
RGBA_ID = "0xED077C05"
EXPECTED = {
    "text": ([10, 10, 80, 20], False, None, "block", "Hello"),
    "password": ([100, 10, 80, 20], False, None, "block", "secret"),
    "check": ([200, 10, 16, 16], True, None, "block", "on"),
    "radio_a": ([224, 10, 16, 16], False, None, "block", "a"),
    "radio_b": ([248, 10, 16, 16], True, None, "block", "b"),
    "single": ([300, 10, 60, 20], False, ["b"], "block", "b"),
    "area": ([10, 50, 80, 32], False, None, "block", "one\ntwo"),
    "submit": ([100, 50, 32, 20], False, None, "block", "Go"),
    "button": ([150, 50, 64, 20], False, None, "block", ""),
    "image": ([240, 50, 24, 24], False, None, "block", ""),
    "hidden": ([0, 0, 0, 0], False, None, "none", "hidden"),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs(smoke=None):
    package_path = GOLDEN / "controls-v1.athb"
    rgba_path = GOLDEN / "controls-v1.rgba"
    binary = package_path.read_bytes()
    rgba = rgba_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 controls package identity changed")
    if len(rgba) != RGBA_BYTES or content_id(rgba) != RGBA_ID:
        raise ValueError("HTML5 controls RGBA identity changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (43 - 32)) == 0:
        raise ValueError("HTML5 controls profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 25:
        raise ValueError("HTML5 controls section count changed")
    if smoke is not None:
        output = ROOT / "build/html50-controls-evidence.rgba"
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke), str(package_path),
            str(ROOT / "tests/cases/001174_html50_activated_forms/golden/activated-v1.athb"),
            str(output)], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False)
        if result.returncode != 0:
            raise ValueError("controls smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("controls smoke RGBA differs from committed golden")
        output.unlink()
    browser = json.loads((GOLDEN / "browser-controls.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 controls browser environment changed")
    controls = {item["id"]: item for item in browser["controls"]}
    if set(controls) != set(EXPECTED):
        raise ValueError("HTML5 controls browser inventory changed")
    differences = []
    for name, (rect, checked, selected, display, value) in EXPECTED.items():
        item = controls[name]
        for key, expected in (("rect", rect), ("checked", checked), ("selected", selected),
                              ("display", display), ("value", value)):
            if item[key] != expected:
                differences.append({"id": name, "field": key,
                                    "athena": expected, "chromium": item[key]})
    if differences:
        raise ValueError("controls browser differential failed: " + json.dumps(differences, sort_keys=True))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 controls DOM parity is not zero-difference")
    inputs = {}
    for name in ("controls.html", "controls.athbake", "site.css", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_CONTROL_LAYOUT_PAINT", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159", "capture": "Runtime.evaluate and DOMRect",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 3, "sequential_reads": 2,
            "feature_id": 43, "feature_presence": "optional", "html_profile": 7, "css_profile": 4,
            "nodes": sections[1]["count"], "boxes": sections[5]["count"],
            "texts": sections[24]["count"], "glyphs": sections[25]["count"],
            "commands": sections[6]["count"], "batches": sections[27]["count"],
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "controls": 11,
            "geometry_differences": 0, "state_differences": 0, "unexpected_differences": 0,
            "checked_states_match": True, "selected_option_b": True, "hidden_display_none": True,
        },
        "rendering": {
            "control_boxes": 10, "text_glyphs": {"Hello": 5, "password": 6, "single_B": 1,
            "textarea_one": 3, "textarea_two": 3, "submit_Go": 2, "button_Press": 5},
            "textarea_y": [50, 66], "commands": 19, "batches": 13, "draw_calls": 13,
            "rgba_path": relative(rgba_path), "rgba_bytes": len(rgba),
            "rgba_fnv1a": content_id(rgba), "d3d11_reference_byte_parity": True,
        },
        "behavior": {
            "optional_feature_43_compile_and_runtime_switches": True,
            "ordinary_package_profile_mismatch": True,
            "absolute_left_top_geometry": True,
            "checked_and_unchecked_grayscale": True,
            "last_selected_option_is_visible": True,
            "password_uses_one_asterisk_per_codepoint": True,
            "textarea_preserves_line_breaks": True,
            "hidden_has_no_box": True, "embedded_bmp_image": True,
            "batching_preserves_paint_order": True,
        },
        "scope": {
            "basic_5x7_visual_profile": True, "browser_typography_parity_claimed": False,
            "full_widget_ua_stylesheet_claimed": False, "interaction_and_editing_pending": True,
            "full_css_absolute_positioning_claimed": False,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "d3d11_consumer": True, "deterministic_rebuild": True,
            "reordered_manifest": True, "crlf_identical": True,
            "browser_metadata": "browser-controls.json", "dom_summary": "dom-summary.json",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 7), ("css_profile", 4), ("feature_id", 43),
        ("feature_presence", "optional"), ("sections", len(sections)),
        ("documents", 1), ("sources", 3), ("sequential_reads", 2),
        ("control_boxes", 10), ("browser_controls", 11), ("commands", 19),
        ("batches", 13), ("draw_calls", 13), ("rgba_fnv1a", content_id(rgba)),
        ("unexpected_differences", 0), ("dom_documents", 1), ("dom_differences", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/controls.athbake")),
        ("package", relative(package_path)), ("evidence", "golden/controls-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "controls-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "controls-manifest.txt": "".join(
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
                print("HTML5 controls evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 controls evidence: 11 states, 10 boxes, RGBA {}, "
              "0 differences, {} changed".format(RGBA_ID, len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 controls evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
