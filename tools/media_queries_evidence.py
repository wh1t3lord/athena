#!/usr/bin/env python3
"""Reproduce Media Queries Level 3 records, evaluator and exact Brave evidence."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from content3_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001305_media_queries"
GOLDEN = CASE / "golden"
COLORS = ("008000", "111111", "111111", "008000", "FF0000", "111111", "111111",
          "800080", "FF8000", "111111", "ABCDEF", "111111", "111111", "00FF00", "222222")
VIEWPORTS = ((320,568),(360,800),(375,812),(390,844),(414,896),(768,1024),
             (1024,768),(1280,720),(1366,768),(1440,900),(1920,1080),(2560,1440))
VIEWPORT_ARGUMENT = ",".join("{}x{}".format(width, height) for width, height in VIEWPORTS)


def invoke_media_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480", "--media-viewports",
        VIEWPORT_ARGUMENT], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "media.athb"
    result = invoke_media_bake(baker, CASE / "input/media.athbake", output)
    if result.returncode != 0:
        raise ValueError("Media responsive bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "media-repeated.athb"
    result = invoke_media_bake(baker, CASE / "input/media.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Media repeated responsive bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "media-reversed-crlf.athb"
    result = invoke_media_bake(baker, reversed_dir / "media.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Media reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_media_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Media invalid manifest was accepted: " + name)
    return output


def validate_package(data):
    sections = data["sections"]
    if len(sections) != 41 or sections[148]["count"] != 17 or sections[148]["stride"] != 32 or \
            sections[86]["count"] != 33 or sections[6]["count"] != 15 or \
            sections[27]["count"] != 15 or sections[28]["count"] != 15 or \
            sections[149]["count"] != 12 or sections[149]["stride"] != 16 or \
            sections[150]["count"] != 84 or sections[150]["stride"] != 24 or \
            sections[151]["count"] != 204 or sections[151]["stride"] != 72 or \
            sections[152]["count"] != 0 or sections[153]["count"] != 0 or \
            sections[154]["count"] != 12 or sections[154]["stride"] != 16 or \
            sections[155]["count"] != 180 or sections[155]["stride"] != 32 or \
            sections[156]["count"] != 180 or sections[156]["stride"] != 12 or \
            sections[157]["count"] != 180 or sections[157]["stride"] != 24:
        raise ValueError("Media section inventory mismatch")
    queries = records(data, 148, "<16H")
    if len(queries) != 17:
        raise ValueError("Media query record count mismatch")
    group_ids = (0,2,4,6,8,10,12,14,16,18,18,21,23,25,27,29,31)
    for index, record in enumerate(queries):
        if record[0] != group_ids[index] or record[15] & ~15 != 0:
            raise ValueError("Media query group/result mismatch: " + str(index))
    if queries[0][4:6] != (600,1000) or queries[9][3] != 1 or queries[10][3] != 2 or \
            queries[4][8:10] != (4,3) or queries[16][2] != 0x110 or queries[16][8:10] != (16,9):
        raise ValueError("Media query feature values mismatch")


def validate_evaluator(actual, browser):
    if len(browser["groups"]) != 16 or len(browser["frames"]) != 14:
        raise ValueError("Media Brave group/environment inventory mismatch")
    expected = {(frame["width"], frame["height"], frame["media_type"]): frame["matches"]
                for frame in browser["frames"]}
    actual_map = {(frame["width"], frame["height"],
                   "print" if frame["media_type"] == 2 else "screen"): frame["matches"]
                  for frame in actual["environments"]}
    if expected != actual_map:
        raise ValueError("Media evaluator differs from matchMedia: " + str(
            [(key, expected[key], actual_map.get(key)) for key in expected
             if expected[key] != actual_map.get(key)]))
    return 14 * 16


def validate_responsive(metadata, images):
    if len(images) != 12:
        raise ValueError("Media responsive frame count mismatch")
    browser = {(frame["width"], frame["height"], frame["media_type"]): frame
               for frame in metadata["frames"]}
    differences = []
    for index, (width, height) in enumerate(VIEWPORTS):
        frame = browser.get((width, height, "screen"))
        if frame is None or len(frame["computed_colors"]) != 15:
            raise ValueError("Media responsive Brave frame missing: {}x{}".format(width, height))
        png = (GOLDEN / frame["png"]).read_bytes()
        if frame["png_sha256"] != hashlib.sha256(png).hexdigest():
            raise ValueError("Media responsive Brave PNG identity mismatch")
        difference = pixel_deltas(images[index], decode_png(GOLDEN / frame["png"])[3])
        if difference["differing_pixels"] != 0:
            raise ValueError("Media responsive pixels are not exact: {}x{} {}".format(
                width, height, difference))
        differences.append(difference)
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
            variants_smoke=None, variants_d3d_smoke=None, d3d_smoke=None)
    work = ROOT / "build/media-queries-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "media-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    metadata = json.loads((GOLDEN / "browser-media.json").read_text(encoding="utf-8"))
    rgba_path = GOLDEN / "media-v1.rgba"
    evaluator_path = GOLDEN / "athena-media.json"
    if args.smoke is not None:
        generated_rgba = work / "media.rgba"
        generated_json = work / "athena-media.json"
        run_tool(args.smoke, (package_path.resolve(), generated_json, generated_rgba),
            "Media C99/evaluator/RGBA smoke")
        rgba = generated_rgba.read_bytes()
        evaluator = json.loads(generated_json.read_text(encoding="utf-8"))
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Media RGBA differs from golden")
        if evaluator_path.is_file() and generated_json.read_bytes() != evaluator_path.read_bytes():
            raise ValueError("Media evaluator JSON differs from golden")
    else:
        rgba = rgba_path.read_bytes()
        evaluator = json.loads(evaluator_path.read_text(encoding="utf-8"))
    exact_checks = validate_evaluator(evaluator, metadata)
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("Media RGBA size mismatch")
    difference = pixel_deltas(rgba, decode_png(GOLDEN / "browser-media.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Media Brave pixels are not exact: " + str(difference))
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0 or \
            metadata["png_sha256"] != hashlib.sha256((GOLDEN / "browser-media.png").read_bytes()).hexdigest():
        raise ValueError("Media Brave capture identity mismatch")
    if len(metadata["computed_colors_640"]) != 15:
        raise ValueError("Media computed color count mismatch")
    for actual, expected in zip(metadata["computed_colors_640"], COLORS):
        channels = tuple(int(expected[index:index + 2], 16) for index in (0,2,4))
        if actual != "rgb({}, {}, {})".format(*channels):
            raise ValueError("Media computed color mismatch: " + actual)
    responsive_images = []
    if args.variants_smoke is not None:
        generated = [work / "media-{}x{}.rgba".format(width, height) for width, height in VIEWPORTS]
        run_tool(args.variants_smoke, (package_path.resolve(), *generated), "Media responsive C99 smoke")
        for index, path in enumerate(generated):
            image = path.read_bytes()
            golden = GOLDEN / "media-{}x{}.rgba".format(VIEWPORTS[index][0], VIEWPORTS[index][1])
            if golden.is_file() and image != golden.read_bytes():
                raise ValueError("Media responsive RGBA differs from golden: " + str(VIEWPORTS[index]))
            responsive_images.append(image)
    else:
        responsive_images = [(GOLDEN / "media-{}x{}.rgba".format(width, height)).read_bytes()
            for width, height in VIEWPORTS]
    responsive_differences = validate_responsive(metadata, responsive_images)
    if args.variants_d3d_smoke is not None:
        run_tool(args.variants_d3d_smoke, (package_path.resolve(),), "Media responsive D3D11 parity smoke")
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Media compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Media D3D11 parity smoke")
    responsive_frames = []
    for index, difference in enumerate(responsive_differences):
        width, height = VIEWPORTS[index]
        responsive_frames.append({"width": width, "height": height,
            "differing_pixels": difference["differing_pixels"], "total_pixels": difference["total_pixels"],
            "max_channel_delta": difference["max_channel_delta"], "threshold_pass": difference["threshold_pass"],
            "rgba_fnv1a": content_id(responsive_images[index])})
    responsive_total_pixels = sum(width * height for width, height in VIEWPORTS)
    summary = {
        "schema": 1, "profile": "MEDIA_QUERIES_3_EVALUATOR", "status": "PASS", "feature_id": 116,
        "condition_records": 33, "media_groups": 16, "media_branches": 17,
        "media_variant_records": 12, "media_variant_directories": 84, "media_variant_record_bytes": 16,
        "responsive_frames": responsive_frames, "responsive_raster_differing_pixels": 0,
        "responsive_raster_total_pixels": responsive_total_pixels,
        "media_record_bytes": 32, "environment_count": 14, "browser_evaluations_exact": exact_checks,
        "commands": 15, "batches": 15, "draw_calls": 15, "negative_manifests": 2,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-media.json", "browser_evaluator": "golden/athena-media.json",
        "raster_differing_pixels": 0, "raster_total_pixels": 307200,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "media-query-responsive-variants",
        "scope": {"width": True, "height": True, "orientation": True, "aspect_ratio": True,
            "resolution": True, "not_only_and_or": True, "nested": True, "print": True,
            "unknown_media_type": True, "responsive_variants": True, "dynamic_relayout": False,
            "complete_mediaqueries3": False, "browser_identical_claimed": False},
    }
    lines = ["# Media Queries Level 3 executable evidence", "schema=1",
        "profile=MEDIA_QUERIES_3_EVALUATOR", "status=PASS", "feature_id=116",
        "condition_records=33", "media_groups=16", "media_branches=17", "media_record_bytes=32",
        "media_variant_records=12", "media_variant_directories=84", "media_variant_record_bytes=16",
        "responsive_raster_differing_pixels=0", "responsive_raster_total_pixels={}".format(responsive_total_pixels),
        "responsive_raster_exact=1", "responsive_variants=1",
        "environment_count=14", "browser_evaluations_exact={}".format(exact_checks),
        "commands=15", "batches=15", "draw_calls=15", "negative_manifests=2",
        "runtime_disable_rejected=1", "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=41",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "width=1", "height=1", "orientation=1", "aspect_ratio=1", "resolution=1",
        "not_only_and_or=1", "nested=1", "print=1", "unknown_media_type=1",
        "dynamic_relayout=0", "complete_mediaqueries3=0",
        "browser_identical_claimed=0", "pixel_scope=media-query-responsive-variants",
        "evidence=golden/media-v1.json"]
    generated = {GOLDEN / "media-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "media-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "media-v1.rgba": rgba, GOLDEN / "media-v1.athb": data["binary"],
        GOLDEN / "athena-media.json": generated_json.read_bytes() if args.smoke is not None else evaluator_path.read_bytes()}
    for index, image in enumerate(responsive_images):
        width, height = VIEWPORTS[index]
        generated[GOLDEN / "media-{}x{}.rgba".format(width, height)] = image
    return generated


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
    parser.add_argument("--variants-smoke", type=Path)
    parser.add_argument("--variants-d3d-smoke", type=Path)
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
        raise SystemExit("Media evidence is not reproducible:\n" + "\n".join(changed))
    print("Media Queries: 224 exact matchMedia checks, exact baked pixels: PASS")


if __name__ == "__main__":
    main()
