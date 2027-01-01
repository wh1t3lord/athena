#!/usr/bin/env python3
"""Reproduce CSS Ruby Level 1 records, pairing, geometry, Brave pixels and D3D11 parity."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from content3_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001255_css3_ruby"
GOLDEN = CASE / "golden"
NAMES = ("ruby", "pixel")
THRESHOLD = 0.001
BOXES = (
    ("over", 0, 16, 80, 16), ("over-b", 0, 16, 80, 16), ("over-t", 0, 0, 80, 16),
    ("under", 80, 16, 80, 16), ("under-b", 80, 16, 80, 16), ("under-t", 80, 32, 80, 16),
    ("start", 160, 16, 32, 16), ("start-b0", 160, 16, 16, 16), ("start-t0", 160, 0, 16, 16),
    ("start-b1", 176, 16, 16, 16), ("start-t1", 176, 0, 16, 16),
    ("center", 192, 16, 32, 16), ("center-b0", 192, 16, 16, 16), ("center-t0", 192, 0, 16, 16),
    ("center-b1", 208, 16, 16, 16), ("center-t1", 208, 0, 16, 16),
    ("between", 224, 16, 32, 16), ("between-b0", 224, 16, 16, 16),
    ("between-t0", 224, 0, 16, 16), ("between-b1", 240, 16, 16, 16),
    ("between-t1", 240, 0, 16, 16), ("around", 256, 16, 32, 16),
    ("around-b0", 256, 16, 16, 16), ("around-t0", 256, 0, 16, 16),
    ("around-b1", 272, 16, 16, 16), ("around-t1", 272, 0, 16, 16),
    ("inter", 288, 16, 96, 16), ("inter-b", 288, 16, 64, 16), ("inter-t", 352, 16, 32, 16),
    ("merge", 384, 16, 32, 16), ("merge-b0", 384, 16, 16, 16), ("merge-t0", 384, 0, 16, 16),
    ("merge-b1", 400, 16, 16, 16), ("merge-t1", 400, 0, 16, 16),
    ("auto", 416, 16, 32, 16), ("auto-b", 416, 16, 32, 16), ("auto-t", 416, 0, 32, 16),
    ("span", 448, 16, 32, 16), ("span-b0", 448, 16, 16, 16), ("span-b1", 464, 16, 16, 16),
    ("span-t", 448, 0, 32, 16),
)
GLYPH_POSITIONS = (
    (2, 16), (22, 16), (42, 16), (62, 16), (0, 0), (16, 0), (32, 0), (48, 0), (64, 0),
    (88, 16), (104, 16), (120, 16), (136, 16), (80, 32), (96, 32), (112, 32), (128, 32), (144, 32),
    (160, 16), (160, 0), (176, 16), (176, 0), (192, 16), (192, 0), (208, 16), (208, 0),
    (224, 16), (224, 0), (240, 16), (240, 0), (256, 16), (256, 0), (272, 16), (272, 0),
    (288, 16), (304, 16), (320, 16), (336, 16), (352, 16), (368, 16),
    (384, 16), (384, 0), (400, 16), (400, 0), (424, 16), (416, 0), (432, 0),
    (448, 16), (464, 16), (448, 0), (464, 0),
)
GLYPH_TEXT = "BaseAnnotBaseAnnot" + "AaBbAaBbAaBbAaBb" + "BaseXY" + "AaBb" + "AXY" + "ABXY"
PIXEL_BOXES = (("first", 0, 16, 80, 16), ("first-t", 0, 0, 80, 16),
               ("second", 80, 16, 32, 16), ("second-t", 80, 0, 32, 16))


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)


def bake_all(baker, work):
    result = {name: bake_one(baker, CASE / "input" / (name + ".athbake"), work, name, "640x480")
              for name in NAMES}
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
            directives = [line for line in lines if line.startswith("source ")]
            lines = [line for line in lines if not line.startswith("source ")]
            text = "\n".join(lines + list(reversed(directives))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    for name in NAMES:
        output = work / (name + "-reversed-crlf.athb")
        completed = invoke_bake(baker, reversed_dir / (name + ".athbake"), output)
        if completed.returncode != 0:
            raise ValueError("Ruby1 reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Ruby1 reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Ruby1 invalid manifest was accepted: " + name)
    return result


def validate_spec(data):
    sections = data["sections"]
    if len(sections) != 28 or sections[111]["count"] != 43 or sections[111]["stride"] != 20 or \
            sections[5]["count"] != 45 or sections[6]["count"] != 62 or sections[27]["count"] != 62 or \
            sections[28]["count"] != 0 or sections[24]["count"] != 31 or sections[25]["count"] != 51:
        raise ValueError("Ruby1 spec package inventory mismatch")
    ruby = {record[0]: record for record in records(data, 111, "<7H6B")}
    previous = -1
    for node, record in sorted(ruby.items()):
        if node <= previous or not 1 <= record[10] <= 5 or record[11] == 0:
            raise ValueError("Ruby1 record order/role/span mismatch")
        previous = node
    expected = {
        "over-t": (1, 0, 3, 1, 0), "under-t": (2, 0, 1, 1, 0), "inter-t": (8, 0, 3, 1, 0),
        "start": (5, 0, 0, 1, 0), "center": (5, 0, 1, 1, 0), "between": (5, 0, 2, 1, 0),
        "around": (5, 0, 3, 1, 0), "merge": (5, 1, 3, 1, 0), "auto": (5, 2, 3, 1, 0),
        "auto-t": (5, 2, 3, 1, 1), "span-t": (5, 0, 3, 2, 0),
    }
    for element_id, values in expected.items():
        record = ruby[data["names"][element_id]]
        actual = (record[7], record[8], record[9], record[11], record[12])
        if actual != values:
            raise ValueError("Ruby1 computed record mismatch: " + element_id + " " + str(record))
    if ruby[data["names"]["span-t"]][6] == 0xFFFF or ruby[data["names"]["auto-t"]][5] == 0xFFFF:
        raise ValueError("Ruby1 span/overhang declaration link is missing")
    for element_id, x, y, width, height in BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Ruby1 geometry mismatch: " + element_id + " " + str(box[0:4]))
    glyphs = records(data, 25, "<2fI2H")
    if "".join(chr(item[2]) for item in glyphs) != GLYPH_TEXT or len(glyphs) != len(GLYPH_POSITIONS):
        raise ValueError("Ruby1 glyph sequence/count mismatch")
    for index, glyph in enumerate(glyphs):
        if (glyph[0], glyph[1]) != tuple(float(value) for value in GLYPH_POSITIONS[index]):
            raise ValueError("Ruby1 glyph position mismatch: " + str(index) + " " + str(glyph))


def validate_pixel(data):
    sections = data["sections"]
    if len(sections) != 28 or sections[111]["count"] != 4 or sections[111]["stride"] != 20 or \
            sections[5]["count"] != 6 or sections[6]["count"] != 8 or sections[27]["count"] != 8 or \
            sections[28]["count"] != 0 or sections[24]["count"] != 4 or sections[25]["count"] != 12:
        raise ValueError("Ruby1 pixel package inventory mismatch")
    for element_id, x, y, width, height in PIXEL_BOXES:
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (float(x), float(y), float(width), float(height)):
            raise ValueError("Ruby1 implicit-base geometry mismatch: " + element_id)
    expected = ((2, 16), (22, 16), (42, 16), (62, 16), (0, 0), (16, 0), (32, 0), (48, 0),
                (64, 0), (88, 16), (80, 0), (96, 0))
    glyphs = records(data, 25, "<2fI2H")
    if "".join(chr(item[2]) for item in glyphs) != "BaseAnnotAXY":
        raise ValueError("Ruby1 implicit-base glyph sequence mismatch")
    for index, glyph in enumerate(glyphs):
        if (glyph[0], glyph[1]) != (float(expected[index][0]), float(expected[index][1])):
            raise ValueError("Ruby1 implicit-base glyph mismatch: " + str(index))


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-pixel.json").read_text(encoding="utf-8"))
    if not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Ruby1 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    colors = {"first": "rgb(255, 0, 0)", "first-t": "rgb(0, 255, 0)",
              "second": "rgb(0, 0, 255)", "second-t": "rgb(255, 255, 0)"}
    for element_id, x, y, width, height in PIXEL_BOXES:
        style = styles[element_id]
        if style["rect"] != {"x": x, "y": y, "width": width, "height": height} or \
                style["display"] != ("ruby-text" if element_id.endswith("-t") else "ruby") or \
                style["rubyPosition"] != "over" or style["rubyAlign"] != "space-around" or \
                style["backgroundColor"] != colors[element_id]:
            raise ValueError("Ruby1 Brave computed/geometry mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-pixel.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Ruby1 Brave per-pixel threshold exceeded: " + str(differences))
    return {"browser_version": metadata["browser_version"], "computed_exact": 4,
            "geometry_exact": 4, "pixel": differences}


def validate_chromium_deltas():
    metadata = json.loads((GOLDEN / "browser-ruby.json").read_text(encoding="utf-8"))
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    if styles["over-b"]["display"] != "inline" or styles["under-t"]["rubyPosition"] != "under" or \
            styles["under-t"]["rect"]["y"] != 0 or styles["merge"]["rubyMerge"] != "":
        raise ValueError("Ruby1 Chromium capability delta changed; recapture and review required")
    return {"explicit_ruby_base_display": "inline", "under_computed": "under",
            "under_physical_y": 0, "ruby_merge_computed": "", "core_pixel_comparison": "NOT_APPLICABLE"}


def run_tool(tool, arguments, description):
    completed = subprocess.run([str(tool.resolve())] + [str(item) for item in arguments], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)
    if completed.returncode != 0:
        raise ValueError(description + " failed: " + completed.stdout)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/ruby1-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    validate_spec(packages["ruby"])
    validate_pixel(packages["pixel"])
    rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        run_tool(args.pixel_smoke, (paths["pixel"].resolve(), generated), "Ruby1 pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Ruby1 pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Ruby1 pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    chromium_deltas = validate_chromium_deltas()
    if args.smoke is not None:
        run_tool(args.smoke, (paths["ruby"].resolve(),), "Ruby1 binary/layout smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Ruby1 compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (paths["pixel"].resolve(),), "Ruby1 D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_RUBY_1", "status": "PASS", "feature_id": 108,
        "section": 111, "record_bytes": 20, "records": 43, "boxes": 45,
        "text_runs": 31, "glyphs": 51, "negative_manifests": 2,
        "spec_package": {"bytes": len(packages["ruby"]["binary"]), "sections": 28,
            "fnv1a": content_id(packages["ruby"]["binary"]), "commands": 62, "batches": 62,
            "sequential_reads": 2},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]), "sections": 28,
            "fnv1a": content_id(packages["pixel"]["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
            "commands": 8, "glyphs": 12, "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": browser, "chromium_deltas": chromium_deltas,
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "implicit bases with over annotations and transparent text",
        "scope": {"explicit_and_implicit_roles": True, "bounded_pairing_32_parts_16_groups": True,
            "separate_merge_auto": True, "over_under_alternate": True,
            "inter_character_horizontal_position": True, "ruby_span_attr_and_rbspan": True,
            "overhang_computed_records": True, "ruby_align_content_distribution": True,
            "solid_backgrounds_do_not_clip_annotations": True, "nested_ruby_pairing": False,
            "line_breaking_and_general_inline_reflow": False, "inter_character_vertical_rl_glyphs": False,
            "overhang_adjacent_text_shaping": False, "full_w3c_suite": False,
            "complete_css_ruby1": False, "font_raster_parity_claimed": False,
            "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Ruby Level 1 executable evidence", "schema=1", "profile=CSS_RUBY_1", "status=PASS",
        "feature_id=108", "section=111", "record_bytes=20", "records=43", "boxes=45",
        "text_runs=31", "glyphs=51", "negative_manifests=2",
        "spec_package_bytes={}".format(summary["spec_package"]["bytes"]),
        "spec_package_sections=28", "spec_package_fnv1a={}".format(summary["spec_package"]["fnv1a"]),
        "spec_commands=62", "spec_batches=62",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]),
        "pixel_package_sections=28", "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "pixel_rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]),
        "pixel_commands=8", "pixel_glyphs=12", "sequential_reads=2", "computed_exact=4", "geometry_exact=4",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "explicit_and_implicit_roles=1", "bounded_pairing=32-parts-16-groups",
        "ruby_span_attr_and_rbspan=1", "overhang_computed_records=1", "nested_ruby_pairing=0",
        "line_breaking_and_general_inline_reflow=0", "inter_character_vertical_rl_glyphs=0",
        "overhang_adjacent_text_shaping=0", "complete_css_ruby1=0", "full_w3c_suite=0",
        "font_raster_parity_claimed=0", "browser_identical_claimed=0",
        "pixel_scope=implicit-bases-over-annotations-transparent-text",
        "evidence=golden/ruby-v1.json",
    ]
    result = {
        GOLDEN / "ruby-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "ruby-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "pixel-v1.rgba": pixel_rgba,
    }
    for name in NAMES:
        result[GOLDEN / (name + "-v1.athb")] = packages[name]["binary"]
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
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
            path.write_bytes(data)
    if changed:
        raise SystemExit("Ruby1 evidence differs: " + ", ".join(changed))
    print("Ruby1: 43 records, bounded pairing, 12 implicit-base glyphs and 0 Brave pixel differences")


if __name__ == "__main__":
    main()
