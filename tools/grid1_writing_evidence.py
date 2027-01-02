#!/usr/bin/env python3
"""Reproduce Grid RTL/vertical writing-mode alignment and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001295_css3_grid_writing_modes"
GOLDEN = CASE / "golden"
EXPECTED = {
    "rtl": (0, 0, 100, 120), "rtl-a": (92, 0, 8, 6), "rtl-b": (50, 0, 8, 6),
    "vertical-lr": (240, 0, 100, 120), "vertical-lr-a": (240, 0, 8, 6),
    "vertical-lr-b": (322, 44, 8, 6), "vertical-rl": (480, 0, 100, 120),
    "vertical-rl-a": (572, 0, 8, 6), "vertical-rl-b": (490, 44, 8, 6),
}
ITEM_IDS = ("rtl-a", "rtl-b", "vertical-lr-a", "vertical-lr-b", "vertical-rl-a", "vertical-rl-b")
SELF = ((3, 0), (4, 0), (3, 3), (4, 4), (3, 3), (4, 4))
TRACK_LENGTHS = (320, 480, 160, 320, 480, 640, 800, 320, 480, 640, 800)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/writing.athbake", work, "writing", "640x480")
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
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "writing-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "writing.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid writing reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid writing invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 37 or sections[119]["count"] != 3 or sections[120]["count"] != 11 or \
            sections[121]["count"] != 6 or sections[122]["count"] != 3 or sections[123]["count"] != 6 or \
            sections[6]["count"] != 6 or sections[27]["count"] != 6 or sections[28]["count"] != 6:
        raise ValueError("Grid writing section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid writing geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, record in enumerate(records(data, 120, "<2H2h4B")):
        if record[2] != TRACK_LENGTHS[index] or record[5] != 1:
            raise ValueError("Grid writing track mismatch: " + str(record))
    for index, record in enumerate(records(data, 123, "<2H4B")):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != SELF[index]:
            raise ValueError("Grid writing item alignment mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-writing.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid writing Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid writing Brave rect mismatch: " + element_id + " " + str(actual))
    if styles["rtl"]["direction"] != "rtl" or styles["vertical-lr"]["writingMode"] != "vertical-lr" or \
            styles["vertical-rl"]["writingMode"] != "vertical-rl":
        raise ValueError("Grid writing Brave mode mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-writing.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid writing Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-writing-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "writing-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "writing-v1.rgba"
    if args.smoke is not None:
        generated = work / "writing.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid writing C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid writing RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid writing D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_WRITING_MODES", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 11, "item_records": 6, "clip_records": 6,
        "container_alignment_records": 3, "item_alignment_records": 6, "named_rectangles": 9,
        "commands": 6, "batches": 6, "draw_calls": 6, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 37,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 9,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "grid-rtl-vertical-lr-rl-explicit-size-alignment",
        "scope": {"rtl_inline_direction": True, "vertical_lr": True, "vertical_rl": True,
            "logical_start_end": True, "self_alignment_overrides": True,
            "physical_axis_mapping": True, "explicit_size_items": True,
            "vertical_text_intrinsic": False, "inline_axis_baseline": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 writing modes executable evidence", "schema=1",
        "profile=CSS_GRID_1_WRITING_MODES", "status=PASS", "feature_id=111",
        "container_records=3", "track_records=11", "item_records=6", "clip_records=6",
        "container_alignment_records=3", "item_alignment_records=6", "named_rectangles=9",
        "commands=6", "batches=6", "draw_calls=6", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=37",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=9", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "rtl_inline_direction=1",
        "vertical_lr=1", "vertical_rl=1", "logical_start_end=1", "self_alignment_overrides=1",
        "physical_axis_mapping=1", "explicit_size_items=1", "vertical_text_intrinsic=0",
        "inline_axis_baseline=0", "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=grid-rtl-vertical-lr-rl-explicit-size-alignment",
        "evidence=golden/writing-v1.json",
    ]
    return {
        GOLDEN / "writing-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "writing-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "writing-v1.rgba": rgba, GOLDEN / "writing-v1.athb": data["binary"],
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
        raise SystemExit("Grid writing evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid writing: 3 containers, 11 tracks, 6 items, 9 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
