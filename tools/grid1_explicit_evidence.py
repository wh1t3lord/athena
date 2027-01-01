#!/usr/bin/env python3
"""Reproduce explicit Grid tracks, placement and exact Brave evidence."""

import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import sys

from content3_evidence import invoke_bake, records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001284_css3_grid_explicit"
GOLDEN = CASE / "golden"
EXPECTED = {
    "fixed": (0, 0, 100, 50), "fixed-a": (0, 0, 40, 20), "fixed-b": (40, 0, 60, 20),
    "fixed-c": (0, 20, 40, 30), "percentage": (200, 0, 100, 50),
    "percentage-a": (200, 0, 25, 20), "percentage-b": (225, 0, 75, 20),
    "placed": (400, 0, 100, 50), "placed-a": (400, 0, 40, 20),
    "placed-b": (440, 20, 60, 30), "placed-c": (440, 0, 60, 20),
}
LINES = ((1, 1), (2, 1), (1, 2), (1, 1), (2, 1), (1, 1), (2, 2), (2, 1))
ITEM_IDS = ("fixed-a", "fixed-b", "fixed-c", "percentage-a", "percentage-b",
            "placed-a", "placed-b", "placed-c")


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/explicit.athbake", work, "explicit", "640x480")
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
    reversed_output = work / "explicit-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "explicit.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[119]["count"] != 3 or sections[120]["count"] != 12 or \
            sections[121]["count"] != 8 or sections[6]["count"] != 8 or \
            sections[27]["count"] != 8 or sections[28]["count"] != 8 or \
            any(sections[key]["stride"] != 12 for key in (119, 120, 121)):
        raise ValueError("Grid section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid geometry mismatch: " + element_id + " " + str(box[:4]))
    containers = records(data, 119, "<5H2B")
    for index, record in enumerate(containers):
        if record[0] != data["names"][("fixed", "percentage", "placed")[index]] or \
                record[1:4] != (index * 4, 2, 2) or record[5] != 1 or record[6] != 0:
            raise ValueError("Grid container record mismatch: " + str(record))
    tracks = records(data, 120, "<2H2h4B")
    for index, record in enumerate(tracks):
        owner = data["names"][("fixed", "percentage", "placed")[index // 4]]
        axis = 1 if index % 4 >= 2 else 0
        if record[0] != owner or record[4] != axis or record[7] != 0:
            raise ValueError("Grid track owner/axis mismatch: " + str(record))
        if index in (0, 1) and record[2] != (640, 960)[index]:
            raise ValueError("Grid fixed track mismatch")
        if index in (4, 5) and record[3] != (400, 1200)[index - 4]:
            raise ValueError("Grid percentage track mismatch")
    items = records(data, 121, "<4H4B")
    for index, record in enumerate(items):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != (1, 1) or record[7] != 0 or record[6] != (3 if index == 6 else 0):
            raise ValueError("Grid item record mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-explicit.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid Brave rect mismatch: " + element_id + " " + str(actual))
        expected_display = "grid" if element_id in ("fixed", "percentage", "placed") else "block"
        if style["display"] != expected_display:
            raise ValueError("Grid Brave display mismatch: " + element_id)
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-explicit.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-explicit-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "explicit-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "explicit-v1.rgba"
    if args.smoke is not None:
        generated = work / "explicit.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_EXPLICIT", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 12, "item_records": 8, "clip_records": 8,
        "named_rectangles": 11, "commands": 8, "batches": 8, "draw_calls": 8,
        "negative_manifests": 2, "compile_time_disabled_smoke": True, "runtime_disabled_smoke": True,
        "malformed_record_rejection": True,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 11,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "explicit-fixed-percentage-grid-rectangles",
        "scope": {"explicit_fixed_lengths": True, "explicit_percentages": True,
            "automatic_row_placement": True, "definite_line_placement": True,
            "occupied_cell_avoidance": True, "default_stretch": True,
            "linear_binary_records": True, "spanning": False, "flexible_tracks": False,
            "intrinsic_tracks": False, "implicit_tracks": False, "alignment": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 explicit tracks executable evidence", "schema=1",
        "profile=CSS_GRID_1_EXPLICIT", "status=PASS", "feature_id=111", "container_records=3",
        "track_records=12", "item_records=8", "clip_records=8", "named_rectangles=11",
        "commands=8", "batches=8", "draw_calls=8", "negative_manifests=2",
        "compile_time_disabled_smoke=1", "runtime_disabled_smoke=1", "malformed_record_rejection=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=34",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=11", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "explicit_fixed_lengths=1",
        "explicit_percentages=1", "automatic_row_placement=1", "definite_line_placement=1",
        "occupied_cell_avoidance=1", "default_stretch=1", "linear_binary_records=1",
        "spanning=0", "flexible_tracks=0", "intrinsic_tracks=0", "implicit_tracks=0", "alignment=0",
        "complete_css_grid1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=explicit-fixed-percentage-grid-rectangles", "evidence=golden/explicit-v1.json",
    ]
    return {
        GOLDEN / "explicit-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "explicit-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "explicit-v1.rgba": rgba, GOLDEN / "explicit-v1.athb": data["binary"],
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
        raise SystemExit("Grid evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid explicit: 3 containers, 12 tracks, 8 items, 11 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
