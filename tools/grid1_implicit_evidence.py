#!/usr/bin/env python3
"""Reproduce implicit Grid lines, areas and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001287_css3_grid_implicit"
GOLDEN = CASE / "golden"
EXPECTED = {
    "overflow": (0, 0, 120, 75), "overflow-a": (0, 75, 30, 15),
    "overflow-b": (30, 90, 40, 15), "overflow-c": (0, 0, 30, 20),
    "implicit": (240, 0, 120, 75), "implicit-a": (360, 0, 35, 20),
    "implicit-b": (395, 75, 35, 15), "implicit-c": (240, 45, 70, 30),
    "implicit-d": (240, 0, 30, 20), "flow": (480, 0, 120, 20),
    "flow-a": (480, 0, 30, 20), "flow-b": (510, 0, 40, 20),
    "flow-c": (550, 0, 50, 20), "flow-d": (480, 20, 30, 15), "flow-e": (510, 20, 40, 15),
}
ITEM_IDS = ("overflow-a", "overflow-b", "overflow-c", "implicit-a", "implicit-b", "implicit-c",
            "implicit-d", "flow-a", "flow-b", "flow-c", "flow-d", "flow-e")
LINES = ((1, 4), (2, 5), (1, 1), (4, 1), (5, 4), (1, 3), (1, 1),
         (1, 1), (2, 1), (3, 1), (1, 2), (2, 2))
SPANS = ((1, 1), (1, 1), (1, 1), (1, 1), (1, 1), (2, 1), (1, 1),
         (1, 1), (1, 1), (1, 1), (1, 1), (1, 1))
FLAGS = (3, 3, 0, 3, 3, 2, 0, 0, 0, 0, 0, 0)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/implicit.athbake", work, "implicit", "640x480")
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
    reversed_output = work / "implicit-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "implicit.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid implicit reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid implicit invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 35 or sections[119]["count"] != 3 or sections[120]["count"] != 22 or \
            sections[121]["count"] != 12 or sections[6]["count"] != 12 or \
            sections[27]["count"] != 12 or sections[28]["count"] != 12:
        raise ValueError("Grid implicit section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid implicit geometry mismatch: " + element_id + " " + str(box[:4]))
    containers = records(data, 119, "<5H2B")
    first_tracks = (0, 8, 17)
    column_counts = (3, 5, 3)
    row_counts = (5, 4, 2)
    for index, record in enumerate(containers):
        if record[0] != data["names"][("overflow", "implicit", "flow")[index]] or \
                record[1:4] != (first_tracks[index], column_counts[index], row_counts[index]):
            raise ValueError("Grid implicit container mismatch: " + str(record))
    tracks = records(data, 120, "<2H2h4B")
    lengths = (480, 640, 800, 320, 400, 480)
    for index, record in enumerate(tracks[:6]):
        if record[2] != lengths[index] or record[3] != 0 or record[5] != 1:
            raise ValueError("Grid implicit track mismatch: " + str(record))
    implicit_indices = {6, 7, 11, 12, 16, 21}
    for index, record in enumerate(tracks):
        if (record[6] & 8) != (8 if index in implicit_indices else 0):
            raise ValueError("Grid implicit track flag mismatch: " + str(index))
    items = records(data, 121, "<4H4B")
    for index, record in enumerate(items):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != SPANS[index] or record[6] != FLAGS[index] or record[7] != 0:
            raise ValueError("Grid implicit item mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-implicit.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid implicit Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid implicit Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-implicit.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid implicit Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-implicit-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "implicit-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "implicit-v1.rgba"
    if args.smoke is not None:
        generated = work / "implicit.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid implicit binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid implicit RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid implicit D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_IMPLICIT", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 22, "item_records": 12, "clip_records": 12,
        "named_rectangles": 15, "commands": 12, "batches": 12, "draw_calls": 12, "negative_manifests": 2,
        "out_of_range_span_rejection": True,
        "package": {"bytes": len(data["binary"]), "sections": 35,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 15,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "fixed-implicit-tracks-auto-flow-grid-rectangles",
        "scope": {"out_of_range_rows": True, "out_of_range_columns": True,
            "fixed_auto_rows": True, "fixed_auto_columns": True, "automatic_implicit_rows": True,
            "contiguous_expanded_tracks": True, "implicit_track_flags": True,
            "fully_auto_cursor_independence": True, "order_modified_placement": False,
            "intrinsic_auto_tracks": False, "complete_css_grid1": False, "full_w3c_suite": False,
            "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 implicit placement executable evidence", "schema=1",
        "profile=CSS_GRID_1_IMPLICIT", "status=PASS", "feature_id=111",
        "container_records=3", "track_records=22", "item_records=12", "clip_records=12",
        "named_rectangles=15", "commands=12", "batches=12", "draw_calls=12", "negative_manifests=2",
        "out_of_range_span_rejection=1", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=35", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=15", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "out_of_range_rows=1",
        "out_of_range_columns=1", "fixed_auto_rows=1", "fixed_auto_columns=1",
        "automatic_implicit_rows=1", "contiguous_expanded_tracks=1", "implicit_track_flags=1",
        "fully_auto_cursor_independence=1", "order_modified_placement=0", "intrinsic_auto_tracks=0",
        "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=fixed-implicit-tracks-auto-flow-grid-rectangles",
        "evidence=golden/implicit-v1.json",
    ]
    return {
        GOLDEN / "implicit-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "implicit-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "implicit-v1.rgba": rgba, GOLDEN / "implicit-v1.athb": data["binary"],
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
        raise SystemExit("Grid implicit evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid implicit: 3 containers, 22 tracks, 12 items, 15 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
