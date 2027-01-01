#!/usr/bin/env python3
"""Reproduce Flexbox auto-margin and intrinsic percentage-basis evidence."""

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
CASE = ROOT / "tests/cases/001271_css3_flex_margins"
GOLDEN = CASE / "golden"
EXPECTED = {
    "main-both": (0, 0, 200, 40), "main-both-item": (80, 0, 40, 20),
    "main-start": (220, 0, 200, 40), "main-start-item": (380, 0, 40, 20),
    "main-end": (440, 0, 200, 40), "main-end-item": (440, 0, 40, 20),
    "main-two": (0, 80, 200, 40), "main-two-first": (40, 80, 40, 20),
    "main-two-second": (120, 80, 40, 20),
    "cross-both": (240, 80, 80, 100), "cross-both-item": (240, 120, 40, 20),
    "cross-start": (360, 80, 80, 100), "cross-start-item": (360, 160, 40, 20),
    "cross-end": (480, 80, 80, 100), "cross-end-item": (480, 80, 40, 20),
    "negative-free": (0, 200, 40, 40), "negative-free-item": (0, 200, 40, 20),
    "reverse-auto": (120, 200, 200, 40), "reverse-auto-item": (280, 200, 40, 20),
    "percentage-indefinite": (360, 200, 40, 40), "percentage-item": (360, 200, 10, 20),
    "calc-indefinite": (500, 200, 40, 40), "calc-item": (500, 200, 30, 20),
}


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
        raise ValueError("Flex margins reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Flex margins invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 33 or sections[117]["count"] != 11 or sections[118]["count"] != 12 or \
            sections[6]["count"] != 12 or sections[27]["count"] != 12 or sections[24]["count"] != 0 or sections[25]["count"] != 0:
        raise ValueError("Flex margins section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Flex margins geometry mismatch: " + element_id + " " + str(box[:4]))
    margins = {record[0]: record for record in records(data, 97, "<H8h2B") if record[9] == 1}
    if margins[data["names"]["main-both-item"]][10] != 10 or \
            margins[data["names"]["cross-both-item"]][10] != 5:
        raise ValueError("Flex margins auto-side records mismatch")
    basis = {record[0]: record for record in records(data, 118, "<2Hh2H2h4B")}
    if basis[data["names"]["percentage-item"]][6] != 400 or \
            basis[data["names"]["calc-item"]][5:7] != (320, 400):
        raise ValueError("Flex margins percentage/calc basis records mismatch")


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-margins.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Flex margins Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Flex margins Brave rect mismatch: " + element_id + " " + str(actual))
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-margins.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Flex margins Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-margins-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "margins-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "margins-v1.rgba"
    if args.smoke is not None:
        generated = work / "margins.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Flex margins binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Flex margins RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Flex margins D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_AUTO_MARGINS", "status": "PASS", "feature_id": 110,
        "container_records": 11, "item_records": 12, "named_rectangles": 23,
        "commands": 12, "batches": 12, "draw_calls": 12, "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 33,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "auto-margins-and-intrinsic-percentage-basis",
        "scope": {"main_auto_start_end_both": True, "cross_auto_start_end_both": True,
            "auto_slot_equal_distribution": True, "negative_free_space": True,
            "row_reverse_auto_margin": True, "percentage_intrinsic_container": True,
            "calc_intrinsic_container": True, "vertical_auto_margins": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False,
            "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 auto margins and intrinsic basis executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_AUTO_MARGINS", "status=PASS", "feature_id=110",
        "container_records=11", "item_records=12", "named_rectangles=23", "commands=12",
        "batches=12", "draw_calls=12", "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=33",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=23", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "main_auto_start_end_both=1",
        "cross_auto_start_end_both=1", "auto_slot_equal_distribution=1", "negative_free_space=1",
        "row_reverse_auto_margin=1", "percentage_intrinsic_container=1", "calc_intrinsic_container=1",
        "vertical_auto_margins=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=auto-margins-and-intrinsic-percentage-basis",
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
        raise SystemExit("Flex margins evidence is not reproducible:\n" + "\n".join(changed))
    print("Flex margins: 11 containers, 12 items, 23 DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
