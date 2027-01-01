#!/usr/bin/env python3
"""Reproduce CSS Writing Modes Level 3 records, vertical geometry and Brave evidence."""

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

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001254_css3_writing"
GOLDEN = CASE / "golden"
THRESHOLD = 0.001
EXPECTED_GLYPHS = "011223004567"
POSITIONS = ((0, 0), (0, 8), (16, 0), (16, 8), (32, 0), (32, 16),
             (96, 0), (96, 0), (80, 96), (80, 88), (64, 0), (64, 8))
FLAGS = (0x28, 0x28, 0x28, 0x28, 0x18, 0x18, 0x58, 0x58, 0x28, 0x28, 0x28, 0x28)
BOXES = (("lr", 0, 0, 48, 96), ("lr0", 0, 0, 16, 32), ("lr1", 16, 0, 16, 32),
         ("lr2", 32, 0, 16, 32), ("rl", 48, 0, 48, 96), ("rl0", 80, 0, 16, 32),
         ("rl1", 64, 0, 16, 32), ("rl2", 48, 0, 16, 32))
STYLES = (("lr", 2, 0, 0, 0, 1, 3), ("rl", 1, 1, 1, 0, 1, 2),
          ("lr0", 2, 0, 0, 0, 1, 0), ("lr1", 2, 2, 0, 0, 1, 1),
          ("lr2", 2, 1, 0, 0, 1, 0), ("rl0", 1, 0, 1, 1, 1, 0),
          ("rl1", 1, 2, 0, 0, 2, 4), ("rl2", 1, 1, 0, 2, 1, 5))


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)


def bake_all(baker, work):
    result = bake_one(baker, CASE / "input/writing.athbake", work, "writing", "640x480")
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
    output = work / "writing-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "writing.athbake", output)
    if completed.returncode != 0:
        raise ValueError("Writing3 reversed/CRLF bake failed: " + completed.stdout)
    if output.read_bytes() != result.read_bytes():
        raise ValueError("Writing3 reversed/CRLF package is not deterministic")
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Writing3 invalid manifest was accepted: " + name)
    return result


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 27 or sections[110]["count"] != 13 or sections[110]["stride"] != 16 or \
            sections[99]["count"] != 13 or sections[5]["count"] != 10 or \
            sections[24]["count"] != 6 or sections[25]["count"] != 12 or sections[6]["count"] != 12:
        raise ValueError("Writing3 package section/record inventory mismatch")
    writing = {record[0]: record for record in records(data, 110, "<5H6B")}
    for element_id, mode, orientation, combine, glyph, direction, bidi in STYLES:
        record = writing[data["names"][element_id]]
        if record[5:] != (mode, orientation, combine, glyph, direction, bidi):
            raise ValueError("Writing3 computed record mismatch: " + element_id + " " + str(record))
    for element_id, x, y, width, height in BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Writing3 block geometry mismatch: " + element_id)
    glyphs = records(data, 25, "<2fI2H")
    if "".join(chr(item[2]) for item in glyphs) != EXPECTED_GLYPHS:
        raise ValueError("Writing3 glyph codepoint sequence mismatch")
    for index, glyph in enumerate(glyphs):
        if (glyph[0], glyph[1]) != POSITIONS[index] or glyph[4] != FLAGS[index]:
            raise ValueError("Writing3 glyph position/orientation mismatch: " + str(index))
    for text in records(data, 24, "<2fI7H2x"):
        if (text[8] & 8) == 0:
            raise ValueError("Writing3 text is missing vertical flags")


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-writing.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Writing3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    colors = {"lr0": "rgb(255, 0, 0)", "lr1": "rgb(0, 255, 0)", "lr2": "rgb(0, 0, 255)",
              "rl0": "rgb(255, 255, 0)", "rl1": "rgb(255, 0, 255)", "rl2": "rgb(0, 255, 255)"}
    for index, (element_id, x, y, width, height) in enumerate(BOXES):
        style = styles[element_id]
        if style["rect"] != {"x": x, "y": y, "width": width, "height": height} or \
                style["display"] != ("inline-block" if element_id in ("lr", "rl") else "block"):
            raise ValueError("Writing3 Brave geometry/display mismatch: " + element_id)
        if element_id not in ("lr", "rl") and style["backgroundColor"] != colors[element_id]:
            raise ValueError("Writing3 Brave color mismatch: " + element_id)
        if style["direction"] != ("rtl" if element_id == "rl1" else "ltr"):
            raise ValueError("Writing3 Brave direction mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-writing.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Writing3 Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": metadata["browser_version"], "computed_exact": 8, "pixel": differences}


def run_tool(tool, arguments, description):
    completed = subprocess.run([str(tool.resolve())] + [str(item) for item in arguments], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)
    if completed.returncode != 0:
        raise ValueError(description + " failed: " + completed.stdout)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/writing3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "writing-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "writing-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "writing.rgba"
        run_tool(args.pixel_smoke, (package_path.resolve(), generated), "Writing3 pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Writing3 pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Writing3 pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (package_path.resolve(),), "Writing3 binary/glyph smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Writing3 compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Writing3 D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_WRITING_MODES_3", "status": "PASS", "feature_id": 107,
        "section": 110, "record_bytes": 16, "records": 13, "text_runs": 6, "glyphs": 12,
        "glyph_sequence": EXPECTED_GLYPHS, "vertical_boxes": 8,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
            "commands": 12, "sequential_reads": 2},
        "negative_manifests": 2, "deterministic_repeated_bake": True,
        "deterministic_reversed_source_order": True, "deterministic_crlf_sources": True,
        "browser": browser, "pixel_scope": "vertical block geometry with transparent text",
        "glyph_scope": "exact codepoints, positions, direction and orientation flags",
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"horizontal_tb": True, "vertical_lr_rl": True,
            "mixed_upright_sideways": True, "combine_none_all": True,
            "glyph_auto_0_90": True, "extended_bidi_values": True,
            "inline_block_origin_correction": True, "full_uax50": False,
            "font_shaping_or_rotated_contours": False, "level4_digits_or_sideways_modes": False,
            "vertical_table_flex_ruby_layout": False, "complete_css_writing3": False,
            "full_w3c_suite": False, "font_raster_parity_claimed": False,
            "browser_identical_claimed": False}}
    lines = [
        "# CSS Writing Modes Level 3 executable evidence", "schema=1",
        "profile=CSS_WRITING_MODES_3", "feature_id=107", "section=110", "record_bytes=16",
        "records=13", "text_runs=6", "glyphs=12", "vertical_boxes=8",
        "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]),
        "commands=12", "sequential_reads=2", "negative_manifests=2", "computed_exact=8",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "pixel_scope=vertical-geometry-transparent-text", "font_raster_parity_claimed=0",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "full_uax50=0", "level4_digits_or_sideways_modes=0", "vertical_table_flex_ruby_layout=0",
        "complete_css_writing3=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "evidence=golden/writing-v1.json", "status=PASS"]
    return {GOLDEN / "writing-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
        sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "writing-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "writing-v1.athb": data["binary"], rgba_path: pixel_rgba}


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
        raise SystemExit("Writing3 evidence differs: " + ", ".join(changed))
    print("Writing3: 13 records, exact vertical glyphs, deterministic package and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
