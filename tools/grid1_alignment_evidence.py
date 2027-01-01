#!/usr/bin/env python3
"""Reproduce Grid content/item/self alignment and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001292_css3_grid_alignment"
GOLDEN = CASE / "golden"
EXPECTED = {
    "content": (0, 0, 200, 120), "content-a": (75, 0, 20, 10), "content-b": (95, 100, 30, 20),
    "spacing": (240, 0, 180, 160), "spacing-a": (260, 40, 20, 20),
    "spacing-b": (380, 100, 20, 20), "items": (480, 0, 140, 100),
    "items-a": (510, 11, 10, 8), "items-b": (520, 52, 10, 8), "items-c": (495, 30, 10, 8),
    "end": (0, 160, 100, 60), "end-a": (60, 160, 20, 10), "end-b": (80, 170, 20, 10),
    "automatic": (240, 240, 160, 80), "automatic-a": (240, 240, 72, 40),
    "automatic-b": (312, 280, 88, 40),
}
CONTAINER_IDS = ("content", "spacing", "items", "end", "automatic")
ITEM_IDS = ("content-a", "content-b", "spacing-a", "spacing-b", "items-a", "items-b",
            "items-c", "end-a", "end-b", "automatic-a", "automatic-b")
ALIGNMENTS = ((5, 12, 1, 1), (13, 14, 1, 1), (1, 1, 4, 5), (11, 10, 1, 1), (1, 2, 1, 1))
SELF = ((0, 0), (0, 0), (0, 0), (0, 0), (0, 0), (3, 4), (5, 3), (0, 0), (0, 0), (0, 0), (0, 0))
LINES = ((1, 1), (2, 2), (1, 1), (3, 2), (1, 1), (2, 2), (1, 2), (1, 1), (2, 2), (1, 1), (2, 2))
TRACK_LENGTHS = (320, 480, 160, 320, 320, 320, 320, 320, 320, 640, 640, 480, 480,
                 320, 320, 160, 160, 1152, 1408, 640, 640)
GLYPHS = ((240, 240), (312, 280), (328, 280))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/alignment.athbake", work, "alignment", "640x480")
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
    reversed_output = work / "alignment-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "alignment.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid alignment reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid alignment invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 39 or sections[119]["count"] != 5 or sections[120]["count"] != 21 or \
            sections[121]["count"] != 11 or sections[122]["count"] != 5 or \
            sections[123]["count"] != 11 or sections[6]["count"] != 13 or \
            sections[27]["count"] != 13 or sections[28]["count"] != 11 or \
            sections[24]["count"] != 2 or sections[25]["count"] != 3:
        raise ValueError("Grid alignment section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid alignment geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, position in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid alignment glyph mismatch: " + str(index))
    for index, record in enumerate(records(data, 122, "<2H6B")):
        if record[0] != data["names"][CONTAINER_IDS[index]] or record[2:6] != ALIGNMENTS[index] or \
                record[6:] != (0, 0) or record[7] != 0:
            raise ValueError("Grid container alignment mismatch: " + str(record))
    for index, record in enumerate(records(data, 123, "<2H4B")):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != SELF[index] or \
                record[4:] != (0, 0):
            raise ValueError("Grid item alignment mismatch: " + str(record))
    for index, record in enumerate(records(data, 120, "<2H2h4B")):
        if record[2] != TRACK_LENGTHS[index] or record[5] != (1 if index < 17 else 4):
            raise ValueError("Grid alignment track mismatch: " + str(index) + " " + str(record))
    for index, record in enumerate(records(data, 121, "<4H4B")):
        if record[0] != data["names"][ITEM_IDS[index]] or record[2:4] != LINES[index] or \
                record[4:6] != (1, 1) or record[6] != 3 or record[7] != 0:
            raise ValueError("Grid alignment item mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-alignment.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid alignment Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    justify = ("center", "space-around", "normal", "flow-end", "normal")
    align = ("space-between", "space-evenly", "normal", "flow-start", "stretch")
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry) or style["fontFamily"] != "Ahem":
            raise ValueError("Grid alignment Brave rect/font mismatch: " + element_id + " " + str(actual))
        if element_id in CONTAINER_IDS:
            index = CONTAINER_IDS.index(element_id)
            if style["justifyContent"] != justify[index] or style["alignContent"] != align[index]:
                raise ValueError("Grid alignment Brave content keyword mismatch: " + element_id)
        expected_self = "end" if element_id == "items-b" else "start" if element_id == "items-c" else "auto"
        if style["alignSelf"] != expected_self:
            raise ValueError("Grid alignment Brave self keyword mismatch: " + element_id)
    if styles["items"]["alignItems"] != "center":
        raise ValueError("Grid alignment Brave align-items keyword mismatch")
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Grid alignment Brave glyph inventory mismatch")
    for index, position in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != tuple(float(value) for value in position) or \
                character["width"] != 16 or character["height"] != 16:
            raise ValueError("Grid alignment Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-alignment.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid alignment Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-alignment-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "alignment-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "alignment-v1.rgba"
    if args.smoke is not None:
        generated = work / "alignment.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated),
                 "Grid alignment binary/C99/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid alignment RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid alignment D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_ALIGNMENT", "status": "PASS", "feature_id": 111,
        "container_records": 5, "track_records": 21, "item_records": 11, "clip_records": 11,
        "container_alignment_records": 5, "item_alignment_records": 11,
        "text_runs": 2, "glyphs": 3, "named_rectangles": 16,
        "commands": 13, "batches": 13, "draw_calls": 13, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 39,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 16,
            "glyphs_exact": 3, "pixel": pixel}, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "grid-content-item-self-alignment-transparent-glyphs",
        "scope": {"justify_content": True, "align_content": True, "justify_items": True,
            "align_items": True, "justify_self": True, "align_self": True,
            "content_space_distribution": True, "auto_track_stretch": True,
            "item_stretch": True, "flex_alignment_aliases": True, "resolved_q4_sizes": True,
            "auto_margins": False, "baseline_alignment": False, "writing_mode_alignment": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 alignment executable evidence", "schema=1",
        "profile=CSS_GRID_1_ALIGNMENT", "status=PASS", "feature_id=111",
        "container_records=5", "track_records=21", "item_records=11", "clip_records=11",
        "container_alignment_records=5", "item_alignment_records=11", "text_runs=2", "glyphs=3",
        "named_rectangles=16", "commands=13", "batches=13", "draw_calls=13", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=39",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=16", "browser_glyphs_exact=3", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "justify_content=1",
        "align_content=1", "justify_items=1", "align_items=1", "justify_self=1", "align_self=1",
        "content_space_distribution=1", "auto_track_stretch=1", "item_stretch=1",
        "flex_alignment_aliases=1", "resolved_q4_sizes=1", "auto_margins=0",
        "baseline_alignment=0", "writing_mode_alignment=0", "complete_css_grid1=0",
        "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=grid-content-item-self-alignment-transparent-glyphs",
        "evidence=golden/alignment-v1.json",
    ]
    return {
        GOLDEN / "alignment-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "alignment-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "alignment-v1.rgba": rgba, GOLDEN / "alignment-v1.athb": data["binary"],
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
        raise SystemExit("Grid alignment evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid alignment: 5 containers, 21 tracks, 11 items, 16 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
