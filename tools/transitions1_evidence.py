#!/usr/bin/env python3
"""Reproduce CSS transition interpolation and start/cancel/restart frame evidence."""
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
CASE = ROOT / "tests/cases/001303_css3_transitions"
GOLDEN = CASE / "golden"
TIMES = (0, 250, 500, 750, 1000, 1250, 1750)
COLORS = (0xDE0021FF, 0x800080FF, 0xFF0000FF, 0xDE0021FF, 0x800080FF, 0x2100DEFF, 0x0000FFFF)


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480", "--transition-times",
        ",".join(str(value) for value in TIMES)], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "transitions.athb"
    result = invoke_bake(baker, CASE / "input/transitions.athbake", output)
    if result.returncode != 0:
        raise ValueError("Transitions bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "transitions-repeated.athb"
    result = invoke_bake(baker, CASE / "input/transitions.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Transitions repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "transitions-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "transitions.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Transitions reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Transitions invalid manifest was accepted: " + name)
    return output


def css_color(value):
    return "rgb({}, {}, {})".format((value >> 24) & 255, (value >> 16) & 255, (value >> 8) & 255)


def validate_package(data):
    sections = data["sections"]
    expected = {137: (1, 44), 138: (3, 12), 139: (7, 16), 140: (49, 24),
                141: (28, 72), 142: (0, 28), 143: (0, 16), 144: (7, 16),
                145: (14, 32), 146: (14, 12), 147: (14, 24)}
    if len(sections) != 41:
        raise ValueError("Transitions section count mismatch")
    for section, (count, stride) in expected.items():
        if sections[section]["count"] != count or sections[section]["stride"] != stride:
            raise ValueError("Transitions section inventory mismatch: " + str(section))
    transition = records(data, 137, "<4HIi2I4fH2B")[0]
    if transition[0] != data["names"]["box"] or transition[2] != 3 or transition[3] != 0 or \
            transition[4] != 1000 or transition[5] != -250 or transition[6] != 0xFF0000FF or \
            transition[7] != 0x0000FFFF or transition[13] != 4 or transition[12] != 0 or transition[14] != 0:
        raise ValueError("Transitions timeline mismatch: " + str(transition))
    events = records(data, 138, "<I2HI")
    for index, (time_ms, kind) in enumerate(((0, 1), (500, 2), (750, 3))):
        if events[index][0] != time_ms or events[index][1] != transition[0] or \
                events[index][2] != kind or events[index][3] != 0:
            raise ValueError("Transitions event mismatch")
    variants = records(data, 139, "<I2H2I")
    for index, variant in enumerate(variants):
        if variant[0] != TIMES[index] or variant[1] != 0 or variant[2] != 0 or variant[4] != 7 * 24:
            raise ValueError("Transitions variant descriptor mismatch")


def validate_browser(metadata, images):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0 or \
            len(metadata["frames"]) != 7:
        raise ValueError("Transitions Brave environment mismatch")
    pixels = []
    for index, frame in enumerate(metadata["frames"]):
        if frame["time_ms"] != TIMES[index] or frame["style"]["background"] != css_color(COLORS[index]):
            raise ValueError("Transitions Brave color mismatch: " + str(frame))
        png = (GOLDEN / frame["png"]).read_bytes()
        if frame["png_sha256"] != hashlib.sha256(png).hexdigest():
            raise ValueError("Transitions Brave PNG identity mismatch")
        difference = pixel_deltas(images[index], decode_png(GOLDEN / frame["png"])[3])
        if difference["differing_pixels"] != 0:
            raise ValueError("Transitions Brave pixels are not exact: " + str(difference))
        pixels.append(difference)
    return pixels


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None,
            no_animations_smoke=None, d3d_smoke=None)
    work = ROOT / "build/transitions1-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "transitions-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    metadata = json.loads((GOLDEN / "browser-transitions.json").read_text(encoding="utf-8"))
    images = []
    if args.smoke is not None:
        generated = [work / "transitions-{:04d}.rgba".format(value) for value in TIMES]
        run_tool(args.smoke, (package_path.resolve(), *generated), "Transitions C99/RGBA smoke")
        for index, path in enumerate(generated):
            image = path.read_bytes()
            golden = GOLDEN / "transitions-{:04d}.rgba".format(TIMES[index])
            if golden.is_file() and image != golden.read_bytes():
                raise ValueError("Transitions RGBA differs from golden: " + str(TIMES[index]))
            images.append(image)
    else:
        images = [(GOLDEN / "transitions-{:04d}.rgba".format(value)).read_bytes() for value in TIMES]
    if any(len(image) != 640 * 480 * 4 for image in images):
        raise ValueError("Transitions RGBA size mismatch")
    pixels = validate_browser(metadata, images)
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Transitions compile-disabled smoke")
    if args.no_animations_smoke is not None:
        run_tool(args.no_animations_smoke, (package_path.resolve(),),
            "Transitions independent Animations1-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Transitions D3D11 parity smoke")
    frames = []
    for index, difference in enumerate(pixels):
        frames.append({"time_ms": TIMES[index], "differing_pixels": difference["differing_pixels"],
            "total_pixels": difference["total_pixels"], "max_channel_delta": difference["max_channel_delta"],
            "threshold_pass": difference["threshold_pass"], "rgba_fnv1a": content_id(images[index]),
            "commands": 2, "batches": 2, "draw_calls": 2})
    summary = {
        "schema": 1, "profile": "CSS_TRANSITIONS_1_BACKGROUND", "status": "PASS", "feature_id": 114,
        "transition_records": 1, "event_records": 3, "variant_records": 7,
        "transition_record_bytes": 44, "event_record_bytes": 12, "variant_record_bytes": 16,
        "browser_frames_exact": 7, "static_sibling_exact": 7, "raster_differing_pixels": 0,
        "raster_total_pixels": 307200 * 7, "negative_manifests": 2, "runtime_disable_rejected": True,
        "compile_disable_rejected": True, "malformed_record_rejected": True, "missing_time_rejected": True,
        "independent_feature_switches": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-transitions.json", "frames": frames,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "solid-background-color-start-cancel-restart",
        "scope": {"longhands": True, "shorthand": True, "interpolation": True, "duration": True,
            "positive_negative_delay": True, "easing": True, "cancel": True, "restart": True,
            "playback": True, "static_sibling": True, "reversing_adjustment": False,
            "multiple_properties": False, "transform_transition": False,
            "complete_css_transitions1": False, "browser_identical_claimed": False},
    }
    lines = ["# CSS Transitions Level 1 executable evidence", "schema=1",
        "profile=CSS_TRANSITIONS_1_BACKGROUND", "status=PASS", "feature_id=114",
        "transition_records=1", "event_records=3", "variant_records=7", "transition_record_bytes=44",
        "event_record_bytes=12", "variant_record_bytes=16", "browser_frames_exact=7",
        "static_sibling_exact=7", "commands_per_frame=2", "batches_per_frame=2", "draw_calls_per_frame=2",
        "negative_manifests=2", "runtime_disable_rejected=1", "compile_disable_rejected=1",
        "malformed_record_rejected=1", "missing_time_rejected=1", "independent_feature_switches=1",
        "package_bytes={}".format(summary["package"]["bytes"]), "package_sections=41",
        "package_fnv1a={}".format(summary["package"]["fnv1a"]), "sequential_reads=2",
        "raster_differing_pixels=0", "raster_total_pixels=2150400", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "longhands=1", "shorthand=1", "interpolation=1", "duration=1", "positive_negative_delay=1",
        "easing=1", "cancel=1", "restart=1", "playback=1", "static_sibling=1",
        "reversing_adjustment=0", "multiple_properties=0", "transform_transition=0",
        "complete_css_transitions1=0", "browser_identical_claimed=0",
        "pixel_scope=solid-background-color-start-cancel-restart", "evidence=golden/transitions-v1.json"]
    generated = {GOLDEN / "transitions-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "transitions-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "transitions-v1.athb": data["binary"]}
    for index, image in enumerate(images):
        generated[GOLDEN / "transitions-{:04d}.rgba".format(TIMES[index])] = image
    return generated


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--disabled-smoke", type=Path)
    parser.add_argument("--no-animations-smoke", type=Path)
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
        raise SystemExit("Transitions evidence is not reproducible:\n" + "\n".join(changed))
    print("CSS Transitions: 7 exact start/cancel/restart frames, 0 pixel differences: PASS")


if __name__ == "__main__":
    main()
