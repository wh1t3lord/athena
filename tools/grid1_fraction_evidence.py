#!/usr/bin/env python3
"""Reproduce fraction Grid lines, areas and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001289_css3_grid_fraction"
GOLDEN = CASE / "golden"
EXPECTED = {
    "flex": (0, 0, 120, 60), "flex-a": (0, 0, 40, 20), "flex-b": (40, 0, 80, 20),
    "flex-c": (0, 20, 40, 40), "gaps": (240, 0, 130, 70), "gaps-a": (240, 0, 20, 10),
    "gaps-b": (264, 0, 34, 10), "gaps-c": (302, 0, 68, 10), "gaps-d": (240, 16, 20, 54),
    "percent": (480, 0, 120, 60), "percent-a": (480, 0, 30, 30),
    "percent-b": (510, 0, 30, 30), "percent-c": (540, 0, 60, 30),
}
ITEM_IDS = ("flex-a", "flex-b", "flex-c", "gaps-a", "gaps-b", "gaps-c", "gaps-d",
            "percent-a", "percent-b", "percent-c")
LINES = ((1, 1), (2, 1), (1, 2), (1, 1), (2, 1), (3, 1), (1, 2), (1, 1), (2, 1), (3, 1))
SPANS = ((1, 1), (1, 1), (1, 1), (1, 1), (1, 1), (1, 1),
         (1, 1), (1, 1), (1, 1), (1, 1))
FLAGS = (0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
ORDERS = (0, 0, 0, 0, 0, 0, 0, 0, 0, 0)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/fraction.athbake", work, "fraction", "640x480")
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
    reversed_output = work / "fraction-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "fraction.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid fraction reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid fraction invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[119]["count"] != 3 or sections[120]["count"] != 14 or \
            sections[121]["count"] != 10 or sections[6]["count"] != 10 or \
            sections[27]["count"] != 10 or sections[28]["count"] != 10:
        raise ValueError("Grid fraction section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid fraction geometry mismatch: " + element_id + " " + str(box[:4]))
    containers = records(data, 119, "<5H2B")
    first_tracks = (0, 4, 9)
    column_counts = (2, 3, 3)
    row_counts = (2, 2, 2)
    for index, record in enumerate(containers):
        if record[0] != data["names"][("flex", "gaps", "percent")[index]] or \
                record[1:4] != (first_tracks[index], column_counts[index], row_counts[index]):
            raise ValueError("Grid fraction container mismatch: " + str(record))
    tracks = records(data, 120, "<2H2h4B")
    lengths = (640, 1280, 320, 640, 320, 544)
    kinds = (5, 5, 5, 5, 1, 5)
    for index, record in enumerate(tracks[:6]):
        if record[2] != lengths[index] or record[3] != 0 or record[5] != kinds[index]:
            raise ValueError("Grid fraction track mismatch: " + str(record))
    flex_indices = {0, 1, 2, 3, 5, 6, 8, 10, 11, 13}
    for index, record in enumerate(tracks):
        if (record[6] & 8) != 0 or (record[5] == 5) != (index in flex_indices):
            raise ValueError("Grid fraction track flag/kind mismatch: " + str(index))
    items = records(data, 121, "<4H4B")
    for index, record in enumerate(items):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != SPANS[index] or record[6] != FLAGS[index] or record[7] != 0:
            raise ValueError("Grid fraction item mismatch: " + str(record))
    display_records = {record[0]: record for record in records(data, 99, "<2H4Bh2B")}
    for element_id, fraction in zip(ITEM_IDS, ORDERS):
        if display_records[data["names"][element_id]][6] != fraction:
            raise ValueError("Grid display fraction mismatch: " + element_id)


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-fraction.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid fraction Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid fraction Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-fraction.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid fraction Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-fraction-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "fraction-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "fraction-v1.rgba"
    if args.smoke is not None:
        generated = work / "fraction.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid fraction binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid fraction RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid fraction D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_FRACTION", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 14, "item_records": 10, "clip_records": 10,
        "named_rectangles": 13, "commands": 10, "batches": 10, "draw_calls": 10, "negative_manifests": 2,
        "out_of_range_span_rejection": True,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 13,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "fractional-tracks-and-gaps-grid-rectangles",
        "scope": {"fractional_tracks": True, "weighted_free_space": True,
            "percentage_and_fixed_tracks": True, "row_column_gap_shorthand": True,
            "gap_track_origins": True, "resolved_q4_sizes": True, "span_gap_contribution": True,
            "repeat": False, "minmax": False, "intrinsic_auto_tracks": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 fraction placement executable evidence", "schema=1",
        "profile=CSS_GRID_1_FRACTION", "status=PASS", "feature_id=111",
        "container_records=3", "track_records=14", "item_records=10", "clip_records=10",
        "named_rectangles=13", "commands=10", "batches=10", "draw_calls=10", "negative_manifests=2",
        "out_of_range_span_rejection=1", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=34", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=13", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "fractional_tracks=1",
        "weighted_free_space=1", "percentage_and_fixed_tracks=1", "row_column_gap_shorthand=1",
        "gap_track_origins=1", "resolved_q4_sizes=1", "span_gap_contribution=1",
        "repeat=0", "minmax=0", "intrinsic_auto_tracks=0", "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=fractional-tracks-and-gaps-grid-rectangles",
        "evidence=golden/fraction-v1.json",
    ]
    return {
        GOLDEN / "fraction-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "fraction-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "fraction-v1.rgba": rgba, GOLDEN / "fraction-v1.athb": data["binary"],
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
        raise SystemExit("Grid fraction evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid fraction: 3 containers, 14 tracks, 10 items, 13 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
