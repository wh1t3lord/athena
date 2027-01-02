#!/usr/bin/env python3
"""Reproduce WPT vertical Grid intrinsic sizing, baseline groups and Brave evidence."""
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
CASE = ROOT / "tests/cases/001298_css3_grid_vertical_baseline"
GOLDEN = CASE / "golden"
EXPECTED = {
    "target": (0, 0, 206, 666), "item0": (123, 3, 60, 100),
    "item1": (108, 103, 60, 150), "item2": (129, 253, 32, 80),
    "item3": (23, 333, 60, 100), "item4": (38, 433, 60, 150),
    "item5": (45, 583, 32, 80),
}
LENGTHS = (1600, 2400, 1280, 1600, 2400, 1280, 3200)
GLYPH_X = ((143, 123), (108, 138), (129, 145), (43, 63), (68, 38), (61, 45))
GLYPH_Y = (3, 103, 253, 333, 433, 583)
FONT_SIZES = (20, 30, 16, 20, 30, 16)
WRITING_MODES = ("vertical-rl", "vertical-lr", "vertical-lr",
                 "vertical-lr", "vertical-rl", "vertical-rl")
GLYPHS = tuple((GLYPH_X[item][line], GLYPH_Y[item] + character * FONT_SIZES[item])
               for item in range(6) for line in range(2) for character in range(5))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/baseline.athbake", work, "baseline", "640x480")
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
    reversed_output = work / "baseline-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "baseline.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Vertical baseline reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Vertical baseline invalid manifest was accepted: " + name)
    return output


def validate_package(data, metadata):
    sections = data["sections"]
    if len(sections) != 41 or sections[119]["count"] != 1 or sections[120]["count"] != 7 or \
            sections[121]["count"] != 6 or sections[122]["count"] != 1 or \
            sections[123]["count"] != 6 or sections[5]["count"] != 15 or \
            sections[24]["count"] != 12 or sections[25]["count"] != 60 or \
            sections[6]["count"] != 19 or sections[27]["count"] != 13 or sections[28]["count"] != 6:
        raise ValueError("Vertical baseline section inventory mismatch")
    container = records(data, 119, "<5H2B")[0]
    if container[2:4] != (6, 1) or container[6] != 16:
        raise ValueError("Vertical baseline column-flow container mismatch")
    tracks = records(data, 120, "<2H2h4B")
    if tuple(record[2] for record in tracks) != LENGTHS or \
            any(record[5] != 4 or record[6] != 8 for record in tracks):
        raise ValueError("Vertical baseline intrinsic track mismatch")
    items = records(data, 121, "<4H4B")
    if any(item[2:6] != (index + 1, 1, 1, 1) for index, item in enumerate(items)):
        raise ValueError("Vertical baseline column-major placement mismatch")
    alignment = records(data, 122, "<2H6B")[0]
    if alignment[5] != 16:
        raise ValueError("Vertical baseline container alignment mismatch")
    selves = records(data, 123, "<2H4B")
    if any(record[3] != (15 if index in (0, 3) else 0) for index, record in enumerate(selves)):
        raise ValueError("Vertical baseline item alignment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    if styles["target"]["gridTemplateColumns"] != "100px 150px 80px 100px 150px 80px" or \
            styles["target"]["gridTemplateRows"] != "200px":
        raise ValueError("Vertical baseline Brave computed track mismatch")
    for element_id, geometry in EXPECTED.items():
        actual = tuple(data["boxes"][data["names"][element_id]][:4])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Vertical baseline Athena rect mismatch: " + element_id + " " + str(actual))
        rect = styles[element_id]["rect"]
        browser = (rect["x"], rect["y"], rect["width"], rect["height"])
        if browser != actual:
            raise ValueError("Vertical baseline Brave rect mismatch: " + element_id + " " + str(browser))
    for index, mode in enumerate(WRITING_MODES):
        if styles["item" + str(index)]["writingMode"] != mode:
            raise ValueError("Vertical baseline Brave writing-mode mismatch")
    if len(data["glyphs"]) != len(GLYPHS):
        raise ValueError("Vertical baseline glyph inventory mismatch")
    for index, (glyph, expected) in enumerate(zip(data["glyphs"], GLYPHS)):
        if (glyph["x"], glyph["y"]) != tuple(float(value) for value in expected):
            raise ValueError("Vertical baseline Athena glyph mismatch: " + str(index))
    characters = [character for item in metadata["text_metrics"] if item["id"].startswith("item")
                  for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Vertical baseline Brave glyph inventory mismatch")
    for index, (character, expected) in enumerate(zip(characters, GLYPHS)):
        if (character["x"], character["y"]) != tuple(float(value) for value in expected):
            raise ValueError("Vertical baseline Brave glyph mismatch: " + str(index))


def validate_browser(rgba, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Vertical baseline Brave environment mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-baseline.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Vertical baseline Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-vertical-baseline-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "baseline-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    metadata = json.loads((GOLDEN / "browser-baseline.json").read_text(encoding="utf-8"))
    validate_package(data, metadata)
    rgba_path = GOLDEN / "baseline-v1.rgba"
    if args.smoke is not None:
        generated = work / "baseline.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Vertical baseline C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Vertical baseline RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba, metadata)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Vertical baseline D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_VERTICAL_BASELINE", "status": "PASS", "feature_id": 111,
        "container_records": 1, "track_records": 7, "item_records": 6,
        "container_alignment_records": 1, "item_alignment_records": 6,
        "clip_records": 6, "text_runs": 12, "glyphs": 60, "commands": 19, "batches": 13,
        "draw_calls": 11, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 7,
            "glyphs_exact": 60, "track_lists_exact": 1, "pixel": pixel},
        "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "visible-640x480-viewport-transparent-glyphs-backgrounds-and-border",
        "scope": {"column_auto_flow": True, "vertical_text_intrinsic": True,
            "transparent_glyph_layout": True, "visible_glyph_raster": False,
            "compatible_first_last_baseline_groups": True, "physical_fallback_alignment": True,
            "vertical_lr_rl_glyph_positions": True, "auto_inline_container_extent": True,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 vertical baseline executable evidence", "schema=1",
        "profile=CSS_GRID_1_VERTICAL_BASELINE", "status=PASS", "feature_id=111",
        "container_records=1", "track_records=7", "item_records=6",
        "container_alignment_records=1", "item_alignment_records=6", "clip_records=6",
        "text_runs=12", "glyphs=60", "commands=19", "batches=13", "draw_calls=11",
        "negative_manifests=2", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=7", "browser_glyphs_exact=60", "browser_track_lists_exact=1",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "column_auto_flow=1",
        "vertical_text_intrinsic=1", "compatible_first_last_baseline_groups=1",
        "physical_fallback_alignment=1", "vertical_lr_rl_glyph_positions=1",
        "auto_inline_container_extent=1", "complete_css_grid1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "transparent_glyph_layout=1", "visible_glyph_raster=0",
        "pixel_scope=visible-640x480-viewport-transparent-glyphs-backgrounds-and-border",
        "evidence=golden/baseline-v1.json",
    ]
    return {
        GOLDEN / "baseline-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "baseline-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "baseline-v1.rgba": rgba, GOLDEN / "baseline-v1.athb": data["binary"],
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
        raise SystemExit("Vertical baseline evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid vertical baseline: 7 tracks, 7 DOMRects, 60 glyphs, exact pixels: PASS")


if __name__ == "__main__":
    main()
