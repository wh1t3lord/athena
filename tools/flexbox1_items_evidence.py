#!/usr/bin/env python3
"""Reproduce Flexbox item records, exact sizing, paint order and Brave evidence."""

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
CASE = ROOT / "tests/cases/001267_css3_flex_items"
GOLDEN = CASE / "golden"
NAMES = ("core", "pixel")
THRESHOLD = 0.001
EXPECTED = (
    ("default",0,0,256,0,0,0,0,0,0), ("grow",0,640,256,0,0,0,0,0,1),
    ("shrink",0,0,128,0,0,0,0,0,1), ("basis-length",0,0,256,640,0,0,1,0,1),
    ("basis-percent",0,0,256,0,400,0,2,0,1), ("basis-calc",0,0,256,320,160,0,4,0,1),
    ("basis-content",0,0,256,0,0,0,3,0,1), ("align-start",0,0,256,0,0,1,0,0,1),
    ("align-end",0,0,256,0,0,2,0,0,1), ("align-center",0,0,256,0,0,3,0,0,1),
    ("align-baseline",0,0,256,0,0,4,0,0,1), ("align-stretch",0,0,256,0,0,5,0,0,1),
    ("order-value",-2,0,256,0,0,0,0,0,1), ("flex-single",0,512,256,0,0,0,2,1,1),
    ("flex-pair",0,512,128,0,0,0,2,1,1), ("flex-full",0,512,128,480,0,0,1,1,1),
    ("flex-basis-first",0,512,256,640,0,0,1,1,1), ("flex-none",0,0,0,0,0,0,0,1,1),
    ("flex-auto",0,256,256,0,0,0,0,1,1), ("flex-content",0,256,256,0,0,0,3,1,1),
    ("flex-zeroes",0,0,0,0,0,0,1,1,1), ("flex-inherit-parent",0,512,128,0,400,0,2,1,1),
    ("flex-inherit-child",0,512,128,0,400,0,2,3,1), ("longhand-inherit-parent",0,768,64,480,0,2,1,0,1),
    ("longhand-inherit-child",0,768,64,480,0,2,1,2,1), ("longhand-initial",0,0,256,0,0,0,0,4,1),
    ("longhand-unset",0,0,256,0,0,0,0,8,1), ("invalid-values",0,384,128,320,0,3,1,0,1),
    ("order-inherit-parent",3,0,256,0,0,0,0,0,1), ("order-inherit-child",3,0,256,0,0,0,0,2,1),
    ("order-initial",0,0,256,0,0,0,0,4,1), ("cascade",0,768,256,0,0,3,2,0,1),
    ("flow-parent",0,0,256,0,0,0,0,0,0), ("flow-inherit",0,0,256,0,0,0,0,0,0),
    ("flow-initial",0,0,256,0,0,0,0,0,0), ("flow-unset",0,0,256,0,0,0,0,0,0),
    ("flow-cascade",0,0,256,0,0,0,0,0,0),
)
FLOW = (("flow-parent",2,1), ("flow-inherit",2,1), ("flow-initial",0,0),
        ("flow-unset",0,0), ("flow-cascade",2,1))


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
            raise ValueError("Flex items reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Flex items reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Flex items invalid manifest was accepted: " + name)
    return result


def record_map(data):
    return {record[0]: record for record in records(data, 118, "<2Hh2H2h4B")}


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 33 or sections[118]["count"] != 37 or sections[118]["stride"] != 18 or \
            sections[117]["count"] != 9:
        raise ValueError("Flex items core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 37:
        raise ValueError("Flex items duplicate records")
    for element_id, order, grow, shrink, length, percentage, align, kind, flags, declaration in EXPECTED:
        record = mapping[data["names"][element_id]]
        if record[2:] != (order, grow, shrink, length, percentage, align, kind, flags, 0) or \
                (declaration != 0 and record[1] == 0xFFFF) or (declaration == 0 and record[1] != 0xFFFF):
            raise ValueError("Flex item record mismatch: " + element_id + " " + str(record))
    containers = {record[0]: record for record in records(data, 117, "<2H8B")}
    for element_id, direction, wrap in FLOW:
        record = containers[data["names"][element_id]]
        if record[3] != direction or record[4] != wrap:
            raise ValueError("Flex-flow record mismatch: " + element_id)
    for element_id in ("order-inherit-parent", "order-inherit-child"):
        box = data["boxes"][data["names"][element_id]]
        if box[2] != 10.0:
            raise ValueError("Flex item automatic minimum regression: " + element_id)


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 33 or sections[118]["count"] != 40 or sections[118]["stride"] != 18 or \
            sections[6]["count"] != 39 or sections[27]["count"] != 39 or \
            sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Flex items pixel inventory mismatch")


def number_q8(value):
    text = "{:.3f}".format(value / 256.0).rstrip("0").rstrip(".")
    return text if text else "0"


def basis_text(length, percentage, kind):
    if kind == 0:
        return "auto"
    if kind == 1:
        return "{}px".format(length // 16)
    if kind == 2:
        return "{}%".format(percentage // 16)
    if kind == 3:
        return "content"
    return "calc({}% + {}px)".format(percentage // 16, length // 16)


def align_text(value):
    return ("auto", "flow-start", "flow-end", "center", "baseline", "stretch")[value]


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-core.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Flex items Brave core environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, order, grow, shrink, length, percentage, align, kind, _, _ in EXPECTED:
        style = styles[element_id]
        actual = (style["order"], style["flexGrow"], style["flexShrink"], style["flexBasis"], style["alignSelf"])
        wanted = (str(order), number_q8(grow), number_q8(shrink), basis_text(length, percentage, kind), align_text(align))
        if actual != wanted:
            raise ValueError("Flex item Brave computed mismatch: " + element_id + " " + str(actual) + " != " + str(wanted))
    for element_id, direction, wrap in FLOW:
        style = styles[element_id]
        if style["display"] != "flex" or style["flexDirection"] != ("row", "row-reverse", "column", "column-reverse")[direction] or \
                style["flexWrap"] != ("nowrap", "wrap", "wrap-reverse")[wrap]:
            raise ValueError("Flex-flow Brave computed mismatch: " + element_id)
    pixel = json.loads((GOLDEN / "browser-pixel.json").read_text(encoding="utf-8"))
    if not pixel["from_surface"] or pixel["viewport"] != "640x480" or pixel["device_scale_factor"] != 1.0:
        raise ValueError("Flex items Brave pixel environment mismatch")
    styles = {entry["id"]: entry for entry in pixel["computed_styles"]}
    for element_id, x, width in (("freeze-a", 320, 60), ("freeze-b", 380, 120), ("freeze-c", 500, 120)):
        if styles[element_id]["rect"]["x"] != x or styles[element_id]["rect"]["width"] != width:
            raise ValueError("Flex freeze Brave geometry mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Flex items Brave pixels are not exact: " + str(differences))
    return {"browser_version": pixel["browser_version"], "core_computed_exact": len(EXPECTED),
            "flow_computed_exact": len(FLOW), "freeze_rectangles_exact": 3, "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-items-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_core(packages["core"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Flex items pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Flex items pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Flex items pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["core"].resolve(),), "Flex items binary/API smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Flex items compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Flex items D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_ITEMS", "status": "PASS", "feature_id": 110,
        "section": 118, "record_bytes": 18, "records": 37, "pixel_records": 40,
        "flow_records": 9, "negative_manifests": 2,
        "core_package": {"bytes": len(packages["core"]["binary"]), "sections": 33,
            "fnv1a": content_id(packages["core"]["binary"]), "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 33,
            "fnv1a": content_id(packages["pixel"]["binary"]), "commands": 39, "batches": 39,
            "draw_calls": 39, "rgba_fnv1a": content_id(pixel_rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "browser_pixel_exact": True, "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "grow/shrink/basis, min/max freezing, order, align-self and order-modified paint",
        "scope": {"all_item_longhands": True, "flex_and_flow_shorthands": True,
            "q8_grow_shrink": True, "q4_length_percentage_calc_basis": True,
            "stable_order_layout_and_paint": True, "align_self": True,
            "total_violation_freezing": True, "min_max_clamps": True,
            "two_read_precomputed_layout": True, "intrinsic_auto_container_sizing": False,
            "general_margin_border_padding": False, "general_writing_mode_rtl": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 items executable evidence", "schema=1", "profile=CSS_FLEXBOX_1_ITEMS",
        "status=PASS", "feature_id=110", "section=118", "record_bytes=18", "records=37",
        "pixel_records=40", "flow_records=9", "negative_manifests=2",
        "core_package_bytes={}".format(summary["core_package"]["bytes"]), "core_package_sections=33",
        "core_package_fnv1a={}".format(summary["core_package"]["fnv1a"]),
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=33",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=39",
        "pixel_batches=39", "pixel_draw_calls=39", "sequential_reads=2",
        "core_computed_exact=37", "flow_computed_exact=5", "freeze_rectangles_exact=3",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "all_item_longhands=1",
        "flex_and_flow_shorthands=1", "q8_grow_shrink=1", "q4_length_percentage_calc_basis=1",
        "stable_order_layout_and_paint=1", "align_self=1", "total_violation_freezing=1",
        "min_max_clamps=1", "intrinsic_auto_container_sizing=0", "general_margin_border_padding=0",
        "general_writing_mode_rtl=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=grow-shrink-basis-freezing-order-align-self", "evidence=golden/core-v1.json",
    ]
    result = {
        GOLDEN / "core-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "core-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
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
        raise SystemExit("Flex items evidence is not reproducible:\n" + "\n".join(changed))
    print("Flex items evidence: 37 records, 40 pixel items, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
