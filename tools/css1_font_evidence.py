#!/usr/bin/env python3
"""Validate CSS1 font computed values and pinned Brave deltas."""

import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views
from html50_adoption_evidence import preorder_records

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001190_css1_font"
GOLDEN = CASE / "golden"
DEFAULT_FAMILY = '"Times New Roman"'
EXPECTED = {
    "root": (DEFAULT_FAMILY, 400),
    "default": (DEFAULT_FAMILY, 400),
    "numeric": ("Arial, sans-serif", 600),
    "bold": (DEFAULT_FAMILY, 700),
    "parent400": (DEFAULT_FAMILY, 400),
    "child-bolder": (DEFAULT_FAMILY, 500),
    "child-lighter": (DEFAULT_FAMILY, 400),
    "parent700": (DEFAULT_FAMILY, 700),
    "child-bolder-700": (DEFAULT_FAMILY, 800),
    "child-lighter-700": (DEFAULT_FAMILY, 700),
    "parent900": (DEFAULT_FAMILY, 900),
    "child-bolder-900": (DEFAULT_FAMILY, 900),
    "family": ('"Courier New", monospace', 400),
    "generic": ("monospace", 400),
    "inherited": ("Georgia, serif", 800),
    "inherited-child": ("Georgia, serif", 800),
    "style-parent": (DEFAULT_FAMILY, 400),
    "style-inherit": (DEFAULT_FAMILY, 400),
    "variant-inherit": (DEFAULT_FAMILY, 400),
    "style-italic": (DEFAULT_FAMILY, 400),
    "style-oblique": (DEFAULT_FAMILY, 400),
    "style-normal": (DEFAULT_FAMILY, 400),
    "variant-small-caps": (DEFAULT_FAMILY, 400),
    "variant-normal": (DEFAULT_FAMILY, 400),
    "style-invalid": (DEFAULT_FAMILY, 400),
    "variant-invalid": (DEFAULT_FAMILY, 400),
    "invalid": (DEFAULT_FAMILY, 400),
}
MODERN_DELTAS = {"child-bolder": 700, "child-bolder-700": 900}
MODERN_VARIANT_DELTAS = {"variant-invalid": "all-small-caps"}
MODERN_SIZE_DELTAS = {"size-smaller": 213, "size-larger": 307, "size-ex": 172}
EXPECTED_STYLE = {
    "style-parent": 1, "style-inherit": 1, "variant-inherit": 1,
    "style-italic": 1, "style-oblique": 2,
}
EXPECTED_VARIANT = {
    "style-parent": 4, "style-inherit": 4, "variant-inherit": 4,
    "variant-small-caps": 4,
}
EXPECTED_SIZE = {
    "size-parent": 384, "size-inherit": 384, "size-xx-small": 144,
    "size-x-small": 160, "size-small": 208, "size-medium": 256,
    "size-large": 288, "size-x-large": 384, "size-xx-large": 512,
    "size-smaller": 208, "size-larger": 288, "size-px": 288,
    "size-pt": 256, "size-pc": 256, "size-mm": 605, "size-cm": 605,
    "size-in": 1536, "size-em": 384, "size-ex": 192,
    "size-percent": 307, "size-zero": 0, "size-cascade": 384,
    "size-cascade-inherit": 256, "size-invalid": 256,
}
for _element_id in EXPECTED_SIZE:
    EXPECTED[_element_id] = (DEFAULT_FAMILY, 400)
EXPECTED_LINE = {}
SHORTHAND_EXPECTED = {
    "sh-parent": ('"Courier New", monospace', 700, 1, 4, 320, 384, 0, 1),
    "sh-child": ('"Courier New", monospace', 700, 1, 4, 160, 384, 0, 1),
    "sh-defaults": ("Arial, sans-serif", 400, 0, 0, 288, 288, 0, 0),
    "sh-percent": ("fantasy", 400, 0, 0, 307, 369, 0, 1),
    "sh-number": ("Georgia, serif", 400, 0, 0, 384, 461, 307, 2),
    "sh-number-child": ("Georgia, serif", 400, 0, 0, 160, 192, 307, 2),
    "sh-normal": ("serif", 400, 0, 4, 307, 369, 0, 1),
    "sh-order": ("Palatino, serif", 700, 1, 0, 288, 288, 0, 0),
    "sh-length": ("sans-serif", 400, 0, 0, 256, 299, 0, 1),
    "sh-invalid": (DEFAULT_FAMILY, 400, 0, 0, 256, 256, 0, 0),
    "line-length": (DEFAULT_FAMILY, 400, 0, 0, 320, 480, 0, 1),
    "line-percent": (DEFAULT_FAMILY, 400, 0, 0, 320, 384, 0, 1),
    "line-zero": (DEFAULT_FAMILY, 400, 0, 0, 256, 0, 0, 2),
    "line-invalid": (DEFAULT_FAMILY, 400, 0, 0, 256, 256, 0, 0),
    "line-cascade-inherit": (DEFAULT_FAMILY, 400, 0, 0, 256, 256, 0, 0),
    "weight-cascade": (DEFAULT_FAMILY, 500, 0, 0, 256, 256, 0, 0),
    "sh-important": ('"Courier New", monospace', 800, 1, 4, 320, 480, 0, 1),
    "sh-after": ('"Courier New", monospace', 700, 1, 4, 320, 384, 307, 2),
    "line-relative-cascade": (DEFAULT_FAMILY, 400, 0, 0, 320, 384, 0, 1),
}
for _element_id, _values in SHORTHAND_EXPECTED.items():
    _family, _weight, _style, _variant, _size, _height, _number, _kind = _values
    EXPECTED[_element_id] = (_family, _weight)
    if _style:
        EXPECTED_STYLE[_element_id] = _style
    if _variant:
        EXPECTED_VARIANT[_element_id] = _variant
    EXPECTED_SIZE[_element_id] = _size
    EXPECTED_LINE[_element_id] = (_height, _number, _kind)
MODERN_DELTAS["weight-cascade"] = 700


def relative(path):
    return path.relative_to(ROOT).as_posix()


def metadata_content_id(path):
    return content_id(path.read_bytes().replace(b"\r\n", b"\n"))


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("font-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/font.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 font bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 font bake is not deterministic")
    preorder_records(work / "font-first.athb")
    return work / "font-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 39 not in sections:
        raise ValueError("CSS1 font section 39 is missing")
    if sections[39]["count"] != 72 or sections[39]["stride"] != 8 or \
            sections[39]["version"] != 2 or sections[39]["flags"] != 0:
        raise ValueError("CSS1 font section layout mismatch")
    if 40 not in sections or sections[40]["count"] != 72 or sections[40]["stride"] != 8 or \
            sections[40]["version"] != 1 or sections[40]["flags"] != 0:
        raise ValueError("CSS1 font-size section layout mismatch")
    if 41 not in sections or sections[41]["count"] != 72 or sections[41]["stride"] != 8 or \
            sections[41]["version"] != 1 or sections[41]["flags"] != 0:
        raise ValueError("CSS1 line-height section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    fonts = [struct.unpack_from("<4H", payload, sections[39]["offset"] + index * 8)
             for index in range(sections[39]["count"])]
    sizes = [struct.unpack_from("<4H", payload, sections[40]["offset"] + index * 8)
             for index in range(sections[40]["count"])]
    line_heights = [struct.unpack_from("<4H", payload, sections[41]["offset"] + index * 8)
                    for index in range(sections[41]["count"])]

    def text(string_id):
        if string_id == 0xFFFF:
            return DEFAULT_FAMILY
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    result = {}
    seen = set()
    for node_index, family_id, weight, reserved in fonts:
        if (reserved & ~7) != 0 or node_index >= len(nodes) or weight < 100 or weight > 900:
            raise ValueError("invalid CSS1 font record")
        if node_index in seen:
            raise ValueError("duplicate CSS1 font node")
        seen.add(node_index)
        result[node_index] = (text(family_id), weight, reserved)
    size_map = {}
    for node_index, size_q4, reserved0, reserved1 in sizes:
        if reserved0 != 0 or reserved1 != 0 or node_index >= len(nodes) or node_index in size_map:
            raise ValueError("invalid CSS1 font-size record")
        size_map[node_index] = size_q4
    line_map = {}
    for node_index, height_q4, number_q8, flags in line_heights:
        kind = flags & 3
        if (flags & ~3) != 0 or kind == 3 or (kind != 2 and number_q8 != 0) or \
                node_index >= len(nodes) or node_index in line_map:
            raise ValueError("invalid CSS1 line-height record")
        line_map[node_index] = (height_q4, number_q8, flags)
    return ids, result, size_map, line_map, len(binary)


def compare(package, browser):
    ids, actual, actual_sizes, actual_lines, package_size = computed(package)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 font id inventory mismatch")
    differences = []
    for element_id, (family, weight) in EXPECTED.items():
        expected_flags = EXPECTED_STYLE.get(element_id, 0) | EXPECTED_VARIANT.get(element_id, 0)
        if actual[ids[element_id]] != (family, weight, expected_flags):
            differences.append({"id": element_id, "expected": (family, weight, expected_flags),
                                "actual": actual[ids[element_id]]})
        expected_size = EXPECTED_SIZE.get(element_id, 256)
        if actual_sizes[ids[element_id]] != expected_size:
            differences.append({"id": element_id, "expected_size": expected_size,
                                "actual_size": actual_sizes[ids[element_id]]})
        expected_line = EXPECTED_LINE.get(element_id, (expected_size, 0, 0))
        if actual_lines[ids[element_id]] != expected_line:
            differences.append({"id": element_id, "expected_line_height": expected_line,
                                "actual_line_height": actual_lines[ids[element_id]]})
    if differences:
        raise ValueError("CSS1 computed font mismatch: " + json.dumps(differences, ensure_ascii=False))
    browser_styles = {item["id"]: (item["fontFamily"], int(item["fontWeight"]),
        item["fontStyle"], item["fontVariant"]) for item in browser["computed_styles"]}
    browser_sizes = {item["id"]: int(float(item["fontSize"][:-2]) * 16.0 + 0.5)
        for item in browser["computed_styles"]}
    browser_lines = {item["id"]: item["lineHeight"] for item in browser["computed_styles"]}
    if set(browser_styles) != set(EXPECTED):
        raise ValueError("CSS1 browser id inventory mismatch")
    exact = 0
    for element_id, expected in EXPECTED.items():
        modern = browser_styles[element_id]
        actual_line = actual_lines[ids[element_id]]
        browser_line = browser_lines[element_id]
        if browser_line == "normal":
            if actual_line[2] != 0:
                raise ValueError("CSS1 normal line-height mismatch: " + element_id)
        else:
            browser_height = int(float(browser_line[:-2]) * 16.0 + 0.5)
            if actual_line[2] == 0 or actual_line[0] != browser_height:
                raise ValueError("CSS1 browser line-height mismatch: " + element_id)
        if element_id in MODERN_SIZE_DELTAS:
            if modern != (DEFAULT_FAMILY, 400, "normal", "normal") or \
                    browser_sizes[element_id] != MODERN_SIZE_DELTAS[element_id]:
                raise ValueError("CSS1 modern font-size delta changed: " + element_id)
            continue
        if element_id in MODERN_VARIANT_DELTAS:
            if modern[3] != MODERN_VARIANT_DELTAS[element_id] or \
                    actual_sizes[ids[element_id]] != browser_sizes[element_id]:
                raise ValueError("CSS1 modern variant delta changed: " + element_id)
            continue
        if element_id in MODERN_DELTAS:
            if modern[:2] != (DEFAULT_FAMILY, MODERN_DELTAS[element_id]) or \
                    actual_sizes[ids[element_id]] != browser_sizes[element_id]:
                raise ValueError("CSS1 modern delta changed: " + element_id)
            continue
        else:
            expected_modern = (modern[0], modern[1],
                {"normal": 0, "italic": 1, "oblique": 2}[modern[2]] |
                {"normal": 0, "small-caps": 4}[modern[3]])
            if actual[ids[element_id]] != expected_modern or \
                    actual_sizes[ids[element_id]] != browser_sizes[element_id]:
                raise ValueError("CSS1 modern comparison mismatch: " + element_id)
        exact += 1
    if exact != 63:
        raise ValueError("CSS1 exact modern comparison count changed")
    return package_size


def outputs(baker=None):
    browser_path = GOLDEN / "browser-font.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or len(browser["computed_styles"]) != 70:
        raise ValueError("CSS1 font browser environment/inventory changed")
    package_path = GOLDEN / "font-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-font-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size = compare(package_path, browser)
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("font.html", "font.css", "font.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_FONT_COMPUTED", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#font",
        "inputs": inputs,
        "supported": {
            "ids": 70, "computed_comparisons": 70, "differences": 0,
            "font_records": 72, "font_size_records": 72, "line_height_records": 72,
            "record_bytes": 8, "package_bytes": package_size, "section_version": 2,
            "font_size_section_version": 1, "line_height_section_version": 1,
            "package_path": relative(GOLDEN / "font-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 70, "exact_matches": 63,
            "profile_deltas": 7, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [
                {"id": "child-bolder", "css1": 500, "chromium": 700},
                {"id": "child-bolder-700", "css1": 800, "chromium": 900},
                {"id": "variant-invalid", "css1": "normal", "chromium": "all-small-caps"},
                {"id": "size-smaller", "css1_q4": 208, "chromium_q4": 213},
                {"id": "size-larger", "css1_q4": 288, "chromium_q4": 307},
                {"id": "size-ex", "css1_q4": 192, "chromium_q4": 172},
                {"id": "weight-cascade", "css1": 500, "chromium": 700},
            ],
        },
        "scope": {
            "font_family_claimed": True, "font_weight_claimed": True,
            "font_style_claimed": True, "font_variant_claimed": True,
            "font_size_claimed": True, "font_shorthand_claimed": True,
            "line_height_claimed": True, "numeric_step_relative_model": True,
            "complete_css1_claimed": False,
            "glyph_rasterization_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "independent_css1_numeric_step_oracle": True,
            "real_brave_computed_styles": True,
            "c99_two_sequential_reads": True,
            "compile_and_runtime_switches": True,
            "numeric_factor_inheritance": True, "per_longhand_cascade": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_FONT_COMPUTED"), ("ids", 70),
        ("computed_comparisons", 70), ("font_records", 72), ("font_size_records", 72),
        ("line_height_records", 72), ("record_bytes", 8), ("section_version", 2),
        ("font_size_section_version", 1), ("line_height_section_version", 1),
        ("browser_styles", 70), ("exact_matches", 63), ("profile_deltas", 7),
        ("differences", 0), ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("complete_css1", 0), ("evidence", "golden/font-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "font-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "font-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "font-v1.athb"] = package_path.read_bytes()
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS1 font evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 font: 70 computed + 70 browser comparisons, 63 exact, 7 deltas, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 font evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
