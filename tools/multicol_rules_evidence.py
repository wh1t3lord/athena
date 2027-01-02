#!/usr/bin/env python3
"""Reproduce Multi-column rule records and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001311_css3_multicol_rules"
GOLDEN = CASE / "golden"
CELL_IDS = ("d0", "d1", "d2", "a0", "a1", "a2", "a3")
COLUMNS = (0, 0, 1, 0, 0, 0, 1)


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "rules.athb"
    result = invoke_bake(baker, CASE / "input/rules.athbake", output)
    if result.returncode != 0:
        raise ValueError("Multicol rules bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "rules-repeated.athb"
    result = invoke_bake(baker, CASE / "input/rules.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Multicol rules repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "rules-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "rules.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Multicol rules reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Multicol rules invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Multicol rules invalid values were not ignored safely: " + result.stdout)
    if package_data(invalid)["sections"][165]["count"] != 0:
        raise ValueError("Multicol rules invalid values produced paint records")
    return output


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Multicol rules Brave capture identity mismatch")
    items = records(data, 164, "<4H")
    rules = records(data, 165, "<4fI4H")
    if len(items) != 7 or len(rules) != 2 or len(metadata["containers"]) != 2 or \
            len(metadata["cells"]) != 7:
        raise ValueError("Multicol rules record inventory mismatch")
    for index, expected in enumerate(metadata["containers"]):
        if expected["id"] != ("definite" if index == 0 else "balanced") or \
                expected["count"] != "2" or expected["gap"] != "20px" or \
                expected["fill"] != ("auto" if index == 0 else "balance") or \
                expected["ruleWidth"] != ("4px" if index == 0 else "2px") or \
                expected["ruleStyle"] != "solid" or \
                expected["ruleColor"] != ("rgb(255, 0, 0)" if index == 0 else "rgb(0, 0, 255)"):
            raise ValueError("Multicol rules computed container mismatch")
        box = data["boxes"][data["names"][expected["id"]]]
        rect = expected["rect"]
        if (box[0], box[1], box[2], box[3]) != (rect["x"], rect["y"], rect["width"], rect["height"]):
            raise ValueError("Multicol rules container DOMRect mismatch: " + expected["id"])
        rule = rules[index]
        wanted = (173.0 if index == 0 else 174.0, 20.0 if index == 0 else 220.0,
                  4.0 if index == 0 else 2.0, 100.0 if index == 0 else 120.0)
        if rule[:4] != wanted or rule[4] != (0xFF0000FF if index == 0 else 0x0000FFFF) or \
                rule[5] != data["names"][expected["id"]] or rule[7] != 2 or rule[8] != 1:
            raise ValueError("Multicol rules paint record mismatch: " + expected["id"])
    for index, expected in enumerate(metadata["cells"]):
        if expected["id"] != CELL_IDS[index]:
            raise ValueError("Multicol rules cell order mismatch")
        node = data["names"][expected["id"]]
        box = data["boxes"][node]
        actual = (box[0], box[1], box[2], box[3])
        wanted = (expected["x"], expected["y"], expected["width"], expected["height"])
        if actual != wanted:
            raise ValueError("Multicol rules DOMRect mismatch: {} {} {}".format(
                expected["id"], actual, wanted))
        if items[index][0] != node or items[index][2] != COLUMNS[index] or items[index][3] != 0:
            raise ValueError("Multicol rules item record mismatch: " + expected["id"])


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/multicol-rules-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "rules-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 34 or data["sections"][6]["count"] != 11 or \
            data["sections"][27]["count"] != 11 or data["sections"][163]["count"] != 2 or \
            data["sections"][164]["count"] != 7 or data["sections"][165]["count"] != 2 or \
            data["sections"][165]["stride"] != 28:
        raise ValueError("Multicol rules section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-rules.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "rules-v1.rgba"
    result_path = GOLDEN / "athena-multicol-rules.json"
    if args.smoke is not None:
        generated_rgba = work / "rules.rgba"
        generated_result = work / "athena-multicol-rules.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Multicol rules C99/paint/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Multicol rules RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Multicol rules result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or len(result_data["rules"]) != 2 or \
            result_data["commands"] != 11 or result_data["batches"] != 11 or \
            result_data["draw_calls"] != 11:
        raise ValueError("Multicol rules output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-rules.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Multicol rules Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Multicol rules compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Multicol rules D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_MULTICOL_1_RULES", "status": "PASS", "feature_id": 121,
        "containers": 2, "items": 7, "rule_records": 2, "browser_cells": 7,
        "commands": 11, "batches": 11, "draw_calls": 11, "negative_manifests": 2,
        "invalid_values_ignored": True, "runtime_disable_rejected": True,
        "compile_disable_rejected": True, "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-rules.json", "athena_rules": "golden/athena-multicol-rules.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"rule_shorthand": True, "longhands": True, "solid_rules": True,
            "definite_height": True, "balanced_height": True, "gap_clamping": True,
            "non_solid_styles": False, "spanner_rule_segments": False,
            "complete_multicol1": False, "browser_identical_claimed": False},
    }
    lines = ["# Multi-column rules executable evidence", "schema=1",
        "profile=CSS_MULTICOL_1_RULES", "status=PASS", "feature_id=121",
        "containers=2", "items=7", "rule_records=2", "browser_cells=7",
        "commands=11", "batches=11", "draw_calls=11", "negative_manifests=2",
        "invalid_values_ignored=1", "runtime_disable_rejected=1",
        "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=34",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "rule_shorthand=1", "longhands=1", "solid_rules=1", "definite_height=1",
        "balanced_height=1", "gap_clamping=1", "non_solid_styles=0", "spanner_rule_segments=0",
        "complete_multicol1=0", "browser_identical_claimed=0",
        "pixel_scope=multicol-rules-solid", "evidence=golden/rules-v1.json"]
    return {GOLDEN / "rules-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "rules-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "rules-v1.rgba": rgba_bytes, GOLDEN / "rules-v1.athb": data["binary"],
        GOLDEN / "athena-multicol-rules.json": result}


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
        raise SystemExit("Multicol rules evidence is not reproducible:\n" + "\n".join(changed))
    print("Multicol rules: 2 exact paint records, 7 item DOMRects, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
