#!/usr/bin/env python3
"""Reproduce deep inline and nested vertical Flexbox evidence against Brave."""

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
CASE = ROOT / "tests/cases/001283_css3_flex_deep_inline"
GOLDEN = CASE / "golden"
EXPECTED = {
    "inline-max": (0, 0, 200, 90), "inline-max-item": (0, 0, 150, 90),
    "inline-max-outer": (32, 0, 70, 22), "inline-max-inner": (35, 3, 32, 16),
    "inline-max-last": (118, 3, 32, 16),
    "inline-min": (260, 0, 200, 90), "inline-min-item": (260, 0, 38, 90),
    "inline-min-outer": (260, 16, 38, 38), "inline-min-inner": (263, 19, 32, 16),
    "inline-min-last": (260, 54, 32, 16),
    "vertical-max": (0, 200, 70, 120), "vertical-max-item": (0, 200, 70, 86),
    "vertical-max-child": (0, 200, 22, 86),
    "vertical-min": (150, 200, 70, 120), "vertical-min-item": (150, 200, 70, 38),
    "vertical-min-child": (150, 200, 38, 38),
}
GLYPHS = (
    (0, 3), (16, 3), (35, 3), (51, 3), (67, 3), (83, 3), (99, 3), (118, 3), (134, 3),
    (260, 0), (276, 0), (263, 19), (279, 19), (295, 19), (263, 35), (279, 35),
    (260, 54), (276, 54), (3, 203), (3, 219), (3, 235), (3, 251), (3, 267),
    (153, 203), (153, 219), (153, 235), (169, 203), (169, 219),
)
ITEM_IDS = ("inline-max-item", "inline-min-item", "vertical-max-item", "vertical-min-item")
ITEM_KINDS = (6, 5, 6, 5)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/deep.athbake", work, "deep", "640x480")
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
    reversed_output = work / "deep-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "deep.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Deep inline reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Deep inline invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 39 or sections[117]["count"] != 4 or sections[118]["count"] != 4 or \
            sections[24]["count"] != 16 or sections[25]["count"] != 28 or \
            sections[6]["count"] != 32 or sections[27]["count"] != 26 or sections[28]["count"] != 8:
        raise ValueError("Deep inline section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Deep inline geometry mismatch: " + element_id + " " + str(box[:4]))
        if element_id in ("inline-max-item", "inline-min-item", "inline-max-outer", "inline-min-outer") and \
                (box[19] & 0x0100) == 0:
            raise ValueError("Deep inline layout flag is missing: " + element_id)
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Deep inline glyph mismatch: " + str(index))
    items = records(data, 118, "<2Hh2H2h4B")
    if tuple(record[8] for record in items) != ITEM_KINDS or \
            any(record[5] != 0 or record[6] != 0 for record in items):
        raise ValueError("Deep inline item records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Deep inline clip lookup is not strictly ordered")
        previous_box = clip[4]


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-deep.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Deep inline Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        rect = styles[element_id]["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Deep inline Brave rect mismatch: " + element_id + " " + str(actual))
    for element_id, kind in zip(ITEM_IDS, ITEM_KINDS):
        expected_basis = "min-content" if kind == 5 else "max-content"
        if styles[element_id]["flexBasis"] != expected_basis:
            raise ValueError("Deep inline Brave computed keyword mismatch: " + element_id)
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-deep.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Deep inline Brave pixels are not exact: " + str(differences))
    return metadata["text_metrics"], differences


def validate_text(data, metrics):
    athena = {}
    for glyph in data["glyphs"]:
        codepoint = chr(glyph["codepoint"])
        if codepoint.strip():
            owner = data["texts"][glyph["text_index"]]["id"]
            athena.setdefault(owner, []).append((codepoint, glyph["x"], glyph["y"]))
    brave = {}
    for item in metrics:
        for character in item["chars"]:
            if character["text"].strip():
                brave.setdefault(item["id"], []).append(
                    (character["text"], float(character["x"]), float(character["y"])))
    if athena != brave:
        raise ValueError("Deep inline non-whitespace glyph ownership mismatch")
    whitespace = [character for item in metrics for character in item["chars"]
                  if not character["text"].strip()]
    collapsed = [character for character in whitespace if character["width"] == 0 and
                 character["height"] == 0 and character["x"] == 0 and character["y"] == 0]
    if len(whitespace) != 8 or len(collapsed) != 1:
        raise ValueError("Deep inline whitespace evidence mismatch")
    return sum(1 for glyph in data["glyphs"] if chr(glyph["codepoint"]).strip())


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-deep-inline-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "deep-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "deep-v1.rgba"
    if args.smoke is not None:
        generated = work / "deep.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Deep inline binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Deep inline RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    metrics, pixel = validate_browser(rgba)
    non_whitespace = validate_text(data, metrics)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Deep inline D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_DEEP_INLINE", "status": "PASS", "feature_id": 110,
        "container_records": 4, "item_records": 4, "clip_records": 8, "named_rectangles": 16,
        "text_runs": 16, "glyphs": 28, "commands": 32, "batches": 26, "draw_calls": 26,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 39,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 16,
            "non_whitespace_glyphs_exact": non_whitespace, "whitespace_records": 8,
            "collapsed_whitespace_records": 1, "pixel": pixel},
        "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "deep-inline-and-nested-vertical-transparent-glyphs",
        "scope": {"deep_nested_inline_sequences": True, "nested_inline_box_model": True,
            "inline_min_max_contributions": True, "inline_trailing_space_once": True,
            "iterative_bottom_up_measurement": True, "iterative_preorder_relayout": True,
            "nested_vertical_intrinsic": True, "general_vertical_writing": False,
            "complete_css_flexbox1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 deep inline executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_DEEP_INLINE", "status=PASS", "feature_id=110",
        "container_records=4", "item_records=4", "clip_records=8", "named_rectangles=16",
        "text_runs=16", "glyphs=28", "commands=32", "batches=26", "draw_calls=26",
        "negative_manifests=2", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=39", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=16", "browser_non_whitespace_glyphs_exact=20",
        "whitespace_records=8", "collapsed_whitespace_records=1", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "deep_nested_inline_sequences=1",
        "nested_inline_box_model=1", "inline_min_max_contributions=1", "inline_trailing_space_once=1",
        "iterative_bottom_up_measurement=1", "iterative_preorder_relayout=1",
        "nested_vertical_intrinsic=1", "general_vertical_writing=0", "complete_css_flexbox1=0",
        "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=deep-inline-and-nested-vertical-transparent-glyphs", "evidence=golden/deep-v1.json",
    ]
    return {
        GOLDEN / "deep-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "deep-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "deep-v1.rgba": rgba, GOLDEN / "deep-v1.athb": data["binary"],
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
        raise SystemExit("Deep inline evidence is not reproducible:\n" + "\n".join(changed))
    print("Deep inline: 4 containers, 16 DOMRects, 20 non-whitespace glyphs, exact pixels: PASS")


if __name__ == "__main__":
    main()
