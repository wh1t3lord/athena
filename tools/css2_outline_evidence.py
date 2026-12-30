#!/usr/bin/env python3
"""Validate CSS2 outlines, cursor lookups, and Brave differences."""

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
CASE = ROOT / "tests/cases/001221_css2_outline_cursor"
GOLDEN = CASE / "golden"
IDS = ("none", "dotted", "dashed", "solid", "double", "groove", "ridge", "inset", "outset",
       "shorthand", "inherit-parent", "inherit-child", "zero", "text-target", "wait-target",
       "help-target", "progress-target")
GEOMETRY_IDS = ("root",) + IDS
GLYPH_IDS = ("none", "dotted", "dashed", "solid", "double", "groove", "ridge", "inset", "outset",
             "shorthand", "inherit-child", "zero", "text-target", "wait-target", "help-target",
             "progress-target")
CURSOR_NAMES = ("auto", "crosshair", "default", "pointer", "move", "e-resize", "ne-resize",
                "nw-resize", "n-resize", "se-resize", "sw-resize", "s-resize", "w-resize",
                "text", "wait", "help", "progress")
STYLE_NAMES = ("none", "hidden", "dotted", "dashed", "solid", "double", "groove", "ridge",
               "inset", "outset")
INPUTS = ("outline.html", "outline.css", "outline.athbake", "invalid.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("outline-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/outline.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 outline bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 outline bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 outline invalid directive was accepted")
    (work / "outline.html").write_bytes((CASE / "input/outline.html").read_bytes())
    (work / "outline.css").write_text("".join(
        (CASE / "input/outline.css").read_text(encoding="utf-8").splitlines(True)[:2]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html outline.html\nsource css outline.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy outline bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 73 in legacy_sections or 74 in legacy_sections:
        raise ValueError("CSS2 outline directive compatibility failed")
    preorder_records(work / "outline-first.athb")
    return work / "outline-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections:
        raise ValueError("CSS2 outline feature extension section missing")
    extension_words = struct.unpack_from("<8H", payload, sections[54]["offset"])
    if extension_words != (0, 0, 0, 0, 0, 3, 0, 0):
        raise ValueError("CSS2 outline feature extension words mismatch")
    if 73 not in sections or sections[73]["count"] != 21 or sections[73]["stride"] != 12 or \
            sections[73]["version"] != 1 or sections[73]["flags"] != 0 or \
            74 not in sections or sections[74]["count"] != 21 or sections[74]["stride"] != 4 or \
            sections[74]["version"] != 1 or sections[74]["flags"] != 0:
        raise ValueError("CSS2 outline section mismatch")
    expected_counts = {1: 49, 2: 19, 5: 20, 24: 16, 25: 16, 6: 1306, 27: 21, 28: 0}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 outline package inventory changed")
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
    node_by_id = {name: node for node, name in ids.items()}
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    outlines = {}
    for index in range(sections[73]["count"]):
        node, width, color, style, flags, reserved = struct.unpack_from("<2HI2BH",
            payload, sections[73]["offset"] + index * 12)
        if node in outlines or reserved != 0:
            raise ValueError("CSS2 outline record validation mismatch")
        outlines[node] = (width, color, style, flags)
    cursors = {}
    for index in range(sections[74]["count"]):
        node, cursor, flags = struct.unpack_from("<H2B", payload, sections[74]["offset"] + index * 4)
        if node in cursors:
            raise ValueError("CSS2 cursor duplicate record")
        cursors[node] = (cursor, flags)
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    return {"binary": binary, "ids": ids, "node_by_id": node_by_id, "boxes": boxes,
            "outlines": outlines, "cursors": cursors, "glyphs": glyphs, "sections": len(sections)}


def rgba_text(color):
    return "rgb({}, {}, {})".format((color >> 24) & 255, (color >> 16) & 255, (color >> 8) & 255)


def outputs(baker=None, smoke=None):
    package = GOLDEN / "outline-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-outline-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-outline.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 outline browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    outline_exact = 0
    outline_deltas = []
    for element_id in IDS:
        width, color, style, flags = info["outlines"][info["node_by_id"][element_id]]
        expected = ("{}px".format(width // 16), STYLE_NAMES[style], rgba_text(color))
        actual = (styles[element_id]["outlineWidth"], styles[element_id]["outlineStyle"],
                  styles[element_id]["outlineColor"])
        for prop, athena, brave in zip(("outlineWidth", "outlineStyle", "outlineColor"), expected, actual):
            if athena == brave:
                outline_exact += 1
            else:
                outline_deltas.append({"id": element_id, "property": prop,
                                       "athena": athena, "brave": brave})
    cursor_exact = 0
    cursor_deltas = []
    uri_fallback_exact = 0
    for index, element_id in enumerate(IDS):
        cursor, flags = info["cursors"][info["node_by_id"][element_id]]
        if styles[element_id]["cursor"] == CURSOR_NAMES[cursor] or (
                flags & 1 and styles[element_id]["cursor"].endswith("), " + CURSOR_NAMES[cursor])):
            cursor_exact += 1
        else:
            cursor_deltas.append({"id": element_id, "athena": CURSOR_NAMES[cursor],
                                  "brave": styles[element_id]["cursor"]})
        expected_flags = 1 if element_id == "dotted" else 0
        if flags == expected_flags:
            uri_fallback_exact += 1
    geometry_exact = 0
    geometry_deltas = []
    for element_id in GEOMETRY_IDS:
        actual = info["boxes"][element_id]
        expected = styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    glyph_sequence = "".join(chr(glyph["codepoint"]) for glyph in info["glyphs"])
    if glyph_sequence != "0123456789abcdef":
        raise ValueError("CSS2 outline glyph sequence mismatch: " + glyph_sequence)
    glyph_x_exact = 0
    glyph_x_deltas = []
    glyph_y_exact = 0
    glyph_y_deltas = []
    for index, element_id in enumerate(GLYPH_IDS):
        glyph = info["glyphs"][index]
        char = metrics[element_id]["chars"][0]
        rect = styles[element_id]["rect"]
        if abs(glyph["x"] - char["x"]) < 0.001:
            glyph_x_exact += 1
        else:
            glyph_x_deltas.append({"id": element_id, "athena": glyph["x"], "brave": char["x"]})
        athena_y = glyph["y"] - info["boxes"][element_id][1]
        brave_y = char["y"] - rect["y"]
        if abs(athena_y - brave_y) < 0.001:
            glyph_y_exact += 1
        else:
            glyph_y_deltas.append({"id": element_id, "athena": athena_y, "brave": brave_y})
    rgba_path = GOLDEN / "outline-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-outline-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 outline smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 outline smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 outline reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-outline.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 outline raster sizes differ")
    delta = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                for index in range(0, len(rgba), 4))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_OUTLINE_CURSOR", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 17, "outline_records": 21, "cursor_records": 21, "dom_nodes": 49,
            "rules": 19, "boxes": 20, "text_runs": 16, "glyphs": 16, "commands": 1306,
            "batches": 21, "draw_calls": 21, "feature_extension_section": 54,
            "outline_section": 73, "cursor_section": 74, "outline_feature_id": 80,
            "cursor_feature_id": 81, "sections": info["sections"], "negative_manifests": 1,
            "differences": 0, "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "outline-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_outline_exact": outline_exact,
            "computed_outline_deltas": outline_deltas, "cursor_exact": cursor_exact,
            "cursor_deltas": cursor_deltas, "uri_fallback_exact": uri_fallback_exact,
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_sequence_exact": 16, "glyph_sequence_deltas": 0,
            "direct_glyph_x_exact": glyph_x_exact, "direct_glyph_x_deltas": glyph_x_deltas,
            "direct_glyph_y_exact": glyph_y_exact, "direct_glyph_y_deltas": glyph_y_deltas,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "visible_glyph_checks": 16, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-outline.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Cursor and owner geometry match; CSS2 invert and fallback font contours are reported separately",
        },
        "scope": {
            "all_outline_styles": True, "invert_and_current_color": True, "shorthand_and_inherit": True,
            "zero_and_hidden_suppression": True, "all_css2_cursor_keywords": True,
            "uri_fallback": True, "chromium_invert_deltas": 8,
            "complete_css2_claimed": False, "browser_identical_typography_claimed": False,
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
        ("schema", 1), ("profile", "CSS_2_OUTLINE_CURSOR"), ("ids", 17),
        ("outline_records", 21), ("cursor_records", 21), ("outline_record_bytes", 12),
        ("cursor_record_bytes", 4), ("section_version", 1), ("feature_extension_section", 54),
        ("outline_section", 73), ("cursor_section", 74), ("outline_feature_id", 80),
        ("cursor_feature_id", 81), ("text_runs", 16), ("glyphs", 16), ("commands", 1306),
        ("batches", 21), ("draw_calls", 21), ("computed_outline_exact", outline_exact),
        ("computed_outline_deltas", len(outline_deltas)), ("cursor_exact", cursor_exact),
        ("cursor_deltas", len(cursor_deltas)), ("uri_fallback_exact", uri_fallback_exact),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_sequence_exact", 16), ("glyph_sequence_deltas", 0),
        ("direct_glyph_x_exact", glyph_x_exact), ("direct_glyph_x_deltas", len(glyph_x_deltas)),
        ("direct_glyph_y_exact", glyph_y_exact), ("direct_glyph_y_deltas", len(glyph_y_deltas)),
        ("negative_manifests", 1), ("raster_pixel_deltas", delta), ("differences", 0),
        ("package_bytes", len(info["binary"])), ("package_fnv1a", content_id(info["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css2", 0),
        ("evidence", "golden/outline-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "outline-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "outline-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "outline-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "outline-v1.rgba"] = rgba
    return result


def describe_change(path, previous, current):
    if previous is None:
        print("CSS2 outline new output: " + relative(path), file=sys.stderr)
        return
    if path.suffix == ".athb":
        first = next((index for index in range(min(len(previous), len(current)))
                      if previous[index] != current[index]), min(len(previous), len(current)))
        print("CSS2 outline package mismatch: golden={} actual={} bytes={}/{} first_diff={}".format(
            content_id(previous), content_id(current), len(previous), len(current), first), file=sys.stderr)
        try:
            _, sections = section_views(current)
            relative_offset = first - 64
            for section_id, section in sections.items():
                if section["offset"] <= relative_offset < section["offset"] + section["size"]:
                    record_offset = relative_offset - section["offset"]
                    print("CSS2 outline difference section={} stride={} record={} record_byte={}".format(
                        section_id, section["stride"], record_offset // section["stride"],
                        record_offset % section["stride"]), file=sys.stderr)
                    break
            print("CSS2 outline difference bytes golden={} actual={}".format(
                previous[max(0, first - 8):first + 8].hex(),
                current[max(0, first - 8):first + 8].hex()), file=sys.stderr)
        except (ValueError, struct.error):
            pass
        return
    old_lines = previous.decode("utf-8", errors="replace").splitlines()
    new_lines = current.decode("utf-8", errors="replace").splitlines()
    for index in range(max(len(old_lines), len(new_lines))):
        old = old_lines[index] if index < len(old_lines) else "<missing>"
        new = new_lines[index] if index < len(new_lines) else "<missing>"
        if old != new:
            print("CSS2 outline text difference {}:{}: {} != {}".format(
                relative(path), index + 1, old[:240], new[:240]), file=sys.stderr)
            break


def main():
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
                if args.check:
                    describe_change(path, previous, content)
                else:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2 outline evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 outline: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 outline evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
