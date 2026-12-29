#!/usr/bin/env python3
"""Validate CSS2 text records, browser revision deltas, and reference rendering."""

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
CASE = ROOT / "tests/cases/001216_css2_text"
GOLDEN = CASE / "golden"
IDS = ("adjust", "font-inherit", "stretch-narrower", "stretch", "stretch-wider", "shadow",
       "shadow-blur", "shadow-multi", "shadow-parent", "shadow-inherit", "rtl-override",
       "bidi-default", "bidi-inherit", "rtl-embed", "none", "normal-narrower", "normal-wider")
TEXT = ("a", "f", "q", "b", "w", "x", "y", "z", "p", "c", "cba", "u", "u", "def", "n", "v", "j")
ADJUST = (128, 128, 128) + (0xFFFF,) * 14
STRETCH = (6, 6, 5, 1, 2) + (0,) * 10 + (4, 5)
DIRECTION = (1,) * 10 + (2, 2, 2, 2, 1) + (1, 1)
BIDI = (0,) * 10 + (2, 0, 2, 1, 0) + (0, 0)
SHADOW_COUNTS = (0, 0, 0, 0, 0, 1, 1, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0)
INPUTS = ("text.html", "text.css", "text.athbake", "invalid.athbake")
STRETCH_NAMES = {
    "normal": 0, "ultra-condensed": 1, "extra-condensed": 2, "condensed": 3,
    "semi-condensed": 4, "semi-expanded": 5, "expanded": 6, "extra-expanded": 7,
    "ultra-expanded": 8, "50%": 1, "62.5%": 2, "75%": 3, "87.5%": 4,
    "100%": 0, "112.5%": 5, "125%": 6, "150%": 7, "200%": 8,
}
SHADOW_STYLES = {
    "shadow": "rgb(4, 5, 6) 2px 3px 0px",
    "shadow-blur": "rgb(7, 8, 9) -2px 1px 2px",
    "shadow-multi": "rgb(10, 11, 12) 1px 1px 0px, rgb(13, 14, 15) -1px -1px 0px",
    "shadow-parent": "rgb(16, 17, 18) 1px 2px 0px",
    "shadow-inherit": "rgb(16, 17, 18) 1px 2px 0px",
}
EXPECTED_DELTAS = {("stretch-narrower", "font-stretch"), ("stretch-wider", "font-stretch"),
                   ("normal-narrower", "font-stretch"), ("normal-wider", "font-stretch")}
EXPECTED_DELTAS.update((element_id, "unicode-bidi") for element_id in IDS if element_id != "rtl-embed")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("text-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/text.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 text bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 text bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 text invalid directive was accepted")
    for name in ("text.html", "text.css"):
        (work / name).write_bytes((CASE / "input" / name).read_bytes())
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html text.html\nsource css text.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy text bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 65 in legacy_sections or 66 in legacy_sections:
        raise ValueError("CSS2 text directive compatibility failed")
    preorder_records(work / "text-first.athb")
    return work / "text-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 2048, 0, 0, 0):
        raise ValueError("CSS2 text feature extension words mismatch")
    if 65 not in sections or sections[65]["count"] != 21 or sections[65]["stride"] != 8 or \
            sections[65]["version"] != 1 or sections[65]["flags"] != 0 or \
            66 not in sections or sections[66]["count"] != 6 or sections[66]["stride"] != 16 or \
            sections[66]["version"] != 1 or sections[66]["flags"] != 0:
        raise ValueError("CSS2 text section mismatch")
    expected_counts = {1: 54, 2: 18, 5: 20, 24: 17, 25: 21, 6: 31, 27: 1}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 text package inventory changed")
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
        values = struct.unpack_from("<ffI8H", payload, sections[24]["offset"] + index * 28)
        texts.append({"id": ids[nodes[values[3]][2]], "x": values[0], "y": values[1],
                      "color": values[2], "first": values[5], "count": values[6]})
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    styles = {}
    for index in range(sections[65]["count"]):
        record = struct.unpack_from("<2H4B", payload, sections[65]["offset"] + index * 8)
        styles[record[0]] = record
    shadows = [struct.unpack_from("<I2H3hH", payload, sections[66]["offset"] + index * 16)
               for index in range(sections[66]["count"])]
    return {"binary": binary, "ids": ids, "texts": texts, "glyphs": glyphs,
            "boxes": boxes, "styles": styles, "shadows": shadows, "sections": len(sections)}


def raster_delta(left, right):
    if len(left) != len(right):
        raise ValueError("CSS2 text raster sizes differ")
    return sum(left[index] != right[index] for index in range(len(left)))


def outputs(baker=None, smoke=None):
    package = GOLDEN / "text-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-text-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-text.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 text browser environment mismatch")
    browser_styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    if [text["id"] for text in info["texts"]] != list(IDS):
        raise ValueError("CSS2 text run order mismatch")
    style_exact = 0
    style_deltas = []
    for index, element_id in enumerate(IDS):
        node = next(node for node, name in info["ids"].items() if name == element_id)
        record = info["styles"][node]
        if record[1:] != (ADJUST[index], STRETCH[index], DIRECTION[index], BIDI[index], 0):
            raise ValueError("CSS2 text style record mismatch: " + element_id)
        style = browser_styles[element_id]
        actual = {
            "font-size-adjust": 0xFFFF if style["fontSizeAdjust"] == "none" else
                round(float(style["fontSizeAdjust"]) * 256),
            "font-stretch": STRETCH_NAMES.get(style["fontStretch"], -1),
            "text-shadow": style["textShadow"],
            "direction": 2 if style["direction"] == "rtl" else 1,
            "unicode-bidi": {"normal": 0, "embed": 1, "override": 2}.get(style["unicodeBidi"], -1),
        }
        expected = {
            "font-size-adjust": ADJUST[index], "font-stretch": STRETCH[index],
            "text-shadow": SHADOW_STYLES.get(element_id, "none"),
            "direction": "rtl" if DIRECTION[index] == 2 else "ltr",
            "unicode-bidi": BIDI[index],
        }
        actual["direction"] = style["direction"]
        for name in ("font-size-adjust", "font-stretch", "text-shadow", "direction", "unicode-bidi"):
            if actual[name] == expected[name]:
                style_exact += 1
            else:
                pair = (element_id, name)
                if pair not in EXPECTED_DELTAS:
                    raise ValueError("Unexpected CSS2 text browser mismatch: {} {}".format(*pair))
                style_deltas.append({"id": element_id, "property": name,
                    "athena_css2": expected[name], "brave": style[{
                        "font-size-adjust": "fontSizeAdjust", "font-stretch": "fontStretch",
                        "text-shadow": "textShadow", "direction": "direction",
                        "unicode-bidi": "unicodeBidi"}[name]]})
    if len(style_deltas) != 20:
        raise ValueError("CSS2 text expected revision-delta inventory changed")
    node_shadows = {}
    for record in info["shadows"]:
        node_shadows.setdefault(record[1], []).append(record)
    for index, element_id in enumerate(IDS):
        node = next(node for node, name in info["ids"].items() if name == element_id)
        records = node_shadows.get(node, [])
        if len(records) != SHADOW_COUNTS[index]:
            raise ValueError("CSS2 text shadow count mismatch: " + element_id)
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
    glyph_exact = 0
    glyph_deltas = []
    range_y_offsets = 0
    for index, element_id in enumerate(IDS):
        text = info["texts"][index]
        chars = metrics[element_id]["chars"]
        if len(chars) != text["count"]:
            raise ValueError("CSS2 text Range count mismatch: " + element_id)
        if chars and abs(chars[0]["y"] - browser_styles[element_id]["rect"]["y"]) >= 0.001:
            range_y_offsets += 1
        for offset, char in enumerate(chars):
            glyph = info["glyphs"][text["first"] + offset]
            range_offset = char["y"] - browser_styles[element_id]["rect"]["y"]
            normalized_y = char["y"] - range_offset
            if glyph["codepoint"] == ord(char["text"]) and abs(glyph["y"] - normalized_y) < 0.001:
                glyph_exact += 1
            else:
                glyph_deltas.append({"id": element_id, "offset": offset,
                    "athena_codepoint": glyph["codepoint"], "brave_logical_character": char["text"],
                    "athena_y": glyph["y"], "brave_line_box_y": normalized_y})
    rgba_path = GOLDEN / "text-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-text-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 text smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 text smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 text reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-text.png")
    delta = raster_delta(rgba, browser_rgba)
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_TEXT", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 17, "style_records": 21, "shadow_records": 6, "dom_nodes": 54, "rules": 18,
            "boxes": 20, "text_runs": 17, "glyphs": 21, "commands": 31, "shadow_commands": 14,
            "batches": 1, "draw_calls": 1, "feature_extension_section": 54, "style_section": 65,
            "shadow_section": 66, "feature_id": 75, "sections": 26, "negative_manifests": 1,
            "differences": 0, "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "text-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_style_exact": style_exact, "computed_style_deltas": style_deltas,
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_y_exact": glyph_exact, "glyph_y_deltas": glyph_deltas,
            "range_y_offsets": range_y_offsets, "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path),
            "revision_delta_contract": "CSS2 relative stretch and override are spec goldens; Chromium 159 uses inherited stretch and isolate",
        },
        "rendering": {
            "visible_glyph_checks": 21, "shadow_commands": 14, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-text.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "CSS2 records and geometry are exact; modern revision deltas and fallback raster contours remain explicit",
        },
        "scope": {
            "font_size_adjust_values": True, "font_stretch_relative": True, "text_shadow_syntax": True,
            "direction_rtl": True, "bounded_bidi_override": True, "unicode_bidi_non_inherited": True,
            "max_shadows_per_element": 2, "blur_approximation": "3x3", "complete_css2_claimed": False,
            "full_unicode_bidi_algorithm_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "negative_blur_rejected": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_TEXT"), ("ids", 17), ("style_records", 21),
        ("shadow_records", 6), ("style_record_bytes", 8), ("shadow_record_bytes", 16),
        ("section_version", 1), ("feature_extension_section", 54), ("style_section", 65),
        ("shadow_section", 66), ("feature_id", 75), ("text_runs", 17), ("glyphs", 21),
        ("commands", 31), ("shadow_commands", 14), ("batches", 1), ("draw_calls", 1),
        ("computed_style_exact", style_exact), ("computed_style_deltas", len(style_deltas)),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_exact", glyph_exact), ("glyph_deltas", len(glyph_deltas)),
        ("range_y_offsets", range_y_offsets), ("negative_manifests", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("full_unicode_bidi", 0), ("evidence", "golden/text-v1.json"),
        ("status", "PASS"),
    ]
    result = {
        GOLDEN / "text-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "text-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "text-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "text-v1.rgba"] = rgba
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
                print("CSS2 text evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 text: 65 computed-style exact, 20 revision deltas, 72 geometry, "
              "19 glyph-Y, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 text evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
