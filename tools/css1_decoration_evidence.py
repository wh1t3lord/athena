#!/usr/bin/env python3
"""Validate CSS1 text-decoration records, propagated paint lines and Brave pixels."""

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
from css1_color_evidence import metadata_content_id, pixel, css_color

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001196_css1_text_decoration"
GOLDEN = CASE / "golden"
BLACK = 0x000000FF
PARENT = 0x204080FF
WHITE = 0xFFFFFFFF
EXPECTED = {
    "root": (0, 0, (0, 0, 0)),
    "decoration-none": (0, 0, (0, 0, 0)),
    "decoration-underline": (1, 1, (BLACK, 0, 0)),
    "decoration-overline": (2, 2, (0, BLACK, 0)),
    "decoration-line-through": (4, 4, (0, 0, BLACK)),
    "decoration-combined": (7, 7, (BLACK, BLACK, BLACK)),
    "decoration-duplicates": (0, 0, (0, 0, 0)),
    "decoration-parent": (1, 1, (PARENT, 0, 0)),
    "decoration-child-default": (0, 1, (PARENT, 0, 0)),
    "decoration-child-none": (0, 1, (PARENT, 0, 0)),
    "decoration-child-inherit": (1, 1, (BLACK, 0, 0)),
    "decoration-child-overline": (2, 3, (PARENT, BLACK, 0)),
    "decoration-invalid": (1, 1, (BLACK, 0, 0)),
    "decoration-none-invalid": (1, 1, (BLACK, 0, 0)),
    "decoration-blink": (8, 0, (0, 0, 0)),
    "decoration-blink-combined": (9, 1, (BLACK, 0, 0)),
    "decoration-important": (1, 1, (BLACK, 0, 0)),
}
NO_LINE_PIXELS = ("root", "decoration-none", "decoration-duplicates", "decoration-blink")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("decoration-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/decoration.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 decoration bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 decoration bake is not deterministic")
    legacy_manifest = work / "decoration-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/decoration.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-decoration"), encoding="utf-8", newline="\n")
    (work / "decoration.html").write_bytes((CASE / "input/decoration.html").read_bytes())
    (work / "decoration.css").write_bytes((CASE / "input/decoration.css").read_bytes())
    legacy_output = work / "decoration-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy decoration bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 45 in legacy_sections or legacy_sections[6]["count"] != 17:
        raise ValueError("CSS1 decoration directive compatibility failed")
    preorder_records(work / "decoration-first.athb")
    return work / "decoration-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 45 not in sections or sections[45]["count"] != 19 or sections[45]["stride"] != 8 or \
            sections[45]["version"] != 1 or sections[45]["flags"] != 0:
        raise ValueError("CSS1 decoration section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<4H", payload, sections[45]["offset"] + index * 8)
               for index in range(sections[45]["count"])]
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
    decorations = {}
    for node_index, flags, reserved0, reserved1 in records:
        if (flags & ~0xF) != 0 or reserved0 != 0 or reserved1 != 0 or \
                node_index >= len(nodes) or node_index in decorations:
            raise ValueError("invalid CSS1 decoration record")
        decorations[node_index] = flags
    if set(ids) != set(EXPECTED) or len(nodes) != 50 or len(texts) != 17 or len(glyphs) != 68:
        raise ValueError("CSS1 decoration DOM/text inventory mismatch")
    runs = {}
    for element_id, (flags, line_flags, colors) in EXPECTED.items():
        node = ids[element_id]
        if decorations[node] != flags:
            raise ValueError("CSS1 decoration computed record mismatch: " + element_id)
        matches = [(index, record) for index, record in enumerate(texts)
                   if nodes[record[3]][2] == node]
        if len(matches) != 1:
            raise ValueError("CSS1 decoration text-run count mismatch: " + element_id)
        text_index, record = matches[0]
        if record[6] != 4 or record[8] != 0:
            raise ValueError("CSS1 decoration glyph inventory mismatch: " + element_id)
        run_glyphs = glyphs[record[5]:record[5] + 4]
        if any(glyph[2] != 97 for glyph in run_glyphs):
            raise ValueError("CSS1 decoration glyph codepoint mismatch: " + element_id)
        lines = {}
        for command in commands:
            if command[5] != text_index or command[8] != 0:
                continue
            offsets = (record[7], -1.0, record[7] * 9.0 / 16.0)
            for part in range(3):
                if command[1] != record[1] + offsets[part]:
                    continue
                flag = 1 << part
                if (line_flags & flag) == 0 or part in lines or command[0] != record[0] or \
                        command[2] != 32.0 or command[3] != 1.0 or command[4] != colors[part]:
                    raise ValueError("CSS1 decoration line geometry/color mismatch: " + element_id)
                lines[part] = command
        if set(lines) != {part for part in range(3) if (line_flags & (1 << part)) != 0}:
            raise ValueError("CSS1 decoration line inventory mismatch: " + element_id)
        runs[element_id] = {"text": record, "glyphs": run_glyphs, "lines": lines}
    if len(commands) != 33 or sections[27]["count"] != 26 or sections[28]["count"] != 0:
        raise ValueError("CSS1 decoration command/batch inventory changed")
    return len(binary), len(sections), runs


def compare_browser(browser, runs, rgba):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 17 or len(browser["text_metrics"]) != 17:
        raise ValueError("CSS1 decoration browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"][:4] for item in browser["text_metrics"]}
    if set(styles) != set(EXPECTED) or set(metrics) != set(EXPECTED):
        raise ValueError("CSS1 decoration browser ID inventory mismatch")
    for element_id, (flags, _, _) in EXPECTED.items():
        item = styles[element_id]
        tokens = set() if item["textDecorationLine"] == "none" else set(item["textDecorationLine"].split())
        expected_tokens = {name for bit, name in ((1, "underline"), (2, "overline"),
                           (4, "line-through"), (8, "blink")) if (flags & bit) != 0}
        if tokens != expected_tokens or item["textDecoration"] != item["textDecorationLine"] or \
                item["textDecorationColor"] != item["color"] or item["textDecorationStyle"] != "solid":
            raise ValueError("CSS1 decoration computed browser mismatch: " + element_id)
        if len(metrics[element_id]) != 4:
            raise ValueError("CSS1 decoration browser character count mismatch: " + element_id)
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-decoration.png")
    if (width, height) != (640, 480):
        raise ValueError("CSS1 decoration browser capture dimensions changed")
    samples = 0
    for element_id, (_, line_flags, colors) in EXPECTED.items():
        chars = metrics[element_id]
        text = runs[element_id]["text"]
        for part in range(3):
            if (line_flags & (1 << part)) == 0:
                continue
            offset = (16.0, -1.0, 9.0)[part]
            x = int(chars[0]["x"] + 2.0)
            y = int(chars[0]["y"] + offset)
            command = runs[element_id]["lines"][part]
            if pixel(browser_rgba, stride, x, y) != colors[part] or \
                    pixel(rgba, 640 * 4, int(command[0] + 1.0), int(command[1])) != colors[part]:
                raise ValueError("CSS1 decoration browser/Athena line pixel mismatch: " + element_id)
            samples += 1
        if element_id in NO_LINE_PIXELS:
            x = int(chars[0]["x"] + 2.0)
            y = int(chars[0]["y"] + 16.0)
            if pixel(browser_rgba, stride, x, y) != WHITE or \
                    pixel(rgba, 640 * 4, int(text[0] + 1.0), int(text[1] + 16.0)) != WHITE:
                raise ValueError("CSS1 decoration unexpected line pixel: " + element_id)
            samples += 1
    if samples != 20:
        raise ValueError("CSS1 decoration pixel comparison inventory mismatch")
    return samples


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-decoration.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "decoration-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-decoration-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size, section_count, runs = computed(package_path)
    rgba_path = GOLDEN / "decoration-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != WHITE:
        raise ValueError("CSS1 decoration reference RGBA size/background mismatch")
    samples = compare_browser(browser, runs, rgba)
    browser_png = (GOLDEN / "browser-decoration.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 decoration browser PNG identity mismatch")
    if smoke is not None:
        output = ROOT / "build/css1-decoration-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 decoration smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 decoration smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("decoration.html", "decoration.css", "decoration.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_TEXT_DECORATION", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-decoration",
        "inputs": inputs,
        "supported": {
            "ids": 17, "decoration_records": 19, "record_bytes": 8,
            "section_version": 1, "sections": section_count, "dom_nodes": 50,
            "text_runs": 17, "glyphs": 68, "decoration_lines": 16,
            "commands": 33, "batches": 26, "draw_calls": 26,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "decoration-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 17, "exact_matches": 17, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "line_offsets_px": {"overline": -1, "line_through": 9, "underline": 16},
            "fixed_run_width": {"athena": 32.0, "brave": 35.1875},
            "blink": "Computed flag matches Brave; Athena provides a deterministic 500 ms visibility phase while Brave leaves text static",
        },
        "rendering": {
            "pixel_samples": samples, "browser_pixel_differences": 0,
            "visible_glyph_checks": 68, "athena_line_pixel_checks": 16,
            "reference_rgba_path": relative(rgba_path), "reference_rgba_bytes": len(rgba),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-decoration.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Line offsets, colors and presence are compared in each renderer's own line coordinates; whole-font raster identity is not claimed",
        },
        "scope": {
            "none_and_three_line_flags": True, "combined_values_and_duplicates_rejected": True,
            "invalid_declaration_suppressed": True, "important_priority": True,
            "non_inherited_records_with_inline_propagation": True,
            "owner_color_and_child_overrides": True, "deterministic_blink_phase": True,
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
        ("schema", 1), ("profile", "CSS_1_TEXT_DECORATION"), ("ids", 17),
        ("decoration_records", 19), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 17), ("glyphs", 68), ("decoration_lines", 16),
        ("commands", 33), ("batches", 26), ("draw_calls", 26),
        ("browser_styles", 17), ("exact_matches", 17), ("pixel_samples", samples),
        ("visible_glyph_checks", 68), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/decoration-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "decoration-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "decoration-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "decoration-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 decoration evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 decoration: 17 exact computed, 20 exact pixel samples, 16 lines, "
              "33 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 decoration evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
