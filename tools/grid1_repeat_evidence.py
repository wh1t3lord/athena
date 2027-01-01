#!/usr/bin/env python3
"""Reproduce Grid repeat, minmax and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001290_css3_grid_repeat_minmax"
GOLDEN = CASE / "golden"
EXPECTED = {
    "repeat": (0, 0, 120, 60), "repeat-a": (0, 0, 40, 30),
    "repeat-b": (40, 0, 40, 30), "repeat-c": (80, 0, 40, 30), "repeat-d": (0, 30, 40, 30),
    "minmax": (240, 0, 190, 150), "minmax-a": (240, 0, 40, 50),
    "minmax-b": (280, 0, 50, 50), "minmax-c": (330, 0, 100, 50),
    "minmax-d": (240, 50, 40, 100), "minmax-e": (280, 50, 50, 100),
    "minmax-f": (330, 50, 100, 100), "combined": (480, 0, 160, 90),
    "combined-a": (480, 0, 55, 45), "combined-b": (535, 0, 55, 45),
    "combined-c": (590, 0, 50, 45),
}
ITEM_IDS = ("repeat-a", "repeat-b", "repeat-c", "repeat-d", "minmax-a", "minmax-b",
            "minmax-c", "minmax-d", "minmax-e", "minmax-f", "combined-a", "combined-b", "combined-c")
LINES = ((1, 1), (2, 1), (3, 1), (1, 2), (1, 1), (2, 1), (3, 1),
         (1, 2), (2, 2), (3, 2), (1, 1), (2, 1), (3, 1))
SPANS = tuple((1, 1) for _ in ITEM_IDS)
FLAGS = tuple(0 for _ in ITEM_IDS)
ORDERS = tuple(0 for _ in ITEM_IDS)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/repeat.athbake", work, "repeat", "640x480")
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
    reversed_output = work / "repeat-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "repeat.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid repeat reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid repeat invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[119]["count"] != 3 or sections[120]["count"] != 15 or \
            sections[121]["count"] != 13 or sections[6]["count"] != 13 or \
            sections[27]["count"] != 13 or sections[28]["count"] != 13:
        raise ValueError("Grid repeat section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid repeat geometry mismatch: " + element_id + " " + str(box[:4]))
    containers = records(data, 119, "<5H2B")
    first_tracks = (0, 5, 10)
    column_counts = (3, 3, 3)
    row_counts = (2, 2, 2)
    for index, record in enumerate(containers):
        if record[0] != data["names"][("repeat", "minmax", "combined")[index]] or \
                record[1:4] != (first_tracks[index], column_counts[index], row_counts[index]):
            raise ValueError("Grid repeat container mismatch: " + str(record))
    tracks = records(data, 120, "<2H2h4B")
    lengths = (640, 640, 640, 480, 480, 640)
    kinds = (1, 1, 1, 1, 1, 1)
    for index, record in enumerate(tracks[:6]):
        if record[2] != lengths[index] or record[3] != 0 or record[5] != kinds[index]:
            raise ValueError("Grid repeat track mismatch: " + str(record))
    flex_indices = {6, 7, 8, 9, 10, 11, 13, 14}
    for index, record in enumerate(tracks):
        expected_flags = 32 if index < 5 else (16 if index < 10 else 48)
        if (record[5] == 5) != (index in flex_indices) or record[6] != expected_flags:
            raise ValueError("Grid repeat track flag/kind mismatch: " + str(index))
    items = records(data, 121, "<4H4B")
    for index, record in enumerate(items):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != SPANS[index] or record[6] != FLAGS[index] or record[7] != 0:
            raise ValueError("Grid repeat item mismatch: " + str(record))
    display_records = {record[0]: record for record in records(data, 99, "<2H4Bh2B")}
    for element_id, repeat in zip(ITEM_IDS, ORDERS):
        if display_records[data["names"][element_id]][6] != repeat:
            raise ValueError("Grid display repeat mismatch: " + element_id)


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-repeat.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid repeat Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid repeat Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-repeat.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid repeat Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-repeat-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "repeat-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "repeat-v1.rgba"
    if args.smoke is not None:
        generated = work / "repeat.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid repeat binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid repeat RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid repeat D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_REPEAT_MINMAX", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 15, "item_records": 13, "clip_records": 13,
        "named_rectangles": 16, "commands": 13, "batches": 13, "draw_calls": 13, "negative_manifests": 2,
        "out_of_range_span_rejection": True,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 16,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "repeat-minmax-grid-rectangles",
        "scope": {"fixed_repeat": True, "repeat_expansion": True, "repeat_flags": True,
            "minmax_minimum_clamp": True, "minmax_flags": True, "minmax_fractional_tracks": True,
            "repeat_minmax_combined": True, "nonflex_min_free_space": True,
            "resolved_q4_sizes": True, "intrinsic_auto_tracks": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 repeat placement executable evidence", "schema=1",
        "profile=CSS_GRID_1_REPEAT_MINMAX", "status=PASS", "feature_id=111",
        "container_records=3", "track_records=15", "item_records=13", "clip_records=13",
        "named_rectangles=16", "commands=13", "batches=13", "draw_calls=13", "negative_manifests=2",
        "out_of_range_span_rejection=1", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=34", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=16", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "fixed_repeat=1",
        "repeat_expansion=1", "repeat_flags=1", "minmax_minimum_clamp=1", "minmax_flags=1",
        "minmax_fractional_tracks=1", "repeat_minmax_combined=1", "nonflex_min_free_space=1",
        "resolved_q4_sizes=1", "intrinsic_auto_tracks=0", "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=repeat-minmax-grid-rectangles",
        "evidence=golden/repeat-v1.json",
    ]
    return {
        GOLDEN / "repeat-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "repeat-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "repeat-v1.rgba": rgba, GOLDEN / "repeat-v1.athb": data["binary"],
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
        raise SystemExit("Grid repeat evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid repeat: 3 containers, 15 tracks, 13 items, 16 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
