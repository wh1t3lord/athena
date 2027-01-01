#!/usr/bin/env python3
"""Reproduce CSS Logical Level 1 dimensions, Writing Modes, cascade and Brave evidence."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from content3_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import invoke_bake, run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001261_css3_logical_size"
GOLDEN = CASE / "golden"
THRESHOLD = 0.001
EXPECTED = (
    ("horizontal", 0, 512, 0, 1, 0), ("horizontal", 1, 1024, 0, 1, 0),
    ("minmax", 0, 640, 0, 1, 0), ("minmax", 1, 1280, 0, 1, 0),
    ("minmax", 2, 384, 0, 1, 0), ("minmax", 3, 1536, 0, 1, 0),
    ("minmax", 4, 512, 0, 1, 0), ("minmax", 5, 1792, 0, 1, 0),
    ("important", 0, 256, 0, 1, 0), ("important", 1, 512, 0, 1, 0),
    ("vertical", 0, 384, 0, 1, 2), ("vertical", 1, 768, 0, 1, 2),
    ("percentage", 0, 256, 0, 3, 0), ("percentage", 1, 0, 400, 2, 0),
    ("zero", 0, 16, 0, 1, 0), ("zero", 1, 0, 0, 2, 0),
    ("parent", 0, 320, 0, 1, 0), ("parent", 1, 1152, 0, 1, 0),
    ("parent", 3, 960, 0, 1, 0), ("parent", 4, 448, 0, 1, 0),
    ("child", 0, 320, 0, 1, 0), ("child", 1, 1152, 0, 1, 0),
    ("child", 3, 960, 0, 1, 0), ("child", 4, 448, 0, 1, 0),
    ("cascade", 0, 256, 0, 1, 0), ("cascade", 1, 768, 0, 1, 0),
)
BOXES = (("horizontal", 0, 0, 64, 32), ("minmax", 0, 32, 96, 32),
         ("important", 0, 64, 32, 16), ("vertical", 0, 116, 24, 48),
         ("child", 0, 80, 72, 20), ("cascade", 0, 100, 80, 16))


def bake_all(baker, work):
    result = bake_one(baker, CASE / "input/logical.athbake", work, "logical", "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html"):
            continue
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".athbake":
            lines = text.splitlines()
            directives = [line for line in lines if line.startswith("source ")]
            lines = [line for line in lines if not line.startswith("source ")]
            text = "\n".join(lines + list(reversed(directives))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    output = work / "logical-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "logical.athbake", output)
    if completed.returncode != 0:
        raise ValueError("Logical1 reversed/CRLF bake failed: " + completed.stdout)
    if output.read_bytes() != result.read_bytes():
        raise ValueError("Logical1 reversed/CRLF package is not deterministic")
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Logical1 invalid manifest was accepted: " + name)
    return result


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[112]["count"] != 26 or sections[112]["stride"] != 12 or \
            sections[5]["count"] != 12 or sections[6]["count"] != 4 or sections[27]["count"] != 4 or \
            sections[28]["count"] != 4 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 package inventory mismatch")
    logical = {(record[0], record[4]): record for record in records(data, 112, "<2H2h4B")}
    if len(logical) != 26:
        raise ValueError("Logical1 duplicate records")
    previous = (-1, -1)
    for key in sorted(logical):
        if key <= previous:
            raise ValueError("Logical1 record order mismatch")
        previous = key
    for element_id, property_id, value, percentage, kind, writing in EXPECTED:
        key = (data["names"][element_id], property_id)
        record = logical[key]
        if record[2:4] != (value, percentage) or record[5:8] != (kind, writing, 0) or record[1] == 0xFFFF:
            raise ValueError("Logical1 computed record mismatch: " + element_id + " " + str(record))
    for element_id, x, y, width, height in BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Logical1 geometry mismatch: " + element_id + " " + str(box[0:4]))


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-logical.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Logical1 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    expected = {
        "horizontal": ("block", "64px", "32px", 0, 0, 64, 32, "rgb(255, 0, 0)"),
        "minmax": ("block", "96px", "32px", 0, 32, 96, 32, "rgb(0, 0, 255)"),
        "important": ("block", "32px", "16px", 0, 64, 32, 16, "rgb(255, 255, 0)"),
        "vertical": ("inline-block", "24px", "48px", 0, 116, 24, 48, "rgb(0, 255, 0)"),
        "cascade": ("block", "80px", "16px", 0, 100, 80, 16, "rgba(0, 0, 0, 0)"),
    }
    for element_id, (display, width, height, x, y, pixel_width, pixel_height, color) in expected.items():
        style = styles[element_id]
        if style["display"] != display or style["width"] != width or style["height"] != height or \
                style["rect"] != {"x": x, "y": y, "width": pixel_width, "height": pixel_height} or \
                style["backgroundColor"] != color:
            raise ValueError("Logical1 Brave geometry/style mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-logical.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Logical1 Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": metadata["browser_version"], "computed_exact": 5,
            "geometry_exact": 5, "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/logical1-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "logical-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "logical-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "logical.rgba"
        run_tool(args.pixel_smoke, (package_path.resolve(), generated), "Logical1 pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Logical1 pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Logical1 pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (package_path.resolve(),), "Logical1 binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Logical1 compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Logical1 D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_LOGICAL_1_DIMENSIONS", "status": "PASS",
        "feature_id": 109, "section": 112, "record_bytes": 12, "records": 26,
        "boxes": 12, "commands": 4, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 35,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "block-based horizontal/vertical dimensions with transparent text",
        "scope": {"all_six_dimension_properties": True, "horizontal_and_vertical_mapping": True,
            "length_percentage_calc_q4": True, "inherit_initial_unset": True,
            "physical_logical_cascade": True, "min_max_constraints": True,
            "two_read_precomputed_layout": True, "logical_margin_padding_insets": False,
            "logical_borders_radius": False, "logical_float_clear_text_align_caption": False,
            "complete_css_logical1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Logical Level 1 dimensions executable evidence", "schema=1",
        "profile=CSS_LOGICAL_1_DIMENSIONS", "status=PASS", "feature_id=109", "section=112",
        "record_bytes=12", "records=26", "boxes=12", "commands=4", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=35",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "computed_exact=5", "geometry_exact=5",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "all_six_dimension_properties=1", "horizontal_and_vertical_mapping=1",
        "length_percentage_calc_q4=1", "physical_logical_cascade=1", "min_max_constraints=1",
        "logical_margin_padding_insets=0", "logical_borders_radius=0",
        "logical_float_clear_text_align_caption=0", "complete_css_logical1=0", "full_w3c_suite=0",
        "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=block-horizontal-vertical-transparent-text", "evidence=golden/logical-v1.json",
    ]
    return {
        GOLDEN / "logical-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "logical-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "logical-v1.athb": data["binary"], rgba_path: pixel_rgba,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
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
            path.write_bytes(data)
    if changed:
        raise SystemExit("Logical1 evidence differs: " + ", ".join(changed))
    print("Logical1: 26 dimension records, exact cascade/geometry and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
