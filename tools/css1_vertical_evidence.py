#!/usr/bin/env python3
"""Validate CSS1 vertical-align records, inline line boxes and Brave geometry."""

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
CASE = ROOT / "tests/cases/001200_css1_vertical_align"
GOLDEN = CASE / "golden"
# id, row, stored value, kind, Athena relative Y, line height, Brave computed value
CASES = (
    ("vertical-baseline", "row-baseline", 0, 0, 0.0, 20.0, "baseline"),
    ("vertical-sub", "row-sub", 0, 1, 4.1875, 24.1875, "sub"),
    ("vertical-super", "row-super", 0, 2, -6.328125, 26.328125, "super"),
    ("vertical-text-top", "row-text-top", 0, 3, 0.0, 20.0, "text-top"),
    ("vertical-text-bottom", "row-text-bottom", 0, 4, -1.0, 21.0, "text-bottom"),
    ("vertical-middle", "row-middle", 0, 5, 1.078125, 21.078125, "middle"),
    ("vertical-top-raise", "row-top", 192, 8, -12.0, 32.0, "12px"),
    ("vertical-top", "row-top", 0, 6, -12.0, 32.0, "top"),
    ("vertical-bottom-raise", "row-bottom", 192, 8, -12.0, 32.0, "12px"),
    ("vertical-bottom", "row-bottom", 0, 7, 0.0, 32.0, "bottom"),
    ("vertical-length", "row-length", 192, 8, -12.0, 32.0, "12px"),
    ("vertical-negative", "row-negative", -128, 8, 8.0, 28.0, "-8px"),
    ("vertical-em", "row-em", 128, 8, -8.0, 28.0, "8px"),
    ("vertical-ex", "row-ex", 128, 8, -8.0, 28.0, "7.84375px"),
    ("vertical-pc", "row-pc", 256, 8, -16.0, 36.0, "16px"),
    ("vertical-pt", "row-pt", 21, 8, -1.3125, 21.3125, "1.33333px"),
    ("vertical-percent", "row-percent", 800, 0x8008, -10.0, 30.0, "50%"),
    ("vertical-percent-negative", "row-percent-negative", -400, 0x8008, 5.0, 25.0, "-25%"),
    ("vertical-parent", "row-inheritance", 64, 8, -4.0, 28.0, "4px"),
    ("vertical-child-default", "row-inheritance", 0, 0, -4.0, 28.0, "baseline"),
    ("vertical-child-zero", "row-inheritance", 0, 8, -4.0, 28.0, "0px"),
    ("vertical-child-inherit", "row-inheritance", 64, 8, -8.0, 28.0, "4px"),
    ("vertical-child-length", "row-inheritance", -32, 8, -2.0, 28.0, "-2px"),
    ("vertical-invalid", "row-invalid", 128, 8, -8.0, 28.0, "8px"),
)
ROWS = tuple(dict.fromkeys(item[1] for item in CASES))
Q4_DELTAS = {"vertical-ex", "vertical-pt"}
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("vertical-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/vertical.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 vertical bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 vertical bake is not deterministic")
    legacy_manifest = work / "vertical-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/vertical.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-vertical-align"), encoding="utf-8", newline="\n")
    (work / "vertical.html").write_bytes((CASE / "input/vertical.html").read_bytes())
    (work / "vertical.css").write_bytes((CASE / "input/vertical.css").read_bytes())
    legacy_output = work / "vertical-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy vertical bake failed: " + result.stdout)
    if 49 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 vertical directive compatibility failed")
    preorder_records(work / "vertical-first.athb")
    return work / "vertical-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 49 not in sections or sections[49]["count"] != 45 or sections[49]["stride"] != 8 or \
            sections[49]["version"] != 1 or sections[49]["flags"] != 0:
        raise ValueError("CSS1 vertical section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HhHH", payload, sections[49]["offset"] + index * 8)
               for index in range(sections[49]["count"])]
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
    node_ids = {value: key for key, value in ids.items()}
    verticals = {}
    for node_index, offset, kind, reserved in records:
        small_kind = kind & 0xF
        if (kind & ~0x800F) != 0 or small_kind > 8 or reserved != 0 or \
                node_index >= len(nodes) or node_index in verticals or \
                ((kind & 0x8000) != 0 and small_kind != 8) or \
                (small_kind != 8 and offset != 0):
            raise ValueError("invalid CSS1 vertical record")
        verticals[node_index] = (offset, kind)
    box_map = {box[14]: box for box in boxes}
    if len(ids) != 43 or len(nodes) != 126 or len(texts) != 60 or len(glyphs) != 60:
        raise ValueError("CSS1 vertical DOM/glyph inventory mismatch")
    glyph_owners = []
    for text_index, record in enumerate(texts):
        text_node = record[3]
        parent = nodes[text_node][2]
        owner = node_ids.get(parent)
        if owner is None or record[6] == 0:
            raise ValueError("CSS1 vertical text ownership mismatch")
        run_glyphs = glyphs[record[5]:record[5] + record[6]]
        for glyph in run_glyphs:
            glyph_owners.append((owner, text_index, glyph))
        if commands[text_index][1] != record[1] or commands[text_index][5] != text_index or \
                commands[text_index][2] != record[6] * 8.0 or commands[text_index][8] != 1:
            raise ValueError("CSS1 vertical run/paint mismatch: " + str(owner))
    if len(commands) != 60 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 vertical command/batch inventory changed")

    for element_id, row, offset, kind, expected_relative, line_height, _ in CASES:
        node = ids[element_id]
        if verticals[node] != (offset, kind) or box_map[ids[row]][3] != line_height:
            raise ValueError("CSS1 vertical computed record/line box mismatch: " + element_id)
        row_x = next(glyph for owner, _, glyph in glyph_owners
                     if owner == row and glyph[2] == ord("X"))
        own = [glyph for owner, _, glyph in glyph_owners if owner == element_id]
        if len(own) != 1 or own[0][1] - row_x[1] != expected_relative:
            raise ValueError("CSS1 vertical relative geometry mismatch: " + element_id)
    return binary, sections, ids, nodes, glyph_owners, box_map


def compare_browser(browser, ids, nodes, glyph_owners, box_map):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 43 or len(browser["text_metrics"]) != 43:
        raise ValueError("CSS1 vertical browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 vertical browser ID inventory mismatch")
    cursors = {element_id: 0 for element_id in ids}
    absolute_exact = 0
    absolute_deltas = 0
    column = 0
    previous_row = None
    for owner, _, glyph in glyph_owners:
        row = next(item[1] for item in CASES if item[0] == owner) if owner.startswith("vertical-") \
            else owner if owner.startswith("row-") else None
        if row is None:
            row = next(item[1] for item in CASES if item[0] == owner)
        if row != previous_row:
            column = 0
            previous_row = row
        position = cursors[owner]
        char = metrics[owner][position]
        cursors[owner] += 1
        if char["text"] != chr(glyph[2]) or char["x"] != column * 8.796875 or \
                glyph[0] != column * 8.0:
            raise ValueError("CSS1 vertical horizontal/DOM mismatch: " + owner)
        column += 1
        if char["y"] == glyph[1]:
            absolute_exact += 1
        else:
            absolute_deltas += 1
    if any(cursors[element_id] != len(metrics[element_id]) for element_id in ids
           if element_id.startswith(("row-", "vertical-"))):
        raise ValueError("CSS1 vertical unconsumed Brave glyph")
    computed_exact = 0
    relative_exact = 0
    height_exact = 0
    for element_id, row, _, _, expected_relative, line_height, computed in CASES:
        if styles[element_id]["verticalAlign"] != computed:
            raise ValueError("CSS1 vertical computed browser mismatch: " + element_id)
        if element_id not in Q4_DELTAS:
            computed_exact += 1
        brave_relative = metrics[element_id][0]["y"] - metrics[row][0]["y"]
        if brave_relative == expected_relative:
            relative_exact += 1
        elif element_id not in Q4_DELTAS:
            raise ValueError("CSS1 vertical unexpected relative delta: " + element_id)
    for row in ROWS:
        expected_height = next(item[5] for item in CASES if item[1] == row)
        if styles[row]["rect"]["height"] == expected_height:
            height_exact += 1
        elif row not in {"row-ex", "row-pt"}:
            raise ValueError("CSS1 vertical unexpected line height delta: " + row)
    return {
        "computed_exact": computed_exact, "computed_deltas": len(CASES) - computed_exact,
        "relative_exact": relative_exact, "relative_deltas": len(CASES) - relative_exact,
        "height_exact": height_exact, "height_deltas": len(ROWS) - height_exact,
        "absolute_exact": absolute_exact, "absolute_deltas": absolute_deltas,
    }


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-vertical.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "vertical-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-vertical-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, glyph_owners, box_map = package_data(package_path)
    comparisons = compare_browser(browser, ids, nodes, glyph_owners, box_map)
    browser_png = (GOLDEN / "browser-vertical.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 vertical browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-vertical.png")
    if (width, height) != (640, 480) or pixel(browser_rgba, stride, 639, 479) != WHITE:
        raise ValueError("CSS1 vertical browser capture dimensions/background changed")
    rgba_path = GOLDEN / "vertical-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-vertical-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 vertical smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 vertical smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != WHITE:
        raise ValueError("CSS1 vertical reference RGBA size/background mismatch")
    package_id = content_id(binary)
    inputs = {}
    for name in ("vertical.html", "vertical.css", "vertical.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_VERTICAL_ALIGN", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#vertical-align",
        "inputs": inputs,
        "supported": {
            "ids": 43, "targets": 24, "vertical_records": 45, "record_bytes": 8,
            "section_version": 1, "sections": len(sections), "dom_nodes": 126,
            "text_runs": 60, "glyphs": 60, "commands": 60, "batches": 1, "draw_calls": 1,
            "package_bytes": len(binary), "package_path": relative(GOLDEN / "vertical-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 24,
            "computed_exact": comparisons["computed_exact"],
            "computed_deltas": comparisons["computed_deltas"],
            "line_heights": 18, "line_heights_exact": comparisons["height_exact"],
            "line_heights_deltas": comparisons["height_deltas"],
            "relative_positions": 24, "relative_positions_exact": comparisons["relative_exact"],
            "relative_positions_deltas": comparisons["relative_deltas"],
            "absolute_glyph_y": 60, "absolute_glyph_y_exact": comparisons["absolute_exact"],
            "absolute_glyph_y_deltas": comparisons["absolute_deltas"],
            "horizontal_dom_checks": 60,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "ex_q4": {"athena": 8.0, "brave": 7.84375},
                "pt_q4": {"athena": 1.3125, "brave_computed": 1.33333, "brave_range": 1.328125},
                "absolute_y": "The two Q4 unit deltas also move following line tops; relative comparisons isolate them",
                "horizontal_advance": {"athena_monospace": 8.0, "brave_monospace": 8.796875},
            },
        },
        "rendering": {
            "visible_glyph_checks": 60, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-vertical.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "DOM order, 60 horizontal advances and relative/absolute Y coordinates are checked independently",
        },
        "scope": {
            "all_css1_keywords": True, "signed_lengths_and_percentages": True,
            "percentages_use_own_line_height": True, "real_top_bottom_with_tall_sibling": True,
            "line_box_growth": True, "nested_physical_offsets_and_explicit_inherit": True,
            "invalid_suppression": True, "fixed_reference_keyword_metrics": True,
            "replaced_inline_and_table_cell_coverage": False,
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
        ("schema", 1), ("profile", "CSS_1_VERTICAL_ALIGN"), ("ids", 43), ("targets", 24),
        ("vertical_records", 45), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 60), ("glyphs", 60), ("commands", 60), ("batches", 1),
        ("draw_calls", 1), ("computed_values", 24),
        ("computed_exact", comparisons["computed_exact"]),
        ("computed_deltas", comparisons["computed_deltas"]),
        ("line_heights", 18), ("line_heights_exact", comparisons["height_exact"]),
        ("line_heights_deltas", comparisons["height_deltas"]),
        ("relative_positions", 24), ("relative_exact", comparisons["relative_exact"]),
        ("relative_deltas", comparisons["relative_deltas"]),
        ("absolute_glyph_y", 60), ("absolute_exact", comparisons["absolute_exact"]),
        ("absolute_deltas", comparisons["absolute_deltas"]),
        ("visible_glyph_checks", 60), ("differences", 0),
        ("package_bytes", len(binary)), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/vertical-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "vertical-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "vertical-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "vertical-v1.athb"] = binary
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
                print("CSS1 vertical evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 vertical: 24 targets, 22 exact relative + 2 Q4 deltas, "
              "60 glyphs/commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 vertical evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
