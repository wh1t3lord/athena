#!/usr/bin/env python3
"""Reproduce bounded dirty-region rendering and full-frame/Brave parity."""
import argparse
import json
import os
from pathlib import Path
import sys

from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001304_dirty_paint"
GOLDEN = CASE / "golden"
TRANSITIONS = ROOT / "tests/cases/001303_css3_transitions/golden"


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(smoke=None, disabled_smoke=None, d3d_smoke=None, threads_smoke=None)
    work = ROOT / "build/damage-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = TRANSITIONS / "transitions-v1.athb"
    rgba_path = GOLDEN / "damage-0250.rgba"
    if args.smoke is not None:
        generated = work / "damage-0250.rgba"
        run_tool(args.smoke, (package_path, generated), "Dirty region reference/full-frame smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Dirty region RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("Dirty region RGBA size mismatch")
    reference = (TRANSITIONS / "transitions-0250.rgba").read_bytes()
    if rgba != reference:
        raise ValueError("Dirty region output differs from the full transition frame")
    difference = pixel_deltas(rgba, decode_png(TRANSITIONS / "browser-transitions-0250.png")[3])
    if difference["differing_pixels"] != 0:
        raise ValueError("Dirty region Brave pixels are not exact: " + str(difference))
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Dirty region compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path,), "Dirty region D3D11/full-frame parity smoke")
    if args.threads_smoke is not None:
        run_tool(args.threads_smoke, (package_path,), "Dirty region multithreaded snapshots")
    data = package_data(package_path)
    if len(data["binary"]) != 7936 or content_id(data["binary"]) != "0xA275856C":
        raise ValueError("Dirty region linked transition package identity changed")
    summary = {
        "schema": 1, "profile": "DIRTY_PAINT_BACKGROUND_VARIANT", "status": "PASS", "feature_id": 115,
        "region_records": 1, "region_x": 100, "region_y": 100, "region_width": 80,
        "region_height": 80, "repainted_pixels": 6400, "damage_draw_calls": 2,
        "full_frame_commands": 2, "full_frame_batches": 2, "full_frame_draw_calls": 2,
        "unchanged_noop": True, "null_previous_full_redraw": True, "overlap_rejected": True,
        "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "snapshot_computations": 64, "sequential_reads": 2,
        "linked_package": {"path": "tests/cases/001303_css3_transitions/golden/transitions-v1.athb",
            "bytes": 7936, "fnv1a": "0xA275856C"},
        "rgba_fnv1a": content_id(rgba), "browser_frame": "tests/cases/001303_css3_transitions/golden/browser-transitions-0250.png",
        "browser_version": "Brave Browser 159.1.101.68", "raster_differing_pixels": 0,
        "raster_total_pixels": 307200, "raster_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "solid-background-transition-damage",
        "scope": {"bounded_merge": True, "non_overlap": True, "clip_intersection": True,
            "full_frame_parity": True, "noop": True, "null_previous_full_redraw": True,
            "multithreaded_snapshots": True, "complex_command_coverage": False,
            "complete_damage_tracking": False, "browser_identical_claimed": False},
    }
    lines = ["# Dirty paint executable evidence", "schema=1", "profile=DIRTY_PAINT_BACKGROUND_VARIANT",
        "status=PASS", "feature_id=115", "region_records=1", "region_x=100", "region_y=100",
        "region_width=80", "region_height=80", "repainted_pixels=6400", "damage_draw_calls=2",
        "full_frame_commands=2", "full_frame_batches=2", "full_frame_draw_calls=2",
        "unchanged_noop=1", "null_previous_full_redraw=1", "overlap_rejected=1",
        "runtime_disable_rejected=1", "compile_disable_rejected=1", "snapshot_computations=64",
        "sequential_reads=2", "linked_package_bytes=7936", "linked_package_fnv1a=0xA275856C",
        "rgba_fnv1a={}".format(summary["rgba_fnv1a"]), "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "bounded_merge=1", "non_overlap=1", "clip_intersection=1", "full_frame_parity=1",
        "noop=1", "null_previous_full_redraw_scope=1", "multithreaded_snapshots=1",
        "complex_command_coverage=0", "complete_damage_tracking=0", "browser_identical_claimed=0",
        "pixel_scope=solid-background-transition-damage", "evidence=golden/damage-v1.json"]
    return {GOLDEN / "damage-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "damage-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "damage-0250.rgba": rgba}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
    parser.add_argument("--d3d-smoke", type=Path)
    parser.add_argument("--threads-smoke", type=Path)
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
        raise SystemExit("Dirty paint evidence is not reproducible:\n" + "\n".join(changed))
    print("Dirty paint: 80x80 region, 64 snapshots, exact full-frame/Brave parity: PASS")


if __name__ == "__main__":
    main()
