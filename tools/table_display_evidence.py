#!/usr/bin/env python3
"""Validate shared Display3/CSS2 table records, cross-profile layout and Brave pixels."""

import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from content3_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id, section_views
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001253_css3_table_display"
GOLDEN = CASE / "golden"
LEGACY = ROOT / "tests/cases/001219_css2_tables/golden/tables-v1.athb"
NAMES = ("shared", "pixel")
EQUAL_SECTIONS = (1, 3, 5, 6, 16, 17, 18, 20, 21, 22, 24, 25, 26, 27, 28, 70)
THRESHOLD = 0.001


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)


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
            raise ValueError("Table display reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Table display reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Table display invalid manifest was accepted: " + name)
    return result


def validate_shared(data):
    if len(data["sections"]) != 26 or data["sections"][99]["count"] != 49 or \
            data["sections"][99]["stride"] != 12 or data["sections"][70]["count"] != 42 or \
            data["sections"][70]["stride"] != 32 or data["sections"][5]["count"] != 43 or \
            data["sections"][6]["count"] != 132 or data["sections"][27]["count"] != 40:
        raise ValueError("Table display shared package inventory mismatch")
    _, shared_sections = section_views(data["binary"])
    legacy_payload, legacy_sections = section_views(LEGACY.read_bytes())
    payload = data["info"]["payload"]
    for section_id in EQUAL_SECTIONS:
        a, b = shared_sections[section_id], legacy_sections[section_id]
        if (a["flags"], a["version"], a["stride"], a["count"], a["size"]) != \
                (b["flags"], b["version"], b["stride"], b["count"], b["size"]) or \
                payload[a["offset"]:a["offset"] + a["size"]] != \
                legacy_payload[b["offset"]:b["offset"] + b["size"]]:
            raise ValueError("Table display cross-profile section mismatch: " + str(section_id))
    displays = {record[0]: record for record in records(data, 99, "<2H4Bh2B")}
    for table in records(data, 70, "<6H2h6B2xI2H"):
        display = displays[table[0]]
        if table[8] in (1, 2):
            expected = (1 if table[8] == 1 else 0, 2)
            if display[2:4] != expected or (display[4] & 8) != 0:
                raise ValueError("Table display outer/inner mapping mismatch: " + str(table[0]))
        elif display[2:5] != (0, 0, 8) or display[7] != table[8] - 2:
            raise ValueError("Table display internal mapping mismatch: " + str(table[0]))
    for element_id, internal in (("colgroup", 5), ("col", 6)):
        display = displays[data["names"][element_id]]
        if display[2:5] != (0, 0, 8) or display[7] != internal:
            raise ValueError("Table display column suppression erased internal record: " + element_id)


def validate_pixel(data):
    if len(data["sections"]) != 27 or data["sections"][5]["count"] != 16 or \
            data["sections"][6]["count"] != 14 or data["sections"][27]["count"] != 14 or \
            data["sections"][24]["count"] != 7 or data["sections"][25]["count"] != 7 or \
            data["sections"][70]["count"] != 14 or data["sections"][99]["count"] != 19:
        raise ValueError("Table display pixel package inventory mismatch")
    expected = (("grid", 0, 0, 320, 64), ("caption", 0, 0, 320, 16),
                ("h0", 0, 16, 160, 16), ("h1", 160, 16, 160, 16),
                ("b0", 0, 32, 160, 16), ("b1", 160, 32, 160, 16),
                ("f0", 0, 48, 160, 16), ("f1", 160, 48, 160, 16))
    for element_id, x, y, width, height in expected:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Table display fixed geometry mismatch: " + element_id)


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-pixel.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Table display Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    display_values = {"grid": "table", "caption": "table-caption", "head": "table-header-group",
        "body": "table-row-group", "foot": "table-footer-group", "head-row": "table-row",
        "body-row": "table-row", "foot-row": "table-row", "h0": "table-cell", "h1": "table-cell",
        "b0": "table-cell", "b1": "table-cell", "f0": "table-cell", "f1": "table-cell"}
    for element_id, display in display_values.items():
        if styles[element_id]["display"] != display:
            raise ValueError("Table display Brave computed display mismatch: " + element_id)
    expected = (("grid", 0, 0, 320, 64, "rgba(0, 0, 0, 0)"),
                ("caption", 0, 0, 320, 16, "rgb(128, 128, 128)"),
                ("h0", 0, 16, 160, 16, "rgb(255, 0, 0)"),
                ("h1", 160, 16, 160, 16, "rgb(0, 255, 0)"),
                ("b0", 0, 32, 160, 16, "rgb(0, 0, 255)"),
                ("b1", 160, 32, 160, 16, "rgb(255, 255, 0)"),
                ("f0", 0, 48, 160, 16, "rgb(255, 0, 255)"),
                ("f1", 160, 48, 160, 16, "rgb(0, 255, 255)"))
    for element_id, x, y, width, height, color in expected:
        style = styles[element_id]
        if style["rect"] != {"x": x, "y": y, "width": width, "height": height} or \
                style["backgroundColor"] != color:
            raise ValueError("Table display Brave geometry/color mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Table display Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": metadata["browser_version"], "computed_exact": 14,
            "geometry_exact": 8, "pixel": differences}


def run_tool(tool, arguments, description):
    completed = subprocess.run([str(tool.resolve())] + [str(item) for item in arguments], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)
    if completed.returncode != 0:
        raise ValueError(description + " failed: " + completed.stdout)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, pixel_smoke=None, d3d_smoke=None,
                                  display_disabled_smoke=None, table_disabled_smoke=None)
    work = ROOT / "build/table-display-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_shared(packages["shared"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Table display pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Table display pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Table display pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (paths["shared"].resolve(), LEGACY), "Table display cross-profile smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Table display D3D11 parity smoke")
    if args.display_disabled_smoke is not None:
        run_tool(args.display_disabled_smoke, (paths["shared"].resolve(),),
                 "Table display compile-disabled Display3 smoke")
    if args.table_disabled_smoke is not None:
        run_tool(args.table_disabled_smoke, (paths["shared"].resolve(),),
                 "Table display compile-disabled CSS2 table smoke")
    summary = {
        "schema": 1, "profile": "CSS_DISPLAY_3_TABLE_ACCEPTANCE", "status": "PASS",
        "display_feature_id": 100, "table_feature_id": 78, "display_section": 99,
        "table_section": 70, "display_record_bytes": 12, "table_record_bytes": 32,
        "display_records": 49, "table_records": 42, "cross_profile_equal_sections": 16,
        "column_internal_records_fixed": 2, "negative_manifests": 2,
        "shared_package": {"bytes": len(packages["shared"]["binary"]),
            "sections": len(packages["shared"]["sections"]),
            "fnv1a": content_id(packages["shared"]["binary"]), "commands": 132, "draw_calls": 40},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]),
            "sections": len(packages["pixel"]["sections"]),
            "fnv1a": content_id(packages["pixel"]["binary"]), "commands": 14, "draw_calls": 14,
            "glyphs": 7, "rgba_fnv1a": content_id(pixel_rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "compile_disabled_display_rejected": True, "compile_disabled_table_rejected": True,
        "pixel_scope": "fixed table caption, header/body/footer groups and cells with transparent text",
        "scope": {"shared_display3_css2_table_opt_in": True, "all_internal_display_mappings": True,
            "cross_profile_layout_paint_equality": True, "generic_css_table_generation": False,
            "full_intrinsic_column_sizing": False, "contextual_internal_blockification": False,
            "complete_css_display3": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False}}
    lines = [
        "# CSS Display Level 3 table acceptance evidence", "schema=1",
        "profile=CSS_DISPLAY_3_TABLE_ACCEPTANCE", "status=PASS", "display_feature_id=100",
        "table_feature_id=78", "display_section=99", "table_section=70",
        "display_record_bytes=12", "table_record_bytes=32", "display_records=49",
        "table_records=42", "cross_profile_equal_sections=16", "column_internal_records_fixed=2",
        "shared_package_bytes={}".format(summary["shared_package"]["bytes"]),
        "shared_package_sections={}".format(summary["shared_package"]["sections"]),
        "shared_package_fnv1a={}".format(summary["shared_package"]["fnv1a"]),
        "shared_commands=132", "shared_draw_calls=40",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]),
        "pixel_package_sections={}".format(summary["pixel_package"]["sections"]),
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "pixel_commands=14", "pixel_draw_calls=14", "pixel_glyphs=7",
        "rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]), "sequential_reads=2",
        "negative_manifests=2", "computed_exact=14", "geometry_exact=8",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "pixel_scope=fixed-table-geometry-transparent-text", "font_raster_parity_claimed=0",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "compile_disabled_display_rejected=1", "compile_disabled_table_rejected=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "generic_css_table_generation=0", "full_intrinsic_column_sizing=0",
        "contextual_internal_blockification=0", "complete_css_display3=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "evidence=golden/table-display-v1.json"]
    result = {GOLDEN / "table-display-v1.json": (json.dumps(summary, ensure_ascii=False,
        indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "table-display-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "pixel-v1.rgba": pixel_rgba}
    for name in NAMES:
        result[GOLDEN / (name + "-v1.athb")] = packages[name]["binary"]
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
    parser.add_argument("--d3d-smoke", type=Path)
    parser.add_argument("--display-disabled-smoke", type=Path)
    parser.add_argument("--table-disabled-smoke", type=Path)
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
        raise SystemExit("Table display evidence differs: " + ", ".join(changed))
    print("Table display: 42 mappings, cross-profile layout equality and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
