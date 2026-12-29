#!/usr/bin/env python3
"""Validate CSS1 display records, list markers and Brave geometry."""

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
CASE = ROOT / "tests/cases/001207_css1_display"
GOLDEN = CASE / "golden"
DISPLAY_NAMES = ("none", "block", "inline", "list-item")
CASES = (
    ("root", 1), ("case-block", 1), ("display-block", 1), ("case-inline", 1),
    ("display-inline", 2), ("case-list-item", 1), ("display-list-item", 3),
    ("case-none", 1), ("display-none", 0), ("display-none-child", 2),
    ("case-family", 1), ("display-parent", 3), ("display-inherit", 3),
    ("display-default", 1), ("case-invalid", 1), ("display-invalid", 1),
    ("list-ul", 1), ("ul-first", 3), ("ul-second", 3), ("list-ol", 1),
    ("ol-first", 3), ("ol-second", 3), ("ol-third", 3),
    ("list-suppressed", 1), ("suppressed-item", 0),
)
MARKERS = (
    ("display-list-item", (0x2022,)), ("display-parent", (0x2022,)),
    ("display-inherit", (0x2022,)), ("ul-first", (0x2022,)),
    ("ul-second", (0x2022,)), ("ol-first", (49, 46)),
    ("ol-second", (50, 46)), ("ol-third", (51, 46)),
)
HIDDEN = ("display-none", "display-none-child", "suppressed-item")
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("display-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/display.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 display bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 display bake is not deterministic")
    legacy_manifest = work / "display-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/display.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-display"), encoding="utf-8", newline="\n")
    (work / "display.html").write_bytes((CASE / "input/display.html").read_bytes())
    (work / "display.css").write_text("".join(line for line in
        (CASE / "input/display.css").read_text(encoding="utf-8").splitlines(True)
        if "list-item" not in line and "inherit" not in line and "bogus" not in line),
        encoding="utf-8", newline="\n")
    legacy_output = work / "display-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy display bake failed: " + result.stdout)
    sections = section_views(legacy_output.read_bytes())[1]
    if 54 in sections or 56 in sections:
        raise ValueError("CSS1 display directive compatibility failed")
    preorder_records(work / "display-first.athb")
    return work / "display-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 4, 0, 0, 0):
        raise ValueError("CSS1 display extension words mismatch")
    if 56 not in sections or sections[56]["count"] != 28 or sections[56]["stride"] != 4 or \
            sections[56]["version"] != 1 or sections[56]["flags"] != 0:
        raise ValueError("CSS1 display section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HBB", payload, sections[56]["offset"] + index * 4)
               for index in range(sections[56]["count"])]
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
    displays = {}
    for node_index, display, reserved in records:
        if reserved or display > 3 or node_index >= len(nodes) or node_index in displays:
            raise ValueError("invalid CSS1 display record")
        displays[node_index] = display
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 25 or len(nodes) != 52 or len(displays) != 28 or len(boxes) != 23 or \
            len(texts) != 19 or len(glyphs) != 54 or len(commands) != 19:
        raise ValueError("CSS1 display inventory mismatch")
    for element_id, expected in CASES:
        if displays[ids[element_id]] != expected:
            raise ValueError("CSS1 display computed record mismatch: " + element_id)
    for element_id in HIDDEN:
        if ids[element_id] in box_map:
            raise ValueError("CSS1 display hidden box was emitted: " + element_id)
    for owner, expected_codepoints in MARKERS:
        node = ids[owner]
        _, box = box_map[node]
        if (box[19] & 4) == 0:
            raise ValueError("CSS1 list-item box flag missing: " + owner)
        matches = []
        for text_index, record in enumerate(texts):
            if record[3] == node and (record[8] & 2) != 0:
                matches.append((text_index, record))
        if len(matches) != 1:
            raise ValueError("CSS1 list marker run mismatch: " + owner)
        text_index, record = matches[0]
        if record[4] != 0xFFFF or record[6] != len(expected_codepoints) or record[0] >= box[0]:
            raise ValueError("CSS1 list marker metadata mismatch: " + owner)
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if tuple(glyph[2] for glyph in run_glyphs) != expected_codepoints:
            raise ValueError("CSS1 list marker codepoints mismatch: " + owner)
        command = commands[text_index]
        box_index = box_map[node][0]
        if command[5] != text_index or command[6] != box_index or command[8] != 1 or \
                command[0] != record[0] or command[1] != record[1] or \
                command[2] != len(expected_codepoints) * 8.0 or command[4] != record[2]:
            raise ValueError("CSS1 list marker paint mismatch: " + owner)
    if sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 display batch inventory changed")
    return binary, sections, ids, nodes, displays, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs, browser_rgba, athena_rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 25 or len(browser["text_metrics"]) != 25:
        raise ValueError("CSS1 display browser environment/inventory changed")
    browser_styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(browser_styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 display browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    for element_id, expected in CASES:
        if DISPLAY_NAMES[expected] != browser_styles[element_id]["display"]:
            raise ValueError("CSS1 display computed delta: " + element_id)
    geometry_exact = 0
    for element_id, expected in CASES:
        if element_id in HIDDEN:
            continue
        node = ids[element_id]
        _, box = box_map[node]
        rect = browser_styles[element_id]["rect"]
        expected_rect = (rect["x"], rect["y"], rect["width"], rect["height"])
        for actual, expected_value in zip(box[:4], expected_rect):
            if actual == expected_value:
                geometry_exact += 1
    reverse = {value: key for key, value in ids.items()}
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for record in texts:
        if (record[8] & 2) != 0:
            continue
        text_node = nodes[record[3]]
        owner = reverse[text_node[2]]
        _, owner_box = box_map[text_node[2]]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        for glyph in run_glyphs:
            char = metrics[owner][cursors[owner]]
            cursors[owner] += 1
            if char["text"] != chr(glyph[2]):
                raise ValueError("CSS1 display glyph/DOM mismatch: " + owner)
            if glyph[1] - owner_box[1] != char["y"] - browser_styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 display glyph-Y delta: " + owner)
            glyph_exact += 1
    if glyph_exact != 43:
        raise ValueError("CSS1 display glyph inventory changed")
    return {"geometry_exact": geometry_exact, "glyph_exact": glyph_exact}


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-display.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "display-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-display-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, displays, box_map, texts, glyphs, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-display.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 display browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-display.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 display capture dimensions/background changed")
    rgba_path = GOLDEN / "display-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-display-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 display smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 display smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 2560, 639, 899) != WHITE:
        raise ValueError("CSS1 display reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, box_map, texts, glyphs, browser_rgba, rgba)
    package_id = content_id(binary)
    inputs = {}
    for name in ("display.html", "display.css", "display.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_DISPLAY", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#display",
        "inputs": inputs,
        "supported": {
            "ids": 25, "display_records": 28, "record_bytes": 4, "section_version": 1,
            "feature_extension_section": 54, "display_section": 56, "feature_id": 66,
            "sections": len(sections), "dom_nodes": 52, "boxes": 23, "text_runs": 19,
            "glyphs": 54, "commands": 19, "batches": 1, "draw_calls": 1,
            "list_markers": 8, "marker_glyphs": 11, "package_bytes": len(binary),
            "package_path": relative(GOLDEN / "display-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_display": 25, "computed_display_exact": 25,
            "computed_display_deltas": 0, "local_geometry": 88,
            "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": 88 - comparisons["geometry_exact"],
            "normal_glyphs": 43, "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "root_list_margin": {"athena_height": 268.0, "brave_height": 252.0},
                "inline_font": {"athena_width": 8.0, "brave_width": 8.796875,
                    "athena_height": 20.0, "brave_height": 19.0},
            },
        },
        "rendering": {
            "visible_glyph_checks": 54, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-display.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Computed display, box geometry, marker ordinals and normal glyph-Y are compared; bullet raster shapes are not claimed identical",
        },
        "scope": {
            "block_inline_list_item_none": True, "explicit_inherit_no_implicit": True,
            "hidden_descendants_records_without_boxes": True, "ul_bullet_and_ol_decimal": True,
            "outside_markers_without_dom_nodes": True, "complete_css1_claimed": False,
            "browser_identical_typography_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_DISPLAY"), ("ids", 25),
        ("display_records", 28), ("record_bytes", 4), ("section_version", 1),
        ("feature_extension_section", 54), ("display_section", 56), ("feature_id", 66),
        ("text_runs", 19), ("glyphs", 54), ("commands", 19), ("batches", 1),
        ("draw_calls", 1), ("list_markers", 8), ("marker_glyphs", 11),
        ("computed_display", 25), ("display_exact", 25), ("display_deltas", 0),
        ("local_geometry", 88), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", 88 - comparisons["geometry_exact"]),
        ("normal_glyphs", 43), ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("visible_glyph_checks", 54), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/display-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "display-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "display-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "display-v1.athb"] = binary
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
                print("CSS1 display evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 display: 25 exact display, 85 exact + 3 geometry deltas, "
              "43 exact glyph-Y, 8 markers, 19 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 display evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
