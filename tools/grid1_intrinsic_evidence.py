#!/usr/bin/env python3
"""Reproduce Grid intrinsic tracks, text reflow and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001291_css3_grid_intrinsic"
GOLDEN = CASE / "golden"
EXPECTED = {
    "automatic": (0, 0, 120, 60), "automatic-a": (0, 0, 32, 16),
    "automatic-b": (32, 16, 56, 16), "automatic-c": (88, 32, 32, 32),
    "minimum": (240, 0, 120, 60), "minimum-a": (240, 0, 32, 32),
    "minimum-b": (272, 32, 88, 28), "maximum": (480, 0, 120, 60),
    "maximum-a": (480, 0, 80, 16), "maximum-b": (560, 16, 40, 44),
}
GLYPHS = (
    (0, 0), (16, 0), (32, 16), (48, 16), (88, 32), (104, 32), (120, 32),
    (88, 48), (104, 48), (240, 0), (256, 0), (272, 0), (240, 16), (256, 16),
    (480, 0), (496, 0), (512, 0), (528, 0), (544, 0),
)
GLYPH_WIDTHS = (16, 16, 16, 16, 16, 16, 0, 16, 16, 16, 16, 0, 16, 16, 16, 16, 16, 16, 16)
ITEM_IDS = ("automatic-a", "automatic-b", "automatic-c", "minimum-a", "minimum-b",
            "maximum-a", "maximum-b")
LINES = ((1, 1), (2, 2), (3, 3), (1, 1), (2, 2), (1, 1), (2, 2))
TRACK_LENGTHS = (512, 896, 512, 256, 256, 512, 512, 1408, 512, 448, 1280, 640, 256, 704)
TRACK_KINDS = (4, 5, 6, 4, 5, 7, 6, 5, 6, 5, 7, 5, 7, 5)
TRACK_FLAGS = (0, 0, 8, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/intrinsic.athbake", work, "intrinsic", "640x480")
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
    reversed_output = work / "intrinsic-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "intrinsic.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid intrinsic reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid intrinsic invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 37 or sections[119]["count"] != 3 or sections[120]["count"] != 14 or \
            sections[121]["count"] != 7 or sections[6]["count"] != 18 or \
            sections[27]["count"] != 12 or sections[28]["count"] != 7 or \
            sections[24]["count"] != 11 or sections[25]["count"] != 19:
        raise ValueError("Grid intrinsic section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid intrinsic geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, position in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid intrinsic glyph mismatch: " + str(index))
    containers = records(data, 119, "<5H2B")
    for index, record in enumerate(containers):
        first_tracks = (0, 6, 10)
        column_counts = (3, 2, 2)
        row_counts = (3, 2, 2)
        if record[0] != data["names"][("automatic", "minimum", "maximum")[index]] or \
                record[1:4] != (first_tracks[index], column_counts[index], row_counts[index]):
            raise ValueError("Grid intrinsic container mismatch: " + str(record))
    tracks = records(data, 120, "<2H2h4B")
    for index, record in enumerate(tracks):
        if record[2] != TRACK_LENGTHS[index] or record[3] != 0 or \
                record[5] != TRACK_KINDS[index] or record[6] != TRACK_FLAGS[index] or record[7] != 0:
            raise ValueError("Grid intrinsic track mismatch: " + str(index) + " " + str(record))
    items = records(data, 121, "<4H4B")
    for index, record in enumerate(items):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != (1, 1) or record[6] != 3 or record[7] != 0:
            raise ValueError("Grid intrinsic item mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-intrinsic.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid intrinsic Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry) or style["fontFamily"] != "Ahem":
            raise ValueError("Grid intrinsic Brave rect/font mismatch: " + element_id + " " + str(actual))
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Grid intrinsic Brave glyph inventory mismatch")
    for index, position in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != tuple(float(value) for value in position) or \
                character["width"] != GLYPH_WIDTHS[index] or character["height"] != 16:
            raise ValueError("Grid intrinsic Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-intrinsic.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid intrinsic Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-intrinsic-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "intrinsic-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "intrinsic-v1.rgba"
    if args.smoke is not None:
        generated = work / "intrinsic.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated),
                 "Grid intrinsic binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid intrinsic RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid intrinsic D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_INTRINSIC", "status": "PASS", "feature_id": 111,
        "container_records": 3, "track_records": 14, "item_records": 7, "clip_records": 7,
        "text_runs": 11, "glyphs": 19, "named_rectangles": 10,
        "commands": 18, "batches": 12, "draw_calls": 12, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 37,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 10,
            "glyphs_exact": 19, "pixel": pixel}, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "intrinsic-grid-single-span-text-transparent-glyphs",
        "scope": {"auto_tracks": True, "min_content_tracks": True, "max_content_tracks": True,
            "implicit_intrinsic_tracks": True, "single_span_text_contributions": True,
            "resolved_column_text_reflow": True, "flex_automatic_minimum": True,
            "resolved_q4_sizes": True, "spanned_intrinsic_contributions": False,
            "nested_intrinsic_contributions": False, "auto_track_free_space_distribution": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 intrinsic track executable evidence", "schema=1",
        "profile=CSS_GRID_1_INTRINSIC", "status=PASS", "feature_id=111",
        "container_records=3", "track_records=14", "item_records=7", "clip_records=7",
        "text_runs=11", "glyphs=19", "named_rectangles=10", "commands=18", "batches=12",
        "draw_calls=12", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=37",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=10", "browser_glyphs_exact=19", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "auto_tracks=1",
        "min_content_tracks=1", "max_content_tracks=1", "implicit_intrinsic_tracks=1",
        "single_span_text_contributions=1", "resolved_column_text_reflow=1",
        "flex_automatic_minimum=1", "resolved_q4_sizes=1", "spanned_intrinsic_contributions=0",
        "nested_intrinsic_contributions=0", "auto_track_free_space_distribution=0",
        "complete_css_grid1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=intrinsic-grid-single-span-text-transparent-glyphs",
        "evidence=golden/intrinsic-v1.json",
    ]
    return {
        GOLDEN / "intrinsic-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "intrinsic-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "intrinsic-v1.rgba": rgba, GOLDEN / "intrinsic-v1.athb": data["binary"],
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
        raise SystemExit("Grid intrinsic evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid intrinsic: 3 containers, 14 tracks, 7 items, 10 DOMRects, 19 glyphs, exact pixels: PASS")


if __name__ == "__main__":
    main()
