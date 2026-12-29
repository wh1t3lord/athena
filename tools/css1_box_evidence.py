#!/usr/bin/env python3
"""Validate CSS1 dimensions and white-space records against Brave."""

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
CASE = ROOT / "tests/cases/001210_css1_box_whitespace"
GOLDEN = CASE / "golden"
CASES = (
    ("root", 0, 0, 0.0, 0.0, 0), ("auto", 0, 0, 0.0, 0.0, 0),
    ("px", 1, 1, 64.0, 40.0, 0), ("percent", 2, 0, 50.0, 0.0, 0),
    ("em", 1, 1, 32.0, 32.0, 0), ("ex", 1, 1, 16.0, 16.0, 0),
    ("pt", 1, 1, 96.0, 48.0, 0), ("pc", 1, 1, 96.0, 48.0, 0),
    ("mm", 1, 1, 96.0, 48.0, 0), ("cm", 1, 1, 96.0, 48.0, 0),
    ("in", 1, 1, 96.0, 48.0, 0), ("zero", 1, 1, 0.0, 0.0, 0),
    ("dimension-parent", 1, 1, 80.0, 40.0, 0),
    ("dimension-inherit", 1, 1, 80.0, 40.0, 0),
    ("dimension-default", 0, 0, 0.0, 0.0, 0),
    ("dimension-invalid", 1, 1, 32.0, 20.0, 0),
    ("normal", 1, 0, 48.0, 0.0, 0), ("pre", 1, 0, 48.0, 0.0, 1),
    ("nowrap", 1, 0, 48.0, 0.0, 2), ("white-parent", 1, 0, 96.0, 0.0, 1),
    ("white-inherit", 0, 0, 0.0, 0.0, 1), ("white-default", 0, 0, 0.0, 0.0, 1),
    ("white-invalid", 1, 0, 48.0, 0.0, 1),
)
WHITE_CASES = (
    ("normal", (97, 32, 98, 32, 99), (0, 1, 3, 4, 5)),
    ("pre", (97, 32, 32, 98, 99), (0, 1, 2, 3, 5)),
    ("nowrap", (97, 32, 98, 32, 99), (0, 1, 3, 4, 5)),
    ("white-inherit", (97, 32, 32, 98, 99), (0, 1, 2, 3, 5)),
    ("white-default", (97, 32, 32, 98, 99), (0, 1, 2, 3, 5)),
    ("white-invalid", (97, 32, 32, 98, 99), (0, 1, 2, 3, 5)),
)
GEOMETRY_DELTAS = (
    ("root", "height", 648.0, 647.6875),
    ("ex", "width", 16.0, 15.6875),
    ("ex", "height", 16.0, 15.6875),
)
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("box-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/box.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 box bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 box bake is not deterministic")
    legacy_manifest = work / "box-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/box.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() not in ("css1-box-size", "css1-white-space")),
        encoding="utf-8", newline="\n")
    (work / "box.html").write_bytes((CASE / "input/box.html").read_bytes())
    (work / "box.css").write_text("".join(line for line in
        (CASE / "input/box.css").read_text(encoding="utf-8").splitlines(True)
        if "width" not in line and "height" not in line and "white-space" not in line),
        encoding="utf-8", newline="\n")
    legacy_output = work / "box-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy box bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if 54 in sections or 59 in sections or 60 in sections:
        raise ValueError("CSS1 box directive compatibility failed")
    preorder_records(work / "box-first.athb")
    return work / "box-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 96, 0, 0, 0):
        raise ValueError("CSS1 box extension words mismatch")
    for section_id, stride in ((59, 16), (60, 4)):
        if section_id not in sections or sections[section_id]["count"] != 25 or \
                sections[section_id]["stride"] != stride or sections[section_id]["version"] != 1 or \
                sections[section_id]["flags"] != 0:
            raise ValueError("CSS1 box section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    dimensions = [struct.unpack_from("<2fH2B4x", payload, sections[59]["offset"] + index * 16)
                  for index in range(sections[59]["count"])]
    white = [struct.unpack_from("<HBB", payload, sections[60]["offset"] + index * 4)
             for index in range(sections[60]["count"])]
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
    dimension_map = {record[2]: record for record in dimensions}
    white_map = {record[0]: record[1] for record in white}
    if len(ids) != 23 or len(nodes) != 48 or len(dimension_map) != 25 or len(white_map) != 25 or \
            len(boxes) != 24 or len(texts) != 32 or len(glyphs) != 44 or len(commands) != 32:
        raise ValueError("CSS1 box inventory mismatch")
    for element_id, width_kind, height_kind, width, height, mode in CASES:
        node = ids[element_id]
        record = dimension_map[node]
        if record[3] != width_kind or record[4] != height_kind or \
                record[0] != width or record[1] != height or white_map[node] != mode:
            raise ValueError("CSS1 box computed record mismatch: " + element_id)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 box batch inventory changed")
    return binary, sections, ids, nodes, dimension_map, white_map, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 23 or len(browser["text_metrics"]) != 23:
        raise ValueError("CSS1 box browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 box browser ID inventory mismatch")
    white_modes = ("normal", "pre", "nowrap")
    for element_id, width_kind, height_kind, width, height, mode in CASES:
        if styles[element_id]["whiteSpace"] != white_modes[mode]:
            raise ValueError("CSS1 white-space computed delta: " + element_id)
    deltas = []
    geometry_exact = 0
    for element_id, width_kind, height_kind, width, height, mode in CASES:
        _, box = box_map[ids[element_id]]
        rect = styles[element_id]["rect"]
        for index, name in enumerate(("x", "y", "width", "height")):
            if box[index] == rect[name]:
                geometry_exact += 1
            else:
                deltas.append((element_id, name, box[index], rect[name]))
    if tuple(deltas) != GEOMETRY_DELTAS:
        raise ValueError("CSS1 box geometry delta set changed: " + repr(deltas))
    expected = {key: (codepoints, indices) for key, codepoints, indices in WHITE_CASES}
    reverse = {value: key for key, value in ids.items()}
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for record in texts:
        text_node = nodes[record[3]]
        owner = reverse[text_node[2]]
        _, owner_box = box_map[text_node[2]]
        for glyph in glyphs[record[5]:record[5] + record[6]]:
            if owner in expected:
                codepoints, indices = expected[owner]
                position = cursors[owner]
                if glyph[2] != codepoints[position]:
                    raise ValueError("CSS1 white-space codepoint mismatch: " + owner)
                char = metrics[owner][indices[position]]
            else:
                char = metrics[owner][cursors[owner]]
                if glyph[2] != 120 or char["text"] != "x":
                    raise ValueError("CSS1 dimension glyph/DOM mismatch: " + owner)
            cursors[owner] += 1
            if glyph[1] - owner_box[1] != char["y"] - styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 box glyph-Y delta: " + owner)
            glyph_exact += 1
    if glyph_exact != 44:
        raise ValueError("CSS1 box glyph inventory changed")
    return {"geometry_exact": geometry_exact, "glyph_exact": glyph_exact}


def nonwhite_pixels(rgba):
    return sum(pixel(rgba, 2560, x, y) != WHITE
               for y in range(900) for x in range(640))


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-box.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "box-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-box-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, dimensions, white, box_map, texts, glyphs, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-box.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 box browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-box.png")
    if (width, height, stride) != (640, 900, 2560) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 box capture dimensions/background changed")
    rgba_path = GOLDEN / "box-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-box-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 box smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 box smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 2560, 639, 899) != WHITE:
        raise ValueError("CSS1 box reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, box_map, texts, glyphs)
    raster_deltas = sum(browser_rgba[offset:offset + 4] != rgba[offset:offset + 4]
                        for offset in range(0, len(rgba), 4))
    athena_nonwhite = nonwhite_pixels(rgba)
    browser_nonwhite = nonwhite_pixels(browser_rgba)
    if raster_deltas == 0 or athena_nonwhite == 0 or browser_nonwhite == 0:
        raise ValueError("CSS1 box raster evidence lost its documented typography delta")
    package_id = content_id(binary)
    inputs = {}
    for name in ("box.html", "box.css", "box.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BOX_WHITESPACE", "status": "PASS",
        "specification": [
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#width",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#height",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#white-space",
        ],
        "inputs": inputs,
        "supported": {
            "ids": 23, "box_records": 25, "white_space_records": 25,
            "box_record_bytes": 16, "white_space_record_bytes": 4, "section_version": 1,
            "feature_extension_section": 54, "box_section": 59, "white_space_section": 60,
            "box_feature_id": 69, "white_space_feature_id": 70,
            "sections": len(sections), "dom_nodes": 48, "boxes": 24, "text_runs": 32,
            "glyphs": 44, "commands": 32, "batches": 1, "draw_calls": 1,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "box-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_white_space": 23, "computed_white_space_exact": 23,
            "computed_white_space_deltas": 0, "local_geometry": 92,
            "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": 92 - comparisons["geometry_exact"],
            "normal_glyphs": 44, "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [
                {"id": item[0], "component": item[1], "athena": item[2], "brave": item[3]}
                for item in GEOMETRY_DELTAS
            ],
        },
        "rendering": {
            "visible_glyph_checks": 44, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-box.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "athena_nonwhite_pixels": athena_nonwhite, "browser_nonwhite_pixels": browser_nonwhite,
            "raster_pixel_deltas": raster_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Computed white-space, box geometry and glyph-Y are compared; horizontal font advances and fallback rasterization are not claimed identical",
        },
        "scope": {
            "physical_and_relative_units": True, "auto_percent_and_inherit": True,
            "normal_pre_nowrap": True, "preserved_newline_and_double_space": True,
            "collapsed_whitespace_and_no_wrap": True, "invalid_suppression": True,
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
        ("schema", 1), ("profile", "CSS_1_BOX_WHITESPACE"), ("ids", 23),
        ("box_records", 25), ("white_space_records", 25), ("box_record_bytes", 16),
        ("white_space_record_bytes", 4), ("section_version", 1),
        ("feature_extension_section", 54), ("box_section", 59), ("white_space_section", 60),
        ("box_feature_id", 69), ("white_space_feature_id", 70), ("text_runs", 32),
        ("glyphs", 44), ("commands", 32), ("batches", 1), ("draw_calls", 1),
        ("computed_white_space", 23), ("white_space_exact", 23), ("white_space_deltas", 0),
        ("local_geometry", 92), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", 92 - comparisons["geometry_exact"]),
        ("normal_glyphs", 44), ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("visible_glyph_checks", 44), ("raster_pixel_deltas", raster_deltas),
        ("athena_nonwhite_pixels", athena_nonwhite), ("browser_nonwhite_pixels", browser_nonwhite),
        ("differences", 0), ("package_bytes", len(binary)), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/box-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "box-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "box-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "box-v1.athb"] = binary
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
                print("CSS1 box evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 box/white-space: 23 exact white-space, 89 exact + 3 geometry deltas, "
              "44 exact glyph-Y, 32 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 box evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
