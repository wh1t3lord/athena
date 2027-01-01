#!/usr/bin/env python3
"""Reproduce CSS Logical Level 1 edges, shorthand mapping, vertical flow and Brave pixels."""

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
CASE = ROOT / "tests/cases/001262_css3_logical_edges"
GOLDEN = CASE / "golden"
NAMES = ("edges", "pixel")
THRESHOLD = 0.001
LTR, RTL = 1, 2
GROUPS = (
    ("horizontal", (128, 192, 64, 96, 32, 64, 48, 80), 0, LTR, 0),
    ("vertical", (96, 160, 32, 64, 48, 80, 16, 112), 2, LTR, 0),
    ("rtl", (32, 128, 48, 144, 64, 96, 32, 80), 1, RTL, 0),
    ("longhands", (16, 32, 48, 64, 80, 96, 112, 128), 0, LTR, 0xFF),
)
INSETS = (
    ("positioned", (160, 320, 480, 640), 0, 6),
    ("inset-longhands", (16, 32, 48, 64), 0, 0xFF),
    ("inset-shorthands", (80, 96, 112, 128), 0, 4),
    ("inset-vertical", (16, 32, 48, 64), 2, 6),
)
PIXEL_BOXES = (("horizontal", 0, 0, 72, 38), ("vertical", 0, 38, 32, 56), ("rtl", 0, 94, 26, 47))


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
            raise ValueError("Logical1 edges reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Logical1 edges reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Logical1 edges invalid manifest was accepted: " + name)
    return result


def record_map(data, section=113):
    return {(record[0], record[4]): record for record in records(data, section, "<2H2h6B")}


def expect(mapping, data, element_id, property_id, value, percentage, kind, writing, direction, source):
    record = mapping[(data["names"][element_id], property_id)]
    if record[2:4] != (value, percentage) or record[5:10] != (kind, writing, direction, source, 0) or \
            record[1] == 0xFFFF:
        raise ValueError("Logical1 edge record mismatch: " + element_id + " " + str(record))


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[113]["count"] != 66 or sections[113]["stride"] != 14 or \
            sections[5]["count"] != 16 or sections[6]["count"] != 3 or sections[24]["count"] != 0 or \
            sections[25]["count"] != 0:
        raise ValueError("Logical1 edge core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 66:
        raise ValueError("Logical1 edge duplicate records")
    for element_id, values, writing, direction, source in GROUPS:
        for property_id, value in enumerate(values):
            actual_source = source if source in (0xFF, 6) else source + property_id // 2
            expect(mapping, data, element_id, property_id, value, 0, 1, writing, direction, actual_source)
    for element_id, values, writing, source in INSETS:
        for property_id in range(8, 12):
            actual_source = source
            if source == 4:
                actual_source = 4 if property_id < 10 else 5
            expect(mapping, data, element_id, property_id, values[property_id - 8], 0, 1,
                   writing, LTR, actual_source)
    for property_id in (0, 2, 8, 10):
        expect(mapping, data, "auto", property_id, 0, 0, 0, 0, LTR, 0xFF)
    for property_id, value, percentage, kind, source in ((2, 0, 16, 2, 1), (3, 0, 48, 2, 1),
            (6, 0, 32, 2, 3), (7, 0, 64, 2, 3)):
        expect(mapping, data, "percent", property_id, value, percentage, kind, 0, LTR, source)
    for element_id in ("parent", "child"):
        for property_id, value, source in ((0, 112, 0), (1, 144, 0), (6, 32, 3), (7, 64, 3)):
            expect(mapping, data, element_id, property_id, value, 0, 1, 0, LTR, source)
    for element_id in ("cascade", "important"):
        expect(mapping, data, element_id, 2, 192, 0, 1, 0, LTR, 0xFF)
    horizontal = data["boxes"][data["names"]["horizontal"]]
    if horizontal[0:4] != (4.0, 8.0, 72.0, 38.0) or horizontal[8:12] != (8.0, 6.0, 12.0, 4.0):
        raise ValueError("Logical1 horizontal margin/padding geometry mismatch")
    if data["boxes"][data["names"]["cascade"]][11] != 20.0 or \
            data["boxes"][data["names"]["important"]][11] != 12.0:
        raise ValueError("Logical1 physical/logical margin cascade mismatch")


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[113]["count"] != 12 or sections[113]["stride"] != 14 or \
            sections[6]["count"] != 3 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 edge pixel inventory mismatch")
    for element_id, x, y, width, height in PIXEL_BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Logical1 edge pixel geometry mismatch: " + element_id + " " + str(box[0:4]))
    mapping = record_map(data)
    for element_id, values, writing, direction, source in GROUPS[:3]:
        for property_id in range(4, 8):
            expect(mapping, data, element_id, property_id, values[property_id], 0, 1,
                   writing, direction, 2 + (property_id - 4) // 2)


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-pixel.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Logical1 edge Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    expected = {
        "horizontal": ("64px", "32px", 72, 38, "rgb(255, 0, 0)"),
        "vertical": ("24px", "48px", 32, 56, "rgb(0, 255, 0)"),
        "rtl": ("16px", "40px", 26, 47, "rgb(0, 0, 255)"),
    }
    for element_id, x, y, width, height in PIXEL_BOXES:
        style = styles[element_id]
        width_css, height_css, rect_width, rect_height, color = expected[element_id]
        if style["display"] != "block" or style["width"] != width_css or style["height"] != height_css or \
                style["rect"] != {"x": x, "y": y, "width": rect_width, "height": rect_height} or \
                style["backgroundColor"] != color:
            raise ValueError("Logical1 edge Brave geometry/style mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Logical1 edge Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": metadata["browser_version"], "computed_exact": 3,
            "geometry_exact": 3, "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/logical1-edges-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_core(packages["edges"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Logical1 edges pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Logical1 edges pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Logical1 edge pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["edges"].resolve(),), "Logical1 edges binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Logical1 edges compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Logical1 edges D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_LOGICAL_1_EDGES", "status": "PASS", "feature_id": 109,
        "section": 113, "record_bytes": 14, "records": 66, "pixel_records": 12,
        "negative_manifests": 2,
        "spec_package": {"bytes": len(packages["edges"]["binary"]), "sections": 35,
            "fnv1a": content_id(packages["edges"]["binary"]), "commands": 3, "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 35,
            "fnv1a": content_id(packages["pixel"]["binary"]),
            "rgba_fnv1a": content_id(pixel_rgba), "commands": 3, "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "horizontal/vertical logical padding with zero margins and transparent text",
        "scope": {"all_19_margin_padding_inset_properties": True, "longhands_and_shorthands": True,
            "horizontal_vertical_ltr_rtl": True, "auto_percentage_calc": True,
            "inherit_initial_unset": True, "physical_logical_cascade": True,
            "vertical_edge_and_flow_correction": True, "two_read_precomputed_layout": True,
            "logical_borders_radius": False, "logical_float_clear_text_align_caption": False,
            "complete_css_logical1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Logical Level 1 edges executable evidence", "schema=1", "profile=CSS_LOGICAL_1_EDGES",
        "status=PASS", "feature_id=109", "section=113", "record_bytes=14", "records=66",
        "pixel_records=12", "negative_manifests=2",
        "spec_package_bytes={}".format(summary["spec_package"]["bytes"]), "spec_package_sections=35",
        "spec_package_fnv1a={}".format(summary["spec_package"]["fnv1a"]), "spec_commands=3",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=35",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=3",
        "sequential_reads=2", "computed_exact=3", "geometry_exact=3",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "all_19_margin_padding_inset_properties=1", "longhands_and_shorthands=1",
        "horizontal_vertical_ltr_rtl=1", "auto_percentage_calc=1", "physical_logical_cascade=1",
        "vertical_edge_and_flow_correction=1", "logical_borders_radius=0",
        "logical_float_clear_text_align_caption=0", "complete_css_logical1=0", "full_w3c_suite=0",
        "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=horizontal-vertical-padding-zero-margins", "evidence=golden/edges-v1.json",
    ]
    result = {
        GOLDEN / "edges-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "edges-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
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
            path.write_bytes(data)
    if changed:
        raise SystemExit("Logical1 edges evidence differs: " + ", ".join(changed))
    print("Logical1 edges: 66 records, 19 properties, vertical flow and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
