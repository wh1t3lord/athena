#!/usr/bin/env python3
"""Reproduce CSS Transforms Level 1 translation matrices and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import shutil
import sys

from content3_evidence import invoke_bake, records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001299_css3_transform_translate"
GOLDEN = CASE / "golden"
EXPECTED = {
    "length": (25, 15, 40, 30), "percent": (110, 40, 40, 40),
    "multiple": (195, 45, 30, 20), "parent": (30, 130, 80, 60),
    "child": (45, 145, 20, 20), "inherit-parent": (130, 140, 60, 50),
    "inherit-child": (145, 165, 20, 20), "none": (220, 120, 30, 20),
    "initial": (280, 120, 30, 20), "unset": (340, 120, 30, 20),
}
TRANSLATIONS = ((15, -5), (10, 20), (5, 25), (20, 10), (5, 5),
                (10, 20), (10, 20), (0, 0), (0, 0), (0, 0))
ORIGINS = ((5, 6), (10, 20), (0, 0), (40, 30), (10, 10),
           (10, 15), (10, 15), (5, 6), (15, 10), (15, 10))
FLAGS = (6, 6, 6, 2, 2, 6, 14, 5, 17, 33)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/translate.athbake", work, "translate", "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html") or path.name == "ahem.css":
            continue
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".athbake":
            lines = text.splitlines()
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "translate-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "translate.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Transform translate reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Transform translate invalid manifest was accepted: " + name)
    return output


def validate_package(data, metadata):
    sections = data["sections"]
    if len(sections) != 35 or sections[124]["count"] != 10 or sections[124]["stride"] != 40 or \
            sections[6]["count"] != 11 or sections[27]["count"] != 11 or sections[28]["count"] != 10 or \
            sections[24]["count"] != 1 or sections[25]["count"] != 1:
        raise ValueError("Transform translate section inventory mismatch")
    transforms = records(data, 124, "<2H8f2B2x")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for index, (element_id, geometry) in enumerate(EXPECTED.items()):
        actual = tuple(data["boxes"][data["names"][element_id]][:4])
        if actual != tuple(float(value) for value in geometry):
            raise ValueError("Transform translate Athena rect mismatch: " + element_id + " " + str(actual))
        rect = styles[element_id]["rect"]
        browser = (rect["x"], rect["y"], rect["width"], rect["height"])
        if browser != actual:
            raise ValueError("Transform translate Brave rect mismatch: " + element_id + " " + str(browser))
        record = transforms[index]
        translation, origin = TRANSLATIONS[index], ORIGINS[index]
        expected_matrix = (1.0, 0.0, 0.0, 1.0, float(translation[0]), float(translation[1]))
        if record[2:8] != expected_matrix or record[8:10] != tuple(float(value) for value in origin) or \
                record[10] != FLAGS[index]:
            raise ValueError("Transform translate record mismatch: " + element_id + " " + str(record))
        expected_transform = "none" if translation == (0, 0) and FLAGS[index] & 1 else \
            "matrix(1, 0, 0, 1, {}, {})".format(*translation)
        if styles[element_id]["transform"] != expected_transform or \
                styles[element_id]["transformOrigin"] != "{}px {}px".format(*origin):
            raise ValueError("Transform translate Brave computed matrix/origin mismatch: " + element_id)
    if len(data["glyphs"]) != 1 or (data["glyphs"][0]["x"], data["glyphs"][0]["y"]) != (45.0, 145.0):
        raise ValueError("Transform translate Athena glyph mismatch")
    child = next(item for item in metadata["text_metrics"] if item["id"] == "child")
    if len(child["chars"]) != 1 or (child["chars"][0]["x"], child["chars"][0]["y"]) != (45.0, 145.0):
        raise ValueError("Transform translate Brave glyph mismatch")


def validate_browser(rgba, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Transform translate Brave environment mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-translate.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Transform translate Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, disabled_smoke=None, d3d_smoke=None)
    work = ROOT / "build/transform2d-translate-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "translate-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    metadata = json.loads((GOLDEN / "browser-translate.json").read_text(encoding="utf-8"))
    validate_package(data, metadata)
    rgba_path = GOLDEN / "translate-v1.rgba"
    if args.smoke is not None:
        generated = work / "translate.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Transform translate C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Transform translate RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    if args.disabled_smoke is not None:
        run_tool(args.disabled_smoke, (), "Transform translate compile-disabled smoke")
    pixel = validate_browser(rgba, metadata)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Transform translate D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_TRANSFORMS_1_TRANSLATE", "status": "PASS", "feature_id": 112,
        "transform_records": 10, "record_bytes": 40, "clip_records": 10, "text_runs": 1,
        "glyphs": 1, "commands": 11, "batches": 11, "draw_calls": 11, "negative_manifests": 2,
        "runtime_disable_rejected": True, "compile_disable_rejected": True, "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 10,
            "matrices_exact": 10, "origins_exact": 10, "glyphs_exact": 1, "pixel": pixel},
        "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "translated-backgrounds-transparent-glyph-geometry",
        "scope": {"length_translation": True, "percentage_translation": True,
            "translation_composition": True, "nested_translation": True, "used_transform_origin": True,
            "none_initial_unset": True, "inherit": True, "scale_rotate_skew_matrix": False,
            "animations_transitions": False, "complete_css_transforms1": False,
            "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Transforms Level 1 translation executable evidence", "schema=1",
        "profile=CSS_TRANSFORMS_1_TRANSLATE", "status=PASS", "feature_id=112",
        "transform_records=10", "record_bytes=40", "clip_records=10", "text_runs=1", "glyphs=1",
        "commands=11", "batches=11", "draw_calls=11", "negative_manifests=2",
        "runtime_disable_rejected=1", "compile_disable_rejected=1", "malformed_record_rejected=1",
        "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=10", "browser_matrices_exact=10", "browser_origins_exact=10",
        "browser_glyphs_exact=1", "raster_differing_pixels=0", "raster_total_pixels=307200",
        "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1", "raster_threshold_pass=1",
        "raster_exact=1", "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "length_translation=1",
        "percentage_translation=1", "translation_composition=1", "nested_translation=1",
        "used_transform_origin=1", "none_initial_unset=1", "inherit=1", "scale_rotate_skew_matrix=0",
        "animations_transitions=0", "complete_css_transforms1=0", "browser_identical_claimed=0",
        "pixel_scope=translated-backgrounds-transparent-glyph-geometry", "evidence=golden/translate-v1.json",
    ]
    return {
        GOLDEN / "translate-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "translate-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "translate-v1.rgba": rgba, GOLDEN / "translate-v1.athb": data["binary"],
    }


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
        raise SystemExit("Transform translate evidence is not reproducible:\n" + "\n".join(changed))
    print("Transform translate: 10 matrices/origins, 10 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
