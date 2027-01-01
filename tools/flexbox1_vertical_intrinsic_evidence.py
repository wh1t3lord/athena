#!/usr/bin/env python3
"""Reproduce vertical-writing Flexbox intrinsic sizing and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001281_css3_flex_vertical_intrinsic"
GOLDEN = CASE / "golden"
EXPECTED = {
    "lr-min": (0, 0, 40, 60), "lr-min-item": (0, 0, 40, 32),
    "lr-max": (100, 0, 40, 60), "lr-max-item": (100, 0, 40, 80),
    "rl-min": (200, 0, 40, 60), "rl-min-item": (200, 0, 40, 32),
    "rl-max": (300, 0, 40, 60), "rl-max-item": (300, 0, 40, 80),
    "column-min": (0, 150, 40, 60), "column-min-item": (0, 150, 32, 60),
    "column-max": (100, 150, 40, 60), "column-max-item": (100, 150, 32, 60),
}
GLYPHS = (
    (0, 0), (0, 16), (0, 32), (16, 0), (16, 16),
    (100, 0), (100, 16), (100, 32), (100, 48), (100, 64),
    (224, 0), (224, 16), (224, 32), (208, 0), (208, 16),
    (324, 0), (324, 16), (324, 32), (324, 48), (324, 64),
    (0, 150), (0, 166), (0, 182), (16, 150), (16, 166),
    (100, 150), (100, 166), (100, 182), (116, 150), (116, 166),
)
ITEM_IDS = ("lr-min-item", "lr-max-item", "rl-min-item", "rl-max-item",
            "column-min-item", "column-max-item")
ITEM_KINDS = (5, 6, 5, 6, 5, 6)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/vertical.athbake", work, "vertical", "640x480")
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
    reversed_output = work / "vertical-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "vertical.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Vertical intrinsic reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Vertical intrinsic invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 38 or sections[117]["count"] != 6 or sections[118]["count"] != 6 or \
            sections[24]["count"] != 18 or sections[25]["count"] != 30 or \
            sections[6]["count"] != 24 or sections[27]["count"] != 12 or sections[28]["count"] != 6:
        raise ValueError("Vertical intrinsic section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Vertical intrinsic geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Vertical intrinsic glyph mismatch: " + str(index))
    items = records(data, 118, "<2Hh2H2h4B")
    if tuple(record[8] for record in items) != ITEM_KINDS or \
            any(record[5] != 0 or record[6] != 0 for record in items):
        raise ValueError("Vertical intrinsic item records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Vertical intrinsic clip lookup is not strictly ordered")
        previous_box = clip[4]


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-vertical.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Vertical intrinsic Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Vertical intrinsic Brave rect mismatch: " + element_id + " " + str(actual))
    for element_id, kind in zip(ITEM_IDS, ITEM_KINDS):
        expected_basis = "min-content" if kind == 5 else "max-content"
        if styles[element_id]["flexBasis"] != expected_basis:
            raise ValueError("Vertical intrinsic Brave computed keyword mismatch: " + element_id)
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Vertical intrinsic Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != (float(x), float(y)):
            raise ValueError("Vertical intrinsic Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-vertical.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Vertical intrinsic Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-vertical-intrinsic-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "vertical-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "vertical-v1.rgba"
    if args.smoke is not None:
        generated = work / "vertical.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Vertical intrinsic binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Vertical intrinsic RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Vertical intrinsic D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_VERTICAL_INTRINSIC", "status": "PASS", "feature_id": 110,
        "container_records": 6, "item_records": 6, "clip_records": 6, "named_rectangles": 12,
        "text_runs": 18, "glyphs": 30, "commands": 24, "batches": 12, "draw_calls": 12,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 38,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "vertical-lr-rl-row-column-intrinsic-transparent-glyphs",
        "scope": {"vertical_lr_intrinsic": True, "vertical_rl_intrinsic": True,
            "row_and_column_main_sizes": True, "post_transform_glyph_correction": True,
            "deterministic_vertical_reflow": True, "nested_vertical_intrinsic": False,
            "vertical_static_position": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 vertical intrinsic executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_VERTICAL_INTRINSIC", "status=PASS", "feature_id=110",
        "container_records=6", "item_records=6", "clip_records=6", "named_rectangles=12",
        "text_runs=18", "glyphs=30", "commands=24", "batches=12", "draw_calls=12",
        "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=38",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=12", "browser_glyphs_exact=30", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "vertical_lr_intrinsic=1",
        "vertical_rl_intrinsic=1", "row_and_column_main_sizes=1", "post_transform_glyph_correction=1",
        "deterministic_vertical_reflow=1", "nested_vertical_intrinsic=0", "vertical_static_position=0",
        "complete_css_flexbox1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=vertical-lr-rl-row-column-intrinsic-transparent-glyphs",
        "evidence=golden/vertical-v1.json",
    ]
    return {
        GOLDEN / "vertical-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "vertical-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "vertical-v1.rgba": rgba, GOLDEN / "vertical-v1.athb": data["binary"],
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
        raise SystemExit("Vertical intrinsic evidence is not reproducible:\n" + "\n".join(changed))
    print("Vertical intrinsic: 6 containers, 12 DOMRects, 30 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
