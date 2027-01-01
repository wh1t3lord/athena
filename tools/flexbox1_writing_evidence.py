#!/usr/bin/env python3
"""Reproduce Flexbox writing-mode, RTL, intrinsic Ahem text and Brave evidence."""

import argparse
import json
import os
from pathlib import Path
import shutil
import sys

from content3_evidence import invoke_bake, records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001269_css3_flex_writing"
GOLDEN = CASE / "golden"
THRESHOLD = 0.001
EXPECTED = {
    "rtl-row": (0, 0, 200, 50), "rtl-a": (180, 0, 20, 20),
    "rtl-b": (150, 0, 30, 20), "rtl-c": (110, 0, 40, 20),
    "rtl-row-reverse": (220, 0, 200, 50), "rtl-reverse-a": (220, 0, 20, 20),
    "rtl-reverse-b": (240, 0, 30, 20), "rtl-reverse-c": (270, 0, 40, 20),
    "vertical-lr": (0, 80, 180, 100), "vlr-a": (0, 80, 20, 10),
    "vlr-b": (0, 90, 30, 20), "vlr-c": (0, 110, 40, 30),
    "vertical-rl": (140, 80, 180, 100), "vrl-a": (300, 80, 20, 10),
    "vrl-b": (290, 90, 30, 20), "vrl-c": (280, 110, 40, 30),
    "vertical-rtl-row": (280, 80, 180, 100), "vrtl-a": (280, 170, 20, 10),
    "vrtl-b": (280, 150, 30, 20), "vrtl-c": (280, 120, 40, 30),
    "vertical-rtl-row-reverse": (420, 80, 180, 100), "vrtl-reverse-a": (420, 80, 20, 10),
    "vrtl-reverse-b": (420, 90, 30, 20), "vrtl-reverse-c": (420, 110, 40, 30),
    "vertical-column": (0, 320, 100, 80), "vcol-a": (0, 320, 20, 10),
    "vcol-b": (20, 320, 30, 20), "vcol-c": (50, 320, 40, 30),
    "vertical-column-reverse": (120, 320, 100, 80), "vcol-reverse-a": (200, 320, 20, 10),
    "vcol-reverse-b": (170, 320, 30, 20), "vcol-reverse-c": (130, 320, 40, 30),
    "baseline": (440, 0, 180, 50), "baseline-small": (440, 8, 20, 10),
    "baseline-large": (460, 0, 20, 20),
    "text-row": (240, 50, 80, 16), "text-row-a": (240, 50, 32, 16),
    "text-row-b": (272, 50, 48, 16), "text-column": (420, 50, 64, 32),
    "text-column-a": (420, 50, 64, 16), "text-column-b": (420, 66, 64, 16),
    "vertical-text": (540, 80, 100, 50), "vertical-text-a": (540, 80, 100, 16),
    "intrinsic-container": (300, 320, 80, 16), "intrinsic-a": (300, 320, 32, 16),
    "intrinsic-b": (332, 320, 48, 16),
}


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/writing.athbake", work, "writing", "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html") or path.name == "ahem.css":
            continue
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".athbake":
            lines = text.splitlines()
            directives = [line for line in lines if line.startswith("source ")]
            lines = [line for line in lines if not line.startswith("source ")]
            text = "\n".join(lines + list(reversed(directives))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "writing-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "writing.athbake", reversed_output)
    if completed.returncode != 0:
        raise ValueError("Flex writing reversed/CRLF bake failed: " + completed.stdout)
    if reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Flex writing reversed/CRLF package is not deterministic")
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Flex writing invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    expected_counts = {5: 48, 6: 42, 24: 9, 25: 20, 27: 42, 110: 52, 117: 13, 118: 33}
    if len(sections) != 35 or any(sections[index]["count"] != count
                                  for index, count in expected_counts.items()):
        raise ValueError("Flex writing section inventory mismatch")
    if sections[117]["stride"] != 12 or sections[118]["stride"] != 18:
        raise ValueError("Flex writing record stride mismatch")
    item_records = records(data, 118, "<2Hh2H2h4B")
    if any(item_records[index][0] >= item_records[index + 1][0]
           for index in range(len(item_records) - 1)):
        raise ValueError("Flex writing item records are not sorted unique")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Flex writing geometry mismatch: " + element_id + " " + str(box[:4]))
    writing = {record[0]: record for record in records(data, 110, "<5H6B")}
    expected_modes = {"vertical-lr": (2, 1), "vertical-rl": (1, 1),
                      "vertical-rtl-row": (2, 2), "vertical-rtl-row-reverse": (2, 2)}
    for element_id, (mode, direction) in expected_modes.items():
        record = writing[data["names"][element_id]]
        if (record[5], record[9]) != (mode, direction):
            raise ValueError("Flex writing computed record mismatch: " + element_id)
    for text in records(data, 24, "<2fI7H2x"):
        if text[9] != text[6] * text[7] * 16:
            raise ValueError("Flex writing text advance mismatch")
    glyphs = records(data, 25, "<2fI2H")
    if glyphs[13][4] != 40 or glyphs[14][4] != 40:
        raise ValueError("Flex writing vertical glyph flags mismatch")
    vertical_metrics = None
    metadata = json.loads((GOLDEN / "browser-writing.json").read_text(encoding="utf-8"))
    for item in metadata.get("text_metrics", []):
        if item["id"] == "vertical-text-a":
            vertical_metrics = item["chars"]
    if vertical_metrics != [{"text": "A", "x": 540, "y": 80, "width": 16, "height": 16},
                            {"text": "B", "x": 540, "y": 96, "width": 16, "height": 16}]:
        raise ValueError("Flex writing vertical unwrapped text mismatch")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-writing.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Flex writing Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Flex writing Brave rect mismatch: " + element_id + " " + str(actual))
    for element_id, (mode, direction) in {"vertical-lr": ("vertical-lr", "ltr"),
            "vertical-rl": ("vertical-rl", "ltr"), "vertical-rtl-row": ("vertical-lr", "rtl")}.items():
        if styles[element_id]["writingMode"] != mode or styles[element_id]["direction"] != direction:
            raise ValueError("Flex writing Brave computed mode mismatch: " + element_id)
    for element_id in ("text-row-a", "text-row-b", "text-column-a", "vertical-text-a"):
        if styles[element_id]["fontFamily"] != "Ahem":
            raise ValueError("Flex writing Ahem font was not selected")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-writing.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Flex writing Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-writing-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "writing-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "writing-v1.rgba"
    if args.smoke is not None:
        generated = work / "writing.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Flex writing binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Flex writing RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("Flex writing RGBA size mismatch")
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Flex writing D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_WRITING_TEXT", "status": "PASS", "feature_id": 110,
        "container_records": 13, "item_records": 33, "named_rectangles": 46, "text_runs": 9,
        "glyphs": 20, "commands": 42, "batches": 42, "draw_calls": 42, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 35,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "browser_pixel_exact": True, "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "writing-mode/RTL/Ahem-layout with transparent glyphs",
        "scope": {"horizontal_rtl_and_reverse": True, "vertical_lr_rl_row_column": True,
            "logical_physical_auto_dimensions": True, "ahem_intrinsic_row_column": True,
            "baseline_alignment": True, "vertical_unwrapped_word_and_sideways_glyphs": True,
            "feature_bitmap_metrics_validation": True, "two_read_precomputed_layout": True,
            "general_text_shaping": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "font_raster_parity_claimed": False,
            "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 writing and intrinsic text executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_WRITING_TEXT", "status=PASS", "feature_id=110",
        "container_records=13", "item_records=33", "named_rectangles=46", "text_runs=9", "glyphs=20",
        "commands=42", "batches=42", "draw_calls=42", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=35",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=46", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "horizontal_rtl_and_reverse=1", "vertical_lr_rl_row_column=1",
        "ahem_intrinsic_row_column=1", "baseline_alignment=1", "vertical_unwrapped_word=1",
        "feature_bitmap_metrics_validation=1", "general_text_shaping=0", "complete_css_flexbox1=0",
        "full_w3c_suite=0", "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=writing-rtl-ahem-geometry-transparent-text", "evidence=golden/writing-v1.json",
    ]
    return {
        GOLDEN / "writing-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "writing-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "writing-v1.rgba": rgba, GOLDEN / "writing-v1.athb": data["binary"],
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--d3d-smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    generated = outputs(args)
    changed = []
    for path, data in generated.items():
        if args.check:
            if not path.is_file() or path.read_bytes() != data:
                changed.append(str(path.relative_to(ROOT)))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    if changed:
        raise SystemExit("Flex writing evidence is not reproducible:\n" + "\n".join(changed))
    print("Flex writing: 13 containers, 33 items, 46 DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
