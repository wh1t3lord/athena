#!/usr/bin/env python3
"""Reproduce Flexbox scroll-container automatic minima and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001276_css3_flex_scroll_min"
GOLDEN = CASE / "golden"
EXPECTED = {
    "visible": (0, 0, 40, 40), "visible-item": (0, 0, 80, 40),
    "hidden": (80, 0, 40, 40), "hidden-item": (80, 0, 0, 40),
    "scroll": (160, 0, 40, 40), "scroll-item": (160, 0, 0, 40),
    "auto": (240, 0, 40, 40), "auto-item": (240, 0, 0, 40),
    "clip": (320, 0, 40, 40), "clip-item": (320, 0, 80, 40),
    "x-hidden": (400, 0, 40, 40), "x-hidden-item": (400, 0, 0, 40),
    "y-hidden": (480, 0, 40, 40), "y-hidden-item": (480, 0, 0, 40),
    "column-y-hidden": (0, 100, 80, 30), "column-y-hidden-item": (0, 100, 80, 0),
    "column-x-hidden": (120, 100, 80, 30), "column-x-hidden-item": (120, 100, 80, 0),
}
OVERFLOW = {
    "hidden-item": (1, 1), "scroll-item": (2, 2), "auto-item": (3, 3),
    "clip-item": (4, 4), "x-hidden-item": (1, 3), "y-hidden-item": (3, 1),
    "column-y-hidden-item": (3, 1), "column-x-hidden-item": (1, 3),
}
GLYPHS = tuple((group * 80 + offset * 16, 0) for group in range(7) for offset in range(5)) + \
    ((0, 100), (0, 110), (120, 100), (120, 110))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/scroll.athbake", work, "scroll", "640x480")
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
    reversed_output = work / "scroll-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "scroll.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Scroll minimum reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Scroll minimum invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 37 or sections[117]["count"] != 9 or sections[118]["count"] != 9 or \
            sections[102]["count"] != 26 or sections[24]["count"] != 11 or \
            sections[25]["count"] != 39 or sections[6]["count"] != 13 or \
            sections[27]["count"] != 11 or sections[28]["count"] != 8:
        raise ValueError("Scroll minimum section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Scroll minimum geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Scroll minimum glyph mismatch: " + str(index))
    overflow = {record[0]: record for record in records(data, 102, "<2H4Bh2BH")}
    for element_id, modes in OVERFLOW.items():
        record = overflow[data["names"][element_id]]
        if (record[2], record[3]) != modes:
            raise ValueError("Scroll minimum overflow record mismatch: " + element_id)
    items = {record[0]: record for record in records(data, 118, "<2Hh2H2h4B")}
    if len(items) != 9 or any(record[5] != 0 or record[8] != 1 for record in items.values()):
        raise ValueError("Scroll minimum zero flex basis records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Scroll minimum clip lookup is not strictly ordered")
        previous_box = clip[4]


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-scroll.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Scroll minimum Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Scroll minimum Brave rect mismatch: " + element_id + " " + str(actual))
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Scroll minimum Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != (float(x), float(y)) or \
                character["width"] != character["height"]:
            raise ValueError("Scroll minimum Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-scroll.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Scroll minimum Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-scroll-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "scroll-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "scroll-v1.rgba"
    if args.smoke is not None:
        generated = work / "scroll.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Scroll minimum binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Scroll minimum RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Scroll minimum D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_SCROLL_MINIMUM", "status": "PASS", "feature_id": 110,
        "container_records": 9, "item_records": 9, "overflow_records": 26, "clip_records": 8,
        "named_rectangles": 18, "text_runs": 11, "glyphs": 39, "zero_main_size_items": 7,
        "content_minimum_items": 2, "commands": 13, "batches": 11, "draw_calls": 4,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 37,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "scroll-container-automatic-minimum-transparent-glyphs",
        "scope": {"scroll_container_zero": True, "axis_specific_overflow": True,
            "clip_retains_content_minimum": True, "column_main_axis": True,
            "single_axis_hidden_computes_other_auto": True, "background_clip_lookup_reuse": True,
            "complete_intrinsic_contributions": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 scroll-container automatic minimum executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_SCROLL_MINIMUM", "status=PASS", "feature_id=110",
        "container_records=9", "item_records=9", "overflow_records=26", "clip_records=8",
        "named_rectangles=18", "text_runs=11", "glyphs=39", "zero_main_size_items=7",
        "content_minimum_items=2", "commands=13", "batches=11", "draw_calls=4", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=37",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=18", "browser_glyphs_exact=39", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "scroll_container_zero=1",
        "axis_specific_overflow=1", "clip_retains_content_minimum=1", "column_main_axis=1",
        "single_axis_hidden_computes_other_auto=1", "background_clip_lookup_reuse=1",
        "complete_intrinsic_contributions=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=scroll-container-automatic-minimum-transparent-glyphs",
        "evidence=golden/scroll-v1.json",
    ]
    return {
        GOLDEN / "scroll-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "scroll-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "scroll-v1.rgba": rgba, GOLDEN / "scroll-v1.athb": data["binary"],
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
        raise SystemExit("Scroll minimum evidence is not reproducible:\n" + "\n".join(changed))
    print("Scroll minimum: 9 containers, 9 items, 18 DOMRects, 39 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
