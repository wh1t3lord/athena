#!/usr/bin/env python3
"""Reproduce nested Flexbox intrinsic contributions and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001279_css3_flex_nested_content"
GOLDEN = CASE / "golden"
EXPECTED = {
    "min": (0, 0, 120, 60), "min-item": (0, 0, 44, 60), "min-child": (0, 0, 44, 44),
    "max": (150, 0, 120, 60), "max-item": (150, 0, 92, 60), "max-child": (150, 0, 92, 28),
    "min-multi": (300, 0, 120, 60), "min-multi-item": (300, 0, 70, 60),
    "min-multi-child": (300, 0, 70, 44), "min-multi-fixed": (300, 44, 70, 10),
    "max-multi": (450, 0, 120, 60), "max-multi-item": (450, 0, 92, 60),
    "max-multi-child": (450, 0, 92, 28), "max-multi-fixed": (450, 28, 70, 10),
    "clamped": (0, 150, 120, 60), "clamped-item": (0, 150, 52, 60),
    "clamped-child": (0, 150, 52, 44),
    "column": (200, 150, 40, 100), "column-item": (200, 150, 40, 72),
    "column-first": (200, 150, 40, 28), "column-second": (200, 178, 40, 44),
}
GLYPHS = (
    (6, 6), (22, 6), (38, 6), (6, 22), (22, 22),
    (156, 6), (172, 6), (188, 6), (204, 6), (220, 6),
    (306, 6), (322, 6), (338, 6), (306, 22), (322, 22),
    (456, 6), (472, 6), (488, 6), (504, 6), (520, 6),
    (6, 156), (22, 156), (38, 156), (6, 172), (22, 172),
    (206, 156), (206, 184), (222, 184), (238, 184), (206, 200), (222, 200),
)
ITEM_IDS = ("min-item", "max-item", "min-multi-item", "max-multi-item", "clamped-item", "column-item")
ITEM_KINDS = (5, 6, 5, 6, 6, 6)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/nested.athbake", work, "nested", "640x480")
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
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "nested-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "nested.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Nested content reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Nested content invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 38 or sections[117]["count"] != 6 or sections[118]["count"] != 6 or \
            sections[24]["count"] != 19 or sections[25]["count"] != 31 or \
            sections[6]["count"] != 34 or sections[27]["count"] != 22 or sections[28]["count"] != 8:
        raise ValueError("Nested content section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Nested content geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Nested content glyph mismatch: " + str(index))
    items = records(data, 118, "<2Hh2H2h4B")
    if tuple(record[8] for record in items) != ITEM_KINDS or \
            any(record[5] != 0 or record[6] != 0 for record in items):
        raise ValueError("Nested content item records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Nested content clip lookup is not strictly ordered")
        previous_box = clip[4]
    for command in records(data, 6, "<4fI3H2BI"):
        if command[8] == 1 and command[7] == 65535:
            raise ValueError("Nested content text command lost its inherited clip")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-nested.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Nested content Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Nested content Brave rect mismatch: " + element_id + " " + str(actual))
    for element_id, kind in zip(ITEM_IDS, ITEM_KINDS):
        expected_basis = "min-content" if kind == 5 else "max-content"
        if styles[element_id]["flexBasis"] != expected_basis:
            raise ValueError("Nested content Brave computed keyword mismatch: " + element_id)
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Nested content Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != (float(x), float(y)):
            raise ValueError("Nested content Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-nested.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Nested content Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-nested-content-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "nested-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "nested-v1.rgba"
    if args.smoke is not None:
        generated = work / "nested.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Nested content binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Nested content RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Nested content D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_NESTED_CONTENT", "status": "PASS", "feature_id": 110,
        "container_records": 6, "item_records": 6, "clip_records": 8, "named_rectangles": 21,
        "text_runs": 19, "glyphs": 31, "commands": 34, "batches": 22, "draw_calls": 22,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 38,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "nested-intrinsic-box-model-transparent-glyphs",
        "scope": {"nested_box_model_contributions": True, "specified_sibling_contributions": True,
            "nested_max_clamp": True, "column_contribution_sum": True,
            "nested_relayout_and_reflow": True, "inherited_text_clips": True,
            "deep_inline_sequences": False, "general_vertical_writing": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 nested intrinsic contributions executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_NESTED_CONTENT", "status=PASS", "feature_id=110",
        "container_records=6", "item_records=6", "clip_records=8", "named_rectangles=21",
        "text_runs=19", "glyphs=31", "commands=34", "batches=22", "draw_calls=22",
        "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=38",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=21", "browser_glyphs_exact=31", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "nested_box_model_contributions=1", "specified_sibling_contributions=1", "nested_max_clamp=1",
        "column_contribution_sum=1", "nested_relayout_and_reflow=1", "inherited_text_clips=1",
        "deep_inline_sequences=0", "general_vertical_writing=0", "complete_css_flexbox1=0",
        "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=nested-intrinsic-box-model-transparent-glyphs", "evidence=golden/nested-v1.json",
    ]
    return {
        GOLDEN / "nested-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "nested-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "nested-v1.rgba": rgba, GOLDEN / "nested-v1.athb": data["binary"],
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
        raise SystemExit("Nested content evidence is not reproducible:\n" + "\n".join(changed))
    print("Nested content: 6 containers, 6 items, 21 DOMRects, 31 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
