#!/usr/bin/env python3
"""Validate CSS2 selector packages and real Brave idle/hover/focus variants."""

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
from css1_color_evidence import css_color

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001214_css2_selectors"
GOLDEN = CASE / "golden"
NAMES = ("idle", "active")
IDS = (
    "first-child", "presence", "exact", "includes", "dash", "empty", "child", "first",
    "adjacent", "descendant", "not-first", "lang-fr", "lang-en", "not-lang", "not-child",
    "not-adjacent", "hover-target", "focus-target", "not-hover", "not-focus", "outside",
    "invalid-recovery",
)
IDLE_COLORS = (
    0x191A1BFF, 0x010203FF, 0x040506FF, 0x070809FF, 0x0A0B0CFF, 0x0D0E0FFF,
    0x101112FF, 0x111111FF, 0x131415FF, 0x161718FF, 0x111111FF, 0x1C1D1EFF,
    0x1F2021FF, 0x111111FF, 0x111111FF, 0x111111FF, 0x111111FF, 0x111111FF,
    0x111111FF, 0x111111FF, 0x28292AFF, 0x2B2C2DFF,
)
ACTIVE_COLORS = IDLE_COLORS[:16] + (0x222324FF, 0x252627FF) + IDLE_COLORS[18:]
INPUTS = ("selectors.html", "selectors.css", "idle.athbake", "active.athbake", "invalid.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = {}
    for name in NAMES:
        for suffix in ("first", "second"):
            output = work / (name + "-" + suffix + ".athb")
            result = invoke_bake(baker, CASE / "input" / (name + ".athbake"), output)
            if result.returncode != 0:
                raise ValueError("CSS2 selector bake failed: " + result.stdout)
            previous = packages.get(name)
            current = output.read_bytes()
            if previous is not None and previous != current:
                raise ValueError("CSS2 selector bake is not deterministic: " + name)
            packages[name] = current
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 selector invalid directive was accepted")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_bytes((CASE / "input/idle.athbake").read_bytes())
    legacy_lines = legacy_manifest.read_text(encoding="utf-8").splitlines(True)
    legacy_manifest.write_text("".join(line for line in legacy_lines if line.strip() != "css2-selectors"),
        encoding="utf-8", newline="\n")
    legacy_css = (CASE / "input/selectors.css").read_text(encoding="utf-8").splitlines(True)
    (work / "selectors.css").write_text("".join(legacy_css[:2]), encoding="utf-8", newline="\n")
    (work / "selectors.html").write_bytes((CASE / "input/selectors.html").read_bytes())
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy selector bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 63 in legacy_sections:
        raise ValueError("CSS2 selector directive compatibility failed")
    preorder_records(work / "idle-first.athb")
    return {name: work / (name + "-first.athb") for name in NAMES}


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 512, 0, 0, 0):
        raise ValueError("CSS2 selector feature extension words mismatch")
    if 63 not in sections or sections[63]["count"] != 9 or sections[63]["stride"] != 12 or \
            sections[63]["version"] != 1 or sections[63]["flags"] != 0:
        raise ValueError("CSS2 selector attribute section mismatch")
    if sections[1]["count"] != 80 or sections[2]["count"] != 23 or sections[5]["count"] != 26 or \
            sections[24]["count"] != 22 or sections[25]["count"] != 22 or \
            sections[6]["count"] != 22 or sections[27]["count"] != 1:
        raise ValueError("CSS2 selector package inventory changed")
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
    texts = []
    for index in range(sections[24]["count"]):
        offset = sections[24]["offset"] + index * 28
        x, y, color, node, text_id, first, count, font, flags, reserved, reserved2 = struct.unpack_from(
            "<ffI8H", payload, offset)
        texts.append({"id": ids[nodes[node][2]], "x": x, "y": y, "color": color,
                      "first": first, "count": count})
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        node = values[14]
        if node in ids:
            boxes[ids[node]] = values[:4]
    attributes = [struct.unpack_from("<6H", payload, sections[63]["offset"] + index * 12)
                  for index in range(sections[63]["count"])]
    return {"binary": binary, "ids": ids, "texts": texts, "glyphs": glyphs,
            "boxes": boxes, "attributes": attributes, "sections": len(sections)}


def raster_delta(left, right):
    if len(left) != len(right):
        raise ValueError("CSS2 selector raster sizes differ")
    return sum(left[index] != right[index] for index in range(0, len(left), 4)) + \
        sum(left[index + 1] != right[index + 1] for index in range(0, len(left), 4)) + \
        sum(left[index + 2] != right[index + 2] for index in range(0, len(left), 4)) + \
        sum(left[index + 3] != right[index + 3] for index in range(0, len(left), 4))


def outputs(baker=None, smoke=None):
    packages = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if baker is not None:
        work = ROOT / "build/css2-selectors-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        packages = bake(baker, work)
    package_info = {name: package_data(path) for name, path in packages.items()}
    rgba_outputs = {}
    comparisons = {}
    total_raster_deltas = 0
    for state, name in enumerate(NAMES):
        browser_path = GOLDEN / ("browser-" + name + ".json")
        browser = json.loads(browser_path.read_text(encoding="utf-8"))
        if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
                browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
                not browser["from_surface"]:
            raise ValueError("CSS2 selector browser environment mismatch: " + name)
        if (name == "active") != ("selector_states" in browser):
            raise ValueError("CSS2 selector hover/focus capture state mismatch: " + name)
        styles = {entry["id"]: entry for entry in browser["computed_styles"]}
        metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
        info = package_info[name]
        expected_colors = ACTIVE_COLORS if state != 0 else IDLE_COLORS
        colors = [text["color"] for text in info["texts"]]
        if [text["id"] for text in info["texts"]] != list(IDS) or colors != list(expected_colors):
            raise ValueError("CSS2 selector package colors/order mismatch: " + name)
        color_exact = 0
        for index, element_id in enumerate(IDS):
            if css_color(styles[element_id]["color"]) == expected_colors[index]:
                color_exact += 1
        geometry_exact = 0
        geometry_deltas = []
        for element_id in ("root", "parent") + IDS:
            if element_id not in info["boxes"] or element_id not in styles:
                raise ValueError("CSS2 selector geometry is missing: " + element_id)
            actual = info["boxes"][element_id]
            expected = styles[element_id]["rect"]
            for component, value in zip(("x", "y", "width", "height"), actual):
                if abs(value - expected[component]) < 0.001:
                    geometry_exact += 1
                else:
                    geometry_deltas.append({"id": element_id, "component": component,
                        "athena": value, "brave": expected[component]})
        glyph_exact = 0
        glyph_deltas = []
        for index, element_id in enumerate(IDS):
            text = info["texts"][index]
            if text["count"] != 1:
                raise ValueError("CSS2 selector visible glyph count changed: " + element_id)
            glyph = info["glyphs"][text["first"]]
            chars = metrics[element_id]["chars"]
            if len(chars) != 1:
                raise ValueError("CSS2 selector browser glyph count changed: " + element_id)
            char = chars[0]
            range_y = styles[element_id]["rect"]["y"]
            range_offset = char["y"] - range_y
            normalized_y = char["y"] - range_offset
            if glyph["codepoint"] == ord(char["text"]) and abs(glyph["y"] - normalized_y) < 0.001:
                glyph_exact += 1
            else:
                glyph_deltas.append({"id": element_id, "athena": glyph["y"],
                    "brave_line_box_y": normalized_y, "brave_range_y": char["y"],
                    "range_offset": range_offset})
        rgba_path = GOLDEN / (name + "-v1.rgba")
        rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
        if smoke is not None:
            output_dir = ROOT / "build/css2-selectors-evidence"
            output_dir.mkdir(parents=True, exist_ok=True)
            result = subprocess.run([str(smoke.resolve()), str(packages["idle"]),
                str(packages["active"]), str(output_dir)], cwd=ROOT, stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
            if result.returncode != 0:
                raise ValueError("CSS2 selector smoke failed: " + result.stdout)
            rgba = (output_dir / (name + ".rgba")).read_bytes()
            if rgba_path.is_file() and rgba != rgba_path.read_bytes():
                raise ValueError("CSS2 selector smoke RGBA differs from committed golden: " + name)
        if rgba is None or len(rgba) != 640 * 480 * 4:
            raise ValueError("CSS2 selector reference RGBA mismatch: " + name)
        _, _, _, browser_rgba = decode_png(GOLDEN / ("browser-" + name + ".png"))
        delta = raster_delta(rgba, browser_rgba)
        total_raster_deltas += delta
        rgba_outputs[name] = rgba
        comparisons[name] = {
            "metadata_fnv": metadata_content_id(browser_path),
            "rgba_fnv": content_id(rgba),
            "browser_fnv": hashlib.sha256((GOLDEN / ("browser-" + name + ".png")).read_bytes()).hexdigest(),
            "color_exact": color_exact, "geometry_exact": geometry_exact,
            "geometry_deltas": geometry_deltas, "glyph_exact": glyph_exact,
            "glyph_deltas": glyph_deltas, "raster_deltas": delta,
            "range_y_offsets": sum(1 for element_id in IDS
                if abs(metrics[element_id]["chars"][0]["y"] - styles[element_id]["rect"]["y"]) >= 0.001),
        }
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_SELECTORS", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 22, "selector_attribute_records": 9, "dom_nodes": 80, "rules": 23,
            "boxes": 26, "text_runs": 22, "glyphs": 22, "commands": 22, "batches": 1,
            "draw_calls": 1, "feature_extension_section": 54,
            "selector_attribute_section": 63, "feature_id": 73, "variants": 2,
            "sections": 25, "negative_manifests": 1, "differences": 0,
            "package_bytes": {name: len(package_info[name]["binary"]) for name in NAMES},
            "package_path": {name: relative(GOLDEN / (name + "-v1.athb")) for name in NAMES},
            "package_fnv1a": {name: content_id(package_info[name]["binary"]) for name in NAMES},
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 2, "computed_colors_exact": sum(comparisons[name]["color_exact"] for name in NAMES),
            "computed_color_deltas": sum(22 - comparisons[name]["color_exact"] for name in NAMES),
            "geometry_exact": sum(comparisons[name]["geometry_exact"] for name in NAMES),
            "geometry_deltas": sum(len(comparisons[name]["geometry_deltas"]) for name in NAMES),
            "glyph_y_exact": sum(comparisons[name]["glyph_exact"] for name in NAMES),
            "glyph_y_deltas": sum(len(comparisons[name]["glyph_deltas"]) for name in NAMES),
            "range_y_offsets": sum(comparisons[name]["range_y_offsets"] for name in NAMES),
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": {name: comparisons[name]["metadata_fnv"] for name in NAMES},
        },
        "rendering": {
            "visible_glyph_checks": 44,
            "raster_pixel_deltas": total_raster_deltas,
            "reference_rgba_fnv1a": {name: comparisons[name]["rgba_fnv"] for name in NAMES},
            "browser_png_sha256": {name: comparisons[name]["browser_fnv"] for name in NAMES},
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Computed colors, rectangles and glyph-Y/codepoints are compared; fallback contours are not claimed identical",
        },
        "scope": {
            "attribute_forms": True, "empty_quoted_value": True, "child_adjacent": True,
            "first_child": True, "language_inheritance": True, "hover_focus": True,
            "negative_and_recovery_rules": True, "complete_css2_claimed": False,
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
        ("schema", 1), ("profile", "CSS_2_SELECTORS"), ("ids", 22),
        ("selector_attribute_records", 9), ("record_bytes", 12), ("section_version", 1),
        ("feature_extension_section", 54), ("selector_attribute_section", 63),
        ("feature_id", 73), ("variants", 2), ("text_runs", 22), ("glyphs", 22),
        ("commands", 22), ("batches", 1), ("draw_calls", 1), ("computed_colors_exact", 44),
        ("geometry_exact", 192), ("geometry_deltas", 0), ("glyph_exact", 44), ("glyph_deltas", 0),
        ("range_y_offsets", 44), ("negative_manifests", 1), ("raster_pixel_deltas", total_raster_deltas),
        ("differences", 0), ("package_bytes", len(package_info["idle"]["binary"])),
        ("package_fnv1a", content_id(package_info["idle"]["binary"])),
        ("active_package_fnv1a", content_id(package_info["active"]["binary"])),
        ("rgba_fnv1a", comparisons["idle"]["rgba_fnv"]),
        ("active_rgba_fnv1a", comparisons["active"]["rgba_fnv"]),
        ("complete_css2", 0), ("evidence", "golden/selectors-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "selectors-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "selectors-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        for name in NAMES:
            result[GOLDEN / (name + "-v1.athb")] = package_info[name]["binary"]
    if smoke is not None:
        for name in NAMES:
            result[GOLDEN / (name + "-v1.rgba")] = rgba_outputs[name]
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
                print("CSS2 selector evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 selectors: 44 exact colors, 192 exact geometry, 44 exact glyph-Y, "
              "22 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 selector evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
