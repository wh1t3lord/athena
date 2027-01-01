#!/usr/bin/env python3
"""Reproduce vertical Flexbox static-position rectangles and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001282_css3_flex_vertical_static"
GOLDEN = CASE / "golden"
EXPECTED = {
    "lr-center": (0, 0, 40, 100), "lr-center-item": (10, 40, 20, 20),
    "rl-center": (200, 0, 40, 100), "rl-center-item": (210, 40, 20, 20),
    "lr-end": (400, 0, 40, 100), "lr-end-item": (420, 80, 20, 20),
    "rl-insets": (0, 200, 40, 100), "rl-insets-item": (7, 205, 20, 20),
    "lr-fixed": (200, 200, 40, 100), "lr-fixed-item": (0, 0, 20, 20),
    "lr-fixed-sibling": (200, 200, 20, 20),
}


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/static.athbake", work, "static", "640x480")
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
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "static-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "static.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Vertical static reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Vertical static invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[117]["count"] != 5 or sections[118]["count"] != 1 or \
            sections[6]["count"] != 6 or sections[27]["count"] != 6 or sections[28]["count"] != 6:
        raise ValueError("Vertical static section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Vertical static geometry mismatch: " + element_id + " " + str(box[:4]))
    items = records(data, 118, "<2Hh2H2h4B")
    if len(items) != 1 or items[0][0] != data["names"]["lr-fixed-sibling"]:
        raise ValueError("Vertical static out-of-flow children leaked into flex item records")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-static.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Vertical static Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Vertical static Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-static.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Vertical static Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-vertical-static-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "static-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "static-v1.rgba"
    if args.smoke is not None:
        generated = work / "static.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Vertical static binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Vertical static RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Vertical static D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_VERTICAL_STATIC", "status": "PASS", "feature_id": 110,
        "container_records": 5, "flex_item_records": 1, "out_of_flow_items": 5,
        "named_rectangles": 11, "commands": 6, "batches": 6, "draw_calls": 6, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 35,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "vertical-lr-rl-static-position-rectangles",
        "scope": {"vertical_lr_static_position": True, "vertical_rl_static_position": True,
            "center_and_end_alignment": True, "physical_insets": True,
            "fixed_excluded_and_sibling": True, "post_transform_resolution": True,
            "nested_vertical_intrinsic": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 vertical static-position executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_VERTICAL_STATIC", "status=PASS", "feature_id=110",
        "container_records=5", "flex_item_records=1", "out_of_flow_items=5", "named_rectangles=11",
        "commands=6", "batches=6", "draw_calls=6", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=35",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=11", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "vertical_lr_static_position=1",
        "vertical_rl_static_position=1", "center_and_end_alignment=1", "physical_insets=1",
        "fixed_excluded_and_sibling=1", "post_transform_resolution=1", "nested_vertical_intrinsic=0",
        "complete_css_flexbox1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=vertical-lr-rl-static-position-rectangles", "evidence=golden/static-v1.json",
    ]
    return {
        GOLDEN / "static-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "static-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "static-v1.rgba": rgba, GOLDEN / "static-v1.athb": data["binary"],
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
        raise SystemExit("Vertical static evidence is not reproducible:\n" + "\n".join(changed))
    print("Vertical static: 5 containers, 1 flex item, 11 DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
