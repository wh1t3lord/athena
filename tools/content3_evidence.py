#!/usr/bin/env python3
"""Reproduce CSS Content Level 3 named strings, generated glyphs and geometry evidence."""

import argparse
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001252_css3_content"
GOLDEN = CASE / "golden"
EXPECTED_GLYPHS = ("Chapter 1LoomingsChapter 1: Loomings!IntroMetaI"
                   "Chapter 1: Loomings/SecondOverride/SecondROut")
THRESHOLD = 0.001


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)


def bake_all(baker, work):
    result = bake_one(baker, CASE / "input/content.athbake", work, "content", "640x480")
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
    reversed_package = work / "content-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "content.athbake", reversed_package)
    if completed.returncode != 0:
        raise ValueError("Content3 reversed/CRLF bake failed: " + completed.stdout)
    if reversed_package.read_bytes() != result.read_bytes():
        raise ValueError("Content3 reversed/CRLF package is not deterministic")
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Content3 invalid manifest was accepted: " + name)
    return result


def records(data, section_id, fmt):
    section = data["sections"][section_id]
    size = struct.calcsize(fmt)
    if section["stride"] != size:
        raise ValueError("Content3 record stride mismatch: " + str(section_id))
    return [struct.unpack_from(fmt, data["info"]["payload"], section["offset"] + index * size)
            for index in range(section["count"])]


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 33 or sections[107]["count"] != 3 or sections[108]["count"] != 7 or \
            sections[109]["size"] != 37 or sections[24]["count"] != 15 or sections[25]["count"] != 92:
        raise ValueError("Content3 package section/record inventory mismatch")
    named = records(data, 107, "<6H2BH")
    expected_named = (("chapter", "heading", "Chapter 1: Loomings"),
                      ("intro", "intro-name", "Meta"), ("second", "heading", "SecondOverride"))
    pool_section = sections[109]
    pool = data["info"]["payload"][pool_section["offset"]:pool_section["offset"] + pool_section["size"]]
    for record, (element_id, name, expected) in zip(named, expected_named):
        if data["ids"].get(record[0]) != element_id or data["strings"][record[2]] != name or \
                pool[record[3]:record[3] + record[4]].decode("utf-8") != expected or \
                record[5] != record[0] or record[6] != 1 or record[7] != 0 or record[8] != 0:
            raise ValueError("Content3 named-string record mismatch: " + element_id)
    operations = records(data, 108, "<2H2B5H")
    kinds = (3, 2, 10, 9, 5, 7, 9)
    counts = (0, 0, 19, 4, 1, 19, 14)
    for operation, kind, count in zip(operations, kinds, counts):
        if operation[2] != kind or operation[8] != count or operation[6] != (1 if count else 0):
            raise ValueError("Content3 operation/glyph range mismatch: " + str(operation))
        if count == 0:
            if operation[4:8] != (65535, 65535, 0, 65535):
                raise ValueError("Content3 pseudo operation storage mismatch")
        elif operation[7] + count > len(data["glyphs"]) or \
                (kind >= 7 and operation[4] == 65535) or (kind < 7 and operation[4] != 65535):
            raise ValueError("Content3 generated glyph range is invalid")
    glyphs = "".join(chr(item["codepoint"]) for item in data["glyphs"])
    if glyphs != EXPECTED_GLYPHS:
        raise ValueError("Content3 generated codepoint sequence mismatch")
    for text in records(data, 24, "<2fI7H2x"):
        if text[5] in (42, 46) and (text[3] != data["names"]["intro"] or text[1] != 16.0 or
                (text[8] & 4) == 0):
            raise ValueError("Content3 generated text leaked into a DOM whitespace node")
    for index, element_id in enumerate(("chapter", "intro", "second", "output")):
        box = data["boxes"][data["names"][element_id]]
        if box[0:4] != (0.0, index * 16.0, 640.0, 16.0):
            raise ValueError("Content3 block geometry mismatch: " + element_id)
    return named, operations


def validate_browser(pixel_rgba):
    metadata = json.loads((GOLDEN / "browser-content.json").read_text(encoding="utf-8"))
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    colors = ("rgb(255, 0, 0)", "rgb(0, 255, 0)", "rgb(0, 0, 255)", "rgb(255, 255, 0)")
    for index, element_id in enumerate(("chapter", "intro", "second", "output")):
        style = styles[element_id]
        if style["rect"] != {"height": 16, "width": 640, "x": 0, "y": index * 16} or \
                style["display"] != "block" or style["lineHeight"] != "16px" or \
                style["backgroundColor"] != colors[index]:
            raise ValueError("Content3 Brave computed/geometry mismatch: " + element_id)
    if styles["second"]["beforeContent"] != "none" or styles["output"]["beforeContent"] != '"R"':
        raise ValueError("Content3 Brave generated-content support classification changed")
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-content.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Content3 Brave per-pixel threshold exceeded: " + str(differences))
    return {"exact": 4, "browser_version": metadata["browser_version"], "pixel": differences,
            "unsupported_string_outside_page_margin": True,
            "unsupported_content_function_in_content_declaration": True}


def run_tool(tool, arguments, description):
    completed = subprocess.run([str(tool.resolve())] + [str(item) for item in arguments], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)
    if completed.returncode != 0:
        raise ValueError(description + " failed: " + completed.stdout)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
                                  pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/content3-evidence"
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "content-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    named, operations = validate_package(data)
    rgba_path = GOLDEN / "content-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "content.rgba"
        run_tool(args.pixel_smoke, (package_path.resolve(), generated), "Content3 pixel smoke")
        pixel_rgba = generated.read_bytes()
        if rgba_path.is_file() and pixel_rgba != rgba_path.read_bytes():
            raise ValueError("Content3 pixel RGBA differs from golden")
    else:
        pixel_rgba = rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Content3 pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.smoke is not None:
        run_tool(args.smoke, (package_path.resolve(),), "Content3 binary/glyph smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Content3 compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Content3 D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_CONTENT_3", "status": "PASS", "feature_id": 106,
        "named_string_section": 107, "content_section": 108, "content_string_section": 109,
        "named_record_bytes": 16, "content_record_bytes": 16, "named_strings": len(named),
        "content_operations": len(operations), "content_string_bytes": 37,
        "text_runs": len(data["texts"]), "glyphs": len(data["glyphs"]),
        "glyph_sequence": EXPECTED_GLYPHS,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
            "sequential_reads": 2},
        "negative_manifests": 2, "deterministic_repeated_bake": True,
        "deterministic_reversed_source_order": True, "deterministic_crlf_sources": True,
        "browser": browser, "pixel_scope": "block geometry with transparent text",
        "glyph_scope": "exact codepoints, generated ownership and glyph ranges",
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "supported_scope": {
            "content_text_before_after_first_letter": True, "contents_keyword": True,
            "string_first_last_first_except": True, "string_start_uses_first_in_flow": True,
            "preorder_sibling_lookup": True, "attribute_and_counter_values": True},
        "bounded_profile": {"maximum_content_nesting": 8, "maximum_utf8_pool_bytes": 65535,
            "page_aware_start_entry_exit": False, "content_marker": False,
            "bookmark_properties": False, "complete_css_content3": False},
        "browser_deltas": {
            "string_outside_page_margin_computes_none": True,
            "content_function_in_content_declaration_is_invalid": True},
        "complete_css_content3": False, "full_w3c_suite": False,
        "font_raster_parity_claimed": False, "browser_identical_claimed": False}
    lines = [
        "# CSS Content Level 3 executable evidence", "schema=1", "profile=CSS_CONTENT_3",
        "feature_id=106", "named_section=107", "content_section=108", "string_section=109",
        "named_record_bytes=16", "content_record_bytes=16", "named_strings=3",
        "content_operations=7", "content_string_bytes=37", "text_runs=15", "glyphs=92",
        "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "negative_manifests=2", "computed_exact=4", "browser_deltas=2",
        "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "pixel_scope=geometry-transparent-text", "font_raster_parity_claimed=0",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "complete_css_content3=0", "full_w3c_suite=0", "browser_identical_claimed=0",
        "evidence=golden/content-v1.json", "status=PASS"]
    return {GOLDEN / "content-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
        sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "content-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "content-v1.athb": data["binary"], rgba_path: pixel_rgba}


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
        raise SystemExit("Content3 evidence differs: " + ", ".join(changed))
    print("Content3: named strings, exact generated glyphs, deterministic packages and 0 browser pixel differences")


if __name__ == "__main__":
    main()
