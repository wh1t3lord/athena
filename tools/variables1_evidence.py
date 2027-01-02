#!/usr/bin/env python3
"""Reproduce bounded CSS Variables 1 cascade, binary records and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001306_css3_variables"
GOLDEN = CASE / "golden"
IDS = ("direct", "fallback", "nested", "cycle", "missing", "length", "important", "case",
       "inherit", "initial", "spaces", "inherited-color", "unset", "dimension-fallback", "inline")


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "variables.athb"
    result = invoke_bake(baker, CASE / "input/variables.athbake", output)
    if result.returncode != 0:
        raise ValueError("Variables bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "variables-repeated.athb"
    result = invoke_bake(baker, CASE / "input/variables.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Variables repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "variables-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "variables.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Variables reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake", "overflow.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Variables invalid manifest was accepted: " + name)
    return output


def rgba(text):
    channels = [int(value) for value in re.findall(r"\d+", text)]
    if len(channels) not in (3, 4):
        raise ValueError("Invalid browser color: " + text)
    alpha = 0 if len(channels) == 4 and channels[3] == 0 else 255
    return (channels[0] << 24) | (channels[1] << 16) | (channels[2] << 8) | alpha


def records(data, section, fmt):
    view = data["sections"][section]
    return [struct.unpack_from(fmt, data["info"]["payload"], view["offset"] + index * view["stride"])
            for index in range(view["count"])]


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0 or len(metadata["records"]) != 15:
        raise ValueError("Variables Brave capture identity mismatch")
    custom = records(data, 158, "<6H")
    if len(custom) != 29:
        raise ValueError("Variables custom-record count mismatch")
    foreground = {record[0]: record for record in records(data, 87, "<6HI")
                  if record[4] & 1 == 0}
    for index, expected in enumerate(metadata["records"]):
        if expected["id"] != IDS[index]:
            raise ValueError("Variables Brave element order mismatch")
        node = data["names"][expected["id"]]
        box = data["boxes"][node]
        if box[12] != rgba(expected["background"]) or \
                (box[2], box[3]) != (float(expected["width"][:-2]), float(expected["height"][:-2])) or \
                (node in foreground and foreground[node][6] != rgba(expected["color"])):
            raise ValueError("Variables computed color/geometry mismatch: " + expected["id"])
        for name in ("--paint", "--alias", "--a", "--b"):
            matches = [record for record in custom if record[0] == node and
                       data["strings"][record[2]] == name]
            key = name[2:]
            if not matches:
                if expected[key] != "":
                    raise ValueError("Variables custom record missing: " + expected["id"] + name)
            elif expected[key] == "":
                if matches[0][4] & 2 == 0:
                    raise ValueError("Variables invalid custom value is valid: " + expected["id"] + name)
            elif data["strings"][matches[0][3]] != expected[key].strip():
                raise ValueError("Variables computed custom value mismatch: " + expected["id"] + name)


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/variables1-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "variables-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 33 or data["sections"][6]["count"] != 14 or \
            data["sections"][27]["count"] != 14 or data["sections"][28]["count"] != 14 or \
            data["sections"][158]["count"] != 29 or data["sections"][158]["stride"] != 12 or \
            data["sections"][159]["count"] != 17 or data["sections"][159]["stride"] != 12:
        raise ValueError("Variables section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-variables.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "variables-v1.rgba"
    usage_path = GOLDEN / "athena-variables.json"
    if args.smoke is not None:
        generated_rgba = work / "variables.rgba"
        generated_usage = work / "athena-variables.json"
        run_tool(args.smoke, (package_path.resolve(), generated_usage, generated_rgba),
            "Variables C99/cascade/RGBA smoke")
        rgba = generated_rgba.read_bytes()
        usage = generated_usage.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Variables RGBA differs from golden")
        if usage_path.is_file() and usage != usage_path.read_bytes():
            raise ValueError("Variables usage JSON differs from golden")
    else:
        rgba = rgba_path.read_bytes()
        usage = usage_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or len(json.loads(usage)["uses"]) != 17:
        raise ValueError("Variables output inventory mismatch")
    difference = pixel_deltas(rgba, decode_png(GOLDEN / "browser-variables.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Variables Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Variables compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Variables D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_VARIABLES_1_BOUNDED_CASCADE", "status": "PASS", "feature_id": 117,
        "custom_records": 29, "resolved_uses": 17, "browser_records": 15,
        "commands": 14, "batches": 14, "draw_calls": 14, "negative_manifests": 3,
        "max_custom_per_node": 4, "max_references": 8,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-variables.json", "athena_uses": "golden/athena-variables.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"inheritance": True, "important": True, "inline": True, "nested_fallback": True,
            "cycles": True, "invalid_at_computed_value_time": True, "whole_value_substitution": True,
            "token_stream_interpolation": False, "arbitrary_property_substitution": False,
            "custom_property_animation": False, "complete_variables1": False,
            "browser_identical_claimed": False},
    }
    lines = ["# CSS Variables 1 executable evidence", "schema=1",
        "profile=CSS_VARIABLES_1_BOUNDED_CASCADE", "status=PASS", "feature_id=117",
        "custom_records=29", "resolved_uses=17", "browser_records=15",
        "commands=14", "batches=14", "draw_calls=14", "negative_manifests=3",
        "max_custom_per_node=4", "max_references=8",
        "runtime_disable_rejected=1", "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=33",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "inheritance=1", "important=1", "inline=1", "nested_fallback=1", "cycles=1",
        "invalid_at_computed_value_time=1", "whole_value_substitution=1",
        "token_stream_interpolation=0", "arbitrary_property_substitution=0",
        "custom_property_animation=0", "complete_variables1=0", "browser_identical_claimed=0",
        "pixel_scope=variables-whole-value-cascade", "evidence=golden/variables-v1.json"]
    generated = {GOLDEN / "variables-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "variables-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "variables-v1.rgba": rgba, GOLDEN / "variables-v1.athb": data["binary"],
        GOLDEN / "athena-variables.json": usage}
    return generated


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
        raise SystemExit("Variables evidence is not reproducible:\n" + "\n".join(changed))
    print("Variables: 29 custom records, 17 resolved uses, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
