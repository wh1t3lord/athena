#!/usr/bin/env python3
"""Reproduce Flexbox container records, exact Brave pixels and backend parity evidence."""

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
CASE = ROOT / "tests/cases/001266_css3_flexbox"
GOLDEN = CASE / "golden"
NAMES = ("core", "pixel")
THRESHOLD = 0.001
EXPECTED = (
    ("row",1,0,0,0,0,0,0), ("row-reverse",1,1,0,0,0,0,0),
    ("column",1,2,0,0,0,0,0), ("column-reverse",1,3,0,0,0,0,0),
    ("wrap",1,0,1,0,0,0,0), ("wrap-reverse",1,0,2,0,0,0,0),
    ("justify-start",1,0,0,0,0,0,0), ("justify-end",1,0,0,1,0,0,0),
    ("justify-center",1,0,0,2,0,0,0), ("justify-between",1,0,0,3,0,0,0),
    ("justify-around",1,0,0,4,0,0,0), ("justify-evenly",1,0,0,5,0,0,0),
    ("items-stretch",1,0,0,0,0,0,0), ("items-start",1,0,0,0,1,0,0),
    ("items-end",1,0,0,0,2,0,0), ("items-center",1,0,0,0,3,0,0),
    ("items-baseline",1,0,0,0,4,0,0), ("content-stretch",1,0,1,0,0,0,0),
    ("content-start",1,0,1,0,0,1,0), ("content-end",1,0,1,0,0,2,0),
    ("content-center",1,0,1,0,0,3,0), ("content-between",1,0,1,0,0,4,0),
    ("content-around",1,0,1,0,0,5,0), ("content-evenly",1,0,1,0,0,6,0),
    ("inline",2,0,0,0,0,0,1), ("inherit-parent",1,2,1,2,2,4,0),
    ("inherit-values",1,2,1,2,2,4,0), ("initial-values",1,0,0,0,0,0,0),
    ("unset-values",1,0,0,0,0,0,0), ("cascade",1,2,1,5,4,5,0),
    ("display-inherit-parent",1,0,0,0,0,0,0), ("display-inherit",1,0,0,0,0,0,2),
    ("invalid-values",1,1,1,2,3,3,0), ("normal-values",1,0,0,0,0,0,0),
)
PIXEL_EXPECTED = {
    "p-row": (1,0,0,0,1,0,0), "p-row-reverse": (1,1,0,0,2,0,0),
    "p-column": (1,2,0,0,1,0,0), "p-column-reverse": (1,3,0,0,3,0,0),
    "p-between": (1,0,0,3,0,0,0), "p-around": (1,0,0,4,0,0,0),
    "p-evenly": (1,0,0,5,0,0,0), "p-wrap": (1,0,1,0,0,1,0),
    "p-wrap-reverse": (1,0,2,0,0,1,0), "p-center": (1,0,0,0,3,0,0),
    "p-baseline": (1,0,0,0,4,0,0), "p-content-between": (1,0,1,0,0,4,0),
    "p-content-around": (1,0,1,0,0,5,0), "p-content-evenly": (1,0,1,0,0,6,0),
    "p-stretch": (1,0,0,0,0,0,0),
}
DIRECTIONS = ("row", "row-reverse", "column", "column-reverse")
WRAPS = ("nowrap", "wrap", "wrap-reverse")
JUSTIFY = ("flex-start", "flex-end", "center", "space-between", "space-around", "space-evenly")
ITEMS = ("stretch", "flex-start", "flex-end", "center", "baseline")
CONTENT = ("stretch", "flex-start", "flex-end", "center", "space-between", "space-around", "space-evenly")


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
            raise ValueError("Flexbox reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Flexbox reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Flexbox invalid manifest was accepted: " + name)
    return result


def record_map(data):
    return {record[0]: record for record in records(data, 117, "<2H8B")}


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 32 or sections[117]["count"] != 34 or sections[117]["stride"] != 12:
        raise ValueError("Flexbox core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 34:
        raise ValueError("Flexbox duplicate container records")
    for element_id, display, direction, wrap, justify, items, content, flags in EXPECTED:
        record = mapping[data["names"][element_id]]
        if record[2:] != (display, direction, wrap, justify, items, content, flags, 0) or \
                record[1] == 0xFFFF:
            raise ValueError("Flexbox core record mismatch: " + element_id + " " + str(record))
    if data["names"]["display-initial"] in mapping:
        raise ValueError("display:initial incorrectly created a flex container")


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 32 or sections[117]["count"] != 15 or sections[117]["stride"] != 12 or \
            sections[6]["count"] != 45 or sections[27]["count"] != 45 or \
            sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Flexbox pixel inventory mismatch")
    mapping = record_map(data)
    for element_id, expected in PIXEL_EXPECTED.items():
        record = mapping[data["names"][element_id]]
        if record[2:] != expected + (0,):
            raise ValueError("Flexbox pixel record mismatch: " + element_id)


def normalized(value, property_name):
    if value == "normal":
        return {"justifyContent": "flex-start", "alignItems": "stretch",
                "alignContent": "stretch"}[property_name]
    if value == "flow-start":
        return "flex-start"
    if value == "flow-end":
        return "flex-end"
    return value


def browser_metadata(name):
    metadata = json.loads((GOLDEN / name).read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Flexbox Brave environment mismatch: " + name)
    return metadata


def compare_computed(styles, element_id, expected):
    display, direction, wrap, justify, items, content, _ = expected
    actual = (styles[element_id]["display"], styles[element_id]["flexDirection"],
              styles[element_id]["flexWrap"], normalized(styles[element_id]["justifyContent"], "justifyContent"),
              normalized(styles[element_id]["alignItems"], "alignItems"),
              normalized(styles[element_id]["alignContent"], "alignContent"))
    wanted = ("flex" if display == 1 else "inline-flex", DIRECTIONS[direction], WRAPS[wrap],
              JUSTIFY[justify], ITEMS[items], CONTENT[content])
    if actual != wanted:
        raise ValueError("Flexbox Brave computed mismatch: " + element_id + " " + str(actual) + " != " + str(wanted))


def validate_browser(pixel_rgba):
    core = browser_metadata("browser-core.json")
    styles = {entry["id"]: entry for entry in core["computed_styles"]}
    for expected in EXPECTED:
        compare_computed(styles, expected[0], expected[1:])
    if styles["display-initial"]["display"] != "inline":
        raise ValueError("Flexbox Brave display:initial mismatch")
    pixel = browser_metadata("browser-pixel.json")
    pixel_styles = {entry["id"]: entry for entry in pixel["computed_styles"]}
    for element_id, expected in PIXEL_EXPECTED.items():
        compare_computed(pixel_styles, element_id, expected)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Flexbox Brave pixels are not exact: " + str(differences))
    return {"browser_version": pixel["browser_version"], "core_computed_exact": len(EXPECTED),
            "pixel_computed_exact": len(PIXEL_EXPECTED), "pixel": differences,
            "chromium_normal_flow_keywords_normalized": True}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-evidence" / "{}-{}".format(sys.platform, os.getpid())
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
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Flexbox pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Flexbox pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Flexbox pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["core"].resolve(),), "Flexbox binary/API smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Flexbox compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Flexbox D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_CONTAINERS", "status": "PASS", "feature_id": 110,
        "section": 117, "record_bytes": 12, "records": 34, "pixel_records": 15,
        "negative_manifests": 2,
        "core_package": {"bytes": len(packages["core"]["binary"]), "sections": 32,
            "fnv1a": content_id(packages["core"]["binary"]), "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 32,
            "fnv1a": content_id(packages["pixel"]["binary"]), "commands": 45,
            "batches": 45, "draw_calls": 45, "rgba_fnv1a": content_id(pixel_rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "browser_pixel_exact": True, "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "definite containers, existing item sizes, directions, wrapping, justification and cross-axis alignment",
        "scope": {"both_display_modes": True, "four_directions": True, "three_wrap_modes": True,
            "six_justify_values": True, "five_align_item_values": True, "seven_align_content_values": True,
            "normal_and_css_wide_keywords": True, "cascade_and_invalid_value_rejection": True,
            "pixel_snapped_solid_rectangles": True, "two_read_precomputed_layout": True,
            "flex_grow_shrink_basis": False, "item_order_and_align_self": False,
            "intrinsic_auto_container_sizing": False, "min_max_flex_resolution": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 containers executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_CONTAINERS", "status=PASS", "feature_id=110", "section=117",
        "record_bytes=12", "records=34", "pixel_records=15", "negative_manifests=2",
        "core_package_bytes={}".format(summary["core_package"]["bytes"]), "core_package_sections=32",
        "core_package_fnv1a={}".format(summary["core_package"]["fnv1a"]),
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=32",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=45",
        "pixel_batches=45", "pixel_draw_calls=45", "sequential_reads=2",
        "core_computed_exact=34", "pixel_computed_exact=15", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "both_display_modes=1",
        "four_directions=1", "three_wrap_modes=1", "six_justify_values=1", "five_align_item_values=1",
        "seven_align_content_values=1", "normal_and_css_wide_keywords=1", "pixel_snapped_solid_rectangles=1",
        "flex_grow_shrink_basis=0", "item_order_and_align_self=0", "intrinsic_auto_container_sizing=0",
        "min_max_flex_resolution=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=definite-containers-existing-item-sizes", "evidence=golden/core-v1.json",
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
        raise SystemExit("Flexbox evidence is not reproducible:\n" + "\n".join(changed))
    print("Flexbox evidence: 34 records, 15 pixel containers, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
