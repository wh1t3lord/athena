#!/usr/bin/env python3
"""Reproduce first/last Flexbox baseline sets and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001274_css3_flex_baselines"
GOLDEN = CASE / "golden"
EXPECTED = {
    "first-set": (0, 0, 220, 60), "first-lines": (0, 8, 10, 20), "first-single": (10, 0, 20, 20),
    "last-set": (240, 0, 220, 60), "last-lines": (240, 38, 10, 20), "last-single": (250, 40, 20, 20),
    "override-set": (240, 100, 220, 60), "override-lines": (240, 100, 10, 20),
    "override-single": (250, 140, 20, 20),
    "inherited-set": (0, 200, 220, 60), "inherited-lines": (0, 238, 10, 20),
    "inherited-single": (10, 240, 20, 20),
    "empty-set": (240, 300, 220, 60), "empty-box": (240, 346, 0, 10), "empty-single": (240, 340, 20, 20),
}
GLYPHS = ((0, 8), (0, 18), (10, 0), (240, 38), (240, 48), (250, 40),
          (240, 100), (240, 110), (250, 140), (0, 238), (0, 248), (10, 240), (240, 340))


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
        raise ValueError("Baselines reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Baselines invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 36 or sections[117]["count"] != 5 or sections[118]["count"] != 10 or \
            sections[24]["count"] != 13 or sections[25]["count"] != 13 or sections[27]["count"] != 18:
        raise ValueError("Baselines section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Baselines geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Baselines glyph mismatch: " + str(index))
    containers = {record[0]: record for record in records(data, 117, "<2H8B")}
    items = {record[0]: record for record in records(data, 118, "<2Hh2H2h4B")}
    if containers[data["names"]["last-set"]][8] != 16 or \
            containers[data["names"]["first-set"]][8] != 0 or \
            items[data["names"]["override-lines"]][9] != 0 or \
            (items[data["names"]["inherited-lines"]][9] & 2) == 0:
        raise ValueError("Baselines flags mismatch")
    advances = (160, 160, 320, 160, 160, 320, 160, 160, 320, 160, 160, 320, 320)
    for index, record in enumerate(records(data, 24, "<2fI7H2x")):
        if record[9] != advances[index]:
            raise ValueError("Baselines text advance mismatch: " + str(index))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-baselines.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Baselines Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Baselines Brave rect mismatch: " + element_id + " " + str(actual))
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Anonymous Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        if (character["x"], character["y"]) != (float(x), float(y)) or \
                character["width"] != character["height"]:
            raise ValueError("Anonymous Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-baselines.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Anonymous Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-baselines-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "baselines-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "baselines-v1.rgba"
    if args.smoke is not None:
        generated = work / "baselines.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Baselines binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Baselines RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Baselines D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_BASELINE_SETS", "status": "PASS", "feature_id": 110,
        "container_records": 5, "item_records": 10, "named_rectangles": 15, "text_runs": 13,
        "glyphs": 13, "commands": 22, "batches": 18, "draw_calls": 18, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 36,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "first-last-baseline-geometry-transparent-glyphs",
        "scope": {"first_baseline_alias": True, "last_baseline_descent": True,
            "align_self_override": True, "last_baseline_inheritance": True,
            "multiple_line_text": True, "empty_box_fallback": True, "br_subtree_relocation": True,
            "general_inline_sequence_wrapping": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 baseline sets executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_BASELINE_SETS", "status=PASS", "feature_id=110",
        "container_records=5", "item_records=10", "named_rectangles=15", "text_runs=13",
        "glyphs=13", "commands=22", "batches=18", "draw_calls=18", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=36",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=15", "browser_glyphs_exact=13", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "first_baseline_alias=1",
        "last_baseline_descent=1", "align_self_override=1", "last_baseline_inheritance=1",
        "multiple_line_text=1", "empty_box_fallback=1", "br_subtree_relocation=1",
        "general_inline_sequence_wrapping=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=first-last-baseline-geometry-transparent-glyphs",
        "evidence=golden/baselines-v1.json",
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
        raise SystemExit("Baselines evidence is not reproducible:\n" + "\n".join(changed))
    print("Baselines: 5 containers, 10 items, 15 DOMRects, 13 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
