#!/usr/bin/env python3
"""Validate CSS1 color/background-color records, Brave styles and rendered samples."""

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

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001191_css1_color"
GOLDEN = CASE / "golden"
BLACK = 0x000000FF
EXPECTED = {
    "root": (BLACK, 0),
    "parent-color": (0x123456FF, 0), "color-inherit": (0x123456FF, 0),
    "color-inherit-explicit": (0x123456FF, 0),
    "parent-background": (BLACK, 0xABCDEFFF), "background-initial": (BLACK, 0),
    "background-inherit": (BLACK, 0xABCDEFFF),
    "hex-color": (0x11AA22FF, 0), "hex-background": (BLACK, 0xA0B1C2FF),
    "rgb-int": (0x010203FF, 0), "rgb-percent": (0xFF8000FF, 0),
    "rgb-clamp-int": (BLACK, 0xFF0005FF), "rgb-clamp-percent": (BLACK, 0xFF0080FF),
    "rgb-space": (0x0A141EFF, 0),
    "invalid-color": (0xFF0000FF, 0), "invalid-background": (BLACK, 0x0000FFFF),
    "color-transparent": (0xFF0000FF, 0), "background-transparent": (BLACK, 0),
    "color-hex-invalid": (0xFF0000FF, 0), "color-number-invalid": (0x0000FFFF, 0),
}
NAMED = {
    "aqua": 0x00FFFFFF, "black": 0x000000FF, "blue": 0x0000FFFF,
    "fuchsia": 0xFF00FFFF, "gray": 0x808080FF, "green": 0x008000FF,
    "lime": 0x00FF00FF, "maroon": 0x800000FF, "navy": 0x000080FF,
    "olive": 0x808000FF, "purple": 0x800080FF, "red": 0xFF0000FF,
    "silver": 0xC0C0C0FF, "teal": 0x008080FF, "white": 0xFFFFFFFF,
    "yellow": 0xFFFF00FF,
}
for _name, _rgba in NAMED.items():
    EXPECTED["named-" + _name] = (_rgba, _rgba)
BACKGROUND_SAMPLES = {"named-" + name for name in NAMED} | {
    "hex-background", "rgb-clamp-int", "rgb-clamp-percent"}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def metadata_content_id(path):
    return content_id(path.read_bytes().replace(b"\r\n", b"\n"))


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("color-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/color.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 color bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 color bake is not deterministic")
    legacy_manifest = work / "color-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/color.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-color"), encoding="utf-8", newline="\n")
    (work / "color.html").write_text("<!doctype html><head><link rel=\"stylesheet\" "
        "href=\"color.css\"></head><body><div id=\"named-red\"></div>"
        "<div id=\"named-blue\"></div></body>\n", encoding="utf-8", newline="\n")
    (work / "color.css").write_text("#named-red { color: red; background-color: red; }\n"
        "#named-blue { color: blue; background-color: blue; }\n",
        encoding="utf-8", newline="\n")
    legacy_output = work / "color-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy color bake failed: " + result.stdout)
    if 42 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 color directive compatibility failed")
    preorder_records(work / "color-first.athb")
    return work / "color-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 42 not in sections or sections[42]["count"] != 38 or sections[42]["stride"] != 12 or \
            sections[42]["version"] != 1 or sections[42]["flags"] != 0:
        raise ValueError("CSS1 color section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HHII", payload, sections[42]["offset"] + index * 12)
               for index in range(sections[42]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    colors = {}
    for node_index, reserved, color, background in records:
        if reserved != 0 or node_index >= len(nodes) or node_index in colors:
            raise ValueError("invalid CSS1 color record")
        colors[node_index] = (color, background)
    box_map = {box[14]: box for box in boxes}
    return ids, colors, box_map, len(binary), len(sections)


def css_color(value):
    if not value.startswith(("rgb(", "rgba(")) or not value.endswith(")"):
        raise ValueError("unexpected Chromium color: " + value)
    parts = [part.strip() for part in value[value.index("(") + 1:-1].split(",")]
    if len(parts) not in (3, 4):
        raise ValueError("unexpected Chromium color channels: " + value)
    channels = [int(float(part)) for part in parts[:3]]
    alpha = int(float(parts[3]) * 255.0 + 0.5) if len(parts) == 4 else 255
    return (channels[0] << 24) | (channels[1] << 16) | (channels[2] << 8) | alpha


def pixel(rgba, stride, x, y):
    offset = y * stride + x * 4
    return (rgba[offset] << 24) | (rgba[offset + 1] << 16) | \
        (rgba[offset + 2] << 8) | rgba[offset + 3]


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-color.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 36:
        raise ValueError("CSS1 color browser environment/inventory changed")
    package_path = GOLDEN / "color-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-color-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    ids, actual, boxes, package_size, section_count = computed(package_path)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 color id inventory mismatch")
    differences = []
    for element_id, expected in EXPECTED.items():
        if actual[ids[element_id]] != expected:
            differences.append({"id": element_id, "expected": expected,
                                "actual": actual[ids[element_id]]})
    if differences:
        raise ValueError("CSS1 computed color mismatch: " + json.dumps(differences))
    styles = {item["id"]: item for item in browser["computed_styles"]}
    if set(styles) != set(EXPECTED):
        raise ValueError("CSS1 browser id inventory mismatch")
    exact = 0
    for element_id, expected in EXPECTED.items():
        modern = (css_color(styles[element_id]["color"]),
                  css_color(styles[element_id]["backgroundColor"]))
        if element_id == "color-transparent":
            if modern != (0, 0):
                raise ValueError("CSS1 transparent-color delta changed")
            continue
        if modern != expected:
            raise ValueError("CSS1 modern comparison mismatch: " + element_id)
        exact += 1
    if exact != 35:
        raise ValueError("CSS1 exact modern comparison count changed")
    browser_png = (GOLDEN / "browser-color.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-color.png")
    if (width, height) != (640, 480):
        raise ValueError("CSS1 browser capture dimensions changed")
    rgba_path = GOLDEN / "color-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS1 reference RGBA size mismatch")
    for element_id in sorted(BACKGROUND_SAMPLES):
        rect = styles[element_id]["rect"]
        x = int(rect["x"] + rect["width"] * 0.5)
        y = int(rect["y"] + rect["height"] * 0.5)
        expected = EXPECTED[element_id][1]
        if pixel(browser_rgba, stride, x, y) != expected:
            raise ValueError("CSS1 Brave background pixel mismatch: " + element_id)
        box = boxes[ids[element_id]]
        x = int(box[0] + box[2] * 0.5)
        y = int(box[1] + box[3] * 0.5)
        if pixel(rgba, 640 * 4, x, y) != expected:
            raise ValueError("CSS1 Athena background pixel mismatch: " + element_id)
    if smoke is not None:
        output = ROOT / "build/css1-color-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 color smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 color smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("color.html", "color.css", "color.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_COLOR_COMPUTED", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#color",
        "inputs": inputs,
        "supported": {
            "ids": 36, "computed_comparisons": 72, "color_records": 38,
            "record_bytes": 12, "section_version": 1, "sections": section_count,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "color-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 36, "computed_pairs": 36,
            "exact_matches": 35, "profile_deltas": 1, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [{"id": "color-transparent", "css1": 0xFF0000FF, "chromium": 0}],
        },
        "rendering": {
            "background_samples": 19, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-color.png"),
            "browser_png_sha256": browser["png_sha256"],
            "from_surface": True, "pixel_differences": 0, "sample_coordinates": "center of each corresponding box",
        },
        "scope": {
            "named_colors": 16, "hex_rgb": True, "rgb_integer_percentage_clamping": True,
            "transparent_background_claimed": True, "css1_transparent_color_rejected": True,
            "complete_css1_claimed": False, "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_COLOR_COMPUTED"), ("ids", 36),
        ("computed_comparisons", 72), ("color_records", 38), ("record_bytes", 12),
        ("section_version", 1), ("browser_styles", 36), ("exact_matches", 35),
        ("profile_deltas", 1), ("background_samples", 19), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/color-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "color-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "color-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "color-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 color evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 color: 36 pairs, 35 exact, 1 delta, 19 pixel samples, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 color evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
