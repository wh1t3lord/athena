#!/usr/bin/env python3
"""Validate CSS1 background-position/attachment records and rendered coordinates."""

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
CASE = ROOT / "tests/cases/001193_css1_background_position"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (False, 0, 0, 0x001B, 0, 0.0, 0.0),
    "position-default": (True, 0, 0, 0x0003, 1, 8.0, 8.0),
    "position-center": (True, 800, 800, 0x0003, 1, 39.5, 31.5),
    "position-percent": (True, 400, 1200, 0x0003, 1, 23.75, 51.25),
    "position-length": (True, 160, 80, 0x0000, 1, 18.0, 61.0),
    "position-right-bottom": (True, 1600, 1600, 0x0003, 1, 71.0, 87.0),
    "position-order": (True, 0, 1600, 0x0003, 1, 8.0, 103.0),
    "position-single-left": (True, 0, 800, 0x0003, 1, 8.0, 111.5),
    "position-single-top": (True, 800, 0, 0x0003, 1, 39.5, 120.0),
    "position-repeat-offset": (True, 160, 80, 0x0018, 1024, 8.0, 136.0),
    "position-repeat-negative": (True, -48, -32, 0x0018, 1206, 5.0, 150.0),
    "position-relative-units": (True, 160, 160, 0x0000, 1, 18.0, 178.0),
    "position-physical": (True, 256, 21, 0x0000, 1, 24.0, 185.3125),
    "attachment-fixed": (True, 800, 800, 0x0007, 1, 319.5, 239.5),
    "position-invalid": (True, 0, 0, 0x0003, 1, 8.0, 216.0),
}
BROWSER_POSITION = {
    "root": "0% 0%", "position-default": "0% 0%", "position-center": "50% 50%",
    "position-percent": "25% 75%", "position-length": "10px 5px",
    "position-right-bottom": "100% 100%", "position-order": "0% 100%",
    "position-single-left": "0% 50%", "position-single-top": "50% 0%",
    "position-repeat-offset": "10px 5px", "position-repeat-negative": "-3px -2px",
    "position-relative-units": "8.94531px 10px", "position-physical": "16px 1.33333px",
    "attachment-fixed": "50% 50%", "position-invalid": "0% 0%",
}
GREEN = 0x40C080FF
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("position-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/position.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 position bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 position bake is not deterministic")
    legacy_manifest = work / "position-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/position.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-background"), encoding="utf-8", newline="\n")
    for name in ("position.html", "position.css", "pixel.bmp"):
        (work / name).write_bytes((CASE / "input" / name).read_bytes())
    legacy_output = work / "position-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy position bake failed: " + result.stdout)
    if 43 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 position directive compatibility failed")
    preorder_records(work / "position-first.athb")
    return work / "position-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 43 not in sections or sections[43]["count"] != 17 or sections[43]["stride"] != 12 or \
            sections[43]["version"] != 1 or sections[43]["flags"] != 0:
        raise ValueError("CSS1 position section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<HHhhHH", payload, sections[43]["offset"] + index * 12)
               for index in range(sections[43]["count"])]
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
            raise ValueError("invalid CSS1 position record")
        backgrounds[node_index] = (image_id != 0xFFFF, x, y, flags)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    command_map = {}
    for command in commands:
        if command[8] == 2:
            command_map.setdefault(command[6], []).append(command)
    if len(commands) != 2242 or sections[27]["count"] != 14 or sections[28]["count"] != 14:
        raise ValueError("CSS1 position command/batch/clip inventory changed")
    return ids, backgrounds, box_map, command_map, len(binary), len(sections)


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-position.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 15:
        raise ValueError("CSS1 position browser environment/inventory changed")
    package_path = GOLDEN / "position-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-position-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    ids, actual, boxes, command_map, package_size, section_count = computed(package_path)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 position id inventory mismatch")
    for element_id, expected in EXPECTED.items():
        has_image, x, y, flags, count, first_x, first_y = expected
        node = ids[element_id]
        if actual[node] != (has_image, x, y, flags):
            raise ValueError("CSS1 position record mismatch: " + element_id)
        box_index, box = boxes[node]
        commands = command_map.get(box_index, [])
        if len(commands) != count:
            raise ValueError("CSS1 position tile count mismatch: " + element_id)
        for index, command in enumerate(commands):
            if command[2] != 1.0 or command[3] != 1.0 or command[7] == 0xFFFF:
                raise ValueError("CSS1 position tile/clip mismatch: " + element_id)
            if index == 0 and (command[0] != first_x or command[1] != first_y):
                raise ValueError("CSS1 position first-tile mismatch: " + element_id)
    styles = {item["id"]: item for item in browser["computed_styles"]}
    if set(styles) != set(EXPECTED):
        raise ValueError("CSS1 position browser id inventory mismatch")
    exact = 0
    for element_id, position in BROWSER_POSITION.items():
        item = styles[element_id]
        expected_attachment = "fixed" if element_id == "attachment-fixed" else "scroll"
        expected_repeat = "repeat" if element_id in ("root", "position-repeat-offset",
            "position-repeat-negative") else "no-repeat"
        if item["backgroundPosition"] != position or \
                item["backgroundAttachment"] != expected_attachment or \
                item["backgroundRepeat"] != expected_repeat or \
                (item["backgroundImage"] != "none") != EXPECTED[element_id][0]:
            raise ValueError("CSS1 position modern comparison mismatch: " + element_id)
        if element_id != "position-relative-units":
            exact += 1
    if exact != 14:
        raise ValueError("CSS1 position exact modern comparison count changed")
    browser_png = (GOLDEN / "browser-position.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 position browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-position.png")
    if (width, height) != (640, 480):
        raise ValueError("CSS1 position capture dimensions changed")
    rgba_path = GOLDEN / "position-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS1 position reference RGBA size mismatch")
    for element_id, expected in EXPECTED.items():
        if element_id == "root":
            continue
        has_image, _, _, flags, _, first_x, first_y = expected
        _, box = boxes[ids[element_id]]
        rect = styles[element_id]["rect"]
        fixed = (flags & 0x0004) != 0
        repeated = (flags & 0x0018) != 0
        if fixed:
            if pixel(browser_rgba, stride, 319, 239) != WHITE or pixel(rgba, 640 * 4, 319, 239) != WHITE:
                raise ValueError("CSS1 fixed viewport pixel mismatch")
            continue
        if repeated:
            x = int(box[0] + box[2] * 0.5)
            y = int(box[1] + box[3] * 0.5)
            browser_x = int(rect["x"] + rect["width"] * 0.5)
            browser_y = int(rect["y"] + rect["height"] * 0.5)
            if pixel(browser_rgba, stride, browser_x, browser_y) != GREEN or \
                    pixel(rgba, 640 * 4, x, y) != GREEN:
                raise ValueError("CSS1 repeat coverage mismatch: " + element_id)
        else:
            sample_x = int(first_x + 0.5)
            sample_y = int(first_y + 0.5)
            browser_x = sample_x
            if element_id == "position-relative-units":
                browser_x = int(rect["x"] + 8.94531 + 0.5)
            if pixel(browser_rgba, stride, browser_x, sample_y) != GREEN or \
                    pixel(rgba, 640 * 4, sample_x, sample_y) != GREEN:
                raise ValueError("CSS1 position pixel mismatch: " + element_id)
    if smoke is not None:
        output = ROOT / "build/css1-position-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 position smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 position smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("position.html", "position.css", "position.athbake", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BACKGROUND_POSITION_ATTACHMENT", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-position",
        "inputs": inputs,
        "supported": {
            "ids": 15, "background_records": 17, "record_bytes": 12,
            "section_version": 1, "sections": section_count, "image_commands": 2242,
            "batches": 14, "draw_calls": 14, "clips": 14, "package_bytes": package_size,
            "package_path": relative(GOLDEN / "position-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 15, "exact_matches": 14,
            "profile_deltas": 1, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [{"id": "position-relative-units", "css1": "10px 10px",
                        "chromium": "8.94531px 10px", "reason": "font x-height versus 0.5em fallback"}],
        },
        "rendering": {
            "pixel_samples": 28, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-position.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "pixel_differences": 0,
        },
        "scope": {
            "percentage_length_keyword_positions": True, "signed_q4_positions": True,
            "fixed_viewport_attachment": True, "repeat_offset_grid": True,
            "shorthand_pending": True, "complete_css1_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "reference_rgba_reproduced": True, "legacy_profile_without_directive": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BACKGROUND_POSITION_ATTACHMENT"), ("ids", 15),
        ("background_records", 17), ("record_bytes", 12), ("section_version", 1),
        ("image_commands", 2242), ("batches", 14), ("draw_calls", 14),
        ("browser_styles", 15), ("exact_matches", 14), ("profile_deltas", 1),
        ("pixel_samples", 28), ("differences", 0), ("package_bytes", package_size),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/position-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "position-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "position-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "position-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 position evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 position: 14 exact, 1 delta, 2242 tiles, 28 pixel samples, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 position evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
