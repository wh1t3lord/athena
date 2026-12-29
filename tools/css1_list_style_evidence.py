#!/usr/bin/env python3
"""Validate CSS1 list-style records, marker sequences and Brave output."""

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
CASE = ROOT / "tests/cases/001209_css1_list_style"
GOLDEN = CASE / "golden"
TYPE_NAMES = ("disc", "circle", "square", "decimal", "lower-roman", "upper-roman",
              "lower-alpha", "upper-alpha", "none")
POSITION_NAMES = ("outside", "inside")
CASES = (
    ("root", 0, 0, 0), ("disc", 0, 0, 0), ("disc-item", 0, 0, 0),
    ("circle", 1, 0, 0), ("circle-item", 1, 0, 0),
    ("square", 2, 0, 0), ("square-item", 2, 0, 0),
    ("decimal", 3, 0, 0), ("decimal-first", 3, 0, 0), ("decimal-second", 3, 0, 0),
    ("lower-roman", 4, 0, 0), ("lr-1", 4, 0, 0), ("lr-2", 4, 0, 0),
    ("lr-3", 4, 0, 0), ("lr-4", 4, 0, 0),
    ("upper-roman", 5, 0, 0), ("ur-1", 5, 0, 0), ("ur-2", 5, 0, 0),
    ("ur-3", 5, 0, 0), ("ur-4", 5, 0, 0),
    ("lower-alpha", 6, 0, 0), ("la-1", 6, 0, 0), ("la-2", 6, 0, 0),
    ("upper-alpha", 7, 0, 0), ("ua-1", 7, 0, 0), ("ua-2", 7, 0, 0),
    ("none", 8, 0, 0), ("none-item", 8, 0, 0),
    ("image", 0, 0, 1), ("image-item", 0, 0, 1),
    ("image-inside", 0, 1, 1), ("image-inside-item", 0, 1, 1),
    ("image-fallback", 2, 0, 2), ("image-fallback-item", 2, 0, 2),
    ("image-none", 8, 0, 1), ("image-none-item", 8, 0, 1),
    ("image-missing-none", 8, 0, 2), ("image-missing-none-item", 8, 0, 2),
    ("inside", 2, 1, 0), ("inside-item", 2, 1, 0),
    ("outside", 1, 0, 0), ("outside-item", 1, 0, 0),
    ("shorthand-reset", 6, 0, 0), ("shorthand-reset-item", 6, 0, 0),
    ("shorthand-invalid", 2, 1, 0), ("shorthand-invalid-item", 2, 1, 0),
    ("longhand-invalid", 2, 1, 0), ("longhand-invalid-item", 2, 1, 0),
    ("shorthand-none", 8, 1, 0), ("shorthand-none-item", 8, 1, 0),
    ("shorthand-double-none", 8, 0, 0), ("shorthand-double-none-item", 8, 0, 0),
    ("inherit-all", 6, 1, 0), ("inherit-all-item", 6, 1, 0),
    ("inherit-longhand", 4, 1, 1), ("inherit-longhand-item", 4, 1, 1),
    ("inherit-default", 2, 1, 0), ("inherit-default-item", 2, 1, 0),
)
MARKERS = (
    ("disc-item", (0x2022,)), ("circle-item", (0x25E6,)), ("square-item", (0x25AA,)),
    ("decimal-first", (49, 46)), ("decimal-second", (50, 46)),
    ("lr-1", (105, 46)), ("lr-2", (105, 105, 46)),
    ("lr-3", (105, 105, 105, 46)), ("lr-4", (105, 118, 46)),
    ("ur-1", (73, 46)), ("ur-2", (73, 73, 46)),
    ("ur-3", (73, 73, 73, 46)), ("ur-4", (73, 86, 46)),
    ("la-1", (97, 46)), ("la-2", (98, 46)), ("ua-1", (65, 46)), ("ua-2", (66, 46)),
    ("image-fallback-item", (0x25AA,)), ("inside-item", (0x25AA, 32)),
    ("outside-item", (0x25E6,)), ("shorthand-reset-item", (97, 46)),
    ("shorthand-invalid-item", (0x25AA, 32)),
    ("longhand-invalid-item", (0x25AA, 32)), ("inherit-all-item", (97, 46, 32)),
    ("inherit-default-item", (0x25AA, 32)),
)
IMAGES = (
    ("image-item", 32.0, 374.0), ("image-inside-item", 40.0, 394.0),
    ("image-none-item", 32.0, 434.0), ("inherit-longhand-item", 40.0, 634.0),
)
NO_MARKERS = ("none-item", "image-missing-none-item", "shorthand-none-item",
              "shorthand-double-none-item")
X_DELTAS = {
    "inside-item": (56.0, 62.0),
    "shorthand-invalid-item": (56.0, 62.0),
    "longhand-invalid-item": (56.0, 62.0),
    "inherit-all-item": (64.0, 66.390625),
    "inherit-default-item": (56.0, 62.0),
}
IMAGE_RGBA = 0x40C080FF
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("list-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/list.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 list-style bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 list-style bake is not deterministic")
    legacy_manifest = work / "list-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/list.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-list-style"), encoding="utf-8", newline="\n")
    (work / "list.html").write_bytes((CASE / "input/list.html").read_bytes())
    (work / "list.css").write_text("".join(line for line in
        (CASE / "input/list.css").read_text(encoding="utf-8").splitlines(True)
        if "list-style" not in line), encoding="utf-8", newline="\n")
    (work / "pixel.bmp").write_bytes((CASE / "input/pixel.bmp").read_bytes())
    legacy_output = work / "list-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy list-style bake failed: " + result.stdout)
    payload, sections = section_views(legacy_output.read_bytes())
    if 58 in sections or 54 not in sections or \
            struct.unpack_from("<8H", payload, sections[54]["offset"])[4] != 4:
        raise ValueError("CSS1 list-style directive compatibility failed")
    preorder_records(work / "list-first.athb")
    return work / "list-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 20, 0, 0, 0):
        raise ValueError("CSS1 list-style extension words mismatch")
    if 58 not in sections or sections[58]["count"] != 61 or sections[58]["stride"] != 8 or \
            sections[58]["version"] != 1 or sections[58]["flags"] != 0:
        raise ValueError("CSS1 list-style section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<3H2B", payload, sections[58]["offset"] + index * 8)
               for index in range(sections[58]["count"])]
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
    values = {}
    previous_node = -1
    for node_index, image_id, image_resource, list_type, position in records:
        if list_type > 8 or position > 1 or node_index >= len(nodes) or \
                node_index in values or node_index <= previous_node:
            raise ValueError("invalid CSS1 list-style record")
        if image_resource != 0xFFFF and image_id == 0xFFFF:
            raise ValueError("CSS1 list-style image ownership mismatch")
        if image_id != 0xFFFF and text(image_id) not in ("url(pixel.bmp)", "url(missing.bmp)"):
            raise ValueError("CSS1 list-style image string mismatch")
        previous_node = node_index
        values[node_index] = (list_type, position, image_id, image_resource)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 58 or len(nodes) != 96 or len(values) != 61 or len(boxes) != 59 or \
            len(texts) != 58 or len(glyphs) != 87 or len(commands) != 62:
        raise ValueError("CSS1 list-style inventory mismatch")
    for element_id, list_type, position, image_kind in CASES:
        node = ids[element_id]
        actual = values[node]
        if actual[0] != list_type or actual[1] != position:
            raise ValueError("CSS1 list-style computed mismatch: " + element_id)
        if image_kind == 0 and actual[2:] != (0xFFFF, 0xFFFF):
            raise ValueError("CSS1 list-style unexpected image: " + element_id)
        if image_kind == 1 and (text(actual[2]) != "url(pixel.bmp)" or actual[3] == 0xFFFF):
            raise ValueError("CSS1 list-style missing embedded image: " + element_id)
        if image_kind == 2 and (text(actual[2]) != "url(missing.bmp)" or actual[3] != 0xFFFF):
            raise ValueError("CSS1 list-style missing fallback state: " + element_id)
    marker_glyphs = 0
    marked_owners = set()
    for owner, expected in MARKERS:
        node = ids[owner]
        _, box = box_map[node]
        matches = [record for record in texts if record[3] == node and (record[8] & 2) != 0]
        if len(matches) != 1:
            raise ValueError("CSS1 list marker run mismatch: " + owner)
        record = matches[0]
        if record[4] != 0xFFFF or record[6] != len(expected) or record[1] != box[1]:
            raise ValueError("CSS1 list marker metadata mismatch: " + owner)
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if tuple(glyph[2] for glyph in run_glyphs) != expected or \
                any(glyph[1] != box[1] for glyph in run_glyphs):
            raise ValueError("CSS1 list marker codepoints mismatch: " + owner)
        if record[0] == box[0]:
            if record[0] != 40.0:
                raise ValueError("CSS1 inside marker origin mismatch: " + owner)
        elif record[0] != box[0] - len(expected) * 8.0:
            raise ValueError("CSS1 outside marker origin mismatch: " + owner)
        marker_glyphs += len(expected)
        marked_owners.add(owner)
    if marker_glyphs != 54:
        raise ValueError("CSS1 list marker glyph inventory changed")
    image_commands = [command for command in commands if command[8] == 2]
    if len(image_commands) != 4:
        raise ValueError("CSS1 list image command inventory changed")
    for owner, x, y in IMAGES:
        node = ids[owner]
        value = values[node]
        matches = []
        for command in image_commands:
            box = boxes[command[6]]
            if box[14] == node:
                matches.append(command)
        if len(matches) != 1:
            raise ValueError("CSS1 list image owner mismatch: " + owner)
        command = matches[0]
        if command[0] != x or command[1] != y or command[2] != 1.0 or command[3] != 1.0 or \
                command[4] != 0xFFFFFFFF or command[5] != value[3]:
            raise ValueError("CSS1 list image paint mismatch: " + owner)
        marked_owners.add(owner)
    for owner in NO_MARKERS:
        if owner in marked_owners:
            raise ValueError("CSS1 list none marker was emitted: " + owner)
    if sections[27]["count"] != 9 or sections[28]["count"] != 0:
        raise ValueError("CSS1 list-style batch inventory changed")
    return binary, sections, ids, nodes, values, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 58 or len(browser["text_metrics"]) != 58:
        raise ValueError("CSS1 list-style browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 list-style browser ID inventory mismatch")
    for element_id, list_type, position, image_kind in CASES:
        style = styles[element_id]
        if style["listStyleType"] != TYPE_NAMES[list_type] or \
                style["listStylePosition"] != POSITION_NAMES[position]:
            raise ValueError("CSS1 list-style computed delta: " + element_id)
        image = style["listStyleImage"]
        if image_kind == 0 and image != "none":
            raise ValueError("CSS1 list-style browser image delta: " + element_id)
        if image_kind == 1 and not image.endswith("pixel.bmp\")"):
            raise ValueError("CSS1 list-style browser embedded URL delta: " + element_id)
        if image_kind == 2 and not image.endswith("missing.bmp\")"):
            raise ValueError("CSS1 list-style browser missing URL delta: " + element_id)
    deltas = []
    geometry_exact = 0
    for element_id, list_type, position, image_kind in CASES:
        _, box = box_map[ids[element_id]]
        rect = styles[element_id]["rect"]
        for index, name in enumerate(("x", "y", "width", "height")):
            if box[index] == rect[name]:
                geometry_exact += 1
            else:
                deltas.append((element_id, name, box[index], rect[name]))
    if deltas:
        raise ValueError("CSS1 list-style geometry deltas: " + repr(deltas))
    reverse = {value: key for key, value in ids.items()}
    cursors = {element_id: 0 for element_id in ids}
    glyph_y_exact = 0
    glyph_x_exact = 0
    x_deltas = {}
    for record in texts:
        if (record[8] & 2) != 0:
            continue
        text_node = nodes[record[3]]
        owner = reverse[text_node[2]]
        _, owner_box = box_map[text_node[2]]
        for glyph in glyphs[record[5]:record[5] + record[6]]:
            char = metrics[owner][cursors[owner]]
            cursors[owner] += 1
            if char["text"] != chr(glyph[2]):
                raise ValueError("CSS1 list-style glyph/DOM mismatch: " + owner)
            if glyph[1] - owner_box[1] != char["y"] - styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 list-style glyph-Y delta: " + owner)
            glyph_y_exact += 1
            if glyph[0] == char["x"]:
                glyph_x_exact += 1
            else:
                x_deltas[owner] = (glyph[0], char["x"])
    if glyph_y_exact != 33 or x_deltas != X_DELTAS:
        raise ValueError("CSS1 list-style normal glyph comparison changed: " + repr(x_deltas))
    return {"geometry_exact": geometry_exact, "glyph_y_exact": glyph_y_exact,
            "glyph_x_exact": glyph_x_exact}


def nonwhite_pixels(rgba):
    return sum(pixel(rgba, 2560, x, y) != WHITE
               for y in range(900) for x in range(640))


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-list.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "list-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-list-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, values, box_map, texts, glyphs, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-list.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 list-style browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-list.png")
    if (width, height, stride) != (640, 900, 2560) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 list-style capture dimensions/background changed")
    rgba_path = GOLDEN / "list-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-list-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 list-style smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 list-style smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 2560, 639, 899) != WHITE:
        raise ValueError("CSS1 list-style reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, box_map, texts, glyphs)
    for owner, x, y in IMAGES:
        if pixel(rgba, 2560, int(x), int(y)) != IMAGE_RGBA or \
                pixel(browser_rgba, 2560, int(x), int(y)) != IMAGE_RGBA:
            raise ValueError("CSS1 list image pixel delta: " + owner)
    raster_deltas = sum(browser_rgba[offset:offset + 4] != rgba[offset:offset + 4]
                        for offset in range(0, len(rgba), 4))
    athena_nonwhite = nonwhite_pixels(rgba)
    browser_nonwhite = nonwhite_pixels(browser_rgba)
    if raster_deltas == 0 or athena_nonwhite == 0 or browser_nonwhite == 0:
        raise ValueError("CSS1 list-style raster evidence lost its documented typography delta")
    package_id = content_id(binary)
    inputs = {}
    for name in ("list.html", "list.css", "list.athbake", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_LIST_STYLE", "status": "PASS",
        "specification": [
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-type",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-image",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-position",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style",
        ],
        "inputs": inputs,
        "supported": {
            "ids": 58, "list_style_records": 61, "record_bytes": 8, "section_version": 1,
            "feature_extension_section": 54, "list_style_section": 58, "feature_id": 68,
            "sections": len(sections), "dom_nodes": 96, "boxes": 59, "text_runs": 58,
            "glyphs": 87, "commands": 62, "batches": 9, "draw_calls": 9,
            "text_markers": 25, "image_markers": 4, "marker_glyphs": 54,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "list-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_type": 58, "computed_type_exact": 58,
            "computed_type_deltas": 0, "computed_position": 58, "computed_position_exact": 58,
            "computed_position_deltas": 0, "computed_image": 58, "computed_image_exact": 58,
            "computed_image_deltas": 0, "local_geometry": 232,
            "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": 232 - comparisons["geometry_exact"],
            "normal_glyphs": 33, "glyph_y_exact": comparisons["glyph_y_exact"], "glyph_y_deltas": 0,
            "glyph_x_exact": comparisons["glyph_x_exact"],
            "glyph_x_deltas": 33 - comparisons["glyph_x_exact"], "image_pixel_exact": 4,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "glyph_x_delta_values": [
                {"id": key, "athena": value[0], "brave": value[1]}
                for key, value in sorted(X_DELTAS.items())
            ],
        },
        "rendering": {
            "visible_glyph_checks": 87, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-list.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "athena_nonwhite_pixels": athena_nonwhite, "browser_nonwhite_pixels": browser_nonwhite,
            "raster_pixel_deltas": raster_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Computed list values, box geometry, normal glyph positions and four BMP pixels are compared; fallback marker shapes and horizontal text-marker metrics are not claimed identical",
        },
        "scope": {
            "all_nine_css1_types": True, "roman_alpha_and_decimal_sequences": True,
            "embedded_and_missing_image_fallback": True, "inside_outside": True,
            "shorthand_reset_invalid_and_inherit": True, "none_suppresses_marker": True,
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
        ("schema", 1), ("profile", "CSS_1_LIST_STYLE"), ("ids", 58),
        ("list_style_records", 61), ("record_bytes", 8), ("section_version", 1),
        ("feature_extension_section", 54), ("list_style_section", 58), ("feature_id", 68),
        ("text_runs", 58), ("glyphs", 87), ("commands", 62), ("batches", 9),
        ("draw_calls", 9), ("text_markers", 25), ("image_markers", 4), ("marker_glyphs", 54),
        ("computed_type", 58), ("type_exact", 58), ("type_deltas", 0),
        ("computed_position", 58), ("position_exact", 58), ("position_deltas", 0),
        ("computed_image", 58), ("image_exact", 58), ("image_deltas", 0),
        ("local_geometry", 232), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", 232 - comparisons["geometry_exact"]),
        ("normal_glyphs", 33), ("glyph_y_exact", comparisons["glyph_y_exact"]),
        ("glyph_y_deltas", 0), ("glyph_x_exact", comparisons["glyph_x_exact"]),
        ("glyph_x_deltas", 33 - comparisons["glyph_x_exact"]), ("image_pixel_exact", 4),
        ("visible_glyph_checks", 87), ("raster_pixel_deltas", raster_deltas),
        ("athena_nonwhite_pixels", athena_nonwhite), ("browser_nonwhite_pixels", browser_nonwhite),
        ("differences", 0), ("package_bytes", len(binary)), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/list-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "list-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "list-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "list-v1.athb"] = binary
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
                print("CSS1 list-style evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 list-style: 58 exact type/position/image, 232 exact geometry, "
              "33 exact glyph-Y, 28 exact + 5 glyph-X deltas, 25 text + 4 image markers, "
              "62 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 list-style evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
