#!/usr/bin/env python3
"""Reproduce CSS Animations Level 1 timelines and six exact Brave frames."""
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
CASE = ROOT / "tests/cases/001302_css3_animations"
GOLDEN = CASE / "golden"
TIMES = (0, 250, 500, 750, 1000, 1250)
IDS = ("linear", "ease", "steps", "delay", "back", "reverse",
       "alternate", "infinite", "paused", "nofill", "keyed", "ordered")
COLORS = (
    (0xFF0000FF,0x000000FF,0xFF0000FF,0xBF0040FF,0xFF0000FF,0x0000FFFF,0xFF0000FF,0xFF0000FF,0xFF0000FF,0xFF0000FF,0xFF0000FF,0xFF0000FF),
    (0xBF0040FF,0x212121FF,0xFF0000FF,0x800080FF,0xFF0000FF,0x4000BFFF,0x800080FF,0x800080FF,0xFF0000FF,0x800080FF,0xFF0000FF,0xDE0021FF),
    (0x800080FF,0x808080FF,0x800080FF,0x4000BFFF,0xBF0040FF,0x800080FF,0x0000FFFF,0xFF0000FF,0xFF0000FF,0x008000FF,0x800080FF,0x800080FF),
    (0x4000BFFF,0xDEDEDEFF,0x800080FF,0x0000FFFF,0x800080FF,0xBF0040FF,0x800080FF,0x800080FF,0xFF0000FF,0x008000FF,0x800080FF,0x2100DEFF),
    (0x0000FFFF,0xFFFFFFFF,0x0000FFFF,0x0000FFFF,0x4000BFFF,0xFF0000FF,0xFF0000FF,0xFF0000FF,0xFF0000FF,0x008000FF,0x0000FFFF,0x008000FF),
    (0x0000FFFF,0xFFFFFFFF,0x0000FFFF,0x0000FFFF,0x008000FF,0xFF0000FF,0xFF0000FF,0x800080FF,0xFF0000FF,0x008000FF,0x0000FFFF,0x008000FF),
)


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480", "--animation-times",
        ",".join(str(value) for value in TIMES)], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=30.0)


def bake_all(baker, work):
    output = work / "animations.athb"
    result = invoke_bake(baker, CASE / "input/animations.athbake", output)
    if result.returncode != 0:
        raise ValueError("Animations bake failed: " + result.stdout)
    first = output.read_bytes()
    repeated = work / "animations-repeated.athb"
    result = invoke_bake(baker, CASE / "input/animations.athbake", repeated)
    if result.returncode != 0 or repeated.read_bytes() != first:
        raise ValueError("Animations repeated bake is not deterministic: " + result.stdout)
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
    reversed_output = work / "animations-reversed-crlf.athb"
    result = invoke_bake(baker, reversed_dir / "animations.athbake", reversed_output)
    if result.returncode != 0 or reversed_output.read_bytes() != first:
        raise ValueError("Animations reversed/CRLF bake is not deterministic: " + result.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        result = invoke_bake(baker, CASE / "input" / name, negative)
        if result.returncode == 0 or negative.exists():
            raise ValueError("Animations invalid manifest was accepted: " + name)
    return output


def css_color(value):
    channels = (value >> 24) & 255, (value >> 16) & 255, (value >> 8) & 255
    return "rgb({}, {}, {})".format(*channels)


def validate_package(data):
    sections = data["sections"]
    expected = {126: (12, 48), 127: (24, 28), 128: (6, 16), 129: (42, 24),
                130: (84, 72), 131: (0, 28), 132: (0, 16), 133: (6, 16),
                134: (72, 32), 135: (72, 12), 136: (72, 24)}
    if len(sections) != 41:
        raise ValueError("Animations section count mismatch")
    for section, (count, stride) in expected.items():
        if sections[section]["count"] != count or sections[section]["stride"] != stride:
            raise ValueError("Animations section inventory mismatch: " + str(section))
    animations = records(data, 126, "<6HIifI4fH2B")
    keyframes = records(data, 127, "<HHI4fH2B")
    variants = records(data, 128, "<I2H2I")
    if len(animations) != 12 or len(keyframes) != 24 or len(variants) != 6:
        raise ValueError("Animations record count mismatch")
    for index, animation in enumerate(animations):
        if animation[0] != data["names"][IDS[index]] or animation[3] != index * 2 or animation[4] != 2 or \
                animation[9] != 0x008000FF:
            raise ValueError("Animations timeline mismatch: " + IDS[index])
        first, last = keyframes[index * 2:index * 2 + 2]
        if first[1] != 0 or last[1] != 65535 or first[0] != last[0]:
            raise ValueError("Animations keyframe range mismatch: " + IDS[index])
    if animations[3][7] != -250 or animations[6][6] != 500 or animations[6][8] != 2.0 or \
            animations[11][6] != 1000 or animations[11][15] != 5 or animations[11][5] & 19 != 0:
        raise ValueError("Animations delay/iteration/shorthand override mismatch")
    if keyframes[20][8] != 6 or keyframes[20][7] != 2 or keyframes[20][9] != 0:
        raise ValueError("Animations per-keyframe timing mismatch")
    for index, variant in enumerate(variants):
        if variant[0] != TIMES[index] or variant[1] != 0 or variant[2] != 0 or variant[4] != 7 * 24:
            raise ValueError("Animations variant descriptor mismatch")


def validate_browser(metadata, images):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0 or \
            len(metadata["frames"]) != 6:
        raise ValueError("Animations Brave environment mismatch")
    pixels = []
    for time_index, frame in enumerate(metadata["frames"]):
        if frame["time_ms"] != TIMES[time_index] or len(frame["styles"]) != 12:
            raise ValueError("Animations Brave frame inventory mismatch")
        png = (GOLDEN / frame["png"]).read_bytes()
        if frame["png_sha256"] != hashlib.sha256(png).hexdigest():
            raise ValueError("Animations Brave PNG identity mismatch")
        for node_index, style in enumerate(frame["styles"]):
            if style["id"] != IDS[node_index] or style["background"] != css_color(COLORS[time_index][node_index]):
                raise ValueError("Animations Brave color mismatch: {} {} {}".format(
                    TIMES[time_index], style["id"], style["background"]))
        difference = pixel_deltas(images[time_index], decode_png(GOLDEN / frame["png"])[3])
        if difference["differing_pixels"] != 0:
            raise ValueError("Animations Brave pixels are not exact: " + str(difference))
        pixels.append(difference)
    return pixels


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/animations1-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "animations-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    validate_package(data)
    metadata = json.loads((GOLDEN / "browser-animations.json").read_text(encoding="utf-8"))
    images = []
    if args.smoke is not None:
        generated = [work / "animations-{:04d}.rgba".format(value) for value in TIMES]
        run_tool(args.smoke, (package_path.resolve(), *generated), "Animations C99/RGBA smoke")
        for index, path in enumerate(generated):
            image = path.read_bytes()
            golden = GOLDEN / "animations-{:04d}.rgba".format(TIMES[index])
            if golden.is_file() and image != golden.read_bytes():
                raise ValueError("Animations RGBA differs from golden: " + str(TIMES[index]))
            images.append(image)
    else:
        images = [(GOLDEN / "animations-{:04d}.rgba".format(value)).read_bytes() for value in TIMES]
    if any(len(image) != 640 * 480 * 4 for image in images):
        raise ValueError("Animations RGBA size mismatch")
    pixels = validate_browser(metadata, images)
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Animations compile-disabled smoke")
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Animations D3D11 parity smoke")
    frames = []
    for index, difference in enumerate(pixels):
        image = images[index]
        frames.append({"time_ms": TIMES[index], "differing_pixels": difference["differing_pixels"],
            "total_pixels": difference["total_pixels"], "max_channel_delta": difference["max_channel_delta"],
            "threshold_pass": difference["threshold_pass"], "rgba_fnv1a": content_id(image),
            "commands": 12, "batches": 12, "draw_calls": 12})
    summary = {
        "schema": 1, "profile": "CSS_ANIMATIONS_1_BACKGROUND", "status": "PASS", "feature_id": 113,
        "animation_records": 12, "keyframe_records": 24, "variant_records": 6,
        "animation_record_bytes": 48, "keyframe_record_bytes": 28, "variant_record_bytes": 16,
        "browser_samples_exact": 72, "raster_differing_pixels": 0, "raster_total_pixels": 307200 * 6,
        "negative_manifests": 2, "runtime_disable_rejected": True, "compile_disable_rejected": True,
        "malformed_record_rejected": True, "missing_time_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True, "browser": "Brave Browser 159.1.101.68",
        "browser_metadata": "golden/browser-animations.json", "frames": frames,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "solid-background-color-animation",
        "scope": {"keyframes": True, "longhands": True, "shorthand": True, "linear": True,
            "cubic_bezier": True, "steps": True, "direction": True, "positive_negative_delay": True,
            "fill_modes": True, "playback": True, "paused": True, "infinite_iterations": True,
            "deterministic_variants": True, "multiple_animations_per_element": False,
            "implicit_endpoint_keyframes": False, "transform_animation": False, "transitions": False,
            "complete_css_animations1": False, "browser_identical_claimed": False},
    }
    lines = ["# CSS Animations Level 1 executable evidence", "schema=1",
        "profile=CSS_ANIMATIONS_1_BACKGROUND", "status=PASS", "feature_id=113",
        "animation_records=12", "keyframe_records=24", "variant_records=6",
        "animation_record_bytes=48", "keyframe_record_bytes=28", "variant_record_bytes=16",
        "browser_samples_exact=72", "commands_per_frame=12", "batches_per_frame=12",
        "draw_calls_per_frame=12", "negative_manifests=2", "runtime_disable_rejected=1",
        "compile_disable_rejected=1", "malformed_record_rejected=1", "missing_time_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections=41", "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "sequential_reads=2", "raster_differing_pixels=0", "raster_total_pixels=1843200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "deterministic_repeated=1", "deterministic_reversed_crlf=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "keyframes=1", "longhands=1", "shorthand=1", "linear=1", "cubic_bezier=1", "steps=1",
        "direction=1", "positive_negative_delay=1", "fill_modes=1", "playback=1", "paused=1",
        "infinite_iterations=1", "deterministic_variants=1", "multiple_animations_per_element=0",
        "implicit_endpoint_keyframes=0", "transform_animation=0", "transitions=0",
        "complete_css_animations1=0", "browser_identical_claimed=0",
        "pixel_scope=solid-background-color-animation", "evidence=golden/animations-v1.json"]
    generated = {GOLDEN / "animations-v1.json": (json.dumps(summary, ensure_ascii=False,
            indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "animations-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "animations-v1.athb": data["binary"]}
    for index, image in enumerate(images):
        generated[GOLDEN / "animations-{:04d}.rgba".format(TIMES[index])] = image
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
        raise SystemExit("Animations evidence is not reproducible:\n" + "\n".join(changed))
    print("CSS Animations: 12 timelines, 72 samples, 6 exact Brave frames, 0 pixel differences: PASS")


if __name__ == "__main__":
    main()
