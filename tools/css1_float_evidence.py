#!/usr/bin/env python3
"""Validate CSS1 float/clear records, linear placement and Brave geometry."""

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
CASE = ROOT / "tests/cases/001208_css1_float_clear"
GOLDEN = CASE / "golden"
FLOAT_NAMES = ("none", "left", "right")
CLEAR_NAMES = ("none", "left", "right", "both")
CASES = (
    ("root", 0), ("case-left", 12), ("float-left", 1), ("flow-left", 0),
    ("case-right", 12), ("float-right", 2), ("flow-right", 0),
    ("case-auto-left", 12), ("float-auto-left", 1), ("flow-auto-left", 0),
    ("case-auto-right", 12), ("float-auto-right", 2), ("flow-auto-right", 0),
    ("case-clear-left", 12), ("clear-left-float", 1), ("clear-left", 4),
    ("case-clear-right", 12), ("clear-right-float", 2), ("clear-right", 8),
    ("case-clear-both", 12), ("clear-both-left", 1), ("clear-both-right", 2),
    ("clear-both", 12), ("case-float-none", 12), ("float-none", 0),
    ("flow-float-none", 0), ("case-clear-none", 12), ("clear-none-float", 1),
    ("clear-none", 0), ("case-float-default", 12), ("float-parent", 1),
    ("float-default", 0), ("case-clear-inherit", 4), ("clear-inherit-float", 1),
    ("clear-inherit", 4), ("case-invalid", 12), ("float-invalid", 1),
    ("clear-invalid", 4),
)
GEOMETRY_DELTAS = (
    ("float-auto-left", "width", 8.0, 8.796875),
    ("float-auto-right", "x", 192.0, 191.203125),
    ("float-auto-right", "width", 8.0, 8.796875),
    ("float-parent", "width", 8.0, 8.796875),
)
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("float-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/float.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 float bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 float bake is not deterministic")
    legacy_manifest = work / "float-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/float.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-float"), encoding="utf-8", newline="\n")
    (work / "float.html").write_bytes((CASE / "input/float.html").read_bytes())
    (work / "float.css").write_text("".join(line for line in
        (CASE / "input/float.css").read_text(encoding="utf-8").splitlines(True)
        if "float" not in line and "clear" not in line), encoding="utf-8", newline="\n")
    legacy_output = work / "float-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy float bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if 54 in sections or 57 in sections:
        raise ValueError("CSS1 float directive compatibility failed")
    preorder_records(work / "float-first.athb")
    return work / "float-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 8, 0, 0, 0):
        raise ValueError("CSS1 float extension words mismatch")
    if 57 not in sections or sections[57]["count"] != 40 or sections[57]["stride"] != 4 or \
            sections[57]["version"] != 1 or sections[57]["flags"] != 0:
        raise ValueError("CSS1 float section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HBB", payload, sections[57]["offset"] + index * 4)
               for index in range(sections[57]["count"])]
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
    for node_index, flags, reserved in records:
        if reserved or flags & ~15 or flags & 3 == 3 or node_index >= len(nodes) or \
                node_index in values or node_index <= previous_node:
            raise ValueError("invalid CSS1 float record")
        previous_node = node_index
        values[node_index] = flags
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 38 or len(nodes) != 80 or len(values) != 40 or len(boxes) != 39 or \
            len(texts) != 41 or len(glyphs) != 80 or len(commands) != 41:
        raise ValueError("CSS1 float inventory mismatch")
    for element_id, expected in CASES:
        node = ids[element_id]
        if values[node] != expected or node not in box_map:
            raise ValueError("CSS1 float computed record mismatch: " + element_id)
        if box_map[node][1][19] & 120 != expected << 3:
            raise ValueError("CSS1 float layout flag mismatch: " + element_id)
    wrapped = [(glyph[0], glyph[1]) for glyph in glyphs
               if glyph[2] == 99 and (glyph[4] & 2) != 0]
    if wrapped != [(80.0, 20.0), (0.0, 60.0)]:
        raise ValueError("CSS1 float line placement mismatch")
    if sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 float batch inventory changed")
    return binary, sections, ids, nodes, values, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 38 or len(browser["text_metrics"]) != 38:
        raise ValueError("CSS1 float browser environment/inventory changed")
    browser_styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(browser_styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 float browser ID inventory mismatch")
    for element_id, expected in CASES:
        style = browser_styles[element_id]
        if FLOAT_NAMES[expected & 3] != style["float"] or \
                CLEAR_NAMES[(expected >> 2) & 3] != style["clear"]:
            raise ValueError("CSS1 float computed delta: " + element_id)
    deltas = []
    geometry_exact = 0
    for element_id, expected in CASES:
        _, box = box_map[ids[element_id]]
        rect = browser_styles[element_id]["rect"]
        for index, name in enumerate(("x", "y", "width", "height")):
            if box[index] == rect[name]:
                geometry_exact += 1
            else:
                deltas.append((element_id, name, box[index], rect[name]))
    if tuple(deltas) != GEOMETRY_DELTAS:
        raise ValueError("CSS1 float geometry delta set changed: " + repr(deltas))
    reverse = {value: key for key, value in ids.items()}
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for record in texts:
        text_node = nodes[record[3]]
        owner = reverse[text_node[2]]
        _, owner_box = box_map[text_node[2]]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        for glyph in run_glyphs:
            char = metrics[owner][cursors[owner]]
            cursors[owner] += 1
            if char["text"] != chr(glyph[2]):
                raise ValueError("CSS1 float glyph/DOM mismatch: " + owner)
            if glyph[1] - owner_box[1] != char["y"] - browser_styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 float glyph-Y delta: " + owner)
            glyph_exact += 1
    if glyph_exact != 80:
        raise ValueError("CSS1 float glyph inventory changed")
    return {"geometry_exact": geometry_exact, "glyph_exact": glyph_exact}


def nonwhite_pixels(rgba):
    return sum(pixel(rgba, 2560, x, y) != WHITE
               for y in range(900) for x in range(640))


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-float.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "float-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-float-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, values, box_map, texts, glyphs, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-float.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 float browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-float.png")
    if (width, height, stride) != (640, 900, 2560) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 float capture dimensions/background changed")
    rgba_path = GOLDEN / "float-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-float-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 float smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 float smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 2560, 639, 899) != WHITE:
        raise ValueError("CSS1 float reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, box_map, texts, glyphs)
    raster_deltas = sum(browser_rgba[offset:offset + 4] != rgba[offset:offset + 4]
                        for offset in range(0, len(rgba), 4))
    athena_nonwhite = nonwhite_pixels(rgba)
    browser_nonwhite = nonwhite_pixels(browser_rgba)
    if raster_deltas == 0 or athena_nonwhite == 0 or browser_nonwhite == 0:
        raise ValueError("CSS1 float raster evidence lost its documented typography delta")
    package_id = content_id(binary)
    inputs = {}
    for name in ("float.html", "float.css", "float.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_FLOAT", "status": "PASS",
        "specification": [
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#float",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#clear",
        ],
        "inputs": inputs,
        "supported": {
            "ids": 38, "float_records": 40, "record_bytes": 4, "section_version": 1,
            "feature_extension_section": 54, "float_section": 57, "feature_id": 67,
            "sections": len(sections), "dom_nodes": 80, "boxes": 39, "text_runs": 41,
            "glyphs": 80, "commands": 41, "batches": 1, "draw_calls": 1,
            "wrapped_line_breaks": 2, "package_bytes": len(binary),
            "package_path": relative(GOLDEN / "float-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_float": 38, "computed_float_exact": 38,
            "computed_float_deltas": 0, "computed_clear": 38, "computed_clear_exact": 38,
            "computed_clear_deltas": 0, "local_geometry": 152,
            "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": 152 - comparisons["geometry_exact"],
            "normal_glyphs": 80, "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "wrapped_line_breaks": 2, "wrapped_line_breaks_exact": 2,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [
                {"id": item[0], "component": item[1], "athena": item[2], "brave": item[3]}
                for item in GEOMETRY_DELTAS
            ],
        },
        "rendering": {
            "visible_glyph_checks": 80, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-float.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "athena_nonwhite_pixels": athena_nonwhite, "browser_nonwhite_pixels": browser_nonwhite,
            "raster_pixel_deltas": raster_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Computed float/clear, box geometry, codepoints, line placement and glyph-Y are compared; horizontal font metrics and fallback raster shapes are not claimed identical",
        },
        "scope": {
            "left_right_none": True, "clear_left_right_both_none": True,
            "explicit_clear_inherit_no_implicit_float": True,
            "normal_block_full_width_line_shortening": True,
            "independent_cases_clear_isolation": True, "basic_sibling_float_profile_only": True,
            "complete_css_float_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_FLOAT"), ("ids", 38),
        ("float_records", 40), ("record_bytes", 4), ("section_version", 1),
        ("feature_extension_section", 54), ("float_section", 57), ("feature_id", 67),
        ("text_runs", 41), ("glyphs", 80), ("commands", 41), ("batches", 1),
        ("draw_calls", 1), ("wrapped_line_breaks", 2), ("computed_float", 38),
        ("float_exact", 38), ("float_deltas", 0), ("computed_clear", 38),
        ("clear_exact", 38), ("clear_deltas", 0), ("local_geometry", 152),
        ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", 152 - comparisons["geometry_exact"]),
        ("normal_glyphs", 80), ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("visible_glyph_checks", 80), ("raster_pixel_deltas", raster_deltas),
        ("athena_nonwhite_pixels", athena_nonwhite), ("browser_nonwhite_pixels", browser_nonwhite),
        ("differences", 0), ("package_bytes", len(binary)), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/float-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "float-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "float-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "float-v1.athb"] = binary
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
                print("CSS1 float evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 float: 38 exact float, 38 exact clear, 148 exact + 4 geometry deltas, "
              "80 exact glyph-Y, two line breaks, 41 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 float evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
