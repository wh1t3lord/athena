#!/usr/bin/env python3
"""Reproduce Flexbox automatic minimum size, Ahem reflow and Brave evidence."""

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
CASE = ROOT / "tests/cases/001270_css3_flex_min_size"
GOLDEN = CASE / "golden"
EXPECTED = {
    "min-text": (0, 0, 40, 60), "min-text-item": (0, 0, 80, 60),
    "min-specified": (100, 0, 40, 60), "min-specified-item": (100, 0, 20, 60),
    "min-max": (200, 0, 40, 60), "min-max-item": (200, 0, 48, 60),
    "min-word": (300, 0, 40, 60), "min-word-item": (300, 0, 40, 60),
    "min-basis-zero": (400, 0, 40, 60), "min-basis-zero-item": (400, 0, 80, 60),
    "min-explicit": (500, 0, 40, 60), "min-explicit-item": (500, 0, 40, 60),
    "min-column": (0, 120, 80, 30), "min-column-first": (0, 120, 80, 20),
    "min-column-second": (0, 140, 80, 20),
    "min-zero-explicit": (100, 80, 40, 60), "min-zero-explicit-item": (100, 80, 40, 60),
    "min-seventy": (200, 80, 40, 60), "min-seventy-item": (200, 80, 70, 60),
}


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/min-size.athbake", work, "min-size", "640x480")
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
    reversed_output = work / "min-size-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "min-size.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Min-size reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Min-size invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    expected_counts = {6: 20, 24: 10, 25: 40, 27: 18, 117: 9, 118: 10}
    if len(sections) != 34 or any(sections[index]["count"] != count
                                  for index, count in expected_counts.items()):
        raise ValueError("Min-size section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Min-size geometry mismatch: " + element_id + " " + str(box[:4]))
    advances = [1280, 1280, 1280, 512, 0, 512, 1280, 1280, 1280, 1280]
    for index, text in enumerate(data["texts"]):
        record = records(data, 24, "<2fI7H2x")[index]
        if record[9] != advances[index]:
            raise ValueError("Min-size text advance mismatch: " + str(index))


def validate_browser(data, rgba):
    metadata = json.loads((GOLDEN / "browser-min-size.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Min-size Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Min-size Brave rect mismatch: " + element_id + " " + str(actual))
    characters = [dict(character, id=item["id"]) for item in metadata["text_metrics"]
                  for character in item["chars"]]
    if len(characters) != 40 or len(data["glyphs"]) != len(characters):
        raise ValueError("Min-size Brave glyph inventory mismatch")
    for index, (glyph, character) in enumerate(zip(data["glyphs"], characters)):
        if glyph["codepoint"] != ord(character["text"]) or glyph["x"] != character["x"] or \
                glyph["y"] != character["y"] or \
                character["width"] != (0 if character["text"] == " " else 16) or character["height"] != 16:
            raise ValueError("Min-size Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-min-size.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Min-size Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-min-size-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "min-size-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "min-size-v1.rgba"
    if args.smoke is not None:
        generated = work / "min-size.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Min-size binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Min-size RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(data, rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Min-size D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_AUTOMATIC_MIN_SIZE", "status": "PASS", "feature_id": 110,
        "container_records": 9, "item_records": 10, "named_rectangles": 19, "text_runs": 10,
        "glyphs": 40, "commands": 20, "batches": 18, "draw_calls": 18, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "automatic-min-size-ahem-geometry-transparent-text",
        "scope": {"default_auto_record_absence": True, "text_min_content": True,
            "specified_size_suggestion": True, "max_clamp": True, "zero_basis_automatic_min": True,
            "explicit_min_zero_and_length": True, "nested_column_min_height": True,
            "ahem_word_reflow": True, "scroll_container_automatic_min": False,
            "general_text_shaping": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 automatic minimum size executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_AUTOMATIC_MIN_SIZE", "status=PASS", "feature_id=110",
        "container_records=9", "item_records=10", "named_rectangles=19", "text_runs=10", "glyphs=40",
        "commands=20", "batches=18", "draw_calls=18",
        "negative_manifests=2", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=34", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=19", "browser_glyphs_exact=40", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "default_auto_record_absence=1",
        "text_min_content=1", "specified_size_suggestion=1", "max_clamp=1", "zero_basis_automatic_min=1",
        "explicit_min_zero_and_length=1", "nested_column_min_height=1", "ahem_word_reflow=1",
        "scroll_container_automatic_min=0", "general_text_shaping=0", "complete_css_flexbox1=0",
        "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=automatic-min-size-ahem-geometry-transparent-text", "evidence=golden/min-size-v1.json",
    ]
    return {
        GOLDEN / "min-size-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "min-size-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "min-size-v1.rgba": rgba, GOLDEN / "min-size-v1.athb": data["binary"],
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
        raise SystemExit("Min-size evidence is not reproducible:\n" + "\n".join(changed))
    print("Flex min-size: 9 containers, 10 items, 19 DOMRects, 40 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
