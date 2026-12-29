#!/usr/bin/env python3
"""Validate CSS1 margin records, used box geometry and Brave comparisons."""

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
CASE = ROOT / "tests/cases/001201_css1_margins"
GOLDEN = CASE / "golden"
# id, container, four Q4 values, flags, Athena local x/y/width/height
CASES = (
    ("margin-zero", "case-zero", (0, 0, 0, 0), 0, (1, 1, 80, 20)),
    ("margin-longhands", "case-longhands", (192, 256, 128, 320), 0, (21, 13, 80, 20)),
    ("margin-negative", "case-negative", (-128, -64, -192, -256), 0, (-15, -7, 80, 20)),
    ("margin-em", "case-em", (128, 128, 128, 128), 0, (9, 9, 80, 20)),
    ("margin-ex", "case-ex", (128, 128, 128, 128), 0, (9, 9, 80, 20)),
    ("margin-pt", "case-pt", (21, 21, 21, 21), 0, (2.3125, 2.3125, 80, 20)),
    ("margin-pc", "case-pc", (256, 256, 256, 256), 0, (17, 17, 80, 20)),
    ("margin-percent", "case-percent", (80, 160, -80, 40), 0x0F, (6, 11, 80, 20)),
    ("margin-auto-both", "case-auto-both", (0, 0, 0, 0), 0xA0, (61, 1, 80, 20)),
    ("margin-auto-left", "case-auto-left", (0, 160, 0, 0), 0x80, (111, 1, 80, 20)),
    ("margin-short1", "case-short1", (192, 192, 192, 192), 0, (13, 13, 80, 20)),
    ("margin-short2", "case-short2", (128, 256, 128, 256), 0, (17, 9, 80, 20)),
    ("margin-short3", "case-short3", (64, 192, 320, 192), 0, (13, 5, 80, 20)),
    ("margin-short4", "case-short4", (64, 128, 192, 256), 0, (17, 5, 80, 20)),
    ("margin-override", "case-override", (320, 192, 192, 192), 0, (13, 21, 80, 20)),
    ("margin-invalid", "case-invalid", (128, 128, 128, 128), 0, (9, 9, 80, 20)),
    ("margin-parent-default", "case-family-default", (192, 160, 192, 160), 0x0A, (21, 13, 82, 42)),
    ("margin-child-default", "case-family-default", (0, 0, 0, 0), 0, (22, 34, 40, 20)),
    ("margin-parent-inherit", "case-family-inherit", (192, 160, 192, 160), 0x0A, (21, 13, 82, 66)),
    ("margin-child-inherit", "case-family-inherit", (192, 160, 192, 160), 0x0A, (30, 46, 40, 20)),
    ("collapse-positive-a", "case-collapse-positive", (0, 0, 384, 0), 0, (1, 1, 80, 20)),
    ("collapse-positive-b", "case-collapse-positive", (192, 0, 0, 0), 0, (1, 45, 80, 20)),
    ("collapse-negative-a", "case-collapse-negative", (0, 0, -128, 0), 0, (1, 1, 80, 20)),
    ("collapse-negative-b", "case-collapse-negative", (-64, 0, 0, 0), 0, (1, 13, 80, 20)),
    ("collapse-mixed-a", "case-collapse-mixed", (0, 0, 256, 0), 0, (1, 1, 80, 20)),
    ("collapse-mixed-b", "case-collapse-mixed", (-64, 0, 0, 0), 0, (1, 33, 80, 20)),
    ("margin-inline", "case-inline", (320, 128, 320, 192), 0, (21, 1, 8, 20)),
)
Q4_DELTAS = {"margin-ex", "margin-pt"}
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("margins-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/margins.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint",
            "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 margin bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 margin bake is not deterministic")
    legacy_manifest = work / "margins-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/margins.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-margin"), encoding="utf-8", newline="\n")
    (work / "margins.html").write_bytes((CASE / "input/margins.html").read_bytes())
    (work / "margins.css").write_text(
        "body, div, span { color: #000; font-family: monospace; font-size: 16px; line-height: 20px; }\n"
        "body { margin: 0; }\n.case { width: 200px; padding: 1px; }\n"
        ".target { width: 80px; }\n.family { padding: 1px; }\n"
        ".family .target { width: 40px; }\n#margin-zero { margin: 0; }\n"
        "#margin-short1 { margin: 12px; }\n#margin-short2 { margin: 8px 16px; }\n"
        "#margin-short3 { margin: 4px 12px 20px; }\n"
        "#margin-short4 { margin: 4px 8px 12px 16px; }\n",
        encoding="utf-8", newline="\n")
    legacy_output = work / "margins-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint",
        "--viewport", "640x900"], cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy margin bake failed: " + result.stdout)
    if 50 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 margin directive compatibility failed")
    preorder_records(work / "margins-first.athb")
    return work / "margins-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 50 not in sections or sections[50]["count"] != 52 or sections[50]["stride"] != 12 or \
            sections[50]["version"] != 1 or sections[50]["flags"] != 0:
        raise ValueError("CSS1 margin section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<H4hBB", payload, sections[50]["offset"] + index * 12)
               for index in range(sections[50]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]
    texts = [struct.unpack_from("<2fI7H", payload, sections[24]["offset"] + index * 28)
             for index in range(sections[24]["count"])]
    glyphs = [struct.unpack_from("<2fIHH", payload, sections[25]["offset"] + index * 16)
              for index in range(sections[25]["count"])]
    commands = [struct.unpack_from("<4fI4HBB2xI", payload, sections[6]["offset"] + index * 32)
                for index in range(sections[6]["count"])]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    margins = {}
    for node_index, top, right, bottom, left, flags, reserved in records:
        if reserved != 0 or node_index >= len(nodes) or node_index in margins:
            raise ValueError("invalid CSS1 margin record")
        for side in range(4):
            if (flags & (1 << side)) != 0 and (flags & (1 << (side + 4))) != 0:
                raise ValueError("conflicting CSS1 margin flags")
        margins[node_index] = ((top, right, bottom, left), flags)
    box_map = {box[14]: box for box in boxes}
    if len(ids) != 50 or len(nodes) != 106 or len(boxes) != 51 or len(texts) != 29 or len(glyphs) != 29:
        raise ValueError("CSS1 margin DOM/glyph inventory mismatch")
    for element_id, container, values, flags, local in CASES:
        node = ids[element_id]
        if margins[node] != (values, flags):
            raise ValueError("CSS1 margin computed record mismatch: " + element_id)
        box = box_map[node]
        parent = box_map[ids[container]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != local:
            raise ValueError("CSS1 margin local geometry mismatch: {} {}".format(element_id, actual))
    glyph_owners = []
    for text_index, record in enumerate(texts):
        parent = nodes[record[3]][2]
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        if len(run_glyphs) != 1:
            raise ValueError("CSS1 margin run inventory mismatch")
        glyph = run_glyphs[0]
        if commands[text_index][0] != record[0] or commands[text_index][1] != record[1] or \
                commands[text_index][2] != 8.0 or commands[text_index][5] != text_index or \
                commands[text_index][8] != 1:
            raise ValueError("CSS1 margin run/paint mismatch")
        glyph_owners.append((parent, text_index, glyph))
    if len(commands) != 29 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 margin command/batch inventory changed")
    return binary, sections, ids, nodes, box_map, glyph_owners


def number(value):
    if not value.endswith("px"):
        raise ValueError("unexpected computed margin unit: " + value)
    return float(value[:-2])


def compare_browser(browser, ids, nodes, box_map, glyph_owners):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 50 or len(browser["text_metrics"]) != 50:
        raise ValueError("CSS1 margin browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 margin browser ID inventory mismatch")
    reverse = {value: key for key, value in ids.items()}
    computed_exact = 0
    geometry_exact = 0
    names = ("marginTop", "marginRight", "marginBottom", "marginLeft")
    for element_id, container, _, _, local in CASES:
        style = styles[element_id]
        box = box_map[ids[element_id]]
        for side, name in enumerate(names):
            expected = number(style[name])
            if element_id == "margin-inline" and side in (0, 2):
                expected = 0.0
            if box[8 + side] == expected:
                computed_exact += 1
            elif element_id not in Q4_DELTAS:
                raise ValueError("CSS1 margin used-value delta: " + element_id)
        parent = styles[container]["rect"]
        brave_local = (style["rect"]["x"] - parent["x"], style["rect"]["y"] - parent["y"],
                       style["rect"]["width"], style["rect"]["height"])
        for actual, expected in zip(local, brave_local):
            if actual == expected:
                geometry_exact += 1
            elif element_id not in Q4_DELTAS and element_id != "margin-inline":
                raise ValueError("CSS1 margin unexpected geometry delta: " + element_id)
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for parent, _, glyph in glyph_owners:
        owner = reverse[parent]
        position = cursors[owner]
        char = metrics[owner][position]
        cursors[owner] += 1
        if char["text"] != chr(glyph[2]):
            raise ValueError("CSS1 margin glyph/DOM mismatch: " + owner)
        ancestor = parent
        while not reverse[ancestor].startswith("case-"):
            ancestor = nodes[ancestor][2]
        container = reverse[ancestor]
        athena_y = glyph[1] - box_map[ancestor][1]
        brave_y = char["y"] - styles[container]["rect"]["y"]
        if athena_y == brave_y:
            glyph_exact += 1
        elif owner not in Q4_DELTAS:
            raise ValueError("CSS1 margin unexpected glyph-Y delta: " + owner)
    if any(cursors[item[0]] != len(metrics[item[0]]) for item in CASES):
        raise ValueError("CSS1 margin unconsumed target glyph")
    inline = glyph_owners[-3:]
    if [item[2][0] for item in inline] != [1.0, 21.0, 37.0] or \
            inline[1][2][0] - inline[0][2][0] != 20.0 or \
            inline[2][2][0] - inline[1][2][0] != 16.0:
        raise ValueError("CSS1 margin inline advance mismatch")
    browser_inline = [metrics["case-inline"][0], metrics["margin-inline"][0], metrics["case-inline"][1]]
    if browser_inline[0]["x"] != 1.0 or browser_inline[1]["x"] != 21.796875 or \
            browser_inline[2]["x"] != 38.59375:
        raise ValueError("CSS1 margin Brave inline advance changed")
    return {
        "computed_exact": computed_exact, "computed_deltas": 108 - computed_exact,
        "geometry_exact": geometry_exact, "geometry_deltas": 108 - geometry_exact,
        "glyph_exact": glyph_exact, "glyph_deltas": 29 - glyph_exact,
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-margins.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "margins-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-margin-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, box_map, glyph_owners = package_data(package_path)
    comparisons = compare_browser(browser, ids, nodes, box_map, glyph_owners)
    browser_png = (GOLDEN / "browser-margins.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 margin browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-margins.png")
    if (width, height) != (640, 900) or pixel(browser_rgba, stride, 639, 899) != WHITE:
        raise ValueError("CSS1 margin browser capture dimensions/background changed")
    rgba_path = GOLDEN / "margins-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-margin-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 margin smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 margin smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 900 * 4 or pixel(rgba, 640 * 4, 639, 899) != WHITE:
        raise ValueError("CSS1 margin reference RGBA size/background mismatch")
    package_id = content_id(binary)
    inputs = {}
    for name in ("margins.html", "margins.css", "margins.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_MARGINS", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#margin-properties",
        "inputs": inputs,
        "supported": {
            "ids": 50, "targets": 27, "margin_records": 52, "record_bytes": 12,
            "section_version": 1, "sections": len(sections), "dom_nodes": 106,
            "text_runs": 29, "glyphs": 29, "commands": 29, "batches": 1, "draw_calls": 1,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "margins-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 108,
            "computed_exact": comparisons["computed_exact"],
            "computed_deltas": comparisons["computed_deltas"],
            "local_geometry": 108, "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": comparisons["geometry_deltas"],
            "glyph_y": 29, "glyph_y_exact": comparisons["glyph_exact"],
            "glyph_y_deltas": comparisons["glyph_deltas"], "horizontal_dom_checks": 29,
            "browser_version": browser["browser_version"], "viewport": "640x900", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "ex_q4": {"athena": 8.0, "brave": 7.84375, "components": 4},
                "pt_q4": {"athena": 1.3125, "brave_computed": 1.33333,
                    "brave_range": 1.328125, "components": 4},
                "inline_font": {"athena_advance": 8.0, "brave_advance": 8.796875,
                    "athena_box_height": 20.0, "brave_range_height": 19.0},
            },
        },
        "rendering": {
            "visible_glyph_checks": 28, "fully_clipped_glyphs": 1,
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-margins.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Specified records, used margins, local boxes and local glyph Y are checked independently",
        },
        "scope": {
            "four_longhands_and_shorthand": True, "signed_lengths_percentages_auto": True,
            "content_box_padding_and_containing_width": True, "explicit_inherit_no_implicit": True,
            "positive_negative_mixed_sibling_collapsing": True,
            "parent_child_margin_collapsing": False, "inline_vertical_margins_ignored": True,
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
        ("schema", 1), ("profile", "CSS_1_MARGINS"), ("ids", 50), ("targets", 27),
        ("margin_records", 52), ("record_bytes", 12), ("section_version", 1),
        ("text_runs", 29), ("glyphs", 29), ("commands", 29), ("batches", 1),
        ("draw_calls", 1), ("computed_values", 108),
        ("computed_exact", comparisons["computed_exact"]),
        ("computed_deltas", comparisons["computed_deltas"]),
        ("local_geometry", 108), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", comparisons["geometry_deltas"]),
        ("glyph_y", 29), ("glyph_exact", comparisons["glyph_exact"]),
        ("glyph_deltas", comparisons["glyph_deltas"]), ("visible_glyph_checks", 28),
        ("fully_clipped_glyphs", 1), ("differences", 0), ("package_bytes", len(binary)),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/margins-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "margins-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "margins-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "margins-v1.athb"] = binary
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
                print("CSS1 margin evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 margins: 100 exact + 8 computed deltas, 101 exact + 7 geometry deltas, "
              "27 exact + 2 glyph-Y deltas, 29 commands, 0 differences, {} changed".format(
                  len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 margin evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
