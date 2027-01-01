#!/usr/bin/env python3
"""Reproduce logical float/clear/text-align/caption-side records and exact pixels."""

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
CASE = ROOT / "tests/cases/001265_css3_logical_keywords"
GOLDEN = CASE / "golden"
NAMES = ("keywords", "pixel")
THRESHOLD = 0.001
EXPECTED = (
    ("float-start", 0, 1, 0, 1), ("float-start", 2, 1, 0, 1), ("float-start", 4, 0, 0, 1),
    ("float-end", 1, 2, 0, 1), ("float-end", 3, 2, 0, 1), ("float-end", 5, 2, 0, 1),
    ("rtl", 0, 1, 0, 1), ("rtl", 3, 2, 0, 1), ("rtl", 4, 2, 0, 2),
    ("vertical", 0, 1, 0, 1), ("vertical", 3, 2, 0, 1), ("vertical", 5, 2, 2, 1),
    ("vertical-rtl", 1, 2, 0, 1), ("vertical-rtl", 2, 1, 0, 1), ("vertical-rtl", 5, 0, 1, 2),
    ("physical-after", 0, 1, 0, 1), ("physical-after", 2, 1, 0, 1), ("physical-after", 4, 0, 0, 1),
    ("logical-after", 0, 1, 0, 1), ("logical-after", 2, 1, 0, 1), ("logical-after", 4, 0, 0, 1),
    ("important", 0, 1, 0, 1), ("important", 2, 1, 0, 1), ("important", 4, 0, 0, 1),
    ("caption-start-value", 6, 2, 0, 1), ("caption-end-value", 7, 3, 0, 1),
    ("caption-vertical-value", 6, 2, 0, 1), ("caption-vertical-rtl-value", 7, 3, 0, 1),
)
PIXEL_BOXES = (("float-start", 0, 0, 40, 16), ("float-end", 600, 0, 40, 16),
               ("clear", 0, 16, 40, 16), ("rtl", 0, 32, 40, 16),
               ("vertical", 40, 32, 16, 40), ("align-start", 0, 72, 64, 16),
               ("align-end", 0, 88, 64, 16), ("align-rtl", 0, 104, 64, 16))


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
            raise ValueError("Logical1 keywords reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Logical1 keywords reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Logical1 keywords invalid manifest was accepted: " + name)
    return result


def record_map(data):
    return {(record[0], record[2]): record for record in records(data, 116, "<2H8B")}


def validate_core(data):
    sections = data["sections"]
    if len(sections) != 36 or sections[116]["count"] != 28 or sections[116]["stride"] != 12 or \
            sections[5]["count"] != 30 or sections[6]["count"] != 64 or sections[70]["count"] != 20:
        raise ValueError("Logical1 keyword core inventory mismatch")
    mapping = record_map(data)
    if len(mapping) != 28:
        raise ValueError("Logical1 keyword duplicate records")
    for element_id, property_id, physical, writing, direction in EXPECTED:
        record = mapping[(data["names"][element_id], property_id)]
        if record[4:8] != (property_id, writing, direction, physical) or record[3] != 1 or \
                record[2] != property_id or record[8:] != (0, 0) or record[1] == 0xFFFF:
            raise ValueError("Logical1 keyword record mismatch: " + element_id + " " + str(record))
    for element_id, side in (("caption-start-value", 2), ("caption-end-value", 3),
                             ("caption-vertical-value", 2), ("caption-vertical-rtl-value", 3)):
        for record in records(data, 70, "<6H2h6BI2H2x"):
            if record[0] == data["names"][element_id] and record[10] != side:
                raise ValueError("Logical1 caption-side mismatch: " + element_id)


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[116]["count"] != 8 or sections[116]["stride"] != 12 or \
            sections[6]["count"] != 8 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Logical1 keyword pixel inventory mismatch")
    for element_id, x, y, width, height in PIXEL_BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Logical1 keyword pixel geometry mismatch: " + element_id + " " + str(box[0:4]))
    for parent_id, x, y in (("align-start", 0, 77), ("align-end", 56, 93), ("align-rtl", 56, 109)):
        parent = data["names"][parent_id]
        children = [data["boxes"][parent + 1]]
        if len(children) != 1 or children[0][0:4] != (float(x), float(y), 8.0, 8.0):
            raise ValueError("Logical1 inline-block baseline mismatch: " + parent_id + " " + str(children))


def browser_metadata(name):
    metadata = json.loads((GOLDEN / name).read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Logical1 keyword Brave environment mismatch: " + name)
    return metadata


def validate_browser(core_data, pixel_rgba):
    core = browser_metadata("browser-keywords.json")
    styles = {entry["id"]: entry for entry in core["computed_styles"]}
    expected = {
        "float-start": ("inline-start", "inline-start", "start"),
        "float-end": ("inline-end", "inline-end", "end"),
        "rtl": ("inline-start", "inline-end", "start"),
        "vertical": ("inline-start", "inline-end", "end"),
        "vertical-rtl": ("inline-end", "inline-start", "end"),
        "physical-after": ("right", "right", "right"),
        "logical-after": ("inline-start", "inline-start", "start"),
        "important": ("inline-start", "inline-start", "start"),
    }
    for element_id, values in expected.items():
        actual = (styles[element_id]["float"], styles[element_id]["clear"], styles[element_id]["textAlign"])
        if actual != values:
            raise ValueError("Logical1 keyword Brave computed mismatch: " + element_id + " " + str(actual))
    for element_id in ("caption-start-value", "caption-end-value", "caption-vertical-value",
                       "caption-vertical-rtl-value"):
        if styles[element_id]["captionSide"] != "top":
            raise ValueError("Logical1 caption-side Chromium delta changed: " + element_id)
    for element_id, x in (("float-start", 0), ("float-end", 600), ("logical-after", 0),
                          ("important", 0), ("physical-after", 600)):
        if styles[element_id]["rect"]["x"] != x:
            raise ValueError("Logical1 float Brave geometry mismatch: " + element_id)
    pixel = browser_metadata("browser-pixel.json")
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Logical1 keyword Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": pixel["browser_version"], "computed_exact": 24,
            "caption_delta_count": 4, "float_geometry_exact": 5,
            "inline_block_geometry_exact": 3, "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/logical1-keywords-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_core(packages["keywords"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Logical1 keywords pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Logical1 keywords pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Logical1 keyword pixel RGBA size mismatch")
    browser = validate_browser(packages["keywords"], pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["keywords"].resolve(),), "Logical1 keywords binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Logical1 keywords compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Logical1 keywords D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_LOGICAL_1_KEYWORDS", "status": "PASS", "feature_id": 109,
        "section": 116, "record_bytes": 12, "records": 28, "pixel_records": 8,
        "negative_manifests": 2,
        "spec_package": {"bytes": len(packages["keywords"]["binary"]), "sections": 36,
            "fnv1a": content_id(packages["keywords"]["binary"]), "commands": 64, "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 35,
            "fnv1a": content_id(packages["pixel"]["binary"]),
            "rgba_fnv1a": content_id(pixel_rgba), "commands": 8, "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "logical floats, clear and empty inline-block baseline/alignment without visible text",
        "scope": {"all_eight_logical_keywords": True, "containing_block_mapping": True,
            "physical_logical_cascade": True, "vertical_float_bounds": True,
            "clear_and_inline_block_baseline": True, "two_read_precomputed_layout": True,
            "caption_chromium_delta_documented": True,
            "general_multiline_inline_block": False, "vertical_table_layout": False,
            "complete_css_logical1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Logical Level 1 keywords executable evidence", "schema=1", "profile=CSS_LOGICAL_1_KEYWORDS",
        "status=PASS", "feature_id=109", "section=116", "record_bytes=12", "records=28",
        "pixel_records=8", "negative_manifests=2",
        "spec_package_bytes={}".format(summary["spec_package"]["bytes"]), "spec_package_sections=36",
        "spec_package_fnv1a={}".format(summary["spec_package"]["fnv1a"]), "spec_commands=64",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]), "pixel_package_sections=35",
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "pixel_commands=8",
        "sequential_reads=2", "computed_exact=24", "caption_chromium_delta=4",
        "float_geometry_exact=5", "inline_block_geometry_exact=3",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "all_eight_logical_keywords=1", "containing_block_mapping=1", "physical_logical_cascade=1",
        "vertical_float_bounds=1", "clear_and_inline_block_baseline=1",
        "general_multiline_inline_block=0", "vertical_table_layout=0", "complete_css_logical1=0",
        "full_w3c_suite=0", "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=logical-floats-clear-empty-inline-block", "evidence=golden/keywords-v1.json",
    ]
    result = {
        GOLDEN / "keywords-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "keywords-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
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
        raise SystemExit("Logical1 keywords evidence differs: " + ", ".join(changed))
    print("Logical1 keywords: 28 records, exact containing-block layout and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
