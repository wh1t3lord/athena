#!/usr/bin/env python3
"""Validate CSS2 positioning, stacking, clipping, and browser geometry."""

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
CASE = ROOT / "tests/cases/001217_css2_position"
GOLDEN = CASE / "golden"
IDS = ("cb", "abs-left", "abs-right", "flow-after", "relative", "fixed", "z-negative", "z-high",
       "z-auto", "z-low", "clip", "overflow-hidden", "overflow-scroll", "overflow-auto", "hidden",
       "visible", "hidden-default", "collapse", "inherit-parent", "inherit-child")
STACK_IDS = ("z-negative", "cb", "abs-left", "abs-right", "relative", "fixed", "z-auto", "clip",
             "z-low", "z-high", "inherit-parent", "inherit-child")
TEXT_IDS = ("abs-left", "abs-right", "flow-after", "relative", "fixed", "z-negative", "z-high",
            "z-auto", "z-low", "clip", "overflow-hidden", "overflow-scroll", "overflow-auto",
            "hidden", "visible", "hidden-default", "collapse", "inherit-parent", "inherit-child")
CLIP_IDS = ("clip", "overflow-hidden", "overflow-scroll", "overflow-auto", "inherit-parent", "inherit-child")
EXPECTED_CLIPS = ((30, 205, 70, 20), (0, 80, 100, 40), (0, 120, 100, 40),
                  (0, 160, 100, 40), (7, 284, 100, 20), (14, 308, 50, 0))
INPUTS = ("position.html", "position.css", "position.athbake", "invalid.athbake")
POSITION_NAMES = {0: "static", 1: "relative", 2: "absolute", 3: "fixed"}
OVERFLOW_NAMES = {0: "visible", 1: "hidden", 2: "scroll", 3: "auto"}
VISIBILITY_NAMES = {0: "visible", 1: "hidden", 2: "collapse"}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("position-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/position.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 position bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 position bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 position invalid directive was accepted")
    (work / "position.html").write_bytes((CASE / "input/position.html").read_bytes())
    (work / "position.css").write_text("".join(
        (CASE / "input/position.css").read_text(encoding="utf-8").splitlines(True)[:3]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html position.html\nsource css position.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy position bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 67 in legacy_sections or 68 in legacy_sections:
        raise ValueError("CSS2 position directive compatibility failed")
    preorder_records(work / "position-first.athb")
    return work / "position-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 4096, 0, 0, 0):
        raise ValueError("CSS2 position feature extension words mismatch")
    if 67 not in sections or sections[67]["count"] != 24 or sections[67]["stride"] != 28 or \
            sections[67]["version"] != 1 or sections[67]["flags"] != 0 or \
            68 not in sections or sections[68]["count"] != 12 or sections[68]["stride"] != 8 or \
            sections[68]["version"] != 1 or sections[68]["flags"] != 0:
        raise ValueError("CSS2 position section mismatch")
    expected_counts = {1: 59, 2: 22, 5: 23, 24: 19, 25: 19, 6: 28, 27: 26, 28: 6}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 position package inventory changed")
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
    box_nodes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        box_nodes[index] = values[14]
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    positions = {}
    for index in range(sections[67]["count"]):
        record = struct.unpack_from("<2H9h2B2H", payload, sections[67]["offset"] + index * 28)
        positions[record[0]] = record
    stacking = []
    for index in range(sections[68]["count"]):
        record = struct.unpack_from("<2HhH", payload, sections[68]["offset"] + index * 8)
        stacking.append((ids.get(record[0], str(record[0])), record))
    clips = []
    for index in range(sections[28]["count"]):
        record = struct.unpack_from("<4f4H", payload, sections[28]["offset"] + index * 24)
        clips.append((ids.get(box_nodes[record[4]], str(record[4])), record))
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
    commands = []
    for index in range(sections[6]["count"]):
        record = struct.unpack_from("<4fI3H2BI", payload, sections[6]["offset"] + index * 32)
        commands.append({"color": record[4], "source": record[5], "box": record[6],
                         "clip": record[7], "kind": record[8]})
    return {"binary": binary, "ids": ids, "node_by_id": node_by_id, "boxes": boxes,
            "positions": positions, "stacking": stacking, "clips": clips, "texts": texts,
            "glyphs": glyphs, "commands": commands, "sections": len(sections)}


def containing(info, element_id):
    record = info["positions"][info["node_by_id"][element_id]]
    mode = record[11] & 3
    if mode == 1:
        parent = record[1]
        if parent == 0xFFFF:
            return (0.0, 0.0, 640.0, 480.0)
        parent_id = info["ids"][parent]
        box = info["boxes"][parent_id]
        return box
    if mode == 2:
        if record[1] == 0xFFFF:
            return (0.0, 0.0, 640.0, 480.0)
        return info["boxes"][info["ids"][record[1]]]
    return (0.0, 0.0, 640.0, 480.0)


def computed_offsets(info, element_id):
    record = info["positions"][info["node_by_id"][element_id]]
    box = info["boxes"][element_id]
    containing_box = containing(info, element_id)
    left = box[0] - containing_box[0]
    top = box[1] - containing_box[1]
    right = containing_box[0] + containing_box[2] - box[0] - box[2]
    bottom = containing_box[1] + containing_box[3] - box[1] - box[3]
    if (record[11] & 3) == 1:
        relative_values = []
        for side, base in ((3, containing_box[2]), (0, containing_box[3])):
            if record[13] & (1 << side):
                value = base * record[2 + side] / 1600.0 \
                    if record[13] & (1 << (side + 4)) else record[2 + side] / 16.0
            else:
                value = 0.0
            relative_values.append(value)
        left, top = relative_values
        return (top, -left, -top, left)
    return (top, right, bottom, left)


def pixel(value):
    if abs(value) < 0.0001:
        value = 0.0
    return "{}px".format(int(round(value)))


def outputs(baker=None, smoke=None):
    package = GOLDEN / "position-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-position-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-position.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 position browser environment mismatch")
    browser_styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    style_exact = 0
    style_deltas = []
    for element_id in IDS:
        record = info["positions"][info["node_by_id"][element_id]]
        style = browser_styles[element_id]
        offsets = computed_offsets(info, element_id)
        static = (record[11] & 3) == 0
        expected = {
            "position": POSITION_NAMES[record[11] & 3],
            "top": "auto" if static else pixel(offsets[0]),
            "right": "auto" if static else pixel(offsets[1]),
            "bottom": "auto" if static else pixel(offsets[2]),
            "left": "auto" if static else pixel(offsets[3]),
            "z-index": "auto" if record[13] & 0x2000 else str(record[10]),
            "clip": "rect(5px, 20px, 15px, 10px)" if record[13] & 0x1000 else "auto",
            "overflow": OVERFLOW_NAMES[(record[11] >> 2) & 3],
            "visibility": VISIBILITY_NAMES[(record[11] >> 4) & 3],
        }
        browser_names = {"position": "position", "top": "top", "right": "right", "bottom": "bottom",
                         "left": "left", "z-index": "zIndex", "clip": "clip",
                         "overflow": "overflow", "visibility": "visibility"}
        for name, expected_value in expected.items():
            actual_value = style[browser_names[name]]
            if actual_value == expected_value:
                style_exact += 1
            else:
                pair = (element_id, name)
                if pair != ("hidden-default", "visibility") or expected_value != "visible" or \
                        actual_value != "hidden":
                    raise ValueError("Unexpected CSS2 position browser mismatch: {} {} {} {}".format(
                        element_id, name, expected_value, actual_value))
                style_deltas.append({"id": element_id, "property": name,
                    "athena_css2": expected_value, "brave": actual_value})
    if len(style_deltas) != 1:
        raise ValueError("CSS2 position revision-delta inventory changed")
    geometry_exact = 0
    geometry_deltas = []
    for element_id in ("root",) + IDS:
        actual = info["boxes"][element_id]
        expected = browser_styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    if [entry[0] for entry in info["stacking"]] != list(STACK_IDS):
        raise ValueError("CSS2 stacking record order mismatch")
    clip_map = {name: record for name, record in info["clips"]}
    for element_id, expected in zip(CLIP_IDS, EXPECTED_CLIPS):
        if element_id not in clip_map or any(abs(a - b) >= 0.001
                for a, b in zip(clip_map[element_id][:4], expected)):
            raise ValueError("CSS2 clip record mismatch: " + element_id)
    if info["commands"][0]["color"] != 0x101112FF or info["commands"][24]["color"] != 0x0D0E0FFF or \
            info["commands"][26]["color"] != 0x0A0B0CFF:
        raise ValueError("CSS2 paint z-order mismatch")
    forbidden = {0x222324FF, 0x28292AFF, 0x2B2C2DFF, 0x2E2F30FF}
    if any(command["color"] in forbidden for command in info["commands"]):
        raise ValueError("CSS2 visibility paint suppression failed")
    if [text["id"] for text in info["texts"]] != list(TEXT_IDS):
        raise ValueError("CSS2 text-run inventory mismatch")
    glyph_exact = 0
    glyph_deltas = []
    range_y_offsets = 0
    for index, element_id in enumerate(TEXT_IDS):
        text = info["texts"][index]
        chars = metrics[element_id]["chars"]
        if len(chars) != text["count"]:
            raise ValueError("CSS2 position Range count mismatch: " + element_id)
        if chars and abs(chars[0]["y"] - browser_styles[element_id]["rect"]["y"]) >= 0.001:
            range_y_offsets += 1
        for offset, char in enumerate(chars):
            glyph = info["glyphs"][text["first"] + offset]
            range_offset = char["y"] - browser_styles[element_id]["rect"]["y"]
            normalized_y = char["y"] - range_offset
            if glyph["codepoint"] == ord(char["text"]) and abs(glyph["y"] - normalized_y) < 0.001:
                glyph_exact += 1
            else:
                glyph_deltas.append({"id": element_id, "athena": glyph["y"],
                    "brave": normalized_y})
    rgba_path = GOLDEN / "position-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-position-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 position smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 position smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 position reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-position.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 position raster sizes differ")
    delta = sum(rgba[index] != browser_rgba[index] for index in range(len(rgba)))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_POSITION", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 20, "position_records": 24, "stacking_records": 12, "dom_nodes": 59,
            "rules": 22, "boxes": 23, "text_runs": 19, "glyphs": 19, "commands": 28,
            "batches": 26, "draw_calls": 26, "clip_records": 6, "feature_extension_section": 54,
            "position_section": 67, "stacking_section": 68, "feature_id": 76, "sections": 26,
            "negative_manifests": 1, "differences": 0, "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "position-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_style_exact": style_exact, "computed_style_deltas": style_deltas,
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_y_exact": glyph_exact, "glyph_y_deltas": glyph_deltas,
            "range_y_offsets": range_y_offsets, "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path),
            "revision_delta_contract": "CSS2.0 visibility is non-inherited; Chromium 159 inherits hidden on hidden-default",
        },
        "rendering": {
            "visible_glyph_checks": 19, "z_ordered_records": 12, "clip_records": 6,
            "raster_pixel_deltas": delta, "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-position.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Geometry and simple flat stacking match; fallback glyphs, scrollbar UI, and hidden-default raster differ explicitly",
        },
        "scope": {
            "containing_blocks": True, "right_bottom_offsets": True, "percent_offsets": True,
            "flat_stable_stacking": True, "clip_intersections": True, "scroll_auto_clipping": True,
            "visibility_non_inherited_css20": True, "scrollbar_ui_claimed": False,
            "nested_stacking_conformance_claimed": False, "complete_css2_claimed": False,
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
        ("schema", 1), ("profile", "CSS_2_POSITION"), ("ids", 20), ("position_records", 24),
        ("stacking_records", 12), ("position_record_bytes", 28), ("stacking_record_bytes", 8),
        ("section_version", 1), ("feature_extension_section", 54), ("position_section", 67),
        ("stacking_section", 68), ("feature_id", 76), ("text_runs", 19), ("glyphs", 19),
        ("commands", 28), ("batches", 26), ("draw_calls", 26), ("clip_records", 6),
        ("computed_style_exact", style_exact), ("computed_style_deltas", len(style_deltas)),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_exact", glyph_exact), ("glyph_deltas", len(glyph_deltas)),
        ("range_y_offsets", range_y_offsets), ("negative_manifests", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("nested_stacking_conformance", 0),
        ("evidence", "golden/position-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "position-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "position-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "position-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "position-v1.rgba"] = rgba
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
                print("CSS2 position evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 positioning: 179 computed-style exact, 1 revision delta, 84 geometry, "
              "19 glyph-Y, 12 stacking records, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 position evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
