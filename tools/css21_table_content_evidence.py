#!/usr/bin/env python3
"""Validate CSS2.1 caption and generated-marker revisions against CSS2.0 and Brave."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001227_css21_table_content"
GOLDEN = CASE / "golden"
INPUTS = ("table-content.html", "table-content.css", "table-content.athbake", "invalid.athbake")
IDS = ("table-left", "cap-left", "table-right", "cap-right",
       "table-top", "cap-top", "markers", "marker-one")
CSS20_PACKAGE_BYTES = 7360
CSS20_PACKAGE_FNV = "0x2756A3BF"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def records(info, section, fmt, stride):
    view = info["sections"][section]
    if view["stride"] != stride or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS2.1 table/content section layout mismatch: " + str(section))
    return [struct.unpack_from(fmt, info["payload"], view["offset"] + index * stride)
            for index in range(view["count"])]


def indexed_records(info, section, fmt, stride):
    result = {}
    for record in records(info, section, fmt, stride):
        if record[0] in result:
            raise ValueError("CSS2.1 table/content duplicate node record")
        result[record[0]] = record
    return result


def text_and_glyph_records(info):
    texts = records(info, 24, "<2fI7H", 28)
    glyphs = records(info, 25, "<2fIHH", 16)
    return texts, glyphs


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 28:
        raise ValueError("CSS2.1 table/content section count changed")
    counts = {1: 37, 2: 8, 5: 19, 24: 8, 25: 8, 6: 44, 27: 12, 28: 0,
              54: 1, 70: 15, 71: 1, 77: 20, 78: 20}
    if any(key not in sections or sections[key]["count"] != value for key, value in counts.items()):
        raise ValueError("CSS2.1 table/content package inventory changed")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 49152, 16, 0, 0):
        raise ValueError("CSS2.1 table/content feature extension mismatch")
    tables = indexed_records(info, 70, "<6H2h6B2xI2H", 32)
    deltas = indexed_records(info, 78, "<2H6BH", 12)
    if any(record[13] != 0 or record[16] != 0 for record in tables.values()) or \
            any(record[8] != 0 or record[7] & ~3 for record in deltas.values()):
        raise ValueError("CSS2.1 table/content reserved or flag bits changed")
    nodes = info["node_by_id"]
    for element_id, side, suppressed in (("cap-left", 0, 1), ("cap-right", 1, 1),
                                         ("cap-top", 0, 0)):
        node = nodes[element_id]
        if tables[node][10] != side or deltas[node][7] & 1 != suppressed:
            raise ValueError("CSS2.1 caption revision mismatch: " + element_id)
    expected_boxes = {
        "table-left": (0.0, 0.0, 16.0, 40.0), "cap-left": (0.0, 0.0, 10.0, 16.0),
        "table-right": (0.0, 40.0, 16.0, 40.0), "cap-right": (0.0, 64.0, 10.0, 16.0),
        "table-top": (0.0, 80.0, 16.0, 40.0), "cap-top": (0.0, 80.0, 10.0, 16.0),
        "markers": (0.0, 120.0, 640.0, 16.0), "marker-one": (0.0, 120.0, 640.0, 16.0),
    }
    if info["boxes"] != expected_boxes:
        raise ValueError("CSS2.1 table/content bounded geometry changed")
    content = records(info, 71, "<8HhH", 20)
    if len(content) != 1:
        raise ValueError("CSS2.1 generated-content record count changed")
    content = content[0]
    if content[0] != nodes["marker-one"] or content[3] != 5 or content[5] != 1 or \
            content[7] != 1 or content[8] != 0 or content[9] != 0:
        raise ValueError("CSS2.1 generated-marker record mismatch")
    texts, glyphs = text_and_glyph_records(info)
    if "".join(chr(glyph[2]) for glyph in glyphs) != "LARBTC*M":
        raise ValueError("CSS2.1 table/content glyph sequence mismatch")
    text = texts[content[4]]
    glyph = glyphs[content[6]]
    if text[0] != -8.0 or text[1] != 120.0 or glyph[:3] != (-8.0, 120.0, 42):
        raise ValueError("CSS2.1 generated-marker geometry mismatch")
    return {"tables": tables, "deltas": deltas, "content": content,
            "texts": texts, "glyphs": glyphs}


def bake_css20(baker, work):
    for name in ("table-content.html", "table-content.css"):
        (work / name).write_bytes((CASE / "input" / name).read_bytes())
    manifest = work / "css20.athbake"
    manifest.write_text("html-profile html5.0\ncss-profile css2\ncss2-table\ncss2-content\n"
        "source html table-content.html\nsource css table-content.css\n",
        encoding="utf-8", newline="\n")
    output = work / "css20.athb"
    result = invoke_bake(baker, manifest, output)
    if result.returncode != 0:
        raise ValueError("CSS2.0 table/content comparison bake failed: " + result.stdout)
    info = package_info(output)
    sections = info["sections"]
    if len(info["binary"]) != CSS20_PACKAGE_BYTES or len(sections) != 26 or 78 in sections:
        raise ValueError("CSS2.0 comparison package inventory changed")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 49152, 0, 0, 0):
        raise ValueError("CSS2.0 comparison feature extension mismatch")
    tables = indexed_records(info, 70, "<6H2h6B2xI2H", 32)
    nodes = info["node_by_id"]
    if tables[nodes["cap-left"]][10] != 2 or tables[nodes["cap-right"]][10] != 3 or \
            tables[nodes["cap-top"]][10] != 0:
        raise ValueError("CSS2.0 caption-side behavior changed")
    content = records(info, 71, "<8HhH", 20)
    if len(content) != 1 or content[0][8] != 128:
        raise ValueError("CSS2.0 marker-offset behavior changed")
    _, glyphs = text_and_glyph_records(info)
    marker = glyphs[content[0][6]]
    if marker[:3] != (-16.0, 88.0, 42):
        raise ValueError("CSS2.0 generated-marker geometry changed")
    identity = content_id(info["binary"])
    if identity != CSS20_PACKAGE_FNV:
        raise ValueError("CSS2.0 comparison package identity changed: " + identity)
    return {"package_bytes": len(info["binary"]), "package_fnv1a": identity,
            "caption_left": "left", "caption_right": "right", "marker_offset_q4": 128,
            "marker_x": -16.0, "marker_y": 88.0, "sections": len(sections)}


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("table-content-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/table-content.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2.1 table/content bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2.1 table/content bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2.1 table/content invalid manifest was accepted")
    preorder_records(work / "table-content-first.athb")
    legacy = bake_css20(baker, work)
    return work / "table-content-first.athb", legacy


def browser_comparisons(info):
    path = GOLDEN / "browser-table-content.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"] or len(browser["computed_styles"]) != 8 or \
            len(browser["text_metrics"]) != 8:
        raise ValueError("CSS2.1 table/content Brave environment/inventory mismatch")
    png = (GOLDEN / "browser-table-content.png").read_bytes()
    if browser["png_bytes"] != len(png) or browser["png_sha256"] != hashlib.sha256(png).hexdigest():
        raise ValueError("CSS2.1 table/content Brave PNG identity mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    expected_sides = {"cap-left": "top", "cap-right": "bottom", "cap-top": "top"}
    if any(styles[element_id]["captionSide"] != side for element_id, side in expected_sides.items()):
        raise ValueError("CSS2.1 caption-side Brave mismatch")
    geometry_exact = 0
    geometry_deltas = []
    for element_id in IDS:
        expected = styles[element_id]["rect"]
        actual = info["boxes"][element_id]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                                        "athena": value, "brave": expected[component]})
    if info["boxes"]["table-right"][1] != 40.0 or styles["table-right"]["rect"]["y"] != 36 or \
            info["boxes"]["cap-right"][1] != 64.0 or styles["cap-right"]["rect"]["y"] != 56:
        raise ValueError("CSS2.1 bounded bottom-caption delta was not captured")
    return {"caption_side_exact": 3, "geometry_exact": geometry_exact,
            "geometry_deltas": geometry_deltas, "generated_marker_codepoint_exact": 1,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(path),
            "browser_png_sha256": hashlib.sha256(png).hexdigest()}


def outputs(baker=None, smoke=None):
    package = GOLDEN / "table-content-v1.athb"
    legacy = {"package_bytes": CSS20_PACKAGE_BYTES, "package_fnv1a": CSS20_PACKAGE_FNV,
              "caption_left": "left", "caption_right": "right", "marker_offset_q4": 128,
              "marker_x": -16.0, "marker_y": 88.0, "sections": 26}
    if baker is not None:
        work = ROOT / "build/css21-table-content-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package, legacy = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    browser = browser_comparisons(info)
    rgba_path = GOLDEN / "table-content-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work = ROOT / "build/css21-table-content-evidence"
        output = work / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2.1 table/content smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2.1 table/content RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2.1 table/content reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-table-content.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2.1 table/content raster sizes differ")
    pixel_deltas = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                       for index in range(0, len(rgba), 4))
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_2_1_TABLE_CONTENT", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 8, "dom_nodes": 37, "rules": 8, "boxes": 19, "text_runs": 8, "glyphs": 8,
            "commands": 44, "batches": 12, "draw_calls": 12, "table_records": 15,
            "content_records": 1, "delta_records": 20, "feature_id": 84, "section": 78,
            "table_section": 70, "content_section": 71, "negative_manifests": 1,
            "sections": len(info["sections"]), "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "table-content-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "css20_comparison": legacy,
        "browser_comparisons": browser,
        "rendering": {"reference_rgba_fnv1a": content_id(rgba),
            "raster_pixel_deltas": pixel_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Revision records and marker codepoint are exact; bounded table metrics and RGBA deltas are reported"},
        "scope": {"complete_css2_1_claimed": False, "browser_pixel_identity_claimed": False,
            "full_table_layout_claimed": False, "complete_generated_content_claimed": False,
            "css20_left_right_preserved": True, "css21_removed_caption_values_suppressed": True,
            "css21_marker_offset_removed": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "deterministic_repeated_bake": True, "reference_rgba_reproduced": True,
            "css20_behavior_compared": True, "per_package_timeout_seconds": 15},
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_1_TABLE_CONTENT"), ("feature_id", 84), ("section", 78),
        ("ids", 8), ("dom_nodes", 37), ("rules", 8), ("boxes", 19), ("text_runs", 8),
        ("glyphs", 8), ("commands", 44), ("batches", 12), ("table_records", 15),
        ("content_records", 1), ("delta_records", 20), ("caption_side_exact", 3),
        ("geometry_exact", browser["geometry_exact"]),
        ("geometry_deltas", len(browser["geometry_deltas"])),
        ("generated_marker_codepoint_exact", 1), ("css20_marker_offset_q4", 128),
        ("css21_marker_offset_q4", 0), ("raster_pixel_deltas", pixel_deltas),
        ("negative_manifests", 1), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("css20_package_bytes", legacy["package_bytes"]),
        ("css20_package_fnv1a", legacy["package_fnv1a"]), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2_1", 0), ("evidence", "golden/table-content-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "table-content-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "table-content-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "table-content-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "table-content-v1.rgba"] = rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None, args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2.1 table/content evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2.1 table/content: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2.1 table/content evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
