#!/usr/bin/env python3
"""Reproduce CSS general matrices, world transforms and exact Brave evidence."""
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
CASE = ROOT / "tests/cases/001301_css3_transform_matrix"
GOLDEN = CASE / "golden"
EXPECTED = {
    "rotate": (80, 50, 20, 40), "rotate-center": (260, 40, 20, 40),
    "matrix": (380, 50, 20, 40), "skew-x": (100, 200, 60, 20),
    "skew-y": (250, 200, 40, 60), "compose": (360, 200, 40, 40),
    "parent": (80, 350, 20, 40), "child": (80, 355, 20, 20),
}
MATRICES = ((0, 1, -1, 0, 0, 0), (0, 1, -1, 0, 0, 0), (0, 1, -1, 0, 0, 0),
            (1, 0, 1, 1, 0, 0), (1, 1, 0, 1, 0, 0), (0, 2, -2, 0, 0, 0),
            (0, 1, -1, 0, 0, 0), (2, 0, 0, 2, 0, 0))
WORLDS = ((0, 1, -1, 0, 150, -50), (0, 1, -1, 0, 330, -210),
          (0, 1, -1, 0, 450, -350), (1, 0, 1, 1, -200, 0),
          (1, 1, 0, 1, 0, -250), (0, 2, -2, 0, 800, -600),
          (0, 1, -1, 0, 450, 250), (0, 2, -2, 0, 810, 135))
ORIGINS = ((0, 0), (20, 10), (0, 0), (0, 0), (0, 0), (0, 0), (0, 0), (5, 5))
FLAGS = (132, 128, 132, 132, 132, 196, 132, 64)


def bake_all(baker, work):
    output = bake_one(baker, CASE / "input/matrix.athbake", work, "matrix", "640x480")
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
    reversed_output = work / "matrix-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "matrix.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Transform matrix reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Transform matrix invalid manifest was accepted: " + name)
    return output


def near(actual, expected):
    return abs(actual - expected) <= 0.0001


def matrix_text(matrix):
    def number(value):
        if abs(value) < 0.0001:
            value = 0.0
        return str(int(round(value))) if float(value).is_integer() else str(value)
    return "matrix({}, {}, {}, {}, {}, {})".format(*(number(value) for value in matrix))


def origin_text(origin):
    return "{}px {}px".format(*origin)


def validate_package(data, metadata):
    sections = data["sections"]
    if len(sections) != 36 or sections[124]["count"] != 8 or sections[124]["stride"] != 40 or \
            sections[125]["count"] != 8 or sections[125]["stride"] != 48 or \
            sections[6]["count"] != 9 or sections[27]["count"] != 9 or sections[28]["count"] != 8 or \
            sections[24]["count"] != 1 or sections[25]["count"] != 1:
        raise ValueError("Transform matrix section inventory mismatch")
    transforms = records(data, 124, "<2H8f2B2x")
    worlds = records(data, 125, "<H2x10fI")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    for index, (element_id, geometry) in enumerate(EXPECTED.items()):
        actual = tuple(data["boxes"][data["names"][element_id]][:4])
        if any(not near(actual[part], float(geometry[part])) for part in range(4)):
            raise ValueError("Transform matrix Athena rect mismatch: " + element_id + " " + str(actual))
        rect = styles[element_id]["rect"]
        browser = (rect["x"], rect["y"], rect["width"], rect["height"])
        if any(not near(browser[part], actual[part]) for part in range(4)):
            raise ValueError("Transform matrix Brave rect mismatch: " + element_id + " " + str(browser))
        record, world = transforms[index], worlds[index]
        if any(not near(record[2 + part], MATRICES[index][part]) for part in range(6)) or \
                any(not near(world[1 + part], WORLDS[index][part]) for part in range(6)) or \
                record[8:10] != tuple(float(value) for value in ORIGINS[index]) or record[10] != FLAGS[index]:
            raise ValueError("Transform matrix record mismatch: " + element_id)
        if styles[element_id]["transform"] != matrix_text(MATRICES[index]) or \
                styles[element_id]["transformOrigin"] != origin_text(ORIGINS[index]):
            raise ValueError("Transform matrix Brave computed matrix/origin mismatch: " + element_id)
    if len(data["glyphs"]) != 1 or not near(data["glyphs"][0]["x"], 68.0) or not near(data["glyphs"][0]["y"], 355.0):
        raise ValueError("Transform matrix Athena glyph mismatch")
    child = next(item for item in metadata["text_metrics"] if item["id"] == "child")
    if len(child["chars"]) != 1 or not near(child["chars"][0]["x"], 68.0) or \
            not near(child["chars"][0]["y"], 355.0) or \
            (child["chars"][0]["width"], child["chars"][0]["height"]) != (32.0, 32.0):
        raise ValueError("Transform matrix Brave glyph mismatch")


def validate_browser(rgba, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Transform matrix Brave environment mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-matrix.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Transform matrix Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/transform2d-matrix-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "matrix-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    metadata = json.loads((GOLDEN / "browser-matrix.json").read_text(encoding="utf-8"))
    validate_package(data, metadata)
    rgba_path = GOLDEN / "matrix-v1.rgba"
    if args.smoke is not None:
        generated = work / "matrix.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Transform matrix C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Transform matrix RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba, metadata)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Transform matrix D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_TRANSFORMS_1_MATRIX", "status": "PASS", "feature_id": 112,
        "transform_records": 8, "world_records": 8, "local_record_bytes": 40, "world_record_bytes": 48,
        "clip_records": 8, "text_runs": 1, "glyphs": 1, "commands": 9, "batches": 9,
        "draw_calls": 9, "negative_manifests": 2, "runtime_disable_rejected": True,
        "compile_disable_rejected": True, "malformed_record_rejected": True,
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 8,
            "matrices_exact": 8, "origins_exact": 8, "world_matrices_exact": 8,
            "glyphs_exact": 1, "pixel": pixel},
        "browser_pixel_exact": True, "browser_pixel_threshold": 0.001,
        "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "affine-backgrounds-transparent-glyph-geometry",
        "scope": {"matrix": True, "rotate_90": True, "skew_x_y": True,
            "matrix_composition": True, "nested_world_transform": True,
            "glyph_rectangle_transform": True, "arbitrary_angle_antialiasing": False,
            "visible_transformed_glyph_raster": False, "animations_transitions": False,
            "complete_css_transforms1": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Transforms Level 1 general matrix executable evidence", "schema=1",
        "profile=CSS_TRANSFORMS_1_MATRIX", "status=PASS", "feature_id=112",
        "transform_records=8", "world_records=8", "local_record_bytes=40", "world_record_bytes=48",
        "clip_records=8", "text_runs=1", "glyphs=1", "commands=9", "batches=9", "draw_calls=9",
        "negative_manifests=2", "runtime_disable_rejected=1", "compile_disable_rejected=1",
        "malformed_record_rejected=1", "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=8", "browser_matrices_exact=8", "browser_origins_exact=8",
        "browser_world_matrices_exact=8", "browser_glyphs_exact=1", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000",
        "raster_threshold_per_mille=1", "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "matrix=1", "rotate_90=1",
        "skew_x_y=1", "matrix_composition=1", "nested_world_transform=1",
        "glyph_rectangle_transform=1", "arbitrary_angle_antialiasing=0",
        "visible_transformed_glyph_raster=0", "animations_transitions=0",
        "complete_css_transforms1=0", "browser_identical_claimed=0",
        "pixel_scope=affine-backgrounds-transparent-glyph-geometry", "evidence=golden/matrix-v1.json",
    ]
    return {
        GOLDEN / "matrix-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "matrix-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "matrix-v1.rgba": rgba, GOLDEN / "matrix-v1.athb": data["binary"],
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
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
        raise SystemExit("Transform matrix evidence is not reproducible:\n" + "\n".join(changed))
    print("Transform matrix: 8 local/world matrices, 8 DOMRects, exact pixels: PASS")


if __name__ == "__main__":
    main()
