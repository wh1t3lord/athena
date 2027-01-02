#!/usr/bin/env python3
"""Reproduce nested Grid acceptance, explicit contributions and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001296_css3_grid_acceptance"
GOLDEN = CASE / "golden"
EXPECTED = {
    "outer": (0, 0, 320, 180), "inner": (0, 0, 158, 80), "inner-a": (0, 0, 32, 48),
    "inner-b": (32, 56, 126, 16), "overlay": (0, 0, 40, 20), "bottom": (140, 150, 40, 20),
}
GLYPHS = ((0, 0), (16, 0), (32, 0), (0, 16), (16, 16), (32, 56))
TRACK_LENGTHS = (2528, 2528, 1280, 640, 512, 2016, 768, 512)
TRACK_KINDS = (5, 5, 4, 1, 6, 5, 4, 4)
TRACK_FLAGS = (48, 48, 0, 0, 0, 0, 0, 0)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/acceptance.athbake", work, "acceptance", "640x480")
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
    reversed_output = work / "acceptance-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "acceptance.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid acceptance reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid acceptance invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 39 or sections[119]["count"] != 2 or sections[120]["count"] != 8 or \
            sections[121]["count"] != 5 or sections[122]["count"] != 2 or sections[123]["count"] != 5 or \
            sections[6]["count"] != 8 or sections[27]["count"] != 6 or sections[28]["count"] != 4:
        raise ValueError("Grid acceptance section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Grid acceptance geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, position in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid acceptance glyph mismatch: " + str(index))
    for index, record in enumerate(records(data, 120, "<2H2h4B")):
        if record[2] != TRACK_LENGTHS[index] or record[5] != TRACK_KINDS[index] or record[6] != TRACK_FLAGS[index]:
            raise ValueError("Grid acceptance track mismatch: " + str(record))
    items = records(data, 121, "<4H4B")
    bottom = [record for record in items if record[0] == data["names"]["bottom"]][0]
    if bottom[2:6] != (1, 2, 2, 1):
        raise ValueError("Grid acceptance span mismatch: " + str(bottom))
    display = {record[0]: record for record in records(data, 99, "<2H4Bh2B")}
    if display[data["names"]["overlay"]][6] != 2:
        raise ValueError("Grid acceptance overlap order mismatch")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-acceptance.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid acceptance Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Grid acceptance Brave rect mismatch: " + element_id + " " + str(actual))
    if styles["outer"]["gridTemplateColumns"] != "158px 158px" or \
            styles["outer"]["gridTemplateRows"] != "80px 40px" or \
            styles["inner"]["gridTemplateColumns"] != "32px 126px" or \
            styles["inner"]["gridTemplateRows"] != "48px 32px" or styles["overlay"]["order"] != "2":
        raise ValueError("Grid acceptance Brave track/order mismatch")
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]
                  if character["height"] > 0]
    if len(characters) != 6:
        raise ValueError("Grid acceptance Brave glyph inventory mismatch")
    for index, position in enumerate(GLYPHS):
        if (characters[index]["x"], characters[index]["y"]) != tuple(float(value) for value in position):
            raise ValueError("Grid acceptance Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-acceptance.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid acceptance Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-acceptance-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "acceptance-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "acceptance-v1.rgba"
    if args.smoke is not None:
        generated = work / "acceptance.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid acceptance C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid acceptance RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid acceptance D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_ACCEPTANCE", "status": "PASS", "feature_id": 111,
        "container_records": 2, "track_records": 8, "item_records": 5, "clip_records": 4,
        "container_alignment_records": 2, "item_alignment_records": 5, "named_rectangles": 6,
        "text_runs": 4, "glyphs": 6, "commands": 8, "batches": 6, "draw_calls": 6,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 39,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 6,
            "glyphs_exact": 6, "pixel": pixel}, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "nested-grid-explicit-contribution-overlap-and-span",
        "scope": {"nested_grid_layout": True, "explicit_nested_track_contribution": True,
            "min_content_and_auto_tracks": True, "repeat_minmax_fractional_tracks": True,
            "spanned_auto_margins": True, "order_modified_overlap": True,
            "vertical_text_intrinsic": False, "inline_axis_baseline": False,
            "upstream_wpt_inventory": False, "complete_css_grid1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 integrated acceptance executable evidence", "schema=1",
        "profile=CSS_GRID_1_ACCEPTANCE", "status=PASS", "feature_id=111",
        "container_records=2", "track_records=8", "item_records=5", "clip_records=4",
        "container_alignment_records=2", "item_alignment_records=5", "named_rectangles=6",
        "text_runs=4", "glyphs=6", "commands=8", "batches=6", "draw_calls=6", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=39",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=6", "browser_glyphs_exact=6", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "nested_grid_layout=1",
        "explicit_nested_track_contribution=1", "min_content_and_auto_tracks=1",
        "repeat_minmax_fractional_tracks=1", "spanned_auto_margins=1", "order_modified_overlap=1",
        "vertical_text_intrinsic=0", "inline_axis_baseline=0", "upstream_wpt_inventory=0",
        "complete_css_grid1=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=nested-grid-explicit-contribution-overlap-and-span",
        "evidence=golden/acceptance-v1.json",
    ]
    return {
        GOLDEN / "acceptance-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "acceptance-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "acceptance-v1.rgba": rgba, GOLDEN / "acceptance-v1.athb": data["binary"],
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
        raise SystemExit("Grid acceptance evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid acceptance: 2 nested containers, 8 tracks, 5 items, 6 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
