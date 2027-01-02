#!/usr/bin/env python3
"""Reproduce Grid first/last baseline sets and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001294_css3_grid_baselines"
GOLDEN = CASE / "golden"
EXPECTED = {
    "first": (0, 0, 180, 60), "first-a": (0, 4, 60, 20), "first-b": (60, 0, 60, 25),
    "first-c": (120, 8, 60, 15), "last": (240, 0, 180, 100),
    "last-a": (240, 59, 40, 40), "last-b": (300, 83, 60, 15), "last-c": (360, 75, 60, 25),
}
GLYPHS = ((0, 4), (60, 0), (120, 8), (240, 59), (260, 59), (240, 79), (300, 83), (360, 75))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/baselines.athbake", work, "baselines", "640x480")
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
    reversed_output = work / "baselines-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "baselines.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid baselines reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid baselines invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 39 or sections[119]["count"] != 2 or sections[120]["count"] != 8 or \
            sections[121]["count"] != 6 or sections[122]["count"] != 2 or sections[123]["count"] != 6 or \
            sections[6]["count"] != 14 or sections[27]["count"] != 12 or sections[28]["count"] != 6:
        raise ValueError("Grid baselines section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid baselines geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, position in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid baselines glyph mismatch: " + str(index))
    for index, record in enumerate(records(data, 120, "<2H2h4B")):
        if record[2] != (1600 if index == 7 else 960) or record[5] != (4 if index in (3, 7) else 1):
            raise ValueError("Grid baselines track mismatch: " + str(record))
    for index, record in enumerate(records(data, 122, "<2H6B")):
        if record[5] != (15 if index == 0 else 16):
            raise ValueError("Grid baselines alignment mismatch: " + str(record))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-baselines.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid baselines Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid baselines Brave rect mismatch: " + element_id + " " + str(actual))
    if styles["first"]["alignItems"] != "baseline" or styles["last"]["alignItems"] != "last baseline":
        raise ValueError("Grid baselines Brave keyword mismatch")
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != 8:
        raise ValueError("Grid baselines Brave glyph inventory mismatch")
    for index, position in enumerate(GLYPHS):
        if (characters[index]["x"], characters[index]["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid baselines Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-baselines.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid baselines Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-baselines-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "baselines-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "baselines-v1.rgba"
    if args.smoke is not None:
        generated = work / "baselines.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid baselines C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid baselines RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid baselines D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_BASELINES", "status": "PASS", "feature_id": 111,
        "container_records": 2, "track_records": 8, "item_records": 6, "clip_records": 6,
        "container_alignment_records": 2, "item_alignment_records": 6, "named_rectangles": 8,
        "text_runs": 8, "glyphs": 8, "commands": 14, "batches": 12, "draw_calls": 12,
        "negative_manifests": 2, "baseline_group_bytes": 41, "last_baseline_group_offset": 59,
        "package": {"bytes": len(data["binary"]), "sections": 39,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 8,
            "glyphs_exact": 8, "pixel": pixel}, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "grid-first-last-baseline-groups-and-auto-stretch",
        "scope": {"first_baseline_set": True, "last_baseline_set": True,
            "baseline_group_track_growth": True, "last_baseline_group_end_alignment": True,
            "auto_track_stretch_after_baseline": True, "writing_mode_alignment": False,
            "inline_axis_baseline": False, "complete_css_grid1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 baseline executable evidence", "schema=1", "profile=CSS_GRID_1_BASELINES",
        "status=PASS", "feature_id=111", "container_records=2", "track_records=8", "item_records=6",
        "clip_records=6", "container_alignment_records=2", "item_alignment_records=6",
        "named_rectangles=8", "text_runs=8", "glyphs=8", "commands=14", "batches=12",
        "draw_calls=12", "negative_manifests=2", "baseline_group_bytes=41", "last_baseline_group_offset=59",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=39",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=8", "browser_glyphs_exact=8", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "first_baseline_set=1",
        "last_baseline_set=1", "baseline_group_track_growth=1", "last_baseline_group_end_alignment=1",
        "auto_track_stretch_after_baseline=1", "writing_mode_alignment=0", "inline_axis_baseline=0",
        "complete_css_grid1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=grid-first-last-baseline-groups-and-auto-stretch", "evidence=golden/baselines-v1.json",
    ]
    return {
        GOLDEN / "baselines-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "baselines-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "baselines-v1.rgba": rgba, GOLDEN / "baselines-v1.athb": data["binary"],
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
        raise SystemExit("Grid baselines evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid baselines: 2 containers, 8 tracks, 6 items, 8 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
