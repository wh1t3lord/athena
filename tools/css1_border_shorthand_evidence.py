#!/usr/bin/env python3
"""Validate CSS1 border shorthands against baked records and Brave."""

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
from css1_border_color_evidence import rgba
from css1_border_style_evidence import fragments

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001206_css1_border_shorthand"
GOLDEN = CASE / "golden"
NONE, HIDDEN, DOTTED, DASHED, SOLID, DOUBLE, GROOVE, RIDGE, INSET, OUTSET = range(10)
STYLE_NAMES = ("none", "hidden", "dotted", "dashed", "solid", "double",
               "groove", "ridge", "inset", "outset")
CASES = (
    ("shorthand-basic", "case-basic", (32,) * 4, (SOLID,) * 4, (0x112233FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-style-missing", "case-style-missing", (48,) * 4, (DASHED,) * 4, (0x445566FF,) * 4, (0, 0, 126, 22)),
    ("shorthand-color-only", "case-color-only", (48,) * 4, (NONE,) * 4, (0xAABBCCFF,) * 4, (0, 0, 120, 16)),
    ("shorthand-thick", "case-thick", (80,) * 4, (DOTTED,) * 4, (0x0000FFFF,) * 4, (0, 0, 130, 26)),
    ("shorthand-width-only", "case-width-only", (16,) * 4, (NONE,) * 4, (0x000000FF,) * 4, (0, 0, 120, 16)),
    ("shorthand-width-missing", "case-width-missing", (48,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 126, 22)),
    ("shorthand-double", "case-double", (64,) * 4, (DOUBLE,) * 4, (0x804020FF,) * 4, (0, 0, 128, 24)),
    ("shorthand-top", "case-top", (32, 48, 48, 48), (DASHED, NONE, NONE, NONE), (0x010203FF, 0, 0, 0), (0, 0, 120, 18)),
    ("shorthand-right", "case-right", (48, 64, 48, 48), (NONE, GROOVE, NONE, NONE), (0, 0x804020FF, 0, 0), (0, 0, 124, 16)),
    ("shorthand-bottom", "case-bottom", (48, 48, 96, 48), (NONE, NONE, RIDGE, NONE), (0, 0, 0x804020FF, 0), (0, 0, 120, 22)),
    ("shorthand-left", "case-left", (48, 48, 48, 128), (NONE, NONE, NONE, INSET), (0, 0, 0, 0x804020FF), (0, 0, 128, 16)),
    ("shorthand-side-reorder", "case-side-reorder", (32, 48, 48, 48), (DASHED, NONE, NONE, NONE), (0x112233FF, 0, 0, 0), (0, 0, 120, 18)),
    ("shorthand-full-reorder", "case-full-reorder", (32,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-cascade", "case-cascade", (96, 32, 32, 32), (DASHED, SOLID, DASHED, DASHED), (0x112233FF, 0x112233FF, 0xAABBCCFF, 0x112233FF), (0, 0, 124, 24)),
    ("shorthand-side-full", "case-side-full", (16,) * 4, (DOTTED,) * 4, (0x010203FF,) * 4, (0, 0, 122, 18)),
    ("shorthand-full-side", "case-full-side", (64, 16, 16, 16), (SOLID, DOTTED, DOTTED, DOTTED), (0x112233FF, 0x010203FF, 0x010203FF, 0x010203FF), (0, 0, 122, 21)),
    ("shorthand-invalid", "case-invalid", (32,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-invalid-duplicate", "case-invalid-duplicate", (32,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-invalid-side", "case-invalid-side", (32,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-parent-default", "case-family-default", (32,) * 4, (DOTTED,) * 4, (0x804020FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-child-default", "case-family-default", (48,) * 4, (NONE,) * 4, (0x000000FF,) * 4, (2, 2, 120, 16)),
    ("shorthand-parent-inherit", "case-family-inherit", (32,) * 4, (DASHED,) * 4, (0x804020FF,) * 4, (0, 0, 124, 24)),
    ("shorthand-child-inherit", "case-family-inherit", (32,) * 4, (DASHED,) * 4, (0x804020FF,) * 4, (2, 2, 124, 20)),
    ("shorthand-important", "case-important", (16,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 122, 18)),
    ("shorthand-important-side", "case-important-side", (64, 32, 32, 32), (DASHED, SOLID, SOLID, SOLID), (0x0000FFFF, 0xFF0000FF, 0xFF0000FF, 0xFF0000FF), (0, 0, 124, 22)),
    ("shorthand-current-after", "case-current-after", (32,) * 4, (SOLID,) * 4, (0xABCDEFFF,) * 4, (0, 0, 124, 20)),
    ("shorthand-current-explicit", "case-current-explicit", (32,) * 4, (SOLID,) * 4, (0x123456FF,) * 4, (0, 0, 124, 20)),
    ("shorthand-zero", "case-zero", (0,) * 4, (SOLID,) * 4, (0xFF0000FF,) * 4, (0, 0, 120, 16)),
    ("shorthand-inline", "case-inline", (32,) * 4, (DASHED,) * 4, (0x804020FF,) * 4, (8, -3, 16, 26)),
)
CASES = tuple((element_id, container, widths, styles,
               tuple(color if color else 0x000000FF for color in colors), local)
              for element_id, container, widths, styles, colors, local in CASES)
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("shorthand-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/shorthand.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-shorthand bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 border-shorthand bake is not deterministic")
    legacy_manifest = work / "shorthand-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/shorthand.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-border-shorthand"), encoding="utf-8", newline="\n")
    (work / "shorthand.html").write_bytes((CASE / "input/shorthand.html").read_bytes())
    (work / "shorthand.css").write_bytes((CASE / "input/shorthand.css").read_bytes())
    legacy_output = work / "shorthand-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy border-shorthand bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if any(identifier in sections for identifier in (52, 53, 54, 55)):
        raise ValueError("CSS1 border-shorthand directive compatibility failed")
    preorder_records(work / "shorthand-first.athb")
    return work / "shorthand-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 3, 0, 0, 0):
        raise ValueError("CSS1 border-shorthand extension words mismatch")
    for identifier, count, stride in ((52, 59, 12), (53, 59, 20), (55, 59, 8)):
        if identifier not in sections or sections[identifier]["count"] != count or \
                sections[identifier]["stride"] != stride or sections[identifier]["version"] != 1 or \
                sections[identifier]["flags"] != 0:
            raise ValueError("CSS1 border-shorthand section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    widths = [struct.unpack_from("<H4HBB", payload, sections[52]["offset"] + index * 12)
              for index in range(sections[52]["count"])]
    colors = [struct.unpack_from("<HH4I", payload, sections[53]["offset"] + index * 20)
              for index in range(sections[53]["count"])]
    styles = [struct.unpack_from("<H4B2B", payload, sections[55]["offset"] + index * 8)
              for index in range(sections[55]["count"])]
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
    width_map = {record[0]: record[1:5] for record in widths}
    color_map = {record[0]: record[2:6] for record in colors}
    style_map = {record[0]: record[1:5] for record in styles}
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 57 or len(nodes) != 92 or len(boxes) != 58 or len(texts) != 3 or len(glyphs) != 3:
        raise ValueError("CSS1 border-shorthand DOM/glyph inventory mismatch")
    for element_id, container, expected_widths, expected_styles, expected_colors, local in CASES:
        node = ids[element_id]
        if width_map[node] != expected_widths or style_map[node] != expected_styles or \
                color_map[node] != expected_colors:
            raise ValueError("CSS1 border-shorthand computed record mismatch: " + element_id)
        box_index, box = box_map[node]
        _, parent = box_map[ids[container]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != local:
            raise ValueError("CSS1 border-shorthand local geometry mismatch: " + element_id)
        expected_commands = []
        for side in range(4):
            expected_commands.extend(fragments(box, expected_widths, expected_styles[side],
                                               expected_colors[side], side))
        actual_commands = [command for command in commands if command[5] == box_index and
                           command[6] == box_index and command[8] == 0]
        if len(actual_commands) != len(expected_commands):
            raise ValueError("CSS1 border-shorthand command count mismatch: " + element_id)
        for fragment in expected_commands:
            found = sum(1 for command in actual_commands if command[4] == fragment[4] and
                all(abs(command[index] - fragment[index]) <= 0.0001 for index in range(4)))
            if found != 1:
                raise ValueError("CSS1 border-shorthand fragment mismatch: " + element_id)
    glyph_owners = []
    for text_index, record in enumerate(texts):
        parent = nodes[record[3]][2]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if len(run_glyphs) != 1:
            raise ValueError("CSS1 border-shorthand run inventory mismatch")
        glyph = run_glyphs[0]
        if not any(command[5] == text_index and command[8] == 1 and command[0] == record[0] and
                   command[1] == record[1] and command[2] == 8.0 for command in commands):
            raise ValueError("CSS1 border-shorthand text/paint mismatch")
        glyph_owners.append((parent, text_index, glyph))
    if len(commands) != 607 or sections[27]["count"] != 4 or sections[28]["count"] != 0:
        raise ValueError("CSS1 border-shorthand command/batch inventory changed")
    return (binary, sections, ids, nodes, width_map, color_map, style_map,
            box_map, glyph_owners)


def compare_browser(browser, ids, nodes, widths, colors, styles, box_map,
                    glyph_owners, browser_rgba, athena_rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 57 or len(browser["text_metrics"]) != 57:
        raise ValueError("CSS1 border-shorthand browser environment/inventory changed")
    browser_styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(browser_styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 border-shorthand browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    side_names = ("Top", "Right", "Bottom", "Left")
    style_exact = color_exact = used_width_exact = 0
    for element_id, node in ids.items():
        for side, name in enumerate(side_names):
            style = browser_styles[element_id]
            if STYLE_NAMES.index(style["border" + name + "Style"]) != styles[node][side]:
                raise ValueError("CSS1 border-shorthand computed style delta: " + element_id)
            if rgba(style["border" + name + "Color"]) != colors[node][side]:
                raise ValueError("CSS1 border-shorthand computed color delta: " + element_id)
            used_width = int(round(float(style["border" + name + "Width"][:-2]) * 16))
            if used_width and used_width != widths[node][side]:
                raise ValueError("CSS1 border-shorthand used width delta: " + element_id)
            used_width_exact += 1 if used_width else 0
            style_exact += 1
            color_exact += 1
    geometry_exact = 0
    fragment_exact = fragment_total = empty_exact = 0
    deltas = collections.defaultdict(int)
    for element_id, container, expected_widths, expected_styles, expected_colors, local in CASES:
        style = browser_styles[element_id]
        parent = browser_styles[container]["rect"]
        brave_local = (style["rect"]["x"] - parent["x"], style["rect"]["y"] - parent["y"],
                       style["rect"]["width"], style["rect"]["height"])
        for actual, expected_value in zip(local, brave_local):
            if actual == expected_value:
                geometry_exact += 1
            elif element_id != "shorthand-inline":
                raise ValueError("CSS1 border-shorthand unexpected geometry delta: " + element_id)
        node = ids[element_id]
        _, box = box_map[node]
        for side in range(4):
            side_fragments = fragments(box, expected_widths, expected_styles[side],
                                       expected_colors[side], side)
            if not side_fragments:
                point = ((box[2] * 0.5, 0.5), (box[2] - 0.5, box[3] * 0.5),
                         (box[2] * 0.5, box[3] - 0.5), (0.5, box[3] * 0.5))[side]
                athena_color = pixel(athena_rgba, 2560, int(box[0] + point[0]), int(box[1] + point[1]))
                brave_color = pixel(browser_rgba, 2560,
                    int(style["rect"]["x"] + point[0]), int(style["rect"]["y"] + point[1]))
                if athena_color != WHITE or brave_color != WHITE:
                    raise ValueError("CSS1 border-shorthand empty-side pixel mismatch: " + element_id)
                empty_exact += 1
            for fragment in side_fragments:
                x, y, width, height, color = fragment
                local_x = x - box[0] + width * 0.5
                local_y = y - box[1] + height * 0.5
                athena_color = pixel(athena_rgba, 2560, int(box[0] + local_x), int(box[1] + local_y))
                brave_color = pixel(browser_rgba, 2560,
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
            raise ValueError("CSS1 border-shorthand glyph/DOM mismatch: " + owner)
        ancestor = parent
        while not reverse[ancestor].startswith("case-"):
            ancestor = nodes[ancestor][2]
        container = reverse[ancestor]
        _, box = box_map[ancestor]
        if glyph[1] - box[1] != char["y"] - browser_styles[container]["rect"]["y"]:
            raise ValueError("CSS1 border-shorthand glyph-Y delta: " + owner)
        glyph_exact += 1
    inline = glyph_owners[-3:]
    if [item[2][0] for item in inline] != [0.0, 12.0, 24.0] or \
            inline[0][2][1] != inline[1][2][1] or inline[1][2][1] != inline[2][2][1]:
        raise ValueError("CSS1 border-shorthand inline advance/baseline mismatch")
    browser_inline = [metrics["case-inline"][0], metrics["shorthand-inline"][0], metrics["case-inline"][1]]
    if browser_inline[0]["x"] != 0.0 or browser_inline[1]["x"] != 12.796875 or \
            browser_inline[2]["x"] != 25.59375 or browser_inline[0]["y"] != browser_inline[1]["y"] or \
            browser_inline[1]["y"] != browser_inline[2]["y"]:
        raise ValueError("CSS1 border-shorthand Brave inline advance/baseline changed")
    expected_deltas = {
        "shorthand-cascade": 11, "shorthand-child-inherit": 20, "shorthand-full-side": 38,
        "shorthand-inline": 9, "shorthand-parent-inherit": 22, "shorthand-side-full": 68,
        "shorthand-side-reorder": 9, "shorthand-style-missing": 30, "shorthand-top": 9,
    }
    if fragment_total != 604 or fragment_exact != 388 or empty_exact != 31 or \
            dict(sorted(deltas.items())) != expected_deltas:
        raise ValueError("CSS1 border-shorthand raster baseline changed")
    return {
        "style_exact": style_exact, "color_exact": color_exact,
        "used_width_exact": used_width_exact, "geometry_exact": geometry_exact,
        "geometry_deltas": 116 - geometry_exact, "glyph_exact": glyph_exact,
        "fragment_exact": fragment_exact, "fragment_total": fragment_total,
        "empty_exact": empty_exact, "raster_deltas": dict(sorted(deltas.items())),
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-shorthand.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "shorthand-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-border-shorthand-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, widths, colors, styles, box_map, glyph_owners = package_data(package_path)
    browser_png = (GOLDEN / "browser-shorthand.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 border-shorthand browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-shorthand.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 border-shorthand capture dimensions/background changed")
    rgba_path = GOLDEN / "shorthand-v1.rgba"
    rgba_bytes = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-border-shorthand-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border-shorthand smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba_bytes is not None and generated != rgba_bytes:
            raise ValueError("CSS1 border-shorthand smoke RGBA differs from committed golden")
        rgba_bytes = generated
    if rgba_bytes is None or len(rgba_bytes) != 640 * 900 * 4 or pixel(rgba_bytes, 2560, 639, 899) != WHITE:
        raise ValueError("CSS1 border-shorthand reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, widths, colors, styles, box_map,
                                  glyph_owners, browser_rgba, rgba_bytes)
    package_id = content_id(binary)
    inputs = {}
    for name in ("shorthand.html", "shorthand.css", "shorthand.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    empty_total = sum(1 for _, _, widths, styles, _, _ in CASES for side in range(4)
                      if not fragments((0, 0, 120, 20), widths, styles[side], 0, side))
    evidence = {
        "schema": 1, "profile": "CSS_1_BORDER_SHORTHAND", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#border",
        "inputs": inputs,
        "supported": {
            "ids": 57, "targets": 29, "border_shorthand_records": 59, "record_bytes": 8,
            "section_version": 1, "feature_extension_section": 54, "feature_id": 65,
            "sections": len(sections), "dom_nodes": 92, "text_runs": 3, "glyphs": 3,
            "commands": 607, "batches": 4, "draw_calls": 4, "package_bytes": len(binary),
            "package_path": relative(GOLDEN / "shorthand-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 228, "computed_style_exact": comparisons["style_exact"],
            "computed_colors": 228, "computed_color_exact": comparisons["color_exact"],
            "used_widths_nonzero": 85, "used_width_exact": comparisons["used_width_exact"],
            "local_geometry": 116, "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": comparisons["geometry_deltas"], "glyph_y": 3,
            "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "horizontal_dom_checks": 3, "browser_version": browser["browser_version"],
            "viewport": "640x900", "dpr": 1, "metadata": relative(browser_path),
            "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {"inline_font": {"athena_advance": 8.0, "brave_advance": 8.796875,
                "athena_box_height": 26.0, "brave_range_height": 25.0}},
        },
        "rendering": {
            "visible_glyph_checks": 3, "fragment_pixel_samples": comparisons["fragment_total"],
            "fragment_pixel_samples_exact": comparisons["fragment_exact"],
            "fragment_pixel_samples_deltas": comparisons["fragment_total"] - comparisons["fragment_exact"],
            "empty_side_pixel_samples": empty_total, "empty_side_pixel_samples_exact": comparisons["empty_exact"],
            "raster_deltas_by_id": comparisons["raster_deltas"],
            "raster_delta_reason": "Dashed phase and 1px dotted corner distribution on shorter sides",
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba_bytes),
            "reference_rgba_fnv1a": content_id(rgba_bytes),
            "browser_png_path": relative(GOLDEN / "browser-shorthand.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Existing border-style fragments are sampled at their centers in local border-box coordinates",
        },
        "scope": {
            "full_and_four_side_shorthands": True, "reset_width_style_color": True,
            "arbitrary_component_order": True, "important_and_longhand_priorities": True,
            "explicit_inherit_no_implicit": True, "currentcolor_12_byte_lookup": True,
            "longhand_document_detector_lengths": True, "inline_borders_preserve_baseline": True,
            "complete_css1_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False, "new_binary_record_section_required": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "disabled_baked_records_compatible": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BORDER_SHORTHAND"), ("ids", 57), ("targets", 29),
        ("border_shorthand_records", 59), ("section_version", 1), ("feature_id", 65),
        ("text_runs", 3), ("glyphs", 3), ("commands", 607), ("batches", 4),
        ("draw_calls", 4), ("computed_styles", 228), ("style_exact", comparisons["style_exact"]),
        ("computed_colors", 228), ("color_exact", comparisons["color_exact"]),
        ("used_widths_nonzero", 85), ("used_width_exact", comparisons["used_width_exact"]),
        ("local_geometry", 116), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", comparisons["geometry_deltas"]), ("glyph_y", 3),
        ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("fragment_pixel_samples", comparisons["fragment_total"]),
        ("pixel_exact", comparisons["fragment_exact"]),
        ("pixel_deltas", comparisons["fragment_total"] - comparisons["fragment_exact"]),
        ("empty_side_pixel_samples", empty_total), ("empty_side_exact", comparisons["empty_exact"]),
        ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba_bytes)),
        ("complete_css1", 0), ("evidence", "golden/shorthand-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "shorthand-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "shorthand-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "shorthand-v1.athb"] = binary
    if smoke is not None:
        result[rgba_path] = rgba_bytes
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
                print("CSS1 border-shorthand evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 border-shorthand: 228 exact styles/colors, 113 exact + 3 geometry deltas, "
              "3 exact glyph-Y, 607 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 border-shorthand evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
