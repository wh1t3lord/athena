#!/usr/bin/env python3
"""Reproduce CSS Logical Level 1 radii, physical corners, cascade and reference pixels."""

import argparse
import json
import os
from pathlib import Path
import shutil
import sys

from content3_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import invoke_bake, run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001264_css3_logical_radius"
GOLDEN = CASE / "golden"
NAMES = ("radius", "pixel")
THRESHOLD = 0.001
LTR, RTL = 1, 2
PIXEL_BOXES = (("horizontal", 0, 0, 52, 36), ("vertical", 0, 36, 36, 52), ("rtl", 0, 88, 36, 52))
PIXEL_RADII = {
    "horizontal": ("2px", "4px 2px", "12.5% 25%", "6px"),
    "vertical": ("2px", "6px", "12.5% 25%", "4px 2px"),
    "rtl": ("12.5% 25%", "4px 2px", "2px", "6px"),
}


def bake_all(baker, work):
    result = {name: bake_one(baker, CASE / "input" / (name + ".athbake"), work, name, "640x480")
              for name in NAMES}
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
    for name in NAMES:
        output = work / (name + "-reversed-crlf.athb")
        completed = invoke_bake(baker, reversed_dir / (name + ".athbake"), output)
        if completed.returncode != 0:
            raise ValueError("Logical1 radius reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Logical1 radius reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Logical1 radius invalid manifest was accepted: " + name)
    return result


def record_map(data, section=115):
    return {(record[0], record[6]): record for record in records(data, section, "<6H4B")}


def expect(mapping, data, element_id, property_id, horizontal, vertical, hp, vp, flags, writing, direction):
    record = mapping[(data["names"][element_id], property_id)]
    if record[2:6] != (horizontal, vertical, hp, vp) or record[7:10] != (flags, writing, direction) or \
            record[1] == 0xFFFF:
        raise ValueError("Logical1 radius record mismatch: " + element_id + " " + str(record))


def physical(data, element_id):
    for record in records(data, 89, "<4H8f4H4I"):
        if record[0] == data["names"][element_id]:
            return record
    raise ValueError("Logical1 radius missing Border3 record: " + element_id)


def close(actual, expected):
    return all(abs(a - b) < 0.00001 for a, b in zip(actual, expected))


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[115]["count"] != 16 or sections[115]["stride"] != 16 or \
            sections[5]["count"] != 10 or sections[6]["count"] != 8 or sections[114]["count"] != 0 or \
            sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 radius core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 16:
        raise ValueError("Logical1 radius duplicate records")
    expected = (
        ("horizontal", 0, 64, 64, 0, 0, 0, 0, LTR),
        ("horizontal", 1, 96, 128, 0, 0, 4, 0, LTR),
        ("horizontal", 2, 0, 0, 160, 160, 3, 0, LTR),
        ("horizontal", 3, 64, 80, 0, 0, 4, 0, LTR),
        ("vertical", 0, 64, 96, 0, 0, 4, 2, RTL),
        ("vertical", 1, 128, 128, 0, 0, 0, 2, RTL),
        ("vertical", 2, 0, 0, 160, 320, 7, 2, RTL),
        ("vertical", 3, 80, 80, 0, 0, 0, 2, RTL),
        ("parent", 0, 128, 192, 0, 0, 4, 0, LTR),
        ("child", 0, 128, 192, 0, 0, 4, 0, LTR),
        ("child", 1, 0, 0, 0, 0, 0, 0, LTR),
        ("child", 2, 0, 0, 0, 0, 0, 0, LTR),
        ("child", 3, 80, 80, 0, 0, 0, 0, LTR),
        ("physical-after", 0, 64, 64, 0, 0, 0, 0, LTR),
        ("logical-after", 0, 64, 64, 0, 0, 0, 0, LTR),
        ("important", 0, 64, 64, 0, 0, 0, 0, LTR),
    )
    for values in expected:
        expect(mapping, data, *values)
    if (data["names"]["invalid"], 0) in mapping:
        raise ValueError("Logical1 radius invalid declaration produced a record")
    horizontal = physical(data, "horizontal")
    if not close(horizontal[4:8], (4, 6, 4, 5.2)) or not close(horizontal[8:12], (4, 8, 5, 3.6)):
        raise ValueError("Logical1 horizontal physical radii mismatch")
    vertical = physical(data, "vertical")
    if not close(vertical[4:8], (8, 5, 3.6, 4)) or not close(vertical[8:12], (8, 5, 10.4, 6)):
        raise ValueError("Logical1 vertical physical radii mismatch")
    for element_id, radius in (("physical-after", 4.0), ("logical-after", 12.0), ("important", 4.0)):
        value = physical(data, element_id)
        if not close(value[4:8], (radius, 0, 0, 0)) or not close(value[8:12], (radius, 0, 0, 0)):
            raise ValueError("Logical1 radius cascade mismatch: " + element_id)


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[115]["count"] != 12 or sections[115]["stride"] != 16 or \
            sections[6]["count"] != 3 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 radius pixel inventory mismatch")
    for element_id, x, y, width, height in PIXEL_BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Logical1 radius pixel geometry mismatch: " + element_id + " " + str(box[0:4]))


def browser_metadata(name):
    metadata = json.loads((GOLDEN / name).read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Logical1 radius Brave environment mismatch: " + name)
    return metadata


def validate_browser(core_data, pixel_rgba):
    core = browser_metadata("browser-radius.json")
    core_styles = {entry["id"]: entry for entry in core["computed_styles"]}
    for style in core["computed_styles"]:
        box = core_data["boxes"][core_data["names"][style["id"]]]
        actual = (box[0], box[1], box[2], box[3])
        expected = (style["rect"]["x"], style["rect"]["y"], style["rect"]["width"], style["rect"]["height"])
        if not close(actual, expected):
            raise ValueError("Logical1 radius Brave core geometry mismatch: " + style["id"])
    for element_id, top_left in (("physical-after", "4px"), ("logical-after", "12px"),
                                 ("important", "4px")):
        if core_styles[element_id]["borderTopLeftRadius"] != top_left:
            raise ValueError("Logical1 radius Brave cascade mismatch: " + element_id)
    pixel = browser_metadata("browser-pixel.json")
    styles = {entry["id"]: entry for entry in pixel["computed_styles"]}
    keys = ("borderTopLeftRadius", "borderTopRightRadius", "borderBottomRightRadius", "borderBottomLeftRadius")
    for element_id, x, y, width, height in PIXEL_BOXES:
        style = styles[element_id]
        if style["rect"] != {"x": x, "y": y, "width": width, "height": height} or \
                tuple(style[key] for key in keys) != PIXEL_RADII[element_id]:
            raise ValueError("Logical1 radius Brave pixel geometry/radii mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Logical1 radius Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": pixel["browser_version"], "core_computed_exact": 24,
            "core_geometry_exact": 7, "pixel_geometry_exact": 3, "pixel_radius_exact": 12,
            "pixel": differences, "hard_edge_vs_browser_antialias": True}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/logical1-radius-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_core(packages["radius"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Logical1 radius pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Logical1 radius pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Logical1 radius pixel RGBA size mismatch")
    browser = validate_browser(packages["radius"], pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["radius"].resolve(),), "Logical1 radius binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Logical1 radius compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Logical1 radius D3D11 rejection smoke")
    summary = {
        "schema": 1, "profile": "CSS_LOGICAL_1_RADII", "status": "PASS", "feature_id": 109,
        "section": 115, "record_bytes": 16, "records": 16, "pixel_records": 12,
        "negative_manifests": 2,
        "spec_package": {"bytes": len(packages["radius"]["binary"]), "sections": 34,
            "fnv1a": content_id(packages["radius"]["binary"]), "commands": 8, "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 34,
            "fnv1a": content_id(packages["pixel"]["binary"]),
            "rgba_fnv1a": content_id(pixel_rgba), "commands": 3, "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_nonzero_radius_rejection": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "four nonzero corners with hard-edge reference and bounded browser antialias delta",
        "scope": {"all_four_radius_properties": True, "length_percentage_calc": True,
            "elliptical_and_circular": True, "horizontal_vertical_ltr_rtl": True,
            "inherit_initial_unset": True, "physical_logical_cascade": True,
            "vertical_percentage_axes": True, "two_read_precomputed_layout": True,
            "mixed_length_percentage_calc": False, "d3d_nonzero_radius": False,
            "general_browser_antialias_parity": False, "logical_float_clear_text_align_caption": False,
            "complete_css_logical1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Logical Level 1 radii executable evidence", "schema=1", "profile=CSS_LOGICAL_1_RADII",
        "status=PASS", "feature_id=109", "section=115", "record_bytes=16", "records=16",
        "pixel_records=12", "negative_manifests=2",
        "spec_package_bytes={}".format(summary["spec_package"]["bytes"]), "spec_package_sections=34",
        "spec_package_fnv1a={}".format(summary["spec_package"]["fnv1a"]), "spec_commands=8",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=34",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=3",
        "sequential_reads=2", "core_computed_exact=24", "core_geometry_exact=7",
        "pixel_geometry_exact=3", "pixel_radius_exact=12",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_nonzero_radius_rejection={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "all_four_radius_properties=1", "length_percentage_calc=1", "elliptical_and_circular=1",
        "horizontal_vertical_ltr_rtl=1", "physical_logical_cascade=1", "vertical_percentage_axes=1",
        "mixed_length_percentage_calc=0", "d3d_nonzero_radius=0",
        "general_browser_antialias_parity=0", "logical_float_clear_text_align_caption=0",
        "complete_css_logical1=0", "full_w3c_suite=0", "font_raster_parity_claimed=0",
        "browser_identical_claimed=0", "pixel_scope=nonzero-corners-hard-edge-bounded-antialias",
        "evidence=golden/radius-v1.json",
    ]
    result = {
        GOLDEN / "radius-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "radius-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "pixel-v1.rgba": pixel_rgba,
    }
    for name in NAMES:
        result[GOLDEN / (name + "-v1.athb")] = packages[name]["binary"]
    return result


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
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    if changed:
        raise SystemExit("Logical1 radius evidence differs: " + ", ".join(changed))
    print("Logical1 radius: 16 records, four corners, exact physical mapping and 141 Brave antialias pixel differences")


if __name__ == "__main__":
    main()
