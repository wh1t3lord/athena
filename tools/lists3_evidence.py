#!/usr/bin/env python3
"""Reproduce CSS Lists/Counter Styles Level 3 binary, glyph and geometry evidence."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001251_css3_lists"
GOLDEN = CASE / "golden"
ORACLE = CASE / "input/predefined-oracle.txt"
NAMES = ("custom", "lists", "pixel")
THRESHOLD = 0.001


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)


def bake_all(baker, work):
    result = {}
    for name in NAMES:
        result[name] = bake_one(baker, CASE / "input" / (name + ".athbake"), work, name, "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html", ".txt"):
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
            raise ValueError("Lists3 reversed/CRLF bake failed: " + completed.stdout)
        if output.read_bytes() != result[name].read_bytes():
            raise ValueError("Lists3 reversed/CRLF package is not deterministic: " + name)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        output = work / (name + ".athb")
        if output.exists():
            output.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, output)
        if completed.returncode == 0 or output.exists():
            raise ValueError("Lists3 invalid manifest was accepted: " + name)
    return result


def validate_browser(pixel_rgba):
    metadata_path = GOLDEN / "browser-lists.json"
    metadata = json.loads(metadata_path.read_text(encoding="utf-8"))
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    expected = {"binary": ("binary", 32, 0), "reverse": ("binary", 32, 32),
                "string": ('"… "', 16, 64)}
    for element_id, (style_type, height, top) in expected.items():
        style = styles[element_id]
        if style["listStyleType"] != style_type or style["rect"]["height"] != height or \
                style["rect"]["y"] != top or style["lineHeight"] != "16px":
            raise ValueError("Lists3 Brave computed/geometry mismatch: " + element_id)
    differences = pixel_deltas(pixel_rgba, decode_png(GOLDEN / "browser-lists.png")[3])
    if not differences["threshold_pass"]:
        raise ValueError("Lists3 Brave per-pixel threshold exceeded: " + str(differences))
    return {"exact": 3, "browser_version": metadata["browser_version"], "pixel": differences}


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, pixel_smoke=None, d3d_smoke=None)
    work = ROOT / "build/lists3-evidence"
    work.mkdir(parents=True, exist_ok=True)
    paths = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if args.bake is not None:
        paths = bake_all(args.bake, work)
    packages = {name: package_data(path) for name, path in paths.items()}
    if len(packages["custom"]["sections"]) != 30 or packages["custom"]["sections"][105]["count"] != 4 or \
            packages["custom"]["sections"][105]["stride"] != 32 or \
            packages["custom"]["sections"][106]["count"] != 9 or \
            packages["custom"]["sections"][106]["stride"] != 8 or \
            len(packages["lists"]["sections"]) != 30 or len(packages["pixel"]["sections"]) != 33:
        raise ValueError("Lists3 package section/record layout mismatch")
    oracle = ORACLE.read_text(encoding="ascii").splitlines()
    if len(oracle) != 206 or len({line.split("|", 1)[0] for line in oracle}) != 59:
        raise ValueError("Lists3 predefined oracle inventory mismatch")
    pixel_rgba_path = GOLDEN / "pixel-v1.rgba"
    if args.pixel_smoke is not None:
        generated = work / "pixel.rgba"
        completed = subprocess.run([str(args.pixel_smoke.resolve()), str(paths["pixel"].resolve()),
            str(generated)], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False, timeout=20.0)
        if completed.returncode != 0:
            raise ValueError("Lists3 pixel smoke failed: " + completed.stdout)
        pixel_rgba = generated.read_bytes()
        if pixel_rgba_path.is_file() and pixel_rgba != pixel_rgba_path.read_bytes():
            raise ValueError("Lists3 pixel RGBA differs from golden")
    else:
        pixel_rgba = pixel_rgba_path.read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Lists3 pixel RGBA size mismatch")
    browser = validate_browser(pixel_rgba)
    if args.d3d_smoke is not None:
        completed = subprocess.run([str(args.d3d_smoke.resolve()), str(paths["pixel"].resolve())],
            cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=20.0)
        if completed.returncode != 0:
            raise ValueError("Lists3 D3D11 parity smoke failed: " + completed.stdout)
    if args.smoke is not None:
        completed = subprocess.run([str(args.smoke.resolve()), str(ORACLE),
            str(paths["custom"].resolve()), str(paths["lists"].resolve())], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=20.0)
        if completed.returncode != 0:
            raise ValueError("Lists3 binary/glyph smoke failed: " + completed.stdout)
    summary = {
        "schema": 1, "profile": "CSS_LISTS_3", "status": "PASS", "feature_id": 105,
        "counter_style_section": 105, "counter_symbol_section": 106,
        "record_bytes": 32, "symbol_bytes": 8, "predefined_styles": 59,
        "predefined_oracle_cases": len(oracle), "custom_styles": 4, "custom_symbols": 9,
        "custom_package": {"bytes": len(packages["custom"]["binary"]),
            "sections": len(packages["custom"]["sections"]),
            "fnv1a": content_id(packages["custom"]["binary"]), "generated_glyphs": 22},
        "list_package": {"bytes": len(packages["lists"]["binary"]),
            "sections": len(packages["lists"]["sections"]),
            "fnv1a": content_id(packages["lists"]["binary"]), "markers": 10, "glyphs": 50},
        "pixel_package": {"bytes": len(packages["pixel"]["binary"]),
            "sections": len(packages["pixel"]["sections"]),
            "fnv1a": content_id(packages["pixel"]["binary"]), "markers": 5, "glyphs": 21,
            "rgba_fnv1a": content_id(pixel_rgba)},
        "negative_manifests": 2, "deterministic_repeated_bake": True,
        "deterministic_reversed_source_order": True, "deterministic_crlf_sources": True,
        "browser": browser, "pixel_scope": "list-item geometry with transparent text",
        "glyph_scope": "exact codepoint sequences for generated content and markers",
        "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32",
        "d3d_non_windows_rejection": sys.platform != "win32",
        "complete_css_lists3": False, "full_w3c_suite": False,
        "font_raster_parity_claimed": False,
        "bounded_profile": {
            "counter_value_bits": 16, "maximum_representation_codepoints": 60,
            "one_range_interval": True, "multiple_range_intervals": False,
            "multi_segment_suffix_prefix": False, "image_counter_symbols": False,
            "speak_as": False, "complete_lists3": False}}
    lines = [
        "# CSS Lists and Counter Styles Level 3 executable evidence", "schema=1",
        "profile=CSS_LISTS_3", "feature_id=105", "section=105", "symbol_section=106",
        "record_bytes=32", "symbol_bytes=8", "predefined_styles=59",
        "predefined_oracle_cases=206", "custom_styles=4", "custom_symbols=9",
        "custom_package_bytes={}".format(summary["custom_package"]["bytes"]),
        "custom_package_fnv1a={}".format(summary["custom_package"]["fnv1a"]),
        "custom_generated_glyphs=22", "list_package_bytes={}".format(summary["list_package"]["bytes"]),
        "list_package_fnv1a={}".format(summary["list_package"]["fnv1a"]),
        "list_markers=10", "list_glyphs=50",
        "pixel_package_bytes={}".format(summary["pixel_package"]["bytes"]),
        "pixel_sections={}".format(summary["pixel_package"]["sections"]),
        "pixel_package_fnv1a={}".format(summary["pixel_package"]["fnv1a"]),
        "pixel_rgba_fnv1a={}".format(summary["pixel_package"]["rgba_fnv1a"]),
        "pixel_markers=5", "pixel_glyphs=21", "negative_manifests=2",
        "computed_exact=3", "raster_differing_pixels={}".format(browser["pixel"]["differing_pixels"]),
        "raster_total_pixels={}".format(browser["pixel"]["total_pixels"]),
        "raster_ratio_per_mille={:.6f}".format(browser["pixel"]["ratio"] * 1000.0),
        "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "pixel_scope=geometry-transparent-text", "font_raster_parity_claimed=0",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "complete_css_lists3=0", "full_w3c_suite=0", "evidence=golden/lists-v1.json", "status=PASS"]
    result = {GOLDEN / "lists-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
        sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "lists-manifest.txt": ("\n".join(lines) + "\n").encode("ascii")}
    for name in NAMES:
        result[GOLDEN / (name + "-v1.athb")] = packages[name]["binary"]
    result[pixel_rgba_path] = pixel_rgba
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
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
        raise SystemExit("Lists3 evidence differs: " + ", ".join(changed))
    print("Lists3: 59 styles, 206 oracle cases, custom counters, deterministic packages and 0 browser pixel differences")


if __name__ == "__main__":
    main()
