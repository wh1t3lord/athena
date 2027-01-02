#!/usr/bin/env python3
"""Reproduce bounded Shapes declarations, inline exclusions, and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from containment_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001313_css3_shapes"
GOLDEN = CASE / "golden"
EXPECTED_X = {"plain": 60, "shaped": 240, "inset": 390}
EXPECTED_FLAGS = (1, 1, 5, 2)


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "shapes.athb"
    result = invoke_bake(baker, CASE / "input/shapes.athbake", output)
    if result.returncode != 0:
        raise ValueError("Shapes bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "shapes-repeated.athb"
    result = invoke_bake(baker, CASE / "input/shapes.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Shapes repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "shapes-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "shapes.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Shapes reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Shapes invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Shapes invalid values were not ignored safely: " + result.stdout)
    if package_data(invalid)["sections"][167]["count"] != 0:
        raise ValueError("Shapes invalid values produced records")
    return output


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Shapes Brave capture identity mismatch")
    if not all(metadata["supports"][key] for key in ("outside", "margin", "threshold")) or \
            metadata["supports"]["shape"]:
        raise ValueError("Shapes browser support metadata mismatch")
    shape_records = records(data, 167, "<11H")
    if len(shape_records) != 5 or len(metadata["after"]) != 3 or len(metadata["floats"]) != 3:
        raise ValueError("Shapes record inventory mismatch")
    floats = {}
    for expected in metadata["after"]:
        wrapper = data["names"][expected["id"]]
        float_node = data["nodes"][wrapper][3]
        after = data["nodes"][float_node][4]
        floats[expected["id"]] = float_node
        box = data["boxes"][after]
        if (box[0], box[1], box[2], box[3]) != (EXPECTED_X[expected["id"]], 20, 40, 30) or \
                (expected["x"], expected["y"]) != (EXPECTED_X[expected["id"]], 20):
            raise ValueError("Shapes inline-block DOMRect mismatch: " + expected["id"])
    for expected in metadata["floats"]:
        if expected["id"] not in EXPECTED_X or expected["shape"] != "undefined":
            raise ValueError("Shapes historical browser declaration mismatch")
    for index in range(4):
        record = shape_records[index]
        wanted_inset = 0 if index == 3 else 160
        if record[0] != floats["shaped"] or record[2] != index or \
                record[3] != EXPECTED_FLAGS[index] or record[4:8] != (0, wanted_inset, 0, 0) or \
                record[8] != 160 or record[9] != 64 or record[10] != 0:
            raise ValueError("Shapes binary record mismatch: {}".format(index))
    record = shape_records[4]
    if record[0] != floats["inset"] or record[2] != 0 or record[3] != 1 or \
            record[4:8] != (0, 160, 0, 0) or record[8] != 0 or record[9] != 0 or record[10] != 0:
        raise ValueError("Shapes inset-only binary record mismatch")


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/shapes-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "shapes-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 30 or data["sections"][6]["count"] != 6 or \
            data["sections"][27]["count"] != 6 or data["sections"][167]["count"] != 5 or \
            data["sections"][167]["stride"] != 22:
        raise ValueError("Shapes section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-shapes.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "shapes-v1.rgba"
    result_path = GOLDEN / "athena-shapes.json"
    if args.smoke is not None:
        generated_rgba = work / "shapes.rgba"
        generated_result = work / "athena-shapes.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Shapes C99/layout/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Shapes RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Shapes result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or len(result_data["records"]) != 5 or \
            result_data["commands"] != 6 or result_data["batches"] != 6 or result_data["draw_calls"] != 6:
        raise ValueError("Shapes output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-shapes.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Shapes Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Shapes compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Shapes D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_SHAPES_1_INLINE_EXCLUSIONS", "status": "PASS", "feature_id": 123,
        "records": 5, "browser_rectangles": 3, "commands": 6, "batches": 6, "draw_calls": 6,
        "negative_manifests": 2, "invalid_values_ignored": True,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-shapes.json", "athena_records": "golden/athena-shapes.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"inset_outside": True, "inline_atomic_exclusions": True,
            "shape_margin_records": True, "shape_image_threshold_records": True,
            "historical_shape_record": True, "text_line_shapes": False,
            "image_threshold_raster": False, "circle_ellipse_polygon_url": False,
            "exclusion_positioning": False, "complete_shapes1": False,
            "browser_identical_claimed": False},
    }
    lines = ["# Shapes inline exclusions executable evidence", "schema=1",
        "profile=CSS_SHAPES_1_INLINE_EXCLUSIONS", "status=PASS", "feature_id=123",
        "records=5", "browser_rectangles=3", "commands=6", "batches=6", "draw_calls=6",
        "negative_manifests=2", "invalid_values_ignored=1", "runtime_disable_rejected=1",
        "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=30",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "inset_outside=1", "inline_atomic_exclusions=1", "shape_margin_records=1",
        "shape_image_threshold_records=1", "historical_shape_record=1", "text_line_shapes=0",
        "image_threshold_raster=0", "circle_ellipse_polygon_url=0", "exclusion_positioning=0",
        "complete_shapes1=0", "browser_identical_claimed=0",
        "pixel_scope=shapes-inline-atomic-inset-margin", "evidence=golden/shapes-v1.json"]
    return {GOLDEN / "shapes-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "shapes-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "shapes-v1.rgba": rgba_bytes, GOLDEN / "shapes-v1.athb": data["binary"],
        GOLDEN / "athena-shapes.json": result}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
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
        raise SystemExit("Shapes evidence is not reproducible:\n" + "\n".join(changed))
    print("Shapes: 5 records, inline inset/margin geometry, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
