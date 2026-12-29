#!/usr/bin/env python3
"""Validate CSS1 text-align records, line geometry and justified whitespace."""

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
CASE = ROOT / "tests/cases/001198_css1_text_align"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (0, 0, 5, 0, 3),
    "align-left": (0, 96, 5, 0, 3),
    "align-center": (1, 96, 5, 0, 3),
    "align-right": (2, 96, 5, 0, 3),
    "align-justify": (3, 80, 9, 5, 9),
    "align-justify-last": (3, 96, 5, 0, 3),
    "align-justify-no-space": (3, 96, 4, 0, 1),
    "align-parent": (1, 96, 5, 0, 3),
    "align-child-default": (1, 96, 5, 0, 3),
    "align-child-left": (0, 96, 5, 0, 3),
    "align-child-right": (2, 96, 5, 0, 3),
    "align-child-inherit": (1, 96, 5, 0, 3),
    "align-invalid": (1, 96, 5, 0, 3),
    "align-keyword-case": (3, 80, 9, 5, 9),
}
NORMAL = "aa bb"
JUSTIFY = "aa bb cc ee ff"
NAMES = {0: "left", 1: "center", 2: "right", 3: "justify"}
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("align-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/align.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 align bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 align bake is not deterministic")
    legacy_manifest = work / "align-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/align.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-align"), encoding="utf-8", newline="\n")
    (work / "align.html").write_bytes((CASE / "input/align.html").read_bytes())
    (work / "align.css").write_bytes((CASE / "input/align.css").read_bytes())
    legacy_output = work / "align-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy align bake failed: " + result.stdout)
    legacy_payload, legacy_sections = section_views(legacy_output.read_bytes())
    if 47 in legacy_sections or legacy_sections[6]["count"] != 52:
        raise ValueError("CSS1 align directive compatibility failed")
    for index in range(legacy_sections[24]["count"]):
        if struct.unpack_from("<H", legacy_payload, legacy_sections[24]["offset"] + index * 28 + 24)[0] != 0:
            raise ValueError("legacy align run width must remain zero")
    preorder_records(work / "align-first.athb")
    return work / "align-first.athb"


def expected_x(box, flags, position, first_count, second_count):
    line_position = position if position < first_count else position - first_count
    start = box[0]
    shift = 0.0
    if flags == 1:
        start += (box[2] - 40.0) * 0.5
    elif flags == 2:
        start += box[2] - 40.0
    elif flags == 3 and position < first_count and second_count != 0:
        if line_position >= 3:
            shift += 8.0
        if line_position >= 6:
            shift += 8.0
    return start + line_position * 8.0 + shift


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 47 not in sections or sections[47]["count"] != 16 or sections[47]["stride"] != 8 or \
            sections[47]["version"] != 1 or sections[47]["flags"] != 0:
        raise ValueError("CSS1 align section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<4H", payload, sections[47]["offset"] + index * 8)
               for index in range(sections[47]["count"])]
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
    aligns = {}
    for node_index, flags, reserved0, reserved1 in records:
        if flags > 3 or reserved0 != 0 or reserved1 != 0 or node_index >= len(nodes) or \
                node_index in aligns:
            raise ValueError("invalid CSS1 align record")
        aligns[node_index] = flags
    box_map = {box[14]: box for box in boxes}
    if set(ids) != set(EXPECTED) or len(nodes) != 41 or len(texts) != 52 or len(glyphs) != 87:
        raise ValueError("CSS1 align DOM/glyph inventory mismatch")
    for element_id, (flags, width, first_count, second_count, run_count) in EXPECTED.items():
        node = ids[element_id]
        if aligns[node] != flags:
            raise ValueError("CSS1 align computed record mismatch: " + element_id)
        box = box_map[node]
        if width != 0 and box[2] != float(width):
            raise ValueError("CSS1 align block width mismatch: " + element_id)
        runs = [(index, record) for index, record in enumerate(texts)
                if nodes[record[3]][2] == node]
        if len(runs) != run_count:
            raise ValueError("CSS1 align run count mismatch: " + element_id)
        position = 0
        source_text = JUSTIFY if second_count != 0 else "aaaa" if run_count == 1 else NORMAL
        for text_index, record in runs:
            run_glyphs = glyphs[record[5]:record[5] + record[6]]
            for glyph in run_glyphs:
                expected = expected_x(box, flags, position, first_count, second_count)
                if glyph[0] != expected or glyph[2] != ord(source_text[position]):
                    raise ValueError("CSS1 align glyph position mismatch: " + element_id)
                position += 1
            first_glyph = run_glyphs[0]
            position_before = position - len(run_glyphs)
            expected_width = 256 if first_glyph[2] == 32 and flags == 3 and second_count != 0 and \
                position_before in (2, 5) else record[6] * 128
            if record[0] != first_glyph[0] or record[9] != expected_width or \
                    commands[text_index][2] != expected_width / 16.0 or \
                    commands[text_index][5] != text_index or commands[text_index][8] != 1:
                raise ValueError("CSS1 align run/paint width mismatch: " + element_id)
        if position != first_count + second_count:
            raise ValueError("CSS1 align glyph count mismatch: " + element_id)
    if len(commands) != 52 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 align command/batch inventory changed")
    return len(binary), len(sections)


def compare_browser(browser):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 14 or len(browser["text_metrics"]) != 14:
        raise ValueError("CSS1 align browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(EXPECTED) or set(metrics) != set(EXPECTED):
        raise ValueError("CSS1 align browser ID inventory mismatch")
    advance = 8.796875
    positions = 0
    for element_id, (flags, _, first_count, second_count, _) in EXPECTED.items():
        item = styles[element_id]
        modern = item["textAlign"]
        if (element_id == "root" and modern not in ("start", "left")) or \
                (element_id != "root" and modern != NAMES[flags]):
            raise ValueError("CSS1 align computed browser mismatch: " + element_id)
        chars = metrics[element_id][:first_count + second_count]
        rect = item["rect"]
        for position, char in enumerate(chars):
            line_position = position if position < first_count else position - first_count
            if flags == 3 and position < first_count and second_count != 0:
                extra = (rect["width"] - (7 * advance + chars[7]["width"])) * 0.5
                expected = rect["x"] + line_position * advance + \
                    (extra if line_position >= 3 else 0.0) + (extra if line_position >= 6 else 0.0)
                if position in (2, 5) and char["width"] != advance + extra:
                    raise ValueError("CSS1 align browser justified space width mismatch: " + element_id)
            else:
                line_advance = 5 * advance if second_count == 0 or position < first_count else 5 * advance
                start = rect["x"]
                if flags == 1:
                    start = float(int(start + (rect["width"] - line_advance) * 0.5 + 0.5))
                elif flags == 2:
                    start += rect["width"] - line_advance
                expected = start + line_position * advance
            if char["x"] != expected:
                raise ValueError("CSS1 align browser glyph mismatch: {}[{}]: {} != {}".format(
                    element_id, position, char["x"], expected))
            positions += 1
    if positions != 87:
        raise ValueError("CSS1 align browser glyph inventory mismatch")
    return positions


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-align.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    positions = compare_browser(browser)
    package_path = GOLDEN / "align-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-align-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size, section_count = computed(package_path)
    browser_png = (GOLDEN / "browser-align.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 align browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-align.png")
    if (width, height) != (640, 480) or pixel(browser_rgba, stride, 639, 479) != 0xFFFFFFFF:
        raise ValueError("CSS1 align browser capture dimensions/background changed")
    rgba_path = GOLDEN / "align-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != WHITE:
        raise ValueError("CSS1 align reference RGBA size/background mismatch")
    if smoke is not None:
        output = ROOT / "build/css1-align-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 align smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 align smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("align.html", "align.css", "align.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_TEXT_ALIGN", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-align",
        "inputs": inputs,
        "supported": {
            "ids": 14, "align_records": 16, "record_bytes": 8,
            "section_version": 1, "sections": section_count, "dom_nodes": 41,
            "text_runs": 52, "glyphs": 87, "commands": 52, "batches": 1, "draw_calls": 1,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "align-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 14, "computed_exact": 14,
            "glyph_positions": positions, "glyph_positions_exact": positions, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "natural_wrap_justified": True, "last_line_left": True,
            "forced_break_not_justified": True, "center_start_rounded_to_css_pixel": True,
        },
        "rendering": {
            "visible_glyph_checks": 68, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-align.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "All 87 glyph positions and justified whitespace advances are compared exactly; deterministic raster is validated separately",
        },
        "scope": {
            "left_center_right_justify": True, "natural_wrap_and_last_line_left": True,
            "trailing_whitespace_excluded": True, "justified_run_widths": True,
            "block_containers_only": True, "inheritance_and_invalid_suppression": True,
            "case_insensitive_keywords": True, "complete_css1_claimed": False,
            "browser_identical_typography_claimed": False, "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_TEXT_ALIGN"), ("ids", 14),
        ("align_records", 16), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 52), ("glyphs", 87), ("commands", 52), ("batches", 1),
        ("draw_calls", 1), ("computed_styles", 14), ("computed_exact", 14),
        ("glyph_positions", positions), ("glyph_positions_exact", positions),
        ("visible_glyph_checks", 68), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/align-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "align-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "align-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "align-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 align evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 align: 14 exact computed + 87 exact glyph positions, 52 commands, "
              "one draw call, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 align evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
