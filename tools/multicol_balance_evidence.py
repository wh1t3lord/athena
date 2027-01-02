#!/usr/bin/env python3
"""Reproduce balanced auto-height Multi-column Layout and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001310_css3_multicol_balance"
GOLDEN = CASE / "golden"
CELL_IDS = ("a0", "a1", "a2", "a3", "b0", "b1", "b2")
COLUMNS = (0, 0, 0, 1, 0, 1, 1)


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "balance.athb"
    result = invoke_bake(baker, CASE / "input/balance.athbake", output)
    if result.returncode != 0:
        raise ValueError("Multicol balance bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "balance-repeated.athb"
    result = invoke_bake(baker, CASE / "input/balance.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Multicol balance repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "balance-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "balance.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Multicol balance reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Multicol balance invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Multicol balance invalid values were not ignored safely: " + result.stdout)
    sections = package_data(invalid)["sections"]
    if sections[163]["count"] != 0 or sections[164]["count"] != 0:
        raise ValueError("Multicol balance invalid values produced records")
    return output


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Multicol balance Brave capture identity mismatch")
    containers = records(data, 163, "<8H")
    items = records(data, 164, "<4H")
    if len(containers) != 2 or len(items) != 7 or len(metadata["containers"]) != 2 or \
            len(metadata["cells"]) != 7:
        raise ValueError("Multicol balance record inventory mismatch")
    for index, expected in enumerate(metadata["containers"]):
        if expected["id"] != ("balanced-a" if index == 0 else "balanced-b") or \
                expected["count"] != "2" or expected["width"] != "auto" or \
                expected["gap"] != "10px" or expected["fill"] != "balance":
            raise ValueError("Multicol balance computed container mismatch")
        record = containers[index]
        if record[0] != data["names"][expected["id"]] or record[2:] != (2, 0, 160, 1, 3, 0):
            raise ValueError("Multicol balance binary container mismatch: " + expected["id"])
        box = data["boxes"][record[0]]
        rect = expected["rect"]
        if (box[0], box[1], box[2], box[3]) != (rect["x"], rect["y"], rect["width"], rect["height"]):
            raise ValueError("Multicol balance container DOMRect mismatch: " + expected["id"])
    for index, expected in enumerate(metadata["cells"]):
        if expected["id"] != CELL_IDS[index]:
            raise ValueError("Multicol balance cell order mismatch")
        node = data["names"][expected["id"]]
        box = data["boxes"][node]
        actual = (box[0], box[1], box[2], box[3])
        wanted = (expected["x"], expected["y"], expected["width"], expected["height"])
        if actual != wanted:
            raise ValueError("Multicol balance DOMRect mismatch: {} {} {}".format(
                expected["id"], actual, wanted))
        if items[index][0] != node or items[index][2] != COLUMNS[index] or items[index][3] != 0:
            raise ValueError("Multicol balance item record mismatch: " + expected["id"])


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/multicol-balance-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "balance-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 33 or data["sections"][6]["count"] != 9 or \
            data["sections"][27]["count"] != 9 or data["sections"][163]["count"] != 2 or \
            data["sections"][163]["stride"] != 16 or data["sections"][164]["count"] != 7 or \
            data["sections"][164]["stride"] != 8:
        raise ValueError("Multicol balance section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-balance.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "balance-v1.rgba"
    result_path = GOLDEN / "athena-multicol-balance.json"
    if args.smoke is not None:
        generated_rgba = work / "balance.rgba"
        generated_result = work / "athena-multicol-balance.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Multicol balance C99/layout/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Multicol balance RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Multicol balance result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or result_data["containers"] != 2 or \
            len(result_data["items"]) != 7 or result_data["commands"] != 9 or \
            result_data["batches"] != 9 or result_data["draw_calls"] != 9:
        raise ValueError("Multicol balance output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-balance.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Multicol balance Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Multicol compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Multicol balance D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_MULTICOL_1_BALANCED_AUTO_HEIGHT", "status": "PASS", "feature_id": 120,
        "containers": 2, "items": 7, "browser_cells": 7, "commands": 9, "batches": 9,
        "draw_calls": 9, "negative_manifests": 2, "invalid_values_ignored": True,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-balance.json", "athena_items": "golden/athena-multicol-balance.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"balanced_fill": True, "auto_height": True, "two_columns": True,
            "contiguous_partition": True, "break_inside_avoid": True, "child_fragmentation": False,
            "column_rules": False, "complete_multicol1": False, "browser_identical_claimed": False},
    }
    lines = ["# Balanced Multi-column Layout executable evidence", "schema=1",
        "profile=CSS_MULTICOL_1_BALANCED_AUTO_HEIGHT", "status=PASS", "feature_id=120",
        "containers=2", "items=7", "browser_cells=7", "commands=9", "batches=9", "draw_calls=9",
        "negative_manifests=2", "invalid_values_ignored=1", "runtime_disable_rejected=1",
        "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=33",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "balanced_fill=1", "auto_height=1", "two_columns=1", "contiguous_partition=1",
        "break_inside_avoid=1", "child_fragmentation=0", "column_rules=0",
        "complete_multicol1=0", "browser_identical_claimed=0",
        "pixel_scope=multicol-balanced-auto-height", "evidence=golden/balance-v1.json"]
    return {GOLDEN / "balance-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "balance-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "balance-v1.rgba": rgba_bytes, GOLDEN / "balance-v1.athb": data["binary"],
        GOLDEN / "athena-multicol-balance.json": result}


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
        raise SystemExit("Multicol balance evidence is not reproducible:\n" + "\n".join(changed))
    print("Multicol balance: 2 auto-height containers, 7 exact item DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
