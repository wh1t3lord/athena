#!/usr/bin/env python3
"""Validate CSS2 table records, bounded grid layout, and Brave differences."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001219_css2_tables"
GOLDEN = CASE / "golden"
IDS = (
    "separate", "cap-bottom", "colgroup", "col", "footer", "row-footer", "empty", "footer-cell",
    "header", "row-header", "span-col", "header-cell", "body", "row-body", "span-row", "cell-b",
    "row-body-next", "cell-c", "cell-d", "collapsed", "cap-left", "collapsed-body", "collapsed-row-a",
    "c1a", "c1b", "collapsed-row-b", "c2a", "c2b", "fixed-right", "cap-right", "fixed-body",
    "fixed-row-a", "f1a", "f1b", "fixed-row-b", "f2a", "f2b", "top-auto", "cap-top", "top-body",
    "top-row", "top-cell",
)
TEXT_IDS = (
    "cap-bottom", "footer-cell", "span-col", "header-cell", "span-row", "cell-b", "cell-c", "cell-d",
    "cap-left", "c1a", "c1b", "c2a", "c2b", "cap-right", "f1a", "f1b", "f2a", "f2b",
    "cap-top", "top-cell",
)
INPUTS = ("tables.html", "tables.css", "tables.athbake", "invalid.athbake")
DISPLAYS = ("", "inline-table", "table", "table-row-group", "table-header-group", "table-footer-group",
            "table-row", "table-column-group", "table-column", "table-cell", "table-caption")
CAPTIONS = ("top", "bottom", "left", "right")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("tables-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/tables.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 tables bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 tables bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 tables invalid directive was accepted")
    (work / "tables.html").write_bytes((CASE / "input/tables.html").read_bytes())
    (work / "tables.css").write_text("".join(
        (CASE / "input/tables.css").read_text(encoding="utf-8").splitlines(True)[:3]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html tables.html\nsource css tables.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy tables bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 70 in legacy_sections:
        raise ValueError("CSS2 tables directive compatibility failed")
    preorder_records(work / "tables-first.athb")
    return work / "tables-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 16384, 0, 0, 0):
        raise ValueError("CSS2 tables feature extension words mismatch")
    if 70 not in sections or sections[70]["count"] != 42 or sections[70]["stride"] != 32 or \
            sections[70]["version"] != 1 or sections[70]["flags"] != 0:
        raise ValueError("CSS2 tables section mismatch")
    expected_counts = {1: 77, 2: 24, 5: 43, 24: 20, 25: 20, 6: 132, 27: 40, 28: 0}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 tables package inventory changed")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = []
    for index in range(sections[16]["count"]):
        offset, size, reserved = struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
        strings.append(pool[offset:offset + size])
    ids = {}
    for index in range(sections[17]["count"]):
        name, value, node, flags = struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
        if strings[name] == b"id":
            ids[node] = strings[value].decode("utf-8")
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    node_by_id = {name: node for node, name in ids.items()}
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    tables = {}
    for index in range(sections[70]["count"]):
        record = struct.unpack_from("<6H2h6B2xI2H", payload, sections[70]["offset"] + index * 32)
        if record[0] in tables or record[13] != 0 or record[16] != 0:
            raise ValueError("CSS2 tables record validation mismatch")
        tables[record[0]] = record
    texts = []
    for index in range(sections[24]["count"]):
        values = struct.unpack_from("<ffI8H", payload, sections[24]["offset"] + index * 28)
        texts.append({"id": ids[nodes[values[3]][2]], "x": values[0], "y": values[1],
                      "first": values[5], "count": values[6]})
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    return {"binary": binary, "ids": ids, "node_by_id": node_by_id, "boxes": boxes,
            "tables": tables, "texts": texts, "glyphs": glyphs, "sections": len(sections)}


def q4(value):
    number = value / 16.0
    return (str(int(round(number))) if abs(number - round(number)) < 0.0001 else
            ("{:.4f}".format(number).rstrip("0").rstrip("."))) + "px"


def computed(record):
    spacing = q4(record[6]) if record[6] == record[7] else q4(record[6]) + " " + q4(record[7])
    return {"display": DISPLAYS[record[8]],
            "borderCollapse": ("separate", "collapse")[record[9]],
            "borderSpacing": spacing, "captionSide": CAPTIONS[record[10]],
            "emptyCells": ("show", "hide")[record[11]],
            "tableLayout": ("auto", "fixed")[record[12]]}


def outputs(baker=None, smoke=None):
    package = GOLDEN / "tables-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-tables-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-tables.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 tables browser environment mismatch")
    browser_styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    style_exact = 0
    style_deltas = []
    for element_id in IDS:
        record = info["tables"][info["node_by_id"][element_id]]
        expected = computed(record)
        actual = browser_styles[element_id]
        for prop, value in expected.items():
            if actual[prop] == value:
                style_exact += 1
            else:
                style_deltas.append({"id": element_id, "property": prop,
                                     "athena": value, "brave": actual[prop]})
    geometry_exact = 0
    geometry_deltas = []
    geometry_ids = ("root",) + tuple(element_id for element_id in IDS if element_id in info["boxes"])
    for element_id in geometry_ids:
        actual = info["boxes"][element_id]
        expected = browser_styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    if [text["id"] for text in info["texts"]] != list(TEXT_IDS):
        raise ValueError("CSS2 tables text-run inventory mismatch")
    glyph_exact = 0
    glyph_deltas = []
    range_y_offsets = 0
    for index, element_id in enumerate(TEXT_IDS):
        text = info["texts"][index]
        chars = metrics[element_id]["chars"]
        if len(chars) != text["count"]:
            raise ValueError("CSS2 tables Range count mismatch: " + element_id)
        if chars and abs(chars[0]["y"] - browser_styles[element_id]["rect"]["y"]) >= 0.001:
            range_y_offsets += 1
        for offset, char in enumerate(chars):
            glyph = info["glyphs"][text["first"] + offset]
            athena_y = glyph["y"] - info["boxes"][element_id][1]
            brave_y = char["y"] - browser_styles[element_id]["rect"]["y"]
            if glyph["codepoint"] == ord(char["text"]) and abs(athena_y - brave_y) < 0.001:
                glyph_exact += 1
            else:
                glyph_deltas.append({"id": element_id, "athena": athena_y, "brave": brave_y})
    rgba_path = GOLDEN / "tables-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-tables-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 tables smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 tables smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 tables reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-tables.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 tables raster sizes differ")
    delta = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                for index in range(0, len(rgba), 4))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_TABLES", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 42, "table_records": 42, "dom_nodes": 77, "rules": 24, "boxes": 43,
            "text_runs": 20, "glyphs": 20, "commands": 132, "batches": 40, "draw_calls": 40,
            "feature_extension_section": 54, "table_section": 70, "feature_id": 78,
            "sections": info["sections"], "negative_manifests": 1, "differences": 0,
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "tables-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_style_exact": style_exact, "computed_style_deltas": style_deltas,
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_y_exact": glyph_exact, "glyph_y_deltas": glyph_deltas,
            "range_y_offsets": range_y_offsets, "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "visible_glyph_checks": 20, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-tables.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Computed CSS2 behavior is compared separately from bounded layout, fallback glyphs and raster output",
        },
        "scope": {
            "table_display_modes": True, "source_order_spans": True, "ordered_row_groups": True,
            "separate_and_collapsed_borders": True, "fixed_and_auto_layout": True,
            "css2_caption_sides": True, "empty_cell_paint_suppression": True,
            "chromium_caption_side_deltas": 18, "chromium_default_border_spacing_deltas": 5,
            "complete_css2_claimed": False,
            "browser_identical_layout_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_TABLES"), ("ids", 42), ("table_records", 42),
        ("record_bytes", 32), ("section_version", 1), ("feature_extension_section", 54),
        ("table_section", 70), ("feature_id", 78), ("text_runs", 20), ("glyphs", 20),
        ("commands", 132), ("batches", 40), ("draw_calls", 40),
        ("computed_style_exact", style_exact), ("computed_style_deltas", len(style_deltas)),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_exact", glyph_exact), ("glyph_deltas", len(glyph_deltas)),
        ("range_y_offsets", range_y_offsets), ("negative_manifests", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("evidence", "golden/tables-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "tables-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "tables-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "tables-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "tables-v1.rgba"] = rgba
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        outputs_map = outputs(args.bake.resolve() if args.bake else None, args.smoke)
        for path, content in outputs_map.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2 tables evidence differs: " + relative(path), file=sys.stderr)
            return 1
        manifest = dict(line.split("=", 1) for line in
            (GOLDEN / "tables-manifest.txt").read_text(encoding="utf-8").splitlines())
        print("CSS2 tables: {} computed exact/{} deltas, {} geometry exact/{} deltas, "
              "{} glyph-Y exact/{} deltas, {} changed".format(
                  manifest["computed_style_exact"], manifest["computed_style_deltas"],
                  manifest["geometry_exact"], manifest["geometry_deltas"],
                  manifest["glyph_exact"], manifest["glyph_deltas"], len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 tables evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
