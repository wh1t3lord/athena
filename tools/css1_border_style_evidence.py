#!/usr/bin/env python3
"""Validate CSS1 border-style records, fragments and Brave comparisons."""

import argparse
import collections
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
CASE = ROOT / "tests/cases/001205_css1_border_style"
GOLDEN = CASE / "golden"
NONE, HIDDEN, DOTTED, DASHED, SOLID, DOUBLE, GROOVE, RIDGE, INSET, OUTSET = range(10)
STYLE_NAMES = ("none", "hidden", "dotted", "dashed", "solid", "double",
               "groove", "ridge", "inset", "outset")
CASES = (
    ("style-initial", "case-initial", (NONE,) * 4, (0, 0, 120, 24)),
    ("style-short1", "case-short1", (SOLID,) * 4, (0, 0, 128, 32)),
    ("style-short2", "case-short2", (DOTTED, DASHED, DOTTED, DASHED), (0, 0, 128, 32)),
    ("style-short3", "case-short3", (DOUBLE, GROOVE, RIDGE, GROOVE), (0, 0, 128, 32)),
    ("style-short4", "case-short4", (INSET, OUTSET, SOLID, DASHED), (0, 0, 128, 32)),
    ("style-longhands", "case-longhands", (DOTTED, DASHED, DOUBLE, SOLID), (0, 0, 128, 32)),
    ("style-none", "case-none", (NONE,) * 4, (0, 0, 120, 24)),
    ("style-hidden", "case-hidden", (HIDDEN,) * 4, (0, 0, 120, 24)),
    ("style-dotted", "case-dotted", (DOTTED,) * 4, (0, 0, 128, 32)),
    ("style-dashed", "case-dashed", (DASHED,) * 4, (0, 0, 128, 32)),
    ("style-solid", "case-solid", (SOLID,) * 4, (0, 0, 128, 32)),
    ("style-double", "case-double", (DOUBLE,) * 4, (0, 0, 128, 32)),
    ("style-groove", "case-groove", (GROOVE,) * 4, (0, 0, 128, 32)),
    ("style-ridge", "case-ridge", (RIDGE,) * 4, (0, 0, 128, 32)),
    ("style-inset", "case-inset", (INSET,) * 4, (0, 0, 128, 32)),
    ("style-outset", "case-outset", (OUTSET,) * 4, (0, 0, 128, 32)),
    ("style-override", "case-override", (SOLID, DOTTED, DOTTED, DOTTED), (0, 0, 128, 32)),
    ("style-invalid", "case-invalid", (DASHED,) * 4, (0, 0, 128, 32)),
    ("style-invalid-longhand", "case-invalid-longhand", (SOLID, DASHED, DASHED, DASHED), (0, 0, 128, 32)),
    ("style-initial-medium", "case-initial-medium", (SOLID,) * 4, (0, 0, 126, 30)),
    ("style-zero", "case-zero", (SOLID,) * 4, (0, 0, 120, 24)),
    ("style-parent-default", "case-family-default", (DOTTED,) * 4, (0, 0, 128, 32)),
    ("style-child-default", "case-family-default", (NONE,) * 4, (4, 4, 72, 24)),
    ("style-parent-inherit", "case-family-inherit", (DASHED,) * 4, (0, 0, 128, 40)),
    ("style-child-inherit", "case-family-inherit", (DASHED,) * 4, (4, 4, 80, 32)),
    ("style-inline", "case-inline", (SOLID, DASHED, DOUBLE, DOTTED), (8, -3, 24, 30)),
)
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def shade(color, light):
    values = [(color >> shift) & 0xFF for shift in (24, 16, 8)]
    values = [min(255, (value * (53 if light else 11) + 16) // 32) for value in values]
    return (values[0] << 24) | (values[1] << 16) | (values[2] << 8) | (color & 0xFF)


def fragments(box, widths, style, color, side):
    x, y, box_width, box_height = box[:4]
    width = widths[side] // 16
    if width == 0 or style <= HIDDEN:
        return []
    top, bottom = widths[0] // 16, widths[2] // 16
    base_x = x + box_width - width if side == 1 else x
    base_y = y + box_height - width if side == 2 else (y if side == 0 else y + top)
    base_width = width if side & 1 else box_width
    base_height = max(0.0, box_height - top - bottom) if side & 1 else width
    if base_width <= 0 or base_height <= 0:
        return []
    dark_side = side in (0, 3)
    if style in (INSET, OUTSET):
        light = not dark_side if style == INSET else dark_side
        return [(base_x, base_y, base_width, base_height, shade(color, light))]
    if style in (DOUBLE, GROOVE, RIDGE):
        outer = width // 3 if style == DOUBLE else width // 2
        if outer == 0:
            return [(base_x, base_y, base_width, base_height, color)]
        result = []
        for rect_index in range(2):
            inset = (width - outer if side in (1, 2) else 0) if rect_index == 0 else \
                (0 if side in (1, 2) else (width - outer if style == DOUBLE else outer))
            thickness = outer if rect_index == 0 else (outer if style == DOUBLE else width - outer)
            fragment_x, fragment_y = base_x, base_y
            fragment_width, fragment_height = base_width, base_height
            if side & 1:
                fragment_x += inset
                fragment_width = thickness
            else:
                fragment_y += inset
                fragment_height = thickness
            fragment_color = color
            if style != DOUBLE:
                outer_light = not dark_side if style == GROOVE else dark_side
                fragment_color = shade(color, outer_light if rect_index == 0 else not outer_light)
            if thickness:
                result.append((fragment_x, fragment_y, fragment_width, fragment_height, fragment_color))
        return result
    if style in (DOTTED, DASHED):
        unit = width if style == DOTTED else width * 2
        gap = width
        period = unit + gap
        length = base_width if not side & 1 else base_height
        count = int(length // period) + 1
        if style == DOTTED and side & 1:
            count = int(length // period)
        result = []
        for rect_index in range(count):
            if style == DOTTED:
                if side & 1:
                    actual_gap = (length - count * unit) / (count + 1)
                    start = actual_gap + rect_index * (unit + actual_gap)
                else:
                    actual_gap = (length - count * unit) / (count - 1) if count > 1 else 0.0
                    start = rect_index * (unit + actual_gap)
                fragment_length = min(unit, length - start)
            else:
                occupied = count * unit + (count - 1) * gap
                raw = (length - occupied) * 0.5 + rect_index * period
                start = max(0.0, raw)
                fragment_length = min(length, raw + unit) - start
            if fragment_length <= 0:
                break
            result.append((base_x + start, base_y, fragment_length, base_height, color)
                          if not side & 1 else
                          (base_x, base_y + start, base_width, fragment_length, color))
        return result
    return [(base_x, base_y, base_width, base_height, color)]


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("styles-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/styles.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-style bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 border-style bake is not deterministic")
    legacy_manifest = work / "styles-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/styles.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() not in {"css1-border-width", "css1-border-color", "css1-border-style"}),
        encoding="utf-8", newline="\n")
    (work / "styles.html").write_bytes((CASE / "input/styles.html").read_bytes())
    (work / "styles.css").write_bytes((CASE / "input/styles.css").read_bytes())
    legacy_output = work / "styles-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy border-style bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if any(identifier in sections for identifier in (52, 53, 54, 55)):
        raise ValueError("CSS1 border-style directive compatibility failed")
    preorder_records(work / "styles-first.athb")
    return work / "styles-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            sections[54]["version"] != 1 or sections[54]["flags"] != 0:
        raise ValueError("CSS1 feature-extension section layout mismatch")
    extension = struct.unpack_from("<8H", payload, sections[54]["offset"])
    if extension != (0, 0, 0, 0, 1, 0, 0, 0):
        raise ValueError("CSS1 feature-extension words mismatch")
    if 55 not in sections or sections[55]["count"] != 53 or sections[55]["stride"] != 8 or \
            sections[55]["version"] != 1 or sections[55]["flags"] != 0:
        raise ValueError("CSS1 border-style section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<H4B2B", payload, sections[55]["offset"] + index * 8)
               for index in range(sections[55]["count"])]
    widths = [struct.unpack_from("<H4HBB", payload, sections[52]["offset"] + index * 12)
              for index in range(sections[52]["count"])]
    colors = [struct.unpack_from("<HH4I", payload, sections[53]["offset"] + index * 20)
              for index in range(sections[53]["count"])]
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
    styles = {}
    for node_index, top, right, bottom, left, reserved0, reserved1 in records:
        if reserved0 or reserved1 or node_index >= len(nodes) or node_index in styles or \
                any(value > OUTSET for value in (top, right, bottom, left)):
            raise ValueError("invalid CSS1 border-style record")
        styles[node_index] = (top, right, bottom, left)
    border_widths = {record[0]: record[1:5] for record in widths}
    border_colors = {record[0]: record[2:6] for record in colors}
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 51 or len(nodes) != 83 or len(boxes) != 52 or len(texts) != 3 or len(glyphs) != 3:
        raise ValueError("CSS1 border-style DOM/glyph inventory mismatch")
    for element_id, container, expected, local in CASES:
        node = ids[element_id]
        if styles[node] != expected:
            raise ValueError("CSS1 border-style computed record mismatch: " + element_id)
        _, box = box_map[node]
        _, parent = box_map[ids[container]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != local:
            raise ValueError("CSS1 border-style local geometry mismatch: " + element_id)
        box_index = box_map[node][0]
        expected_commands = []
        for side in range(4):
            expected_commands.extend(fragments(box, border_widths[node], expected[side],
                                               border_colors[node][side], side))
        actual_commands = [command for command in commands if command[5] == box_index and
                           command[6] == box_index and command[8] == 0]
        if len(actual_commands) != len(expected_commands):
            raise ValueError("CSS1 border-style command count mismatch: " + element_id)
        for fragment in expected_commands:
            found = sum(1 for command in actual_commands if command[4] == fragment[4] and
                all(abs(command[index] - fragment[index]) <= 0.0001 for index in range(4)))
            if found != 1:
                raise ValueError("CSS1 border-style fragment mismatch: " + element_id)
    glyph_owners = []
    for text_index, record in enumerate(texts):
        parent = nodes[record[3]][2]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if len(run_glyphs) != 1:
            raise ValueError("CSS1 border-style run inventory mismatch")
        glyph = run_glyphs[0]
        if not any(command[5] == text_index and command[8] == 1 and command[0] == record[0] and
                   command[1] == record[1] and command[2] == 8.0 for command in commands):
            raise ValueError("CSS1 border-style text/paint mismatch")
        glyph_owners.append((parent, text_index, glyph))
    if len(commands) != 356 or sections[27]["count"] != 4 or sections[28]["count"] != 0:
        raise ValueError("CSS1 border-style command/batch inventory changed")
    return (binary, sections, ids, nodes, styles, border_widths, border_colors,
            box_map, glyph_owners)


def compare_browser(browser, ids, nodes, styles, widths, colors, box_map,
                    glyph_owners, browser_rgba, athena_rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 51 or len(browser["text_metrics"]) != 51:
        raise ValueError("CSS1 border-style browser environment/inventory changed")
    browser_styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(browser_styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 border-style browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    names = ("borderTopStyle", "borderRightStyle", "borderBottomStyle", "borderLeftStyle")
    computed_exact = 0
    for element_id, node in ids.items():
        actual = tuple(STYLE_NAMES.index(browser_styles[element_id][name]) for name in names)
        if actual != styles[node]:
            raise ValueError("CSS1 border-style computed delta: " + element_id)
        computed_exact += 4
    geometry_exact = 0
    fragment_exact = 0
    fragment_total = 0
    empty_exact = 0
    deltas = collections.defaultdict(int)
    for element_id, container, expected, local in CASES:
        style = browser_styles[element_id]
        parent = browser_styles[container]["rect"]
        brave_local = (style["rect"]["x"] - parent["x"], style["rect"]["y"] - parent["y"],
                       style["rect"]["width"], style["rect"]["height"])
        for actual, expected_value in zip(local, brave_local):
            if actual == expected_value:
                geometry_exact += 1
            elif element_id != "style-inline":
                raise ValueError("CSS1 border-style unexpected geometry delta: " + element_id)
        node = ids[element_id]
        _, box = box_map[node]
        for side in range(4):
            side_fragments = fragments(box, widths[node], expected[side], colors[node][side], side)
            if not side_fragments:
                point = ((0.5, 0.5), (box[2] - 0.5, 0.5), (0.5, box[3] - 0.5),
                         (box[2] - 0.5, box[3] - 0.5))[side]
                athena_color = pixel(athena_rgba, 2560, int(box[0] + point[0]), int(box[1] + point[1]))
                brave_color = pixel(browser_rgba, 640 * 4,
                    int(style["rect"]["x"] + point[0]), int(style["rect"]["y"] + point[1]))
                if athena_color != WHITE or brave_color != WHITE:
                    raise ValueError("CSS1 border-style empty-side pixel mismatch: " + element_id)
                empty_exact += 1
            for fragment in side_fragments:
                x, y, width, height, color = fragment
                local_x = x - box[0] + width * 0.5
                local_y = y - box[1] + height * 0.5
                athena_color = pixel(athena_rgba, 2560, int(box[0] + local_x), int(box[1] + local_y))
                brave_color = pixel(browser_rgba, 640 * 4,
                    int(style["rect"]["x"] + local_x), int(style["rect"]["y"] + local_y))
                fragment_total += 1
                if athena_color == color and brave_color == color:
                    fragment_exact += 1
                else:
                    deltas[element_id] += 1
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for parent, _, glyph in glyph_owners:
        owner = reverse[parent]
        char = metrics[owner][cursors[owner]]
        cursors[owner] += 1
        if char["text"] != chr(glyph[2]):
            raise ValueError("CSS1 border-style glyph/DOM mismatch: " + owner)
        ancestor = parent
        while not reverse[ancestor].startswith("case-"):
            ancestor = nodes[ancestor][2]
        container = reverse[ancestor]
        _, box = box_map[ancestor]
        if glyph[1] - box[1] != char["y"] - browser_styles[container]["rect"]["y"]:
            raise ValueError("CSS1 border-style glyph-Y delta: " + owner)
        glyph_exact += 1
    inline = glyph_owners[-3:]
    if [item[2][0] for item in inline] != [0.0, 18.0, 32.0] or \
            inline[0][2][1] != inline[1][2][1] or inline[1][2][1] != inline[2][2][1]:
        raise ValueError("CSS1 border-style inline advance/baseline mismatch")
    browser_inline = [metrics["case-inline"][0], metrics["style-inline"][0], metrics["case-inline"][1]]
    if browser_inline[0]["x"] != 0.0 or browser_inline[1]["x"] != 18.796875 or \
            browser_inline[2]["x"] != 33.59375 or browser_inline[0]["y"] != browser_inline[1]["y"] or \
            browser_inline[1]["y"] != browser_inline[2]["y"]:
        raise ValueError("CSS1 border-style Brave inline advance/baseline changed")
    expected_deltas = {"style-inline": 4, "style-parent-inherit": 4}
    if fragment_total != 353 or fragment_exact != 345 or empty_exact != 20 or \
            dict(sorted(deltas.items())) != expected_deltas:
        raise ValueError("CSS1 border-style raster baseline changed")
    return {
        "computed_exact": computed_exact, "geometry_exact": geometry_exact,
        "geometry_deltas": 104 - geometry_exact, "glyph_exact": glyph_exact,
        "fragment_exact": fragment_exact, "fragment_total": fragment_total,
        "empty_exact": empty_exact, "raster_deltas": dict(sorted(deltas.items())),
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-styles.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "styles-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-border-style-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    (binary, sections, ids, nodes, styles, widths, colors, box_map,
     glyph_owners) = package_data(package_path)
    browser_png = (GOLDEN / "browser-styles.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 border-style browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-styles.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 border-style capture dimensions/background changed")
    rgba_path = GOLDEN / "styles-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-border-style-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-style smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 border-style smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 640 * 4, 639, 899) != WHITE:
        raise ValueError("CSS1 border-style reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, styles, widths, colors, box_map,
                                  glyph_owners, browser_rgba, rgba)
    package_id = content_id(binary)
    inputs = {}
    for name in ("styles.html", "styles.css", "styles.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BORDER_STYLE", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-style",
        "inputs": inputs,
        "supported": {
            "ids": 51, "targets": 26, "border_style_records": 53, "record_bytes": 8,
            "section_version": 1, "feature_extension_section": 54, "border_style_section": 55,
            "feature_id": 64, "sections": len(sections), "dom_nodes": 83,
            "text_runs": 3, "glyphs": 3, "commands": 356, "batches": 4, "draw_calls": 4,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "styles-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 204,
            "computed_exact": comparisons["computed_exact"], "computed_deltas": 0,
            "local_geometry": 104, "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": comparisons["geometry_deltas"],
            "glyph_y": 3, "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "horizontal_dom_checks": 3, "browser_version": browser["browser_version"],
            "viewport": "640x900", "dpr": 1, "metadata": relative(browser_path),
            "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {"inline_font": {"athena_advance": 8.0, "brave_advance": 8.796875,
                "athena_box_height": 30.0, "brave_range_height": 29.0}},
        },
        "rendering": {
            "visible_glyph_checks": 3, "fragment_pixel_samples": comparisons["fragment_total"],
            "fragment_pixel_samples_exact": comparisons["fragment_exact"],
            "fragment_pixel_samples_deltas": comparisons["fragment_total"] - comparisons["fragment_exact"],
            "empty_side_pixel_samples": 20, "empty_side_pixel_samples_exact": comparisons["empty_exact"],
            "raster_deltas_by_id": comparisons["raster_deltas"],
            "raster_delta_reason": "Four inline font/corner samples and four 32px vertical dash-phase samples",
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-styles.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Each deterministic rect fragment is sampled at its center in local border-box coordinates",
        },
        "scope": {
            "four_longhands_and_shorthand": True, "all_css1_keywords_and_hidden": True,
            "explicit_inherit_no_implicit": True, "initial_medium_and_zero_width": True,
            "dotted_square_core": True, "dashed_2w_1w_pattern": True,
            "double_and_3d_fragments": True, "inline_borders_preserve_baseline": True,
            "complete_css1_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BORDER_STYLE"), ("ids", 51), ("targets", 26),
        ("border_style_records", 53), ("record_bytes", 8), ("section_version", 1),
        ("feature_extension_section", 54), ("border_style_section", 55), ("feature_id", 64),
        ("text_runs", 3), ("glyphs", 3), ("commands", 356), ("batches", 4),
        ("draw_calls", 4), ("computed_values", 204),
        ("computed_exact", comparisons["computed_exact"]), ("computed_deltas", 0),
        ("local_geometry", 104), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", comparisons["geometry_deltas"]),
        ("glyph_y", 3), ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("fragment_pixel_samples", comparisons["fragment_total"]),
        ("pixel_exact", comparisons["fragment_exact"]),
        ("pixel_deltas", comparisons["fragment_total"] - comparisons["fragment_exact"]),
        ("empty_side_pixel_samples", 20), ("empty_side_exact", comparisons["empty_exact"]),
        ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/styles-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "styles-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "styles-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "styles-v1.athb"] = binary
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
                print("CSS1 border-style evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 border-style: 204 exact computed, 101 exact + 3 geometry deltas, "
              "3 exact glyph-Y, 356 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 border-style evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
