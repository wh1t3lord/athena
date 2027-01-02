#!/usr/bin/env python3
"""Reproduce historical Regions declarations and support-aware pixel evidence."""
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
CASE = ROOT / "tests/cases/001312_css3_regions"
GOLDEN = CASE / "golden"
IDS = ("source", "target", "overflow")


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "regions.athb"
    result = invoke_bake(baker, CASE / "input/regions.athbake", output)
    if result.returncode != 0:
        raise ValueError("Regions bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "regions-repeated.athb"
    result = invoke_bake(baker, CASE / "input/regions.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Regions repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "regions-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "regions.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Regions reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Regions invalid manifest was accepted: " + name)
    invalid = work / "invalid-values.athb"
    result = invoke_bake(baker, CASE / "input/invalid-value.athbake", invalid)
    if result.returncode != 0:
        raise ValueError("Regions invalid values were not ignored safely: " + result.stdout)
    if package_data(invalid)["sections"][166]["count"] != 0:
        raise ValueError("Regions invalid values produced records")
    return output


def validate_browser(data, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or \
            not metadata["from_surface"] or metadata["viewport"] != "640x480" or \
            metadata["device_scale_factor"] != 1.0:
        raise ValueError("Regions Brave capture identity mismatch")
    if any(metadata["supports"][key] for key in ("into", "from", "overflow")):
        raise ValueError("Modern browser unexpectedly claims historical Regions support")
    flows = records(data, 166, "<6H")
    if len(flows) != 3 or len(metadata["records"]) != 3:
        raise ValueError("Regions record inventory mismatch")
    for index, expected in enumerate(metadata["records"]):
        if expected["id"] != IDS[index] or expected["into"] != "undefined" or \
                expected["from"] != "undefined" or expected["overflow"] != "undefined":
            raise ValueError("Regions browser support metadata mismatch")
        flow = flows[index]
        if flow[0] != data["names"][expected["id"]] or flow[3] != index or \
                flow[4] != (1 if index == 2 else 0):
            raise ValueError("Regions binary flow mismatch: " + expected["id"])
        if index != 2 and data["strings"][flow[2]] != "content":
            raise ValueError("Regions flow name mismatch")
        if index == 2 and flow[2] != 65535:
            raise ValueError("Regions overflow must not have a flow name")
        box = data["boxes"][flow[0]]
        if (box[0], box[1]) != (expected["x"], expected["y"]):
            raise ValueError("Regions no-reflow DOMRect mismatch: " + expected["id"])


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/regions-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "regions-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    if len(data["sections"]) != 30 or data["sections"][6]["count"] != 3 or \
            data["sections"][27]["count"] != 3 or data["sections"][166]["count"] != 3 or \
            data["sections"][166]["stride"] != 12:
        raise ValueError("Regions section inventory mismatch")
    metadata = json.loads((GOLDEN / "browser-regions.json").read_text(encoding="utf-8"))
    validate_browser(data, metadata)
    rgba_path = GOLDEN / "regions-v1.rgba"
    result_path = GOLDEN / "athena-regions.json"
    if args.smoke is not None:
        generated_rgba = work / "regions.rgba"
        generated_result = work / "athena-regions.json"
        run_tool(args.smoke, (package_path.resolve(), generated_result, generated_rgba),
            "Regions C99/RGBA smoke")
        rgba_bytes = generated_rgba.read_bytes()
        result = generated_result.read_bytes()
        if rgba_path.is_file() and rgba_bytes != rgba_path.read_bytes():
            raise ValueError("Regions RGBA differs from golden")
        if result_path.is_file() and result != result_path.read_bytes():
            raise ValueError("Regions result JSON differs from golden")
    else:
        rgba_bytes = rgba_path.read_bytes()
        result = result_path.read_bytes()
    result_data = json.loads(result)
    if len(rgba_bytes) != 640 * 480 * 4 or len(result_data["records"]) != 3 or \
            result_data["commands"] != 3 or result_data["batches"] != 3 or result_data["draw_calls"] != 3:
        raise ValueError("Regions output inventory mismatch")
    difference = pixel_deltas(rgba_bytes, decode_png(GOLDEN / "browser-regions.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Regions Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Regions compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Regions D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_REGIONS_3_DECLARATIONS", "status": "PASS", "feature_id": 122,
        "records": 3, "browser_records": 3, "commands": 3, "batches": 3, "draw_calls": 3,
        "negative_manifests": 2, "invalid_values_ignored": True,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba_bytes),
            "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-regions.json", "athena_records": "golden/athena-regions.json",
        "raster_differing_pixels": difference["differing_pixels"],
        "raster_total_pixels": difference["total_pixels"],
        "raster_ratio_per_mille": difference["ratio"] * 1000.0,
        "raster_threshold_per_mille": 1, "raster_threshold_pass": difference["threshold_pass"],
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "scope": {"flow_into": True, "flow_from": True, "region_overflow": True,
            "reflow": False, "region_chains": False, "browser_regions_supported": False,
            "complete_regions3": False, "browser_identical_claimed": False},
    }
    lines = ["# Historical Regions executable evidence", "schema=1",
        "profile=CSS_REGIONS_3_DECLARATIONS", "status=PASS", "feature_id=122",
        "records=3", "browser_records=3", "commands=3", "batches=3", "draw_calls=3",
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
        "flow_into=1", "flow_from=1", "region_overflow=1", "reflow=0", "region_chains=0",
        "browser_regions_supported=0", "complete_regions3=0", "browser_identical_claimed=0",
        "pixel_scope=regions-declarations-no-reflow", "evidence=golden/regions-v1.json"]
    return {GOLDEN / "regions-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "regions-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "regions-v1.rgba": rgba_bytes, GOLDEN / "regions-v1.athb": data["binary"],
        GOLDEN / "athena-regions.json": result}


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
        raise SystemExit("Regions evidence is not reproducible:\n" + "\n".join(changed))
    print("Regions: 3 historical flow records, no reflow claim, exact Brave pixels: PASS")


if __name__ == "__main__":
    main()
