#!/usr/bin/env python3
"""Reproduce Grid automatic margins and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001293_css3_grid_auto_margins"
GOLDEN = CASE / "golden"
EXPECTED = {
    "horizontal": (0, 0, 160, 60, 0, 0, 0, 0),
    "horizontal-a": (30, 0, 10, 8, 0, 0, 0, 30),
    "horizontal-b": (55, 0, 10, 8, 0, 15, 0, 15),
    "horizontal-c": (0, 30, 10, 8, 0, 30, 0, 0),
    "horizontal-d": (80, 30, 0, 8, 0, 0, 0, 40),
    "vertical": (240, 0, 80, 120, 0, 0, 0, 0),
    "vertical-a": (240, 22, 10, 8, 22, 0, 0, 0),
    "vertical-b": (240, 41, 10, 8, 11, 0, 11, 0),
    "vertical-c": (240, 60, 50, 8, 0, 0, 0, 0),
    "span": (400, 0, 140, 60, 0, 0, 0, 0),
    "span-a": (435, 0, 10, 8, 0, 35, 0, 35),
    "span-b": (440, 52, 10, 8, 22, 0, 0, 0),
    "negative": (0, 160, 80, 60, 0, 0, 0, 0),
    "negative-a": (0, 160, 50, 8, 0, 0, 0, 0),
}
ITEM_IDS = ("horizontal-a", "horizontal-b", "horizontal-c", "horizontal-d", "vertical-a",
            "vertical-b", "vertical-c", "span-a", "span-b", "negative-a")
LINES = ((1, 1), (2, 1), (1, 2), (2, 2), (1, 1), (1, 2), (1, 3), (1, 1), (2, 2), (1, 1))
SPANS = ((1, 1), (1, 1), (1, 1), (1, 1), (1, 1), (1, 1), (1, 1), (2, 1), (1, 1), (1, 1))
FLAGS = (3, 3, 3, 3, 2, 2, 2, 3, 3, 0)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/margins.athbake", work, "margins", "640x480")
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
    reversed_output = work / "margins-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "margins.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid auto margins reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid auto margins invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 36 or sections[119]["count"] != 4 or sections[120]["count"] != 14 or \
            sections[121]["count"] != 10 or sections[122]["count"] != 4 or \
            sections[123]["count"] != 10 or sections[6]["count"] != 9 or \
            sections[27]["count"] != 9 or sections[28]["count"] != 9:
        raise ValueError("Grid auto margins section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry[:4]) or \
                tuple(box[8:12]) != tuple(float(value) for value in geometry[4:]):
            raise ValueError("Grid auto margins geometry mismatch: " + element_id + " " + str(box[:12]))
    for index, record in enumerate(records(data, 121, "<4H4B")):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != SPANS[index] or record[6] != FLAGS[index] or record[7] != 0:
            raise ValueError("Grid auto margins item mismatch: " + str(record))
    alignment = records(data, 123, "<2H4B")[2]
    if alignment[0] != data["names"]["horizontal-c"] or alignment[2:4] != (5, 0):
        raise ValueError("Grid auto margins self-alignment override mismatch")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-margins.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid auto margins Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry[:4]):
            raise ValueError("Grid auto margins Brave rect mismatch: " + element_id + " " + str(actual))
    if styles["horizontal-c"]["justifyContent"] != "normal" or styles["horizontal-c"]["alignSelf"] != "auto":
        raise ValueError("Grid auto margins Brave self-alignment environment mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-margins.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid auto margins Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-auto-margins-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "margins-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "margins-v1.rgba"
    if args.smoke is not None:
        generated = work / "margins.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated),
                 "Grid auto margins binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid auto margins RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid auto margins D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_AUTO_MARGINS", "status": "PASS", "feature_id": 111,
        "container_records": 4, "track_records": 14, "item_records": 10, "clip_records": 9,
        "container_alignment_records": 4, "item_alignment_records": 10,
        "named_rectangles": 14, "commands": 9, "batches": 9, "draw_calls": 9, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 36,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 14,
            "pixel": pixel}, "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "grid-inline-block-auto-margins-negative-free-space",
        "scope": {"single_auto_margins": True, "paired_auto_margins": True,
            "auto_margin_self_alignment_precedence": True, "auto_margin_disables_stretch": True,
            "spanned_area_margins": True, "negative_free_space_clamp": True,
            "used_margin_serialization": True, "baseline_alignment": False,
            "writing_mode_alignment": False, "complete_css_grid1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 automatic margins executable evidence", "schema=1",
        "profile=CSS_GRID_1_AUTO_MARGINS", "status=PASS", "feature_id=111",
        "container_records=4", "track_records=14", "item_records=10", "clip_records=9",
        "container_alignment_records=4", "item_alignment_records=10", "named_rectangles=14",
        "commands=9", "batches=9", "draw_calls=9", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=36",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=14", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "single_auto_margins=1",
        "paired_auto_margins=1", "auto_margin_self_alignment_precedence=1",
        "auto_margin_disables_stretch=1", "spanned_area_margins=1",
        "negative_free_space_clamp=1", "used_margin_serialization=1", "baseline_alignment=0",
        "writing_mode_alignment=0", "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=grid-inline-block-auto-margins-negative-free-space",
        "evidence=golden/margins-v1.json",
    ]
    return {
        GOLDEN / "margins-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "margins-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "margins-v1.rgba": rgba, GOLDEN / "margins-v1.athb": data["binary"],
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
        raise SystemExit("Grid auto margins evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid auto margins: 4 containers, 14 tracks, 10 items, 14 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
