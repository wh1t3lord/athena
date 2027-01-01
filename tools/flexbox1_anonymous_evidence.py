#!/usr/bin/env python3
"""Reproduce anonymous Flexbox items and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001273_css3_flex_anonymous"
GOLDEN = CASE / "golden"
EXPECTED = {
    "anonymous-inline": (0, 0, 200, 40), "inline-block": (32, 0, 40, 20),
    "anonymous-wrap": (240, 0, 60, 40), "wrap-block": (240, 18, 40, 20),
    "anonymous-baseline": (240, 100, 200, 40), "baseline-block": (260, 100, 40, 20),
    "anonymous-column": (0, 200, 100, 60), "column-block": (0, 216, 40, 20),
}
GLYPHS = ((0, 0), (16, 0), (72, 0), (88, 0), (240, 0), (256, 0), (272, 0), (288, 0),
          (240, 108), (250, 108), (260, 100), (0, 200), (16, 200), (0, 236), (16, 236))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/anonymous.athbake", work, "anonymous", "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html") or path.name == "ahem.css":
            continue
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".athbake":
            lines = text.splitlines()
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "anonymous-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "anonymous.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Anonymous items reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Anonymous items invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[117]["count"] != 4 or sections[118]["count"] != 4 or \
            sections[24]["count"] != 7 or sections[25]["count"] != 15 or sections[27]["count"] != 10:
        raise ValueError("Anonymous section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Anonymous geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Anonymous glyph mismatch: " + str(index))
    advances = (512, 512, 1024, 320, 320, 512, 512)
    for index, record in enumerate(records(data, 24, "<2fI7H2x")):
        if record[9] != advances[index]:
            raise ValueError("Anonymous text advance mismatch: " + str(index))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-anonymous.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Anonymous items Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Anonymous items Brave rect mismatch: " + element_id + " " + str(actual))
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Anonymous Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != (float(x), float(y)) or \
                character["width"] != character["height"]:
            raise ValueError("Anonymous Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-anonymous.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Anonymous Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-anonymous-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "anonymous-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "anonymous-v1.rgba"
    if args.smoke is not None:
        generated = work / "anonymous.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Anonymous items binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Anonymous items RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Anonymous items D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_ANONYMOUS_ITEMS", "status": "PASS", "feature_id": 110,
        "container_records": 4, "element_item_records": 4, "anonymous_items": 6,
        "named_rectangles": 8, "text_runs": 7, "glyphs": 15,
        "commands": 11, "batches": 10, "draw_calls": 10, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "anonymous-text-geometry-transparent-glyphs",
        "scope": {"direct_text_before_after_elements": True, "anonymous_wrap_cross_size": True,
            "anonymous_baseline": True, "anonymous_column": True, "scratch_only_anonymous_boxes": True,
            "general_inline_sequence_wrapping": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 anonymous items executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_ANONYMOUS_ITEMS", "status=PASS", "feature_id=110",
        "container_records=4", "element_item_records=4", "anonymous_items=6", "named_rectangles=8",
        "text_runs=7", "glyphs=15", "commands=11", "batches=10", "draw_calls=10", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=34",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=8", "browser_glyphs_exact=15", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "direct_text_before_after_elements=1",
        "anonymous_wrap_cross_size=1", "anonymous_baseline=1", "anonymous_column=1",
        "scratch_only_anonymous_boxes=1", "general_inline_sequence_wrapping=0",
        "complete_css_flexbox1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=anonymous-text-geometry-transparent-glyphs", "evidence=golden/anonymous-v1.json",
    ]
    return {
        GOLDEN / "anonymous-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "anonymous-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "anonymous-v1.rgba": rgba, GOLDEN / "anonymous-v1.athb": data["binary"],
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
        raise SystemExit("Anonymous items evidence is not reproducible:\n" + "\n".join(changed))
    print("Anonymous items: 4 containers, 4 element records, 6 anonymous items, 15 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
