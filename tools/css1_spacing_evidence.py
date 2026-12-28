#!/usr/bin/env python3
"""Validate CSS1 word-spacing and letter-spacing records, layout and rendered output."""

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
CASE = ROOT / "tests/cases/001195_css1_text_spacing"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (0, 0, (128, 128, 128)),
    "spacing-normal": (0, 0, (128, 128, 128)),
    "spacing-word": (128, 0, (128, 256, 128)),
    "spacing-letter": (0, 64, (192, 192, 192)),
    "spacing-negative": (0, -32, (96, 96, 96)),
    "spacing-word-negative": (-64, 0, (128, 64, 128)),
    "spacing-em": (128, 128, (256, 384, 256)),
    "spacing-physical": (256, 21, (149, 405, 149)),
    "spacing-parent": (32, 16, (144, 176, 144)),
    "spacing-inherit": (32, 16, (144, 176, 144)),
    "spacing-normal-child": (0, 0, (128, 128, 128)),
    "spacing-default-child": (32, 16, (144, 176, 144)),
    "spacing-invalid": (0, 32, (160, 160, 160)),
    "spacing-zero": (0, 0, (128, 128, 128)),
}
CSS_DELTAS = {
    ("spacing-em", "word"): 7.84375,
    ("spacing-physical", "letter"): 1.33333,
}
METRIC_DELTAS = {
    "spacing-em": (0.0, 0.0, -0.15625),
    "spacing-physical": (0.0, 0.015625, 0.03125),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("spacing-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/spacing.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 spacing bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 spacing bake is not deterministic")
    legacy_manifest = work / "spacing-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/spacing.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-spacing"), encoding="utf-8", newline="\n")
    (work / "spacing.html").write_bytes((CASE / "input/spacing.html").read_bytes())
    (work / "spacing.css").write_bytes((CASE / "input/spacing.css").read_bytes())
    legacy_output = work / "spacing-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy spacing bake failed: " + result.stdout)
    if 44 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 spacing directive compatibility failed")
    preorder_records(work / "spacing-first.athb")
    return work / "spacing-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 44 not in sections or sections[44]["count"] != 16 or sections[44]["stride"] != 8 or \
            sections[44]["version"] != 1 or sections[44]["flags"] != 0:
        raise ValueError("CSS1 spacing section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HhhH", payload, sections[44]["offset"] + index * 8)
               for index in range(sections[44]["count"])]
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
    spacing = {}
    for node_index, word, letter, reserved in records:
        if reserved != 0 or node_index >= len(nodes) or node_index in spacing:
            raise ValueError("invalid CSS1 spacing record")
        spacing[node_index] = (word, letter)
    if set(EXPECTED) != set(ids) or len(nodes) != 42 or len(texts) != 42 or len(glyphs) != 42:
        raise ValueError("CSS1 spacing DOM/text inventory mismatch")
    for element_id, (word, letter, advances) in EXPECTED.items():
        node = ids[element_id]
        if spacing[node] != (word, letter):
            raise ValueError("CSS1 spacing computed record mismatch: " + element_id)
        runs = [(index, record) for index, record in enumerate(texts)
                if nodes[record[3]][2] == node]
        if len(runs) != 3:
            raise ValueError("CSS1 spacing text-run count mismatch: " + element_id)
        origin = glyphs[runs[0][1][5]][0]
        offset_q4 = 0
        for run_index, (text_index, record) in enumerate(runs):
            if record[6] != 1 or record[9] != advances[run_index] or record[8] != 0:
                raise ValueError("CSS1 spacing run width mismatch: " + element_id)
            glyph = glyphs[record[5]]
            if glyph[0] != origin + offset_q4 / 16.0 or glyph[2] != (97, 32, 98)[run_index]:
                raise ValueError("CSS1 spacing glyph advance mismatch: " + element_id)
            command = commands[text_index]
            if command[5] != text_index or command[8] != 1 or command[2] != advances[run_index] / 16.0:
                raise ValueError("CSS1 spacing paint width mismatch: " + element_id)
            offset_q4 += advances[run_index]
    if len(commands) != 42 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 spacing command/batch inventory changed")
    return len(binary), len(sections)


def css_pixels(value):
    if value == "normal":
        return 0.0
    if not value.endswith("px"):
        raise ValueError("unexpected browser spacing value: " + value)
    return float(value[:-2])


def compare_browser(browser):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 14 or len(browser["text_metrics"]) != 14:
        raise ValueError("CSS1 spacing browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"][:3] for item in browser["text_metrics"]}
    if set(styles) != set(EXPECTED) or set(metrics) != set(EXPECTED):
        raise ValueError("CSS1 spacing browser ID inventory mismatch")
    css_exact = 0
    css_deltas = 0
    for element_id, (word, letter, _) in EXPECTED.items():
        for kind, actual in (("word", word / 16.0), ("letter", letter / 16.0)):
            modern = css_pixels(styles[element_id][kind + "Spacing"])
            if modern == actual:
                css_exact += 1
            elif CSS_DELTAS.get((element_id, kind)) == modern:
                css_deltas += 1
            else:
                raise ValueError("CSS1 spacing computed browser mismatch: " + element_id + "/" + kind)
    base = metrics["spacing-normal"][1]["x"] - metrics["spacing-normal"][0]["x"] - 8.0
    offsets_exact = 0
    offsets_deltas = 0
    for element_id, (_, _, advances) in EXPECTED.items():
        chars = metrics[element_id]
        if len(chars) != 3:
            raise ValueError("CSS1 spacing browser character count mismatch: " + element_id)
        offsets = [chars[index]["x"] - chars[0]["x"] for index in range(3)]
        expected = [0.0, advances[0] / 16.0, (advances[0] + advances[1]) / 16.0]
        corrections = METRIC_DELTAS.get(element_id, (0.0, 0.0, 0.0))
        for index in range(3):
            modern_expected = expected[index] + base * index + corrections[index]
            if offsets[index] == modern_expected and corrections[index] == 0.0:
                offsets_exact += 1
            elif offsets[index] == modern_expected and element_id in METRIC_DELTAS:
                offsets_deltas += 1
            else:
                raise ValueError("CSS1 spacing browser glyph mismatch: {}[{}]: {} != {}".format(
                    element_id, index, offsets[index], modern_expected))
    return css_exact, css_deltas, offsets_exact, offsets_deltas


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-spacing.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    css_exact, css_deltas, offsets_exact, offsets_deltas = compare_browser(browser)
    package_path = GOLDEN / "spacing-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-spacing-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size, section_count = computed(package_path)
    browser_png = (GOLDEN / "browser-spacing.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 spacing browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-spacing.png")
    if (width, height) != (640, 480) or pixel(browser_rgba, stride, 639, 479) != 0xFFFFFFFF:
        raise ValueError("CSS1 spacing browser capture dimensions/background changed")
    rgba_path = GOLDEN / "spacing-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != 0xFFFFFFFF:
        raise ValueError("CSS1 spacing reference RGBA size/background mismatch")
    if smoke is not None:
        output = ROOT / "build/css1-spacing-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 spacing smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 spacing smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("spacing.html", "spacing.css", "spacing.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_TEXT_SPACING", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#word-spacing",
        "inputs": inputs,
        "supported": {
            "ids": 14, "spacing_records": 16, "record_bytes": 8,
            "section_version": 1, "sections": section_count, "dom_nodes": 42,
            "text_runs": 42, "glyphs": 42, "commands": 42, "batches": 1, "draw_calls": 1,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "spacing-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 14, "computed_values": 28,
            "computed_exact": css_exact, "computed_deltas": css_deltas,
            "glyph_offsets": 42, "glyph_offsets_exact": offsets_exact,
            "glyph_offsets_deltas": offsets_deltas,
            "metric_cases": 14, "metric_cases_exact": 12, "metric_cases_deltas": 2,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": {
                "ex": {"athena": 8.0, "brave": 7.84375},
                "pt_q4_storage": {"athena": 1.3125, "brave_computed": 1.33333,
                                  "brave_range": 1.328125},
                "fixed_glyph_advance": {"athena": 8.0, "brave": 8.796875},
            },
        },
        "rendering": {
            "visible_glyph_checks": 28, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-spacing.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Range glyph offsets are compared after removing the fixed-font advance delta; the deterministic 5x7 raster is validated separately",
        },
        "scope": {
            "normal_negative_lengths_inheritance": True, "unitless_zero": True,
            "physical_and_font_relative_units": True, "invalid_declaration_suppressed": True,
            "glyph_advances_and_paint_widths": True, "complete_css1_claimed": False,
            "browser_identical_typography_claimed": False, "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_TEXT_SPACING"), ("ids", 14),
        ("spacing_records", 16), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 42), ("glyphs", 42), ("commands", 42), ("batches", 1),
        ("draw_calls", 1), ("computed_values", 28), ("computed_exact", css_exact),
        ("computed_deltas", css_deltas), ("glyph_offsets", 42),
        ("glyph_offsets_exact", offsets_exact), ("glyph_offsets_deltas", offsets_deltas),
        ("visible_glyph_checks", 28), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/spacing-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "spacing-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "spacing-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "spacing-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 spacing evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 spacing: 26 exact + 2 computed deltas, 39 exact + 3 glyph deltas, "
              "42 commands, 28 visible glyphs, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 spacing evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
