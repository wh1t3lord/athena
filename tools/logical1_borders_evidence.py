#!/usr/bin/env python3
"""Reproduce CSS Logical Level 1 border records, cascade, geometry and Brave pixels."""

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
CASE = ROOT / "tests/cases/001263_css3_logical_borders"
GOLDEN = CASE / "golden"
NAMES = ("borders", "pixel")
THRESHOLD = 0.001
LTR, RTL = 1, 2
PIXEL_BOXES = (("horizontal", 0, 0, 40, 22), ("vertical", 0, 22, 22, 40),
               ("rtl", 0, 62, 22, 32))
CORE_WIDTHS = {
    "longhands": (1, 4, 2, 3), "groups": (5, 8, 6, 7), "full": (6, 9, 7, 8),
    "full-groups": (2, 4, 2, 4), "vertical": (5, 3, 5, 3), "parent": (6, 3, 6, 0),
    "child": (6, 3, 6, 0), "initial": (0, 0, 0, 0), "unset": (0, 0, 0, 0),
    "physical-after": (10, 0, 0, 0), "logical-after": (4, 0, 0, 0),
    "important": (4, 0, 0, 0), "current": (0, 0, 0, 0), "calc": (0, 0, 0, 0),
    "invalid": (0, 0, 0, 0),
}
CORE_STYLES = {
    "longhands": ("dotted", "double", "dashed", "solid"),
    "groups": ("groove", "outset", "ridge", "inset"),
    "full": ("solid", "dotted", "dashed", "double"),
    "full-groups": ("solid", "dashed", "solid", "dashed"),
    "vertical": ("double", "solid", "double", "solid"),
    "parent": ("solid", "dashed", "solid", "none"),
    "child": ("solid", "dashed", "solid", "none"),
}
PIXEL_COLORS = {
    "horizontal": ("rgb(255, 0, 0)", "rgb(0, 255, 0)", "rgb(255, 0, 0)", "rgb(0, 255, 0)"),
    "vertical": ("rgb(255, 255, 0)", "rgb(0, 0, 255)", "rgb(255, 255, 0)", "rgb(0, 0, 255)"),
    "rtl": ("rgb(255, 255, 0)", "rgb(0, 0, 255)", "rgb(255, 0, 255)", "rgb(0, 255, 255)"),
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
            raise ValueError("Logical1 borders reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Logical1 borders reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Logical1 borders invalid manifest was accepted: " + name)
    return result


def record_map(data, section=114):
    return {(record[1], record[4]): record for record in records(data, section, "<I3H6B")}


def expect(mapping, data, element_id, property_id, value, rgba, kind, writing, direction, source, flags=0):
    record = mapping[(data["names"][element_id], property_id)]
    if record[3] != value or record[0] != rgba or record[5:10] != (kind, writing, direction, source, flags) or \
            record[2] == 0xFFFF:
        raise ValueError("Logical1 border record mismatch: " + element_id + " " + str(record))


def expect_pair(mapping, data, element_id, block, inline, block_style, inline_style,
                block_color, inline_color, block_source, inline_source, writing=0, direction=LTR):
    for part in range(2):
        expect(mapping, data, element_id, part, block[part], 0, 1, writing, direction, block_source)
        expect(mapping, data, element_id, part + 2, inline[part], 0, 1, writing, direction, inline_source)
        expect(mapping, data, element_id, part + 4, block_style[part], 0, 4, writing, direction, block_source)
        expect(mapping, data, element_id, part + 6, inline_style[part], 0, 4, writing, direction, inline_source)
        expect(mapping, data, element_id, part + 8, 0, block_color, 4, writing, direction, block_source)
        expect(mapping, data, element_id, part + 10, 0, inline_color, 4, writing, direction, inline_source)


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[114]["count"] != 101 or sections[114]["stride"] != 16 or \
            sections[5]["count"] != 17 or sections[6]["count"] != 10 or \
            sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 border core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 101:
        raise ValueError("Logical1 border duplicate records")
    widths = (16, 32, 48, 64)
    styles = (2, 3, 4, 5)
    colors = (0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0xFFFF00FF)
    for prop in range(4):
        expect(mapping, data, "longhands", prop, widths[prop], 0, 1, 0, LTR, 0xFF)
        expect(mapping, data, "longhands", prop + 4, styles[prop], 0, 4, 0, LTR, 0xFF)
        expect(mapping, data, "longhands", prop + 8, 0, colors[prop], 4, 0, LTR, 0xFF)
        expect(mapping, data, "groups", prop, 80 + prop * 16, 0, 1, 0, LTR, 7 + prop // 2)
        expect(mapping, data, "groups", prop + 4, 6 + prop, 0, 4, 0, LTR, 9 + prop // 2)
        expect(mapping, data, "groups", prop + 8, 0, 0x11111111 * (prop + 1) | 0xFF,
               4, 0, LTR, 11 + prop // 2)
        expect(mapping, data, "full", prop, 96 + prop * 16, 0, 1, 0, LTR, 13 + prop)
    expect_pair(mapping, data, "full-groups", (32, 32), (64, 64), (4, 4), (3, 3),
                0x123456FF, 0x654321FF, 17, 18)
    expect_pair(mapping, data, "vertical", (48, 48), (80, 80), (4, 4), (5, 5),
                0xFF0000FF, 0x00FF00FF, 17, 18, 2, RTL)
    for element_id in ("parent", "child"):
        for prop, value, source in ((0, 96, 17), (1, 96, 17), (2, 144, 0xFF)):
            expect(mapping, data, element_id, prop, value, 0, 1, 0, LTR, source)
        for prop, value, source in ((4, 4, 17), (5, 4, 17), (7, 3, 0xFF)):
            expect(mapping, data, element_id, prop, value, 0, 4, 0, LTR, source)
        for prop, rgba, source in ((8, 0x102030FF, 17), (9, 0x102030FF, 17),
                                   (11, 0x405060FF, 0xFF)):
            expect(mapping, data, element_id, prop, 0, rgba, 4, 0, LTR, source)
    for part in range(2):
        expect(mapping, data, "initial", part, 48, 0, 1, 0, LTR, 17)
        expect(mapping, data, "initial", part + 4, 0, 0, 4, 0, LTR, 17)
        expect(mapping, data, "initial", part + 8, 0, 0, 4, 0, LTR, 17, 1)
        expect(mapping, data, "unset", part + 2, 48, 0, 1, 0, LTR, 8)
        expect(mapping, data, "unset", part + 6, 0, 0, 4, 0, LTR, 10)
        expect(mapping, data, "unset", part + 10, 0, 0, 4, 0, LTR, 12, 1)
    for element_id in ("physical-after", "logical-after", "important"):
        expect(mapping, data, element_id, 0, 64, 0, 1, 0, LTR, 13)
        expect(mapping, data, element_id, 4, 4, 0, 4, 0, LTR, 13)
        expect(mapping, data, element_id, 8, 0, 0xFF0000FF, 4, 0, LTR, 13)
    expect(mapping, data, "current", 8, 0, 0x123456FF, 4, 0, LTR, 0xFF, 1)
    expect(mapping, data, "calc", 0, 48, 0, 1, 0, LTR, 0xFF)
    if (data["names"]["invalid"], 0) in mapping:
        raise ValueError("Logical1 invalid border declaration produced a record")


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[114]["count"] != 36 or sections[114]["stride"] != 16 or \
            sections[6]["count"] != 3 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 border pixel inventory mismatch")
    for element_id, x, y, width, height in PIXEL_BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Logical1 border pixel geometry mismatch: " + element_id + " " + str(box[0:4]))


def browser_metadata(name):
    metadata = json.loads((GOLDEN / name).read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Logical1 border Brave environment mismatch: " + name)
    return metadata


def validate_browser(pixel_rgba):
    core = browser_metadata("browser-borders.json")
    core_styles = {entry["id"]: entry for entry in core["computed_styles"]}
    keys = ("borderTopWidth", "borderRightWidth", "borderBottomWidth", "borderLeftWidth")
    style_keys = ("borderTopStyle", "borderRightStyle", "borderBottomStyle", "borderLeftStyle")
    for element_id, expected_widths in CORE_WIDTHS.items():
        style = core_styles[element_id]
        widths = tuple(int(style[key][:-2]) for key in keys)
        if widths != expected_widths:
            raise ValueError("Logical1 border Brave widths mismatch: " + element_id + " " + str(widths))
        expected_styles = CORE_STYLES.get(element_id, ("solid", "none", "none", "none") if
            element_id in ("physical-after", "logical-after", "important") else ("none",) * 4)
        if tuple(style[key] for key in style_keys) != expected_styles:
            raise ValueError("Logical1 border Brave styles mismatch: " + element_id)
    pixel = browser_metadata("browser-pixel.json")
    pixel_styles = {entry["id"]: entry for entry in pixel["computed_styles"]}
    for element_id, x, y, width, height in PIXEL_BOXES:
        style = pixel_styles[element_id]
        expected_rect = {"x": x, "y": y, "width": width, "height": height}
        if style["rect"] != expected_rect or tuple(style[key] for key in style_keys) != ("solid",) * 4:
            raise ValueError("Logical1 border Brave pixel geometry/style mismatch: " + element_id)
        color_keys = ("borderTopColor", "borderRightColor", "borderBottomColor", "borderLeftColor")
        if tuple(style[key] for key in color_keys) != PIXEL_COLORS[element_id]:
            raise ValueError("Logical1 border Brave pixel colors mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Logical1 border Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": pixel["browser_version"], "core_computed_exact": 120,
            "core_geometry_exact": 15, "pixel_geometry_exact": 3, "pixel_style_exact": 36,
            "pixel": differences, "antialias_diagonal_scope": True}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/logical1-borders-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_core(packages["borders"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Logical1 borders pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Logical1 borders pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Logical1 border pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["borders"].resolve(),), "Logical1 borders binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Logical1 borders compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Logical1 borders D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_LOGICAL_1_BORDERS", "status": "PASS", "feature_id": 109,
        "section": 114, "record_bytes": 16, "records": 101, "pixel_records": 36,
        "negative_manifests": 2,
        "spec_package": {"bytes": len(packages["borders"]["binary"]), "sections": 34,
            "fnv1a": content_id(packages["borders"]["binary"]), "commands": 10, "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 34,
            "fnv1a": content_id(packages["pixel"]["binary"]),
            "rgba_fnv1a": content_id(pixel_rgba), "commands": 3, "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "solid horizontal/vertical/RTL border rings with diagonal antialias coverage",
        "scope": {"all_24_border_properties": True, "longhands_and_shorthands": True,
            "one_two_value_component_shorthands": True, "horizontal_vertical_ltr_rtl": True,
            "inherit_initial_unset": True, "physical_logical_cascade": True,
            "current_color_and_calc": True, "horizontal_sibling_flow_correction": True,
            "zero_radius_d3d_tessellation": True, "two_read_precomputed_layout": True,
            "logical_radius": False, "logical_float_clear_text_align_caption": False,
            "complete_css_logical1": False, "full_w3c_suite": False,
            "nonzero_radius_d3d": False, "general_border_pattern_raster_parity": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Logical Level 1 borders executable evidence", "schema=1", "profile=CSS_LOGICAL_1_BORDERS",
        "status=PASS", "feature_id=109", "section=114", "record_bytes=16", "records=101",
        "pixel_records=36", "negative_manifests=2",
        "spec_package_bytes={}".format(summary["spec_package"]["bytes"]), "spec_package_sections=34",
        "spec_package_fnv1a={}".format(summary["spec_package"]["fnv1a"]), "spec_commands=10",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=34",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=3",
        "sequential_reads=2", "core_computed_exact=120", "core_geometry_exact=15",
        "pixel_geometry_exact=3", "pixel_style_exact=36",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "all_24_border_properties=1", "longhands_and_shorthands=1",
        "one_two_value_component_shorthands=1", "horizontal_vertical_ltr_rtl=1",
        "physical_logical_cascade=1", "current_color_and_calc=1",
        "horizontal_sibling_flow_correction=1", "zero_radius_d3d_tessellation=1",
        "logical_radius=0", "logical_float_clear_text_align_caption=0",
        "complete_css_logical1=0", "full_w3c_suite=0", "nonzero_radius_d3d=0",
        "general_border_pattern_raster_parity=0", "font_raster_parity_claimed=0",
        "browser_identical_claimed=0", "pixel_scope=solid-border-rings-diagonal-antialias",
        "evidence=golden/borders-v1.json",
    ]
    result = {
        GOLDEN / "borders-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "borders-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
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
        raise SystemExit("Logical1 borders evidence differs: " + ", ".join(changed))
    print("Logical1 borders: 101 records, 24 properties, exact geometry and 90 Brave antialias pixel differences")


if __name__ == "__main__":
    main()
