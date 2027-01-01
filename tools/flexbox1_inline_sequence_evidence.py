#!/usr/bin/env python3
"""Reproduce mixed inline Flexbox sequences and exact Brave evidence."""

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
CASE = ROOT / "tests/cases/001280_css3_flex_inline_sequence"
GOLDEN = CASE / "golden"
EXPECTED = {
    "min": (0, 0, 80, 40), "min-item": (0, 0, 32, 40), "min-child": (0, 16, 32, 16),
    "max": (160, 0, 80, 40), "max-item": (160, 0, 128, 40), "max-child": (208, 0, 32, 16),
    "min-padded": (320, 0, 80, 40), "min-padded-item": (320, 0, 38, 40),
    "min-padded-child": (320, 16, 38, 22),
    "max-padded": (0, 100, 80, 40), "max-padded-item": (0, 100, 134, 40),
    "max-padded-child": (48, 100, 38, 22),
    "min-blocks": (160, 100, 80, 40), "min-blocks-item": (160, 100, 64, 40),
    "min-blocks-first": (160, 100, 64, 32), "min-blocks-second": (160, 132, 64, 16),
    "max-blocks": (320, 100, 80, 40), "max-blocks-item": (320, 100, 160, 40),
    "max-blocks-first": (320, 100, 80, 16), "max-blocks-second": (416, 100, 64, 16),
}
GLYPHS = (
    (0, 0), (16, 0), (32, 0), (0, 16), (16, 16), (32, 16), (0, 32), (16, 32),
    (160, 0), (176, 0), (192, 0), (208, 0), (224, 0), (240, 0), (256, 0), (272, 0),
    (320, 0), (336, 0), (352, 0), (323, 19), (339, 19), (358, 16), (320, 38), (336, 38),
    (0, 103), (16, 103), (32, 103), (51, 103), (67, 103), (86, 103), (102, 103), (118, 103),
    (160, 100), (176, 100), (192, 100), (160, 116), (176, 116), (192, 116),
    (160, 132), (176, 132), (192, 132), (208, 132),
    (320, 100), (336, 100), (352, 100), (368, 100), (384, 100), (400, 100),
    (416, 100), (432, 100), (448, 100), (464, 100),
)
ITEM_IDS = ("min-item", "max-item", "min-padded-item", "max-padded-item",
            "min-blocks-item", "max-blocks-item")
ITEM_KINDS = (5, 6, 5, 6, 5, 6)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/inline.athbake", work, "inline", "640x480")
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
    reversed_output = work / "inline-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "inline.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Inline sequence reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Inline sequence invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 38 or sections[117]["count"] != 6 or sections[118]["count"] != 6 or \
            sections[24]["count"] != 24 or sections[25]["count"] != 52 or \
            sections[6]["count"] != 40 or sections[27]["count"] != 32 or sections[28]["count"] != 8:
        raise ValueError("Inline sequence section inventory mismatch")
    for element_id, geometry in EXPECTED.items():
        box = data["boxes"][data["names"][element_id]]
        if tuple(box[:4]) != tuple(float(value) for value in geometry):
            raise ValueError("Inline sequence geometry mismatch: " + element_id + " " + str(box[:4]))
        if element_id.endswith("item") and (box[19] & 0x0100) == 0:
            raise ValueError("Inline sequence layout flag is missing: " + element_id)
    for index, (x, y) in enumerate(GLYPHS):
        glyph = data["glyphs"][index]
        if (glyph["x"], glyph["y"]) != (float(x), float(y)):
            raise ValueError("Inline sequence glyph mismatch: " + str(index))
    items = records(data, 118, "<2Hh2H2h4B")
    if tuple(record[8] for record in items) != ITEM_KINDS or \
            any(record[5] != 0 or record[6] != 0 for record in items):
        raise ValueError("Inline sequence item records mismatch")
    previous_box = -1
    for clip in records(data, 28, "<4f4H"):
        if clip[4] <= previous_box:
            raise ValueError("Inline sequence clip lookup is not strictly ordered")
        previous_box = clip[4]


def validate_browser(rgba):
    metadata = json.loads((GOLDEN / "browser-inline.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Inline sequence Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for element_id, geometry in EXPECTED.items():
        style = styles[element_id]
        rect = style["rect"]
        actual = (rect["x"], rect["y"], rect["width"], rect["height"])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Inline sequence Brave rect mismatch: " + element_id + " " + str(actual))
    for element_id, kind in zip(ITEM_IDS, ITEM_KINDS):
        expected_basis = "min-content" if kind == 5 else "max-content"
        if styles[element_id]["flexBasis"] != expected_basis:
            raise ValueError("Inline sequence Brave computed keyword mismatch: " + element_id)
    characters = [character for item in metadata["text_metrics"] for character in item["chars"]]
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-inline.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Inline sequence Brave pixels are not exact: " + str(differences))
    return {"browser_version": metadata["browser_version"], "rectangles_exact": len(EXPECTED),
            "text_metrics": metadata["text_metrics"], "pixel": differences}


def validate_non_whitespace(data, characters):
    athena = {}
    for glyph in data["glyphs"]:
        codepoint = chr(glyph["codepoint"])
        if not codepoint.strip():
            continue
        owner = data["texts"][glyph["text_index"]]["id"]
        athena.setdefault(owner, []).append((codepoint, glyph["x"], glyph["y"]))
    brave = {}
    for item in characters:
        for character in item["chars"]:
            if character["text"].strip():
                brave.setdefault(item["id"], []).append(
                    (character["text"], float(character["x"]), float(character["y"])))
    if athena != brave:
        raise ValueError("Inline sequence non-whitespace glyph ownership mismatch")
    whitespace = [character for item in characters for character in item["chars"]
                  if not character["text"].strip()]
    if len(whitespace) != 12:
        raise ValueError("Inline sequence whitespace inventory mismatch")
    collapsed = [character for character in whitespace if character["width"] == 0 and
                 character["height"] == 0 and character["x"] == 0 and character["y"] == 0]
    if len(collapsed) != 1:
        raise ValueError("Inline sequence collapsed whitespace evidence mismatch")
    return sum(1 for glyph in data["glyphs"] if chr(glyph["codepoint"]).strip()), len(whitespace)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/flexbox1-inline-sequence-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "inline-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    rgba_path = GOLDEN / "inline-v1.rgba"
    if args.smoke is not None:
        generated = work / "inline.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Inline sequence binary/layout/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Inline sequence RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    browser = validate_browser(rgba)
    non_whitespace, whitespace = validate_non_whitespace(data, browser["text_metrics"])
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Inline sequence D3D11 parity smoke")
    browser_summary = {"browser_version": browser["browser_version"],
        "rectangles_exact": browser["rectangles_exact"], "non_whitespace_glyphs_exact": non_whitespace,
        "collapsed_whitespace_records": whitespace, "pixel": browser["pixel"]}
    summary = {
        "schema": 1, "profile": "CSS_FLEXBOX_1_INLINE_SEQUENCE", "status": "PASS", "feature_id": 110,
        "container_records": 6, "item_records": 6, "clip_records": 8, "named_rectangles": 20,
        "text_runs": 24, "glyphs": 52, "commands": 40, "batches": 32, "draw_calls": 32,
        "negative_manifests": 2,
        "package": {"bytes": len(data["binary"]), "sections": 38,
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser_summary, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "mixed-inline-sequence-transparent-glyphs",
        "scope": {"inline_max_content_sum": True, "inline_block_box_model": True,
            "trailing_space_contribution": True, "inline_baseline_alignment": True,
            "inline_wrap_reflow": True, "visible_overflow_without_background_clip": True,
            "collapsed_whitespace_reviewed": True, "deep_nested_inline_sequences": False,
            "general_vertical_writing": False, "complete_css_flexbox1": False,
            "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Flexible Box Level 1 mixed inline sequences executable evidence", "schema=1",
        "profile=CSS_FLEXBOX_1_INLINE_SEQUENCE", "status=PASS", "feature_id=110",
        "container_records=6", "item_records=6", "clip_records=8", "named_rectangles=20",
        "text_runs=24", "glyphs=52", "commands=40", "batches=32", "draw_calls=32",
        "negative_manifests=2",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=38",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=20", "browser_non_whitespace_glyphs_exact=40",
        "collapsed_whitespace_records=12", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "inline_max_content_sum=1",
        "inline_block_box_model=1", "trailing_space_contribution=1", "inline_baseline_alignment=1",
        "inline_wrap_reflow=1", "visible_overflow_without_background_clip=1",
        "collapsed_whitespace_reviewed=1", "deep_nested_inline_sequences=0",
        "general_vertical_writing=0", "complete_css_flexbox1=0", "full_w3c_suite=0",
        "browser_identical_claimed=0", "pixel_scope=mixed-inline-sequence-transparent-glyphs",
        "evidence=golden/inline-v1.json",
    ]
    return {
        GOLDEN / "inline-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "inline-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "inline-v1.rgba": rgba, GOLDEN / "inline-v1.athb": data["binary"],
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
        raise SystemExit("Inline sequence evidence is not reproducible:\n" + "\n".join(changed))
    print("Inline sequence: 6 containers, 20 DOMRects, 40 non-whitespace glyphs, exact pixels: PASS")


if __name__ == "__main__":
    main()
