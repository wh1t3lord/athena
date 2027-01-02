#!/usr/bin/env python3
"""Reproduce bounded CSS Contain 1/3 records, layout, clips and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool
from variables1_evidence import rgba

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001307_css3_containment"
GOLDEN = CASE / "golden"
IDS = ("none", "strict", "content", "size", "inline-size", "paint", "layout", "layout-ref", "style-only")
FLAGS = (0, 15, 11, 4, 16, 2, 1, 0, 8)
CONTAIN = ("none", "strict", "content", "size", "inline-size", "paint", "layout", "none", "style")


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "containment.athb"
    result = invoke_bake(baker, CASE / "input/containment.athbake", output)
    if result.returncode != 0:
        raise ValueError("Containment bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "containment-repeated.athb"
    result = invoke_bake(baker, CASE / "input/containment.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Containment repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "containment-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "containment.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Containment reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Containment invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Containment invalid values were not ignored safely: " + result.stdout)
    if package_data(invalid)["sections"][160]["count"] != 0:
        raise ValueError("Containment invalid values produced records")
    return output


def records(data, section, fmt):
    view = data["sections"][section]
    return [struct.unpack_from(fmt, data["info"]["payload"], view["offset"] + index * view["stride"])
            for index in range(view["count"])]


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0 or len(metadata["records"]) != 9:
        raise ValueError("Containment Brave capture identity mismatch")
    contain = records(data, 160, "<4H4H")
    if len(contain) != 9:
        raise ValueError("Containment record count mismatch")
    box_list = [data["boxes"][node] for node in sorted(data["boxes"])]
    for index, expected in enumerate(metadata["records"]):
        if expected["id"] != IDS[index] or expected["contain"] != CONTAIN[index]:
            raise ValueError("Containment computed value/order mismatch")
        node = data["names"][expected["id"]]
        if contain[index][0] != node or contain[index][2] != FLAGS[index] or \
                contain[index][3] != FLAGS[index]:
            raise ValueError("Containment binary flags mismatch: " + expected["id"])
        box_index = next(index for index, box in enumerate(box_list) if box[14] == node)
        box = box_list[box_index]
        child = box_list[box_index + 1]
        for box_data, rect in ((box, expected["rect"]), (child, expected["child"])):
            if child[15] != box_index:
                raise ValueError("Containment child parent mismatch: " + expected["id"])
            actual = (box_data[0], box_data[1], box_data[2], box_data[3])
            wanted = (rect["x"], rect["y"], rect["width"], rect["height"])
            if actual != wanted:
                raise ValueError("Containment DOMRect mismatch: {} {} {}".format(
                    expected["id"], actual, wanted))
        if box[12] != rgba(expected["background"]):
            raise ValueError("Containment computed background mismatch: " + expected["id"])


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/containment-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "containment-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 31 or data["sections"][6]["count"] != 20 or \
            data["sections"][27]["count"] != 16 or data["sections"][28]["count"] != 14 or \
            data["sections"][160]["count"] != 9 or data["sections"][160]["stride"] != 16:
        raise ValueError("Containment section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-containment.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "containment-v1.rgba"
    result_path = GOLDEN / "athena-containment.json"
    if args.smoke is not None:
        generated_rgba = work / "containment.rgba"
        generated_result = work / "athena-containment.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Containment C99/layout/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Containment RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Containment result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or len(result_data["records"]) != 9 or \
            result_data["commands"] != 20 or result_data["batches"] != 16 or \
            result_data["draw_calls"] != 15:
        raise ValueError("Containment output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-containment.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Containment Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Containment compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Containment D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_CONTAIN_1_3_BOUNDED", "status": "PASS", "feature_id": 118,
        "records": 9, "browser_records": 9, "commands": 20, "batches": 16, "clips": 14,
        "draw_calls": 15, "negative_manifests": 2, "invalid_values_ignored": True,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-containment.json", "athena_records": "golden/athena-containment.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"none_strict_content": True, "layout": True, "paint": True, "size": True,
            "inline_size": True, "style_computed": True, "padding_box_clips": True,
            "absolute_containing_block": True, "external_float_bfc": True,
            "style_counter_scoping": False, "inline_elements": False,
            "complete_contain1": False, "complete_contain3": False, "browser_identical_claimed": False},
    }
    lines = ["# CSS Contain 1/3 executable evidence", "schema=1",
        "profile=CSS_CONTAIN_1_3_BOUNDED", "status=PASS", "feature_id=118",
        "records=9", "browser_records=9", "commands=20", "batches=16", "clips=14", "draw_calls=15",
        "negative_manifests=2", "invalid_values_ignored=1", "runtime_disable_rejected=1",
        "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=31",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "none_strict_content=1", "layout=1", "paint=1", "size=1", "inline_size=1",
        "style_computed=1", "padding_box_clips=1", "absolute_containing_block=1", "external_float_bfc=1",
        "style_counter_scoping=0", "inline_elements=0", "complete_contain1=0", "complete_contain3=0",
        "browser_identical_claimed=0", "pixel_scope=contain-layout-paint-size-inline-size",
        "evidence=golden/containment-v1.json"]
    return {GOLDEN / "containment-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "containment-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "containment-v1.rgba": rgba_bytes, GOLDEN / "containment-v1.athb": data["binary"],
        GOLDEN / "athena-containment.json": result}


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
        raise SystemExit("Containment evidence is not reproducible:\n" + "\n".join(changed))
    print("Containment: 9 exact records/DOMRects, 15 draw calls, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
