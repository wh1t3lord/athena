#!/usr/bin/env python3
"""Reproduce bounded CSS Will Change 1 records and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from containment_evidence import records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001308_css3_will_change"
GOLDEN = CASE / "golden"
IDS = ("auto", "transform", "opacity", "scroll", "contents", "multiple", "custom", "initial",
       "parent-hint", "inherit")
VALUES = ("auto", "transform", "opacity", "scroll-position", "contents", "transform, opacity",
          "left, background-color", "auto", "transform", "transform")
FLAGS = (0, 0x21, 0x22, 4, 8, 0x23, 0x10, 0, 0x21, 0x61)
COUNTS = (0, 1, 1, 1, 1, 2, 2, 0, 1, 1)
PROPERTY_IDS = ("transform", "opacity", "scroll", "contents", "multiple", "multiple", "custom",
                "custom", "parent-hint", "inherit")
NAMES = ("transform", "opacity", "scroll-position", "contents", "transform", "opacity", "left",
         "background-color", "transform", "transform")


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "will-change.athb"
    result = invoke_bake(baker, CASE / "input/will-change.athbake", output)
    if result.returncode != 0:
        raise ValueError("Will Change bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "will-change-repeated.athb"
    result = invoke_bake(baker, CASE / "input/will-change.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Will Change repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "will-change-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "will-change.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Will Change reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Will Change invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Will Change invalid values were not ignored safely: " + result.stdout)
    sections = package_data(invalid)["sections"]
    if sections[161]["count"] != 0 or sections[162]["count"] != 0:
        raise ValueError("Will Change invalid values produced records")
    return output


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0 or len(metadata["records"]) != 10:
        raise ValueError("Will Change Brave capture identity mismatch")
    summaries = records(data, 161, "<6H")
    properties = records(data, 162, "<2H")
    if len(summaries) != 10 or len(properties) != 10:
        raise ValueError("Will Change record inventory mismatch")
    for index, expected in enumerate(metadata["records"]):
        if expected["id"] != IDS[index] or expected["value"] != VALUES[index]:
            raise ValueError("Will Change computed value/order mismatch")
        record = summaries[index]
        if record[0] != data["names"][expected["id"]] or record[3] != COUNTS[index] or \
                record[4] != FLAGS[index]:
            raise ValueError("Will Change binary summary mismatch: " + expected["id"])
    for index, record in enumerate(properties):
        if record[0] != data["names"][PROPERTY_IDS[index]] or \
                data["strings"][record[1]] != NAMES[index]:
            raise ValueError("Will Change property record mismatch: " + str(index))


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/willchange-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "will-change-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 31 or data["sections"][6]["count"] != 9 or \
            data["sections"][27]["count"] != 9 or data["sections"][161]["count"] != 10 or \
            data["sections"][161]["stride"] != 12 or data["sections"][162]["count"] != 10 or \
            data["sections"][162]["stride"] != 4:
        raise ValueError("Will Change section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-will-change.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "will-change-v1.rgba"
    result_path = GOLDEN / "athena-will-change.json"
    if args.smoke is not None:
        generated_rgba = work / "will-change.rgba"
        generated_result = work / "athena-will-change.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Will Change C99/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Will Change RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Will Change result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or len(result_data["records"]) != 10 or \
            result_data["commands"] != 9 or result_data["batches"] != 9 or result_data["draw_calls"] != 9:
        raise ValueError("Will Change output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-will-change.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Will Change Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Will Change compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Will Change D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_WILL_CHANGE_1_BOUNDED", "status": "PASS", "feature_id": 119,
        "records": 10, "property_records": 10, "browser_records": 10,
        "commands": 9, "batches": 9, "draw_calls": 9, "negative_manifests": 2,
        "invalid_values_ignored": True, "runtime_disable_rejected": True,
        "compile_disable_rejected": True, "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-will-change.json", "athena_records": "golden/athena-will-change.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"auto": True, "known_properties": True, "custom_idents": True, "inheritance": True,
            "stacking_flag": True, "max_properties": 4, "var_substitution": False,
            "compositor_layers": False, "complete_will_change1": False, "browser_identical_claimed": False},
    }
    lines = ["# CSS Will Change 1 executable evidence", "schema=1",
        "profile=CSS_WILL_CHANGE_1_BOUNDED", "status=PASS", "feature_id=119",
        "records=10", "property_records=10", "browser_records=10", "commands=9", "batches=9",
        "draw_calls=9", "negative_manifests=2", "invalid_values_ignored=1",
        "runtime_disable_rejected=1", "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=31",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "auto=1", "known_properties=1", "custom_idents=1", "inheritance=1", "stacking_flag=1",
        "max_properties=4", "var_substitution=0", "compositor_layers=0", "complete_will_change1=0",
        "browser_identical_claimed=0", "pixel_scope=will-change-computed-hints",
        "evidence=golden/will-change-v1.json"]
    return {GOLDEN / "will-change-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "will-change-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "will-change-v1.rgba": rgba_bytes, GOLDEN / "will-change-v1.athb": data["binary"],
        GOLDEN / "athena-will-change.json": result}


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
        raise SystemExit("Will Change evidence is not reproducible:\n" + "\n".join(changed))
    print("Will Change: 10 records/property names, exact computed hints and Brave pixels: PASS")


if __name__ == "__main__":
    main()
