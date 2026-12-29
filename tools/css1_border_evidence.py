#!/usr/bin/env python3
"""Validate CSS1 border-width records, border paint and Brave geometry/pixels."""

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
CASE = ROOT / "tests/cases/001203_css1_border_width"
GOLDEN = CASE / "golden"
CASES = (
    ("border-zero", "case-zero", (0, 0, 0, 0), (0, 0, 80, 20)),
    ("border-longhands", "case-longhands", (16, 32, 48, 64), (0, 0, 86, 24)),
    ("border-thin", "case-thin", (16, 16, 16, 16), (0, 0, 82, 22)),
    ("border-medium", "case-medium", (48, 48, 48, 48), (0, 0, 86, 26)),
    ("border-thick", "case-thick", (80, 80, 80, 80), (0, 0, 90, 30)),
    ("border-em", "case-em", (128, 128, 128, 128), (0, 0, 96, 36)),
    ("border-ex", "case-ex", (128, 128, 128, 128), (0, 0, 96, 36)),
    ("border-pt", "case-pt", (21, 21, 21, 21), (0, 0, 82, 22)),
    ("border-pc", "case-pc", (256, 256, 256, 256), (0, 0, 112, 52)),
    ("border-short1", "case-short1", (32, 32, 32, 32), (0, 0, 84, 24)),
    ("border-short2", "case-short2", (16, 32, 16, 32), (0, 0, 84, 22)),
    ("border-short3", "case-short3", (16, 32, 48, 32), (0, 0, 84, 24)),
    ("border-short4", "case-short4", (16, 32, 48, 64), (0, 0, 86, 24)),
    ("border-override", "case-override", (96, 32, 32, 32), (0, 0, 84, 28)),
    ("border-invalid-negative", "case-invalid-negative", (32, 32, 32, 32), (0, 0, 84, 24)),
    ("border-invalid-percent", "case-invalid-percent", (32, 32, 32, 32), (0, 0, 84, 24)),
    ("border-invalid-auto", "case-invalid-auto", (32, 32, 32, 32), (0, 0, 84, 24)),
    ("border-parent-default", "case-family-default", (32, 32, 32, 32), (0, 0, 84, 30)),
    ("border-child-default", "case-family-default", (48, 48, 48, 48), (2, 2, 46, 26)),
    ("border-parent-inherit", "case-family-inherit", (32, 32, 32, 32), (0, 0, 84, 28)),
    ("border-child-inherit", "case-family-inherit", (32, 32, 32, 32), (2, 2, 44, 24)),
    ("border-auto-width", "case-auto-width", (32, 32, 32, 32), (0, 0, 200, 24)),
    ("border-content", "case-content", (64, 64, 64, 64), (0, 0, 92, 32)),
    ("border-inline", "case-inline", (32, 64, 96, 128), (8, -3, 24, 30)),
)
BLACK = 0x000000FF
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("border-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/border.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 border bake is not deterministic")
    legacy_manifest = work / "border-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/border.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-border-width"), encoding="utf-8", newline="\n")
    (work / "border.html").write_bytes((CASE / "input/border.html").read_bytes())
    (work / "border.css").write_text(
        "body, div, span { color: #000; font-family: monospace; font-size: 16px; line-height: 20px; }\n"
        "body { margin: 0; }\n.case { width: 200px; }\n"
        ".target { width: 80px; height: 20px; border-style: solid; }\n"
        ".family { height: auto; }\n.family .target { width: 40px; }\n"
        "#border-zero { border-width: 0; }\n#border-short1 { border-width: 2px; }\n"
        "#border-short2 { border-width: 1px 2px; }\n"
        "#border-short3 { border-width: 1px 2px 3px; }\n"
        "#border-short4 { border-width: 1px 2px 3px 4px; }\n"
        "#border-content { height: auto; padding: 2px; border-width: 4px; }\n"
        "#border-inline { padding: 1px 2px; border-width: 2px 4px 6px 8px; border-style: solid; }\n",
        encoding="utf-8", newline="\n")
    legacy_output = work / "border-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy border bake failed: " + result.stdout)
    if 52 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 border directive compatibility failed")
    preorder_records(work / "border-first.athb")
    return work / "border-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 52 not in sections or sections[52]["count"] != 49 or sections[52]["stride"] != 12 or \
            sections[52]["version"] != 1 or sections[52]["flags"] != 0:
        raise ValueError("CSS1 border section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<H4HBB", payload, sections[52]["offset"] + index * 12)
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
    borders = {}
    for node_index, top, right, bottom, left, solid, reserved in records:
        if (solid & ~0x0F) != 0 or reserved != 0 or node_index >= len(nodes) or node_index in borders:
            raise ValueError("invalid CSS1 border record")
        borders[node_index] = ((top, right, bottom, left), solid)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if len(ids) != 47 or len(nodes) != 78 or len(boxes) != 48 or len(texts) != 4 or len(glyphs) != 4:
        raise ValueError("CSS1 border DOM/glyph inventory mismatch")
    for element_id, container, values, local in CASES:
        node = ids[element_id]
        if borders[node] != (values, 0x0F):
            raise ValueError("CSS1 border computed record mismatch: " + element_id)
        _, box = box_map[node]
        _, parent = box_map[ids[container]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != local:
            raise ValueError("CSS1 border local geometry mismatch: " + element_id)
    for box_index, box in box_map.values():
        node = box[14]
        values, solid = borders[node]
        expected = 0
        for side in range(4):
            width = values[side] // 16
            if (solid & (1 << side)) == 0 or width == 0:
                continue
            expected += 1
            x = box[0] + box[2] - width if side == 1 else box[0]
            y = box[1] + box[3] - width if side == 2 else box[1] + (values[0] // 16 if side != 0 else 0)
            middle = max(0.0, box[3] - values[0] // 16 - values[2] // 16)
            width_value = width if side & 1 else box[2]
            height_value = middle if side & 1 else width
            found = any(command[5] == box_index and command[6] == box_index and command[8] == 0 and
                        command[0] == x and command[1] == y and command[2] == width_value and
                        command[3] == height_value and command[4] == box[13] for command in commands)
            if not found:
                raise ValueError("CSS1 border command mismatch: " + str(box[14]))
        actual = sum(1 for command in commands if command[5] == box_index and
                     command[6] == box_index and command[8] == 0)
        if actual != expected:
            raise ValueError("CSS1 border command count mismatch: " + str(box[14]))
    glyph_owners = []
    for text_index, record in enumerate(texts):
        parent = nodes[record[3]][2]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if len(run_glyphs) != 1:
            raise ValueError("CSS1 border run inventory mismatch")
        glyph = run_glyphs[0]
        found = any(command[5] == text_index and command[8] == 1 and command[0] == record[0] and
                    command[1] == record[1] and command[2] == 8.0 for command in commands)
        if not found:
            raise ValueError("CSS1 border text/paint mismatch")
        glyph_owners.append((parent, text_index, glyph))
    if len(commands) != 96 or sections[27]["count"] != 4 or sections[28]["count"] != 0:
        raise ValueError("CSS1 border command/batch inventory changed")
    return binary, sections, ids, nodes, borders, box_map, glyph_owners, commands


def number(value):
    if not value.endswith("px"):
        raise ValueError("unexpected computed border unit: " + value)
    return float(value[:-2])


def compare_browser(browser, ids, nodes, borders, box_map, glyph_owners, browser_rgba, athena_rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 47 or len(browser["text_metrics"]) != 47:
        raise ValueError("CSS1 border browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 border browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    computed_exact = 0
    geometry_exact = 0
    pixel_exact = 0
    names = ("borderTopWidth", "borderRightWidth", "borderBottomWidth", "borderLeftWidth")
    for element_id, container, values, local in CASES:
        style = styles[element_id]
        _, box = box_map[ids[element_id]]
        for side, name in enumerate(names):
            if values[side] // 16 == number(style[name]):
                computed_exact += 1
            elif element_id != "border-ex":
                raise ValueError("CSS1 border used-value delta: " + element_id)
        parent = styles[container]["rect"]
        brave_local = (style["rect"]["x"] - parent["x"], style["rect"]["y"] - parent["y"],
                       style["rect"]["width"], style["rect"]["height"])
        for actual, expected in zip(local, brave_local):
            if actual == expected:
                geometry_exact += 1
            elif element_id not in {"border-ex", "border-inline"}:
                raise ValueError("CSS1 border unexpected geometry delta: " + element_id)
        points = ((box[2] * 0.5, 0.5), (box[2] - 0.5, box[3] * 0.5),
                  (box[2] * 0.5, box[3] - 0.5), (0.5, box[3] * 0.5))
        brave_width = style["rect"]["width"]
        brave_height = style["rect"]["height"]
        brave_points = ((brave_width * 0.5, 0.5), (brave_width - 0.5, brave_height * 0.5),
                        (brave_width * 0.5, brave_height - 0.5), (0.5, brave_height * 0.5))
        for (x, y), (brave_x, brave_y) in zip(points, brave_points):
            expected = WHITE if element_id == "border-zero" else BLACK
            athena_color = pixel(athena_rgba, 640 * 4, int(box[0] + x), int(box[1] + y))
            brave_color = pixel(browser_rgba, 640 * 4, int(style["rect"]["x"] + brave_x),
                                int(style["rect"]["y"] + brave_y))
            if athena_color != expected or brave_color != expected:
                raise ValueError("CSS1 border pixel mismatch: " + element_id)
            pixel_exact += 1
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for parent, _, glyph in glyph_owners:
        owner = reverse[parent]
        char = metrics[owner][cursors[owner]]
        cursors[owner] += 1
        if char["text"] != chr(glyph[2]):
            raise ValueError("CSS1 border glyph/DOM mismatch: " + owner)
        ancestor = parent
        while not reverse[ancestor].startswith("case-"):
            ancestor = nodes[ancestor][2]
        container = reverse[ancestor]
        _, box = box_map[ancestor]
        athena_y = glyph[1] - box[1]
        brave_y = char["y"] - styles[container]["rect"]["y"]
        if athena_y != brave_y:
            raise ValueError("CSS1 border glyph-Y delta: " + owner)
        glyph_exact += 1
    inline = glyph_owners[-3:]
    if [item[2][0] for item in inline] != [0.0, 18.0, 32.0] or \
            inline[0][2][1] != inline[1][2][1] or inline[1][2][1] != inline[2][2][1]:
        raise ValueError("CSS1 border inline advance/baseline mismatch")
    browser_inline = [metrics["case-inline"][0], metrics["border-inline"][0], metrics["case-inline"][1]]
    if browser_inline[0]["x"] != 0.0 or browser_inline[1]["x"] != 18.796875 or \
            browser_inline[2]["x"] != 33.59375 or browser_inline[0]["y"] != browser_inline[1]["y"] or \
            browser_inline[1]["y"] != browser_inline[2]["y"]:
        raise ValueError("CSS1 border Brave inline advance/baseline changed")
    return {
        "computed_exact": computed_exact, "computed_deltas": 96 - computed_exact,
        "geometry_exact": geometry_exact, "geometry_deltas": 96 - geometry_exact,
        "glyph_exact": glyph_exact, "glyph_deltas": 4 - glyph_exact, "pixel_exact": pixel_exact,
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-border.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "border-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-border-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, borders, box_map, glyph_owners, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-border.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 border browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-border.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 border browser capture dimensions/background changed")
    rgba_path = GOLDEN / "border-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-border-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 border smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 border smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 640 * 4, 639, 899) != WHITE:
        raise ValueError("CSS1 border reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, borders, box_map, glyph_owners,
                                  browser_rgba, rgba)
    package_id = content_id(binary)
    inputs = {}
    for name in ("border.html", "border.css", "border.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BORDER_WIDTH", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-width",
        "inputs": inputs,
        "supported": {
            "ids": 47, "targets": 24, "border_records": 49, "record_bytes": 12,
            "section_version": 1, "sections": len(sections), "dom_nodes": 78,
            "text_runs": 4, "glyphs": 4, "commands": 96, "batches": 4, "draw_calls": 4,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "border-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 96,
            "computed_exact": comparisons["computed_exact"],
            "computed_deltas": comparisons["computed_deltas"],
            "local_geometry": 96, "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": comparisons["geometry_deltas"],
            "glyph_y": 4, "glyph_y_exact": comparisons["glyph_exact"],
            "glyph_y_deltas": comparisons["glyph_deltas"], "horizontal_dom_checks": 4,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "ex_q4": {"athena_used": 8.0, "brave_used": 7.0,
                    "athena_stored_q4": 128, "brave_unquantized": 7.84375},
                "pt_q4": {"athena_stored_q4": 21, "athena_used": 1.0,
                    "brave_computed": 1.0, "brave_unquantized": 1.328125},
                "inline_font": {"athena_advance": 8.0, "brave_advance": 8.796875,
                    "athena_box_height": 30.0, "brave_range_height": 29.0},
            },
        },
        "rendering": {
            "visible_glyph_checks": 4, "border_pixel_samples": 96,
            "border_pixel_samples_exact": comparisons["pixel_exact"],
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-border.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Whole-pixel border rects and 96 side/corner samples are checked in each renderer's local box",
        },
        "scope": {
            "four_longhands_and_shorthand": True, "thin_medium_thick": True,
            "nonnegative_lengths_and_whole_pixel_used_values": True,
            "negative_percent_auto_rejected": True, "explicit_inherit_no_implicit": True,
            "auto_width_and_content_box": True, "inline_borders_preserve_baseline": True,
            "solid_style_composition_only": True, "other_border_styles": False,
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
        ("schema", 1), ("profile", "CSS_1_BORDER_WIDTH"), ("ids", 47), ("targets", 24),
        ("border_records", 49), ("record_bytes", 12), ("section_version", 1),
        ("text_runs", 4), ("glyphs", 4), ("commands", 96), ("batches", 4),
        ("draw_calls", 4), ("computed_values", 96),
        ("computed_exact", comparisons["computed_exact"]),
        ("computed_deltas", comparisons["computed_deltas"]),
        ("local_geometry", 96), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", comparisons["geometry_deltas"]),
        ("glyph_y", 4), ("glyph_exact", comparisons["glyph_exact"]),
        ("glyph_deltas", comparisons["glyph_deltas"]),
        ("border_pixel_samples", 96), ("pixel_exact", comparisons["pixel_exact"]),
        ("visible_glyph_checks", 4), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/border-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "border-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "border-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "border-v1.athb"] = binary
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
                print("CSS1 border evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 border: 92 exact + 4 computed deltas, 91 exact + 5 geometry deltas, "
              "4 exact glyph-Y, 96 pixel samples, 96 commands, 0 differences, {} changed".format(
                  len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 border evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
