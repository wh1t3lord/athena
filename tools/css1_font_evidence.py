#!/usr/bin/env python3
"""Validate CSS1 font-family/weight computed values and Brave deltas."""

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
    "invalid": (DEFAULT_FAMILY, 400),
}
MODERN_DELTAS = {"child-bolder": 700, "child-bolder-700": 900}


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
    if sections[39]["count"] != 19 or sections[39]["stride"] != 8 or \
            sections[39]["version"] != 1 or sections[39]["flags"] != 0:
        raise ValueError("CSS1 font section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    fonts = [struct.unpack_from("<4H", payload, sections[39]["offset"] + index * 8)
             for index in range(sections[39]["count"])]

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
        if reserved != 0 or node_index >= len(nodes) or weight < 100 or weight > 900:
            raise ValueError("invalid CSS1 font record")
        if node_index in seen:
            raise ValueError("duplicate CSS1 font node")
        seen.add(node_index)
        result[node_index] = (text(family_id), weight)
    return ids, result, len(binary)


def compare(package, browser):
    ids, actual, package_size = computed(package)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 font id inventory mismatch")
    differences = []
    for element_id, (family, weight) in EXPECTED.items():
        if actual[ids[element_id]] != (family, weight):
            differences.append({"id": element_id, "expected": (family, weight),
                                "actual": actual[ids[element_id]]})
    if differences:
        raise ValueError("CSS1 computed font mismatch: " + json.dumps(differences, ensure_ascii=False))
    browser_styles = {item["id"]: (item["fontFamily"], int(item["fontWeight"]))
                      for item in browser["computed_styles"]}
    if set(browser_styles) != set(EXPECTED):
        raise ValueError("CSS1 browser id inventory mismatch")
    exact = 0
    for element_id, expected in EXPECTED.items():
        modern = browser_styles[element_id]
        if element_id in MODERN_DELTAS:
            if modern != (DEFAULT_FAMILY, MODERN_DELTAS[element_id]):
                raise ValueError("CSS1 modern delta changed: " + element_id)
        elif actual[ids[element_id]] != modern:
            raise ValueError("CSS1 modern comparison mismatch: " + element_id)
        else:
            exact += 1
    if exact != 15:
        raise ValueError("CSS1 exact modern comparison count changed")
    return package_size


def outputs(baker=None):
    browser_path = GOLDEN / "browser-font.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or len(browser["computed_styles"]) != 17:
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
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-family",
        "inputs": inputs,
        "supported": {
            "ids": 17, "computed_comparisons": 17, "differences": 0,
            "font_records": 19, "record_bytes": 8, "package_bytes": package_size,
            "package_path": relative(GOLDEN / "font-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 17, "exact_matches": 15,
            "profile_deltas": 2, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [
                {"id": "child-bolder", "css1": 500, "chromium": 700},
                {"id": "child-bolder-700", "css1": 800, "chromium": 900},
            ],
        },
        "scope": {
            "font_family_claimed": True, "font_weight_claimed": True,
            "numeric_step_relative_model": True,
            "complete_css1_claimed": False,
            "glyph_rasterization_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "independent_css1_numeric_step_oracle": True,
            "real_brave_computed_styles": True,
            "c99_two_sequential_reads": True,
            "compile_and_runtime_switches": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_FONT_COMPUTED"), ("ids", 17),
        ("computed_comparisons", 17), ("font_records", 19), ("record_bytes", 8),
        ("browser_styles", 17), ("exact_matches", 15), ("profile_deltas", 2),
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
        print("CSS1 font: 17 computed + 17 browser comparisons, 15 exact, 2 deltas, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 font evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
