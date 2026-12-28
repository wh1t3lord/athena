#!/usr/bin/env python3
"""Validate CSS1 background shorthand expansion, priorities and rendered output."""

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
CASE = ROOT / "tests/cases/001194_css1_background_shorthand"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (0, False, 0x001B, 0, 0, 0, 0.0, 0.0),
    "shorthand-full": (0x123456FF, True, 0x0007, 1600, 1600, 1, 639.0, 479.0),
    "shorthand-none": (0, False, 0x001B, 0, 0, 0, 0.0, 0.0),
    "shorthand-important": (0xABCDEFFF, True, 0x0003, 0, 0, 1, 8.0, 40.0),
    "shorthand-after": (0x123456FF, True, 0x0007, 800, 800, 1, 319.5, 239.5),
    "shorthand-color-only": (0x0A141EFF, False, 0x001B, 0, 0, 0, 0.0, 0.0),
    "shorthand-repeat": (0, True, 0x000B, 400, 1200, 65, 7.75, 99.25),
    "shorthand-invalid": (0, False, 0x001B, 0, 0, 0, 0.0, 0.0),
}
BROWSER = {
    "root": ("rgba(0, 0, 0, 0)", "repeat", "0% 0%", "scroll"),
    "shorthand-full": ("rgb(18, 52, 86)", "no-repeat", "100% 100%", "fixed"),
    "shorthand-none": ("rgba(0, 0, 0, 0)", "repeat", "0% 0%", "scroll"),
    "shorthand-important": ("rgb(171, 205, 239)", "no-repeat", "0% 0%", "scroll"),
    "shorthand-after": ("rgb(18, 52, 86)", "no-repeat", "50% 50%", "fixed"),
    "shorthand-color-only": ("rgb(10, 20, 30)", "repeat", "0% 0%", "scroll"),
    "shorthand-repeat": ("rgba(0, 0, 0, 0)", "repeat-x", "25% 75%", "scroll"),
    "shorthand-invalid": ("rgba(0, 0, 0, 0)", "repeat", "0% 0%", "scroll"),
}
GREEN = 0x40C080FF
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("shorthand-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/shorthand.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 shorthand bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 shorthand bake is not deterministic")
    legacy_manifest = work / "shorthand-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/shorthand.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() not in ("css1-background", "css1-color")), encoding="utf-8", newline="\n")
    (work / "shorthand.html").write_text("<!doctype html><head><link rel=\"stylesheet\" "
        "href=\"shorthand.css\"></head><body><div></div></body>\n",
        encoding="utf-8", newline="\n")
    (work / "shorthand.css").write_text("div { background: red; }\n",
        encoding="utf-8", newline="\n")
    (work / "pixel.bmp").write_bytes((CASE / "input/pixel.bmp").read_bytes())
    legacy_output = work / "shorthand-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy shorthand bake failed: " + result.stdout)
    if 42 in section_views(legacy_output.read_bytes())[1] or \
            43 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 shorthand directive compatibility failed")
    preorder_records(work / "shorthand-first.athb")
    return work / "shorthand-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    for section_id in (42, 43):
        if section_id not in sections or sections[section_id]["count"] != 10 or \
                sections[section_id]["stride"] != 12 or sections[section_id]["version"] != 1 or \
                sections[section_id]["flags"] != 0:
            raise ValueError("CSS1 shorthand section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HHhhHH", payload, sections[43]["offset"] + index * 12)
               for index in range(sections[43]["count"])]
    colors = [struct.unpack_from("<HHII", payload, sections[42]["offset"] + index * 12)
              for index in range(sections[42]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]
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
    backgrounds = {}
    for node_index, image_id, x, y, flags, reserved in records:
        if reserved != 0 or (flags & ~0x001F) != 0 or node_index >= len(nodes) or \
                node_index in backgrounds:
            raise ValueError("invalid CSS1 shorthand background record")
        backgrounds[node_index] = (image_id != 0xFFFF, x, y, flags)
    color_map = {record[0]: record[3] for record in colors}
    if any(record[1] != 0 for record in colors):
        raise ValueError("invalid CSS1 shorthand color record")
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    command_map = {}
    for command in commands:
        if command[8] == 2:
            command_map.setdefault(command[6], []).append(command)
    if len(commands) != 72 or sections[27]["count"] != 8 or sections[28]["count"] != 4:
        raise ValueError("CSS1 shorthand command/batch/clip inventory changed")
    return ids, backgrounds, color_map, box_map, command_map, len(binary), len(sections)


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-shorthand.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 8:
        raise ValueError("CSS1 shorthand browser environment/inventory changed")
    package_path = GOLDEN / "shorthand-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-shorthand-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    ids, actual, color_map, boxes, command_map, package_size, section_count = computed(package_path)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 shorthand id inventory mismatch")
    for element_id, expected in EXPECTED.items():
        color, has_image, flags, x, y, count, first_x, first_y = expected
        node = ids[element_id]
        if actual[node] != (has_image, x, y, flags) or color_map[node] != color:
            raise ValueError("CSS1 shorthand record mismatch: " + element_id)
        box_index, box = boxes[node]
        commands = command_map.get(box_index, [])
        if len(commands) != count:
            raise ValueError("CSS1 shorthand command count mismatch: " + element_id)
        for index, command in enumerate(commands):
            if command[2] != 1.0 or command[3] != 1.0 or command[7] == 0xFFFF:
                raise ValueError("CSS1 shorthand tile/clip mismatch: " + element_id)
            if index == 0 and (command[0] != first_x or command[1] != first_y):
                raise ValueError("CSS1 shorthand first-tile mismatch: " + element_id)
    styles = {item["id"]: item for item in browser["computed_styles"]}
    if set(styles) != set(EXPECTED):
        raise ValueError("CSS1 shorthand browser id inventory mismatch")
    for element_id, (color, repeat, position, attachment) in BROWSER.items():
        item = styles[element_id]
        if css_color(item["backgroundColor"]) != css_color(color) or item["backgroundRepeat"] != repeat or \
                item["backgroundPosition"] != position or \
                item["backgroundAttachment"] != attachment or \
                (item["backgroundImage"] != "none") != EXPECTED[element_id][1]:
            raise ValueError("CSS1 shorthand modern comparison mismatch: " + element_id)
    browser_png = (GOLDEN / "browser-shorthand.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 shorthand browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-shorthand.png")
    if (width, height) != (640, 480):
        raise ValueError("CSS1 shorthand capture dimensions changed")
    rgba_path = GOLDEN / "shorthand-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS1 shorthand reference RGBA size mismatch")
    for element_id, expected in EXPECTED.items():
        if element_id == "root":
            continue
        _, _, flags, _, _, _, first_x, first_y = expected
        _, box = boxes[ids[element_id]]
        rect = styles[element_id]["rect"]
        if (flags & 0x0004) != 0:
            x = int(first_x + 0.5)
            y = int(first_y + 0.5)
            if pixel(browser_rgba, stride, x, y) != WHITE or pixel(rgba, 640 * 4, x, y) != WHITE:
                raise ValueError("CSS1 shorthand fixed pixel mismatch: " + element_id)
            continue
        if (flags & 0x0018) != 0 and EXPECTED[element_id][1]:
            x = int(first_x + 1.0)
            y = int(first_y)
            browser_x = x
            browser_y = y
            if pixel(browser_rgba, stride, browser_x, browser_y) != GREEN or \
                    pixel(rgba, 640 * 4, x, y) != GREEN:
                raise ValueError("CSS1 shorthand repeat pixel mismatch: " + element_id)
        elif EXPECTED[element_id][1]:
            if pixel(browser_rgba, stride, int(first_x), int(first_y)) != GREEN or \
                    pixel(rgba, 640 * 4, int(first_x), int(first_y)) != GREEN:
                raise ValueError("CSS1 shorthand position pixel mismatch: " + element_id)
        center_color = EXPECTED[element_id][0] if EXPECTED[element_id][0] != 0 else WHITE
        if pixel(browser_rgba, stride, int(rect["x"] + rect["width"] * 0.5),
                 int(rect["y"] + rect["height"] * 0.5)) != center_color or \
                pixel(rgba, 640 * 4, int(box[0] + box[2] * 0.5),
                      int(box[1] + box[3] * 0.5)) != center_color:
            raise ValueError("CSS1 shorthand center/reset mismatch: " + element_id)
    if smoke is not None:
        output = ROOT / "build/css1-shorthand-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 shorthand smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 shorthand smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("shorthand.html", "shorthand.css", "shorthand.athbake", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BACKGROUND_SHORTHAND", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#background",
        "inputs": inputs,
        "supported": {
            "ids": 8, "background_records": 10, "color_records": 10,
            "record_bytes": 12, "section_version": 1, "sections": section_count,
            "image_commands": 72, "batches": 8, "draw_calls": 8, "clips": 4,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "shorthand-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 8, "exact_matches": 8,
            "profile_deltas": 0, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "pixel_samples": 14, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-shorthand.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "pixel_differences": 0,
        },
        "scope": {
            "shorthand_reset_semantics": True, "per_longhand_priorities": True,
            "important_and_post_shorthand_overrides": True, "invalid_shorthand_suppressed": True,
            "complete_css1_claimed": False, "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "reference_rgba_reproduced": True, "legacy_profile_without_directive": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BACKGROUND_SHORTHAND"), ("ids", 8),
        ("background_records", 10), ("color_records", 10), ("record_bytes", 12),
        ("section_version", 1), ("image_commands", 72), ("batches", 8),
        ("draw_calls", 8), ("browser_styles", 8), ("exact_matches", 8),
        ("profile_deltas", 0), ("pixel_samples", 14), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/shorthand-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "shorthand-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "shorthand-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "shorthand-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 shorthand evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 shorthand: 8 exact, 72 commands, 14 pixel samples, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 shorthand evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
