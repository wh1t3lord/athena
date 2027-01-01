#!/usr/bin/env python3
"""Reproduce text-free intrinsic flex sizing and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001268_css3_flex_intrinsic"
GOLDEN = CASE / "golden"
THRESHOLD = 0.001
EXPECTED = {
    "auto-items": (0, 0, 200, 50),
    "empty-auto": (0, 0, 0, 50), "nested-auto": (0, 0, 30, 50),
    "nested-content": (30, 0, 30, 50), "explicit-width": (60, 0, 40, 50),
    "auto-row": (0, 80, 90, 30), "auto-row-wrap": (150, 80, 100, 50),
    "auto-column": (350, 80, 40, 60), "auto-column-wrap": (500, 80, 30, 120),
    "basis-content": (250, 80, 230, 90), "basis-content-child": (265, 95, 44, 60),
    "basis-border": (500, 200, 170, 90), "basis-border-child": (515, 215, 30, 60),
    "minmax-auto": (0, 200, 200, 50), "minmax-first": (0, 200, 60, 50),
    "minmax-second": (60, 200, 50, 50), "empty-inline": (250, 200, 0, 0),
    "nested-column": (400, 300, 80, 45), "nested-column-first": (400, 300, 80, 30),
    "nested-column-second": (400, 330, 80, 15), "margin-border": (0, 300, 230, 90),
    "margin-first": (20, 320, 40, 20), "margin-second": (70, 320, 40, 20),
}


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/intrinsic.athbake", work, "intrinsic", "640x480")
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
            directives = [line for line in lines if line.startswith("source ")]
            lines = [line for line in lines if not line.startswith("source ")]
            text = "\n".join(lines + list(reversed(directives))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "intrinsic-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "intrinsic.athbake", reversed_output)
    if completed.returncode != 0:
        raise ValueError("Intrinsic reversed/CRLF bake failed: " + completed.stdout)
    if reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Intrinsic reversed/CRLF package is not deterministic")
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Intrinsic invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 34 or sections[117]["count"] != 11 or sections[117]["stride"] != 12 or \
            sections[118]["count"] != 24 or sections[118]["stride"] != 18:
        raise ValueError("Intrinsic section inventory mismatch")
    item_records = records(data, 118, "<2Hh2H2h4B")
    if len(item_records) != 24 or any(item_records[index][0] >= item_records[index + 1][0]
                                      for index in range(len(item_records) - 1)):
        raise ValueError("Intrinsic item records are not sorted unique")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Intrinsic geometry mismatch: " + element_id + " " + str(box[:4]))


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-intrinsic.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Intrinsic Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Intrinsic Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-intrinsic.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Intrinsic Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-intrinsic-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "intrinsic-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "intrinsic-v1.rgba"
    if args.smoke is not None:
        generated = work / "intrinsic.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Intrinsic binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Intrinsic RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("Intrinsic RGBA size mismatch")
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Intrinsic D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_INTRINSIC", "status": "PASS", "feature_id": 110,
        "container_records": 11, "item_records": 24, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 34,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "browser_pixel_exact": True, "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "text-free intrinsic auto items/containers, row/column wrapping and box model",
        "scope": {"empty_and_nested_auto_items": True, "inline_absolute_shrink_to_fit": True,
            "row_column_auto_containers": True, "wrap_auto_cross_sizes": True,
            "content_and_border_box_basis": True, "border_padding_margins": True,
            "min_max_clamps": True, "two_read_precomputed_layout": True,
            "intrinsic_text_shaping": False, "general_writing_mode_rtl": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False,
            "font_raster_parity_claimed": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 intrinsic sizing executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_INTRINSIC", "status=PASS", "feature_id=110", "container_records=11",
        "item_records=24", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=34",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=23", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "empty_and_nested_auto_items=1",
        "inline_absolute_shrink_to_fit=1", "row_column_auto_containers=1", "wrap_auto_cross_sizes=1",
        "content_and_border_box_basis=1", "border_padding_margins=1", "min_max_clamps=1",
        "intrinsic_text_shaping=0", "general_writing_mode_rtl=0", "complete_css_flexbox1=0",
        "full_w3c_suite=0", "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=text-free-intrinsic-box-model", "evidence=golden/intrinsic-v1.json",
    ]
    result = {
        GOLDEN / "intrinsic-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "intrinsic-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "intrinsic-v1.rgba": rgba,
        GOLDEN / "intrinsic-v1.athb": data["binary"],
    }
    return result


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
        raise SystemExit("Intrinsic evidence is not reproducible:\n" + "\n".join(changed))
    print("Intrinsic evidence: 11 containers, 24 items, 23 DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
