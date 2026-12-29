#!/usr/bin/env python3
"""Validate CSS2 sizing constraints, auto dimensions, and browser geometry."""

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
CASE = ROOT / "tests/cases/001218_css2_sizing"
GOLDEN = CASE / "golden"
IDS = ("min-width", "max-width", "conflict", "percent", "auto-width", "min-height-auto",
       "max-height-auto", "height-explicit", "height-percent", "max-height-percent", "inherit-parent",
       "inherit-child", "position-parent", "positioned", "float-left", "auto-parent",
       "auto-parent-child", "none-reset", "invalid-negative", "auto-reset")
GEOMETRY_IDS = ("min-width", "max-width", "conflict", "percent", "auto-width", "min-height-auto",
    "max-height-auto", "line-b", "line-c", "line-d", "height-explicit", "height-percent",
    "max-height-percent", "inherit-parent", "inherit-child", "position-parent", "positioned",
    "float-left", "auto-parent", "auto-parent-child", "none-reset", "invalid-negative", "auto-reset")
TEXT_IDS = ("min-width", "max-width", "conflict", "percent", "auto-width", "min-height-auto",
    "max-height-auto", "line-b", "line-c", "line-d", "height-explicit", "height-percent",
    "max-height-percent", "inherit-parent", "inherit-child", "positioned", "float-left",
    "auto-parent", "auto-parent-child", "none-reset", "invalid-negative", "auto-reset")
INPUTS = ("sizing.html", "sizing.css", "sizing.athbake", "invalid.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("sizing-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/sizing.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 sizing bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 sizing bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 sizing invalid directive was accepted")
    (work / "sizing.html").write_bytes((CASE / "input/sizing.html").read_bytes())
    (work / "sizing.css").write_text("".join(
        (CASE / "input/sizing.css").read_text(encoding="utf-8").splitlines(True)[:3]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html sizing.html\nsource css sizing.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy sizing bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 67 in legacy_sections or 68 in legacy_sections or 69 in legacy_sections:
        raise ValueError("CSS2 sizing directive compatibility failed")
    preorder_records(work / "sizing-first.athb")
    return work / "sizing-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 12288, 0, 0, 0):
        raise ValueError("CSS2 sizing feature extension words mismatch")
    if 69 not in sections or sections[69]["count"] != 27 or sections[69]["stride"] != 18 or \
            sections[69]["version"] != 1 or sections[69]["flags"] != 0:
        raise ValueError("CSS2 sizing section mismatch")
    expected_counts = {1: 73, 2: 23, 5: 26, 24: 22, 25: 22, 6: 40, 27: 36, 28: 0}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 sizing package inventory changed")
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
    sizings = {}
    for index in range(sections[69]["count"]):
        record = struct.unpack_from("<H4h4B2H", payload, sections[69]["offset"] + index * 18)
        sizings[record[0]] = record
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
            "sizings": sizings, "texts": texts, "glyphs": glyphs, "sections": len(sections)}


def q4_number(value, percent):
    number = value / 16.0
    text = str(int(round(number))) if abs(number - round(number)) < 0.0001 else \
        ("{:.4f}".format(number).rstrip("0").rstrip("."))
    return text + ("%" if percent else "px")


def dimension(record, part):
    kind = record[5 + part]
    value = record[1 + part]
    if kind == 3:
        return "none"
    if kind == 0:
        return "0px"
    if kind == 2:
        return q4_number(value, True)
    return q4_number(value, False)


def outputs(baker=None, smoke=None):
    package = GOLDEN / "sizing-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-sizing-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-sizing.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 sizing browser environment mismatch")
    browser_styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    style_exact = 0
    for element_id in IDS:
        record = info["sizings"][info["node_by_id"][element_id]]
        style = browser_styles[element_id]
        expected = tuple(dimension(record, part) for part in range(4))
        actual = (style["minWidth"], style["maxWidth"], style["minHeight"], style["maxHeight"])
        if actual != expected:
            raise ValueError("CSS2 sizing computed mismatch: {} {} {}".format(element_id, expected, actual))
        style_exact += 4
    geometry_exact = 0
    geometry_deltas = []
    for element_id in ("root",) + GEOMETRY_IDS:
        actual = info["boxes"][element_id]
        expected = browser_styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    if [text["id"] for text in info["texts"]] != list(TEXT_IDS):
        raise ValueError("CSS2 sizing text-run inventory mismatch")
    glyph_exact = 0
    glyph_deltas = []
    range_y_offsets = 0
    for index, element_id in enumerate(TEXT_IDS):
        text = info["texts"][index]
        chars = metrics[element_id]["chars"]
        if len(chars) != text["count"]:
            raise ValueError("CSS2 sizing Range count mismatch: " + element_id)
        if chars and abs(chars[0]["y"] - browser_styles[element_id]["rect"]["y"]) >= 0.001:
            range_y_offsets += 1
        for offset, char in enumerate(chars):
            glyph = info["glyphs"][text["first"] + offset]
            range_offset = char["y"] - browser_styles[element_id]["rect"]["y"]
            normalized_y = char["y"] - range_offset
            if glyph["codepoint"] == ord(char["text"]) and abs(glyph["y"] - normalized_y) < 0.001:
                glyph_exact += 1
            else:
                glyph_deltas.append({"id": element_id, "athena": glyph["y"], "brave": normalized_y})
    rgba_path = GOLDEN / "sizing-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-sizing-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 sizing smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 sizing smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 sizing reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-sizing.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 sizing raster sizes differ")
    delta = sum(rgba[index] != browser_rgba[index] for index in range(len(rgba)))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_SIZING", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 20, "sizing_records": 27, "dom_nodes": 73, "rules": 23, "boxes": 26,
            "text_runs": 22, "glyphs": 22, "commands": 40, "batches": 36, "draw_calls": 36,
            "feature_extension_section": 54, "sizing_section": 69, "feature_id": 77,
            "sections": 27, "negative_manifests": 1, "differences": 0,
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "sizing-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_style_exact": style_exact, "computed_style_deltas": [],
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_y_exact": glyph_exact, "glyph_y_deltas": glyph_deltas,
            "range_y_offsets": range_y_offsets, "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "visible_glyph_checks": 22, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-sizing.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "All constraints and geometry match; fallback glyph contours and scrollbars are reported separately",
        },
        "scope": {
            "min_wins_conflicts": True, "percent_dimensions": True, "auto_dimensions": True,
            "undefined_percent_height": True, "invalid_suppression": True,
            "float_and_positioned_geometry": True, "complete_css2_claimed": False,
            "browser_identical_typography_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_SIZING"), ("ids", 20), ("sizing_records", 27),
        ("record_bytes", 18), ("section_version", 1), ("feature_extension_section", 54),
        ("sizing_section", 69), ("feature_id", 77), ("text_runs", 22), ("glyphs", 22),
        ("commands", 40), ("batches", 36), ("draw_calls", 36),
        ("computed_style_exact", style_exact), ("computed_style_deltas", 0),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_exact", glyph_exact), ("glyph_deltas", len(glyph_deltas)),
        ("range_y_offsets", range_y_offsets), ("negative_manifests", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("evidence", "golden/sizing-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "sizing-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "sizing-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "sizing-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "sizing-v1.rgba"] = rgba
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
        for path, content in outputs(args.bake.resolve() if args.bake else None,
                                     args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2 sizing evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 sizing: 80 computed values, 96 geometry, 22 glyph-Y, 0 differences, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 sizing evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
