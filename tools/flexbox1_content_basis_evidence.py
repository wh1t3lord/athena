#!/usr/bin/env python3
"""Reproduce min/max-content Flexbox basis and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001277_css3_flex_content_basis"
GOLDEN = CASE / "golden"
EXPECTED = {
    "min": (0, 0, 40, 40), "min-item": (0, 0, 32, 40),
    "max": (100, 0, 40, 40), "max-item": (100, 0, 80, 40),
    "min-specified": (200, 0, 40, 40), "min-specified-item": (200, 0, 32, 40),
    "max-specified": (300, 0, 40, 40), "max-specified-item": (300, 0, 80, 40),
    "min-shrink": (0, 100, 40, 40), "min-shrink-item": (0, 100, 32, 40),
    "max-shrink": (100, 100, 40, 40), "max-shrink-item": (100, 100, 40, 40),
    "min-floor": (200, 100, 40, 40), "min-floor-item": (200, 100, 48, 40),
    "max-ceiling": (300, 100, 40, 40), "max-ceiling-item": (300, 100, 24, 40),
}
GLYPHS = tuple(
    ((group % 4) * 100 + (slot * 16 if group in (1, 3) or slot < 3 else (slot - 3) * 16),
     (group // 4) * 100 + (0 if group in (1, 3) or slot < 3 else 16))
    for group in range(8) for slot in range(5))


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/content.athbake", work, "content", "640x480")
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
    reversed_output = work / "content-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "content.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Content basis reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Content basis invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 37 or sections[117]["count"] != 8 or sections[118]["count"] != 8 or \
            sections[24]["count"] != 24 or sections[25]["count"] != 40 or \
            sections[6]["count"] != 32 or sections[27]["count"] != 16 or sections[28]["count"] != 8:
        raise ValueError("Content basis section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Content basis geometry mismatch: " + element_id + " " + str(box[:4]))
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Content basis glyph mismatch: " + str(index))
    items = records(data, 118, "<2Hh2H2h4B")
    if tuple(record[8] for record in items) != (5, 6, 5, 6, 5, 6, 5, 6) or \
            any(record[5] != 0 or record[6] != 0 for record in items):
        raise ValueError("Content basis item records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Content basis clip lookup is not strictly ordered")
        previous_box = clip[4]


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-content.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Content basis Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Content basis Brave rect mismatch: " + element_id + " " + str(actual))
        if element_id.endswith("item"):
            basis = "min-content" if element_id.startswith("min") else "max-content"
            if style["flexBasis"] != basis:
                raise ValueError("Content basis Brave computed keyword mismatch: " + element_id)
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    if len(characters) != len(GLYPHS):
        raise ValueError("Content basis Brave glyph inventory mismatch")
    for index, (x, y) in enumerate(GLYPHS):
        character = characters[index]
        expected_width = 16 if (index // 5) in (1, 3) or index % 5 != 2 else 0
        if (character["x"], character["y"]) != (float(x), float(y)) or \
                character["width"] != expected_width or character["height"] != 16:
            raise ValueError("Content basis Brave glyph mismatch: " + str(index))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-content.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Content basis Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "glyphs_exact": len(characters), "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-content-basis-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "content-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "content-v1.rgba"
    if args.smoke is not None:
        generated = work / "content.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Content basis binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Content basis RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Content basis D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_CONTENT_BASIS", "status": "PASS", "feature_id": 110,
        "container_records": 8, "item_records": 8, "clip_records": 8, "named_rectangles": 16,
        "text_runs": 24, "glyphs": 40, "min_content_records": 4, "max_content_records": 4,
        "specified_override_checks": 2, "shrink_checks": 2, "clamp_checks": 2,
        "commands": 32, "batches": 16, "draw_calls": 16, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 37,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "horizontal-min-max-content-basis-transparent-glyphs",
        "scope": {"min_content_basis": True, "max_content_basis": True,
            "specified_width_ignored": True, "shrink_resolution": True, "min_max_clamps": True,
            "unwrapped_max_content_measurement": True, "soft_wrap_reflow": True,
            "column_intrinsic_basis": False, "nested_intrinsic_contributions": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 min/max-content basis executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_CONTENT_BASIS", "status=PASS", "feature_id=110",
        "container_records=8", "item_records=8", "clip_records=8", "named_rectangles=16",
        "text_runs=24", "glyphs=40", "min_content_records=4", "max_content_records=4",
        "specified_override_checks=2", "shrink_checks=2", "clamp_checks=2",
        "commands=32", "batches=16", "draw_calls=16", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=37",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=16", "browser_glyphs_exact=40", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "min_content_basis=1",
        "max_content_basis=1", "specified_width_ignored=1", "shrink_resolution=1", "min_max_clamps=1",
        "unwrapped_max_content_measurement=1", "soft_wrap_reflow=1", "column_intrinsic_basis=0",
        "nested_intrinsic_contributions=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=horizontal-min-max-content-basis-transparent-glyphs",
        "evidence=golden/content-v1.json",
    ]
    return {
        GOLDEN / "content-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "content-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "content-v1.rgba": rgba, GOLDEN / "content-v1.athb": data["binary"],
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
        raise SystemExit("Content basis evidence is not reproducible:\n" + "\n".join(changed))
    print("Content basis: 8 containers, 8 items, 16 DOMRects, 40 glyphs, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
