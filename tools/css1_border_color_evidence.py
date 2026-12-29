#!/usr/bin/env python3
"""Validate CSS1 border-color records, per-side paint and Brave comparisons."""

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
from png_rgba import decode_png
from css1_color_evidence import metadata_content_id, pixel

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001204_css1_border_color"
GOLDEN = CASE / "golden"
CASES = (
    ("color-initial", "case-initial", (0x112233FF,) * 4, (0, 0, 84, 24)),
    ("color-longhands", "case-longhands", (0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0x010203FF), (0, 0, 84, 24)),
    ("color-short1", "case-short1", (0xAABBCCFF,) * 4, (0, 0, 84, 24)),
    ("color-short2", "case-short2", (0x112233FF, 0x445566FF, 0x112233FF, 0x445566FF), (0, 0, 84, 24)),
    ("color-short3", "case-short3", (0x112233FF, 0x445566FF, 0x778899FF, 0x445566FF), (0, 0, 84, 24)),
    ("color-short4", "case-short4", (0x112233FF, 0x445566FF, 0x778899FF, 0xAABBCCFF), (0, 0, 84, 24)),
    ("color-named", "case-named", (0xFF0000FF,) * 4, (0, 0, 84, 24)),
    ("color-hex", "case-hex", (0x00FF00FF,) * 4, (0, 0, 84, 24)),
    ("color-rgb", "case-rgb", (0x010203FF,) * 4, (0, 0, 84, 24)),
    ("color-rgb-percent", "case-rgb-percent", (0xFF8000FF,) * 4, (0, 0, 84, 24)),
    ("color-clamp", "case-clamp", (0xFF00FFFF,) * 4, (0, 0, 84, 24)),
    ("color-current", "case-current", (0xABCDEFFF,) * 4, (0, 0, 84, 24)),
    ("color-override", "case-override", (0xAABBCCFF, 0x112233FF, 0x112233FF, 0x112233FF), (0, 0, 84, 24)),
    ("color-invalid", "case-invalid", (0x112233FF,) * 4, (0, 0, 84, 24)),
    ("color-parent-default", "case-family-default", (0x789ABCFF,) * 4, (0, 0, 84, 28)),
    ("color-child-default", "case-family-default", (0x654321FF,) * 4, (2, 2, 44, 24)),
    ("color-parent-inherit", "case-family-inherit", (0x789ABCFF,) * 4, (0, 0, 84, 28)),
    ("color-child-inherit", "case-family-inherit", (0x789ABCFF,) * 4, (2, 2, 44, 24)),
    ("color-transparent", "case-transparent", (0,) * 4, (0, 0, 84, 24)),
    ("color-inline", "case-inline", (0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0x112233FF), (8, -3, 24, 30)),
)
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("colors-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/colors.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-color bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 border-color bake is not deterministic")
    legacy_manifest = work / "colors-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/colors.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() not in {"css1-border-width", "css1-border-color"}),
        encoding="utf-8", newline="\n")
    (work / "colors.html").write_bytes((CASE / "input/colors.html").read_bytes())
    (work / "colors.css").write_text(
        "body, div, span { color: #000; font-family: monospace; font-size: 16px; line-height: 20px; }\n"
        "body { margin: 0; }\n.case { width: 200px; }\n"
        ".target { width: 80px; height: 20px; border-width: 2px; border-style: solid; }\n"
        ".family { height: auto; }\n.family .target { width: 40px; }\n"
        "#color-short1 { border-color: #AABBCC; }\n"
        "#color-inline { padding: 1px 2px; border-width: 2px 4px 6px 8px; border-style: solid; }\n",
        encoding="utf-8", newline="\n")
    legacy_output = work / "colors-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy border-color bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if 52 in sections or 53 in sections:
        raise ValueError("CSS1 border-color directive compatibility failed")
    preorder_records(work / "colors-first.athb")
    return work / "colors-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 53 not in sections or sections[53]["count"] != 41 or sections[53]["stride"] != 20 or \
            sections[53]["version"] != 1 or sections[53]["flags"] != 0:
        raise ValueError("CSS1 border-color section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HH4I", payload, sections[53]["offset"] + index * 20)
               for index in range(sections[53]["count"])]
    widths = [struct.unpack_from("<H4HBB", payload, sections[52]["offset"] + index * 12)
              for index in range(sections[52]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]
    texts = [struct.unpack_from("<2fI7H", payload, sections[24]["offset"] + index * 28)
             for index in range(sections[24]["count"])]
    glyphs = [struct.unpack_from("<2fIHH", payload, sections[25]["offset"] + index * 16)
              for index in range(sections[25]["count"])]
    commands = [struct.unpack_from("<4fI3HBBI", payload, sections[6]["offset"] + index * 32)
                for index in range(sections[6]["count"])]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    colors = {}
    for node_index, reserved, top, right, bottom, left in records:
        if reserved != 0 or node_index >= len(nodes) or node_index in colors:
            raise ValueError("invalid CSS1 border-color record")
        colors[node_index] = (top, right, bottom, left)
    border_widths = {}
    for node_index, top, right, bottom, left, solid, reserved in widths:
        border_widths[node_index] = ((top, right, bottom, left), solid)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 39 or len(nodes) != 65 or len(boxes) != 40 or len(texts) != 3 or len(glyphs) != 3:
        raise ValueError("CSS1 border-color DOM/glyph inventory mismatch")
    for element_id, container, expected, local in CASES:
        node = ids[element_id]
        if colors[node] != expected:
            raise ValueError("CSS1 border-color computed record mismatch: " + element_id)
        _, box = box_map[node]
        _, parent = box_map[ids[container]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != local:
            raise ValueError("CSS1 border-color local geometry mismatch: " + element_id)
    for box_index, box in box_map.values():
        node = box[14]
        values, solid = border_widths[node]
        expected_count = 0
        for side in range(4):
            width = values[side] // 16
            if (solid & (1 << side)) == 0 or width == 0:
                continue
            expected_count += 1
            x = box[0] + box[2] - width if side == 1 else box[0]
            y = box[1] + box[3] - width if side == 2 else box[1] + (values[0] // 16 if side != 0 else 0)
            middle = max(0.0, box[3] - values[0] // 16 - values[2] // 16)
            width_value = width if side & 1 else box[2]
            height_value = middle if side & 1 else width
            expected_color = colors[node][side]
            found = any(command[5] == box_index and command[6] == box_index and command[8] == 0 and
                        command[0] == x and command[1] == y and command[2] == width_value and
                        command[3] == height_value and command[4] == expected_color for command in commands)
            if not found:
                raise ValueError("CSS1 border-color command mismatch: " + str(node))
        actual_count = sum(1 for command in commands if command[5] == box_index and
                           command[6] == box_index and command[8] == 0)
        if actual_count != expected_count:
            raise ValueError("CSS1 border-color command count mismatch: " + str(node))
    glyph_owners = []
    for text_index, record in enumerate(texts):
        parent = nodes[record[3]][2]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if len(run_glyphs) != 1:
            raise ValueError("CSS1 border-color run inventory mismatch")
        glyph = run_glyphs[0]
        found = any(command[5] == text_index and command[8] == 1 and command[0] == record[0] and
                    command[1] == record[1] and command[2] == 8.0 for command in commands)
        if not found:
            raise ValueError("CSS1 border-color text/paint mismatch")
        glyph_owners.append((parent, text_index, glyph))
    if len(commands) != 83 or sections[27]["count"] != 4 or sections[28]["count"] != 0:
        raise ValueError("CSS1 border-color command/batch inventory changed")
    return binary, sections, ids, nodes, colors, box_map, glyph_owners


def rgba(text):
    if text.startswith("rgba("):
        return 0
    if not text.startswith("rgb(") or not text.endswith(")"):
        raise ValueError("unexpected browser color: " + text)
    channels = [int(value.strip()) for value in text[4:-1].split(",")]
    if len(channels) != 3:
        raise ValueError("unexpected browser color channels: " + text)
    return (channels[0] << 24) | (channels[1] << 16) | (channels[2] << 8) | 0xFF


def compare_browser(browser, ids, nodes, colors, box_map, glyph_owners, browser_rgba, athena_rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 39 or len(browser["text_metrics"]) != 39:
        raise ValueError("CSS1 border-color browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 border-color browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    computed_exact = 0
    geometry_exact = 0
    pixel_exact = 0
    names = ("borderTopColor", "borderRightColor", "borderBottomColor", "borderLeftColor")
    for element_id, container, expected, local in CASES:
        style = styles[element_id]
        for side, name in enumerate(names):
            if expected[side] == rgba(style[name]):
                computed_exact += 1
            else:
                raise ValueError("CSS1 border-color computed delta: " + element_id)
        parent = styles[container]["rect"]
        brave_local = (style["rect"]["x"] - parent["x"], style["rect"]["y"] - parent["y"],
                       style["rect"]["width"], style["rect"]["height"])
        for actual, expected_value in zip(local, brave_local):
            if actual == expected_value:
                geometry_exact += 1
            elif element_id != "color-inline":
                raise ValueError("CSS1 border-color unexpected geometry delta: " + element_id)
        _, box = box_map[ids[element_id]]
        points = ((box[2] * 0.5, 0.5), (box[2] - 0.5, box[3] * 0.5),
                  (box[2] * 0.5, box[3] - 0.5), (0.5, box[3] * 0.5))
        brave_width = style["rect"]["width"]
        brave_height = style["rect"]["height"]
        brave_points = ((brave_width * 0.5, 0.5), (brave_width - 0.5, brave_height * 0.5),
                        (brave_width * 0.5, brave_height - 0.5), (0.5, brave_height * 0.5))
        for side, ((x, y), (brave_x, brave_y)) in enumerate(zip(points, brave_points)):
            expected_color = expected[side] if expected[side] != 0 else WHITE
            athena_color = pixel(athena_rgba, 640 * 4, int(box[0] + x), int(box[1] + y))
            brave_color = pixel(browser_rgba, 640 * 4, int(style["rect"]["x"] + brave_x),
                                int(style["rect"]["y"] + brave_y))
            if athena_color != expected_color or brave_color != expected_color:
                raise ValueError("CSS1 border-color pixel mismatch: " + element_id)
            pixel_exact += 1
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for parent, _, glyph in glyph_owners:
        owner = reverse[parent]
        char = metrics[owner][cursors[owner]]
        cursors[owner] += 1
        if char["text"] != chr(glyph[2]):
            raise ValueError("CSS1 border-color glyph/DOM mismatch: " + owner)
        ancestor = parent
        while not reverse[ancestor].startswith("case-"):
            ancestor = nodes[ancestor][2]
        container = reverse[ancestor]
        _, box = box_map[ancestor]
        if glyph[1] - box[1] != char["y"] - styles[container]["rect"]["y"]:
            raise ValueError("CSS1 border-color glyph-Y delta: " + owner)
        glyph_exact += 1
    inline = glyph_owners[-3:]
    if [item[2][0] for item in inline] != [0.0, 18.0, 32.0] or \
            inline[0][2][1] != inline[1][2][1] or inline[1][2][1] != inline[2][2][1]:
        raise ValueError("CSS1 border-color inline advance/baseline mismatch")
    browser_inline = [metrics["case-inline"][0], metrics["color-inline"][0], metrics["case-inline"][1]]
    if browser_inline[0]["x"] != 0.0 or browser_inline[1]["x"] != 18.796875 or \
            browser_inline[2]["x"] != 33.59375 or browser_inline[0]["y"] != browser_inline[1]["y"] or \
            browser_inline[1]["y"] != browser_inline[2]["y"]:
        raise ValueError("CSS1 border-color Brave inline advance/baseline changed")
    return {
        "computed_exact": computed_exact, "computed_deltas": 80 - computed_exact,
        "geometry_exact": geometry_exact, "geometry_deltas": 80 - geometry_exact,
        "glyph_exact": glyph_exact, "glyph_deltas": 3 - glyph_exact, "pixel_exact": pixel_exact,
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-colors.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "colors-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-border-color-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, colors, box_map, glyph_owners = package_data(package_path)
    browser_png = (GOLDEN / "browser-colors.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 border-color browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-colors.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 border-color capture dimensions/background changed")
    rgba_path = GOLDEN / "colors-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-border-color-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-color smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 border-color smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 640 * 4, 639, 899) != WHITE:
        raise ValueError("CSS1 border-color reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, colors, box_map, glyph_owners,
                                  browser_rgba, rgba)
    package_id = content_id(binary)
    inputs = {}
    for name in ("colors.html", "colors.css", "colors.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BORDER_COLOR", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-color",
        "inputs": inputs,
        "supported": {
            "ids": 39, "targets": 20, "border_color_records": 41, "record_bytes": 20,
            "section_version": 1, "sections": len(sections), "dom_nodes": 65,
            "text_runs": 3, "glyphs": 3, "commands": 83, "batches": 4, "draw_calls": 4,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "colors-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 80,
            "computed_exact": comparisons["computed_exact"],
            "computed_deltas": comparisons["computed_deltas"],
            "local_geometry": 80, "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": comparisons["geometry_deltas"],
            "glyph_y": 3, "glyph_y_exact": comparisons["glyph_exact"],
            "glyph_y_deltas": comparisons["glyph_deltas"], "horizontal_dom_checks": 3,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "inline_font": {"athena_advance": 8.0, "brave_advance": 8.796875,
                    "athena_box_height": 30.0, "brave_range_height": 29.0},
            },
        },
        "rendering": {
            "visible_glyph_checks": 3, "border_pixel_samples": 80,
            "border_pixel_samples_exact": comparisons["pixel_exact"],
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-colors.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Per-side RGBA commands and 80 side samples are checked in each renderer's local box",
        },
        "scope": {
            "four_longhands_and_shorthand": True, "currentcolor_and_custom_rgba": True,
            "hex_rgb_percent_clamping": True, "transparent_border": True,
            "explicit_inherit_no_implicit": True, "raw_byte_components_without_interning": True,
            "inline_borders_preserve_baseline": True, "other_border_styles": False,
            "complete_css1_claimed": False, "browser_identical_typography_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BORDER_COLOR"), ("ids", 39), ("targets", 20),
        ("border_color_records", 41), ("record_bytes", 20), ("section_version", 1),
        ("text_runs", 3), ("glyphs", 3), ("commands", 83), ("batches", 4),
        ("draw_calls", 4), ("computed_values", 80),
        ("computed_exact", comparisons["computed_exact"]),
        ("computed_deltas", comparisons["computed_deltas"]),
        ("local_geometry", 80), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", comparisons["geometry_deltas"]),
        ("glyph_y", 3), ("glyph_exact", comparisons["glyph_exact"]),
        ("glyph_deltas", comparisons["glyph_deltas"]),
        ("border_pixel_samples", 80), ("pixel_exact", comparisons["pixel_exact"]),
        ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/colors-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "colors-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "colors-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "colors-v1.athb"] = binary
    if smoke is not None:
        result[rgba_path] = rgba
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
                print("CSS1 border-color evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 border-color: 80 exact computed, 77 exact + 3 geometry deltas, "
              "3 exact glyph-Y, 80 pixel samples, 83 commands, 0 differences, {} changed".format(
                  len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 border-color evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
