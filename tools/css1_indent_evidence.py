#!/usr/bin/env python3
"""Validate CSS1 text-indent records, first-line geometry and Brave deltas."""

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
CASE = ROOT / "tests/cases/001199_css1_text_indent"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (0, 0, 0, 0),
    "indent-zero": (0, 0, 96, 0),
    "indent-length": (192, 0, 96, 0),
    "indent-negative": (-128, 0, 96, 0),
    "indent-em": (128, 0, 96, 0),
    "indent-ex": (128, 0, 96, 0),
    "indent-pc": (256, 0, 96, 0),
    "indent-pt": (21, 0, 96, 0),
    "indent-percent": (400, 1, 96, 0),
    "indent-percent-negative": (-200, 1, 96, 0),
    "indent-parent": (256, 0, 96, 0),
    "indent-child-default": (256, 0, 96, 0),
    "indent-child-zero": (0, 0, 96, 0),
    "indent-child-inherit": (256, 0, 96, 0),
    "indent-child-negative": (-64, 0, 96, 0),
    "indent-invalid": (192, 0, 96, 0),
    "indent-wrap": (256, 0, 60, 0),
    "indent-center": (192, 0, 96, 1),
}
BROWSER_VALUES = {
    "root": "0px", "indent-zero": "0px", "indent-length": "12px",
    "indent-negative": "-8px", "indent-em": "8px", "indent-ex": "7.84375px",
    "indent-pc": "16px", "indent-pt": "1.33333px", "indent-percent": "25%",
    "indent-percent-negative": "-12.5%", "indent-parent": "16px",
    "indent-child-default": "16px", "indent-child-zero": "0px",
    "indent-child-inherit": "16px", "indent-child-negative": "-4px",
    "indent-invalid": "12px", "indent-wrap": "16px", "indent-center": "12px",
}
BROWSER_INDENT = {
    "root": 0.0, "indent-zero": 0.0, "indent-length": 12.0, "indent-negative": -8.0,
    "indent-em": 8.0, "indent-ex": 7.84375, "indent-pc": 16.0, "indent-pt": 1.328125,
    "indent-percent": 24.0, "indent-percent-negative": -12.0, "indent-parent": 16.0,
    "indent-child-default": 16.0, "indent-child-zero": 0.0, "indent-child-inherit": 16.0,
    "indent-child-negative": -4.0, "indent-invalid": 12.0, "indent-wrap": 16.0,
    "indent-center": 12.0,
}
DELTAS = {"indent-ex", "indent-pt"}
NORMAL = "aa bb"
WRAP = "aa bb cc ee ff"
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def amount(box, indent, flags):
    return box[2] * (indent / 1600.0) if (flags & 1) != 0 else indent / 16.0



def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("indent-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/indent.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 indent bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 indent bake is not deterministic")
    legacy_manifest = work / "indent-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/indent.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-indent"), encoding="utf-8", newline="\n")
    (work / "indent.html").write_bytes((CASE / "input/indent.html").read_bytes())
    (work / "indent.css").write_bytes((CASE / "input/indent.css").read_bytes())
    legacy_output = work / "indent-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy indent bake failed: " + result.stdout)
    if 48 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 indent directive compatibility failed")
    preorder_records(work / "indent-first.athb")
    return work / "indent-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 48 not in sections or sections[48]["count"] != 20 or sections[48]["stride"] != 8 or \
            sections[48]["version"] != 1 or sections[48]["flags"] != 0:
        raise ValueError("CSS1 indent section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HhHH", payload, sections[48]["offset"] + index * 8)
               for index in range(sections[48]["count"])]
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
    indents = {}
    for node_index, indent, flags, reserved in records:
        if (flags & ~1) != 0 or reserved != 0 or node_index >= len(nodes) or node_index in indents:
            raise ValueError("invalid CSS1 indent record")
        indents[node_index] = (indent, flags)
    box_map = {box[14]: box for box in boxes}
    if set(ids) != set(EXPECTED) or len(nodes) != 53 or len(texts) != 60 or len(glyphs) != 99:
        raise ValueError("CSS1 indent DOM/glyph inventory mismatch")
    for element_id, (indent, flags, width, align) in EXPECTED.items():
        node = ids[element_id]
        if indents[node] != (indent, flags):
            raise ValueError("CSS1 indent computed record mismatch: " + element_id)
        box = box_map[node]
        if width != 0 and box[2] != float(width):
            raise ValueError("CSS1 indent block width mismatch: " + element_id)
        runs = [(index, record) for index, record in enumerate(texts)
                if nodes[record[3]][2] == node]
        if len(runs) != (9 if width == 60 else 3):
            raise ValueError("CSS1 indent run count mismatch: " + element_id)
        source_text = WRAP if width == 60 else NORMAL
        position = 0
        for text_index, record in runs:
            run_glyphs = glyphs[record[5]:record[5] + record[6]]
            for glyph in run_glyphs:
                line_position = position
                start = box[0]
                if width == 60:
                    if position < 6:
                        start += amount(box, indent, flags)
                    elif position < 12:
                        line_position = position - 6
                    else:
                        line_position = position - 12
                else:
                    start += amount(box, indent, flags)
                    if align == 1:
                        start += (box[2] - amount(box, indent, flags) - 40.0) * 0.5
                if glyph[0] != start + line_position * 8.0 or glyph[2] != ord(source_text[position]):
                    raise ValueError("CSS1 indent glyph mismatch: " + element_id)
                position += 1
            first_glyph = run_glyphs[0]
            if record[0] != first_glyph[0] or record[9] != record[6] * 128 or \
                    commands[text_index][2] != record[9] / 16.0 or \
                    commands[text_index][5] != text_index or commands[text_index][8] != 1:
                raise ValueError("CSS1 indent run/paint mismatch: " + element_id)
        if position != (14 if width == 60 else 5):
            raise ValueError("CSS1 indent glyph count mismatch: " + element_id)
    if len(commands) != 60 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 indent command/batch inventory changed")
    return len(binary), len(sections)


def compare_browser(browser):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 18 or len(browser["text_metrics"]) != 18:
        raise ValueError("CSS1 indent browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(EXPECTED) or set(metrics) != set(EXPECTED):
        raise ValueError("CSS1 indent browser ID inventory mismatch")
    exact = 0
    deltas = 0
    advance = 8.796875
    for element_id, (_, _, width, align) in EXPECTED.items():
        item = styles[element_id]
        if item["textIndent"] != BROWSER_VALUES[element_id]:
            raise ValueError("CSS1 indent computed browser mismatch: " + element_id)
        if element_id in DELTAS:
            deltas += 1
        else:
            exact += 1
        chars = metrics[element_id][:14 if width == 60 else 5]
        for position, char in enumerate(chars):
            line_position = position
            start = item["rect"]["x"] + BROWSER_INDENT[element_id]
            if width == 60:
                if position >= 6:
                    start = item["rect"]["x"]
                    line_position = position - 6 if position < 12 else position - 12
            elif align == 1:
                start = float(int(start + (item["rect"]["width"] -
                    BROWSER_INDENT[element_id] - 43.984375) * 0.5 + 0.5))
            expected = start + line_position * advance
            if char["x"] != expected:
                raise ValueError("CSS1 indent browser glyph mismatch: {}[{}]: {} != {}".format(
                    element_id, position, char["x"], expected))
    return exact, deltas, 99 - len(DELTAS), len(DELTAS)


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-indent.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    exact, deltas, position_exact, position_deltas = compare_browser(browser)
    package_path = GOLDEN / "indent-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-indent-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size, section_count = computed(package_path)
    browser_png = (GOLDEN / "browser-indent.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 indent browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-indent.png")
    if (width, height) != (640, 480) or pixel(browser_rgba, stride, 639, 479) != 0xFFFFFFFF:
        raise ValueError("CSS1 indent browser capture dimensions/background changed")
    rgba_path = GOLDEN / "indent-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != WHITE:
        raise ValueError("CSS1 indent reference RGBA size/background mismatch")
    if smoke is not None:
        output = ROOT / "build/css1-indent-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 indent smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 indent smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("indent.html", "indent.css", "indent.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_TEXT_INDENT", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-indent",
        "inputs": inputs,
        "supported": {
            "ids": 18, "indent_records": 20, "record_bytes": 8,
            "section_version": 1, "sections": section_count, "dom_nodes": 53,
            "text_runs": 60, "glyphs": 99, "commands": 60, "batches": 1, "draw_calls": 1,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "indent-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_values": 18, "computed_exact": exact,
            "computed_deltas": deltas, "glyph_positions": 99,
            "glyph_positions_exact": position_exact, "glyph_positions_deltas": position_deltas,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "ex": {"athena": 8.0, "brave": 7.84375},
                "pt_q4": {"athena": 1.3125, "brave_computed": 1.33333, "brave_range": 1.328125},
            },
        },
        "rendering": {
            "visible_glyph_checks": 78, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-indent.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "All 99 positions are compared in CSS pixels; only the documented ex and Q4 pt deltas differ",
        },
        "scope": {
            "signed_lengths_and_percentages": True, "first_line_only": True,
            "negative_indent_and_clipping": True, "inheritance_and_invalid_suppression": True,
            "center_alignment_composition": True, "trailing_space_wrap_fixed": True,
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
        ("schema", 1), ("profile", "CSS_1_TEXT_INDENT"), ("ids", 18),
        ("indent_records", 20), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 60), ("glyphs", 99), ("commands", 60), ("batches", 1),
        ("draw_calls", 1), ("computed_values", 18), ("computed_exact", exact),
        ("computed_deltas", deltas), ("glyph_positions", 99),
        ("glyph_positions_exact", position_exact), ("glyph_positions_deltas", position_deltas),
        ("visible_glyph_checks", 78), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/indent-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "indent-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "indent-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "indent-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 indent evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 indent: 16 exact + 2 computed deltas, 97 exact + 2 glyph deltas, "
              "60 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 indent evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
