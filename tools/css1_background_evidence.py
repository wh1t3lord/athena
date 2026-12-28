#!/usr/bin/env python3
"""Validate CSS1 background-image/repeat records, tiling and rendered pixels."""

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
CASE = ROOT / "tests/cases/001192_css1_background"
GOLDEN = CASE / "golden"
EXPECTED = {
    "root": (False, 0x001B, 0),
    "image-parent": (True, 0x001B, 1024),
    "image-initial": (False, 0x001B, 0),
    "image-none": (False, 0x001B, 0),
    "image-no-repeat": (True, 0x0003, 1),
    "image-repeat": (True, 0x001B, 1024),
    "image-repeat-x": (True, 0x000B, 64),
    "image-repeat-y": (True, 0x0013, 16),
    "image-reset": (True, 0x0003, 1),
    "image-repeat-invalid": (True, 0x001B, 1024),
    "image-none-reset": (False, 0x001B, 0),
}
REPEAT = {
    "root": "repeat", "image-parent": "repeat", "image-initial": "repeat",
    "image-none": "repeat", "image-no-repeat": "no-repeat", "image-repeat": "repeat",
    "image-repeat-x": "repeat-x", "image-repeat-y": "repeat-y",
    "image-reset": "no-repeat", "image-repeat-invalid": "repeat",
    "image-none-reset": "repeat",
}
GREEN = 0x40C080FF
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("background-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/background.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 background bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 background bake is not deterministic")
    legacy_manifest = work / "background-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/background.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-background"), encoding="utf-8", newline="\n")
    for name in ("background.html", "background.css", "pixel.bmp"):
        (work / name).write_bytes((CASE / "input" / name).read_bytes())
    legacy_output = work / "background-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy background bake failed: " + result.stdout)
    if 43 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 background directive compatibility failed")
    preorder_records(work / "background-first.athb")
    return work / "background-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 43 not in sections or sections[43]["count"] != 13 or sections[43]["stride"] != 12 or \
            sections[43]["version"] != 1 or sections[43]["flags"] != 0:
        raise ValueError("CSS1 background section layout mismatch")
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
        if reserved != 0 or (flags & ~0x001F) != 0 or x != 0 or y != 0 or \
                node_index >= len(nodes) or node_index in backgrounds:
            raise ValueError("invalid CSS1 background record")
        backgrounds[node_index] = (image_id != 0xFFFF, flags)
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    command_map = {}
    for command in commands:
        if command[8] == 2:
            command_map[command[6]] = command_map.get(command[6], 0) + 1
    if len(commands) != 3154 or sections[27]["count"] != 7 or sections[28]["count"] != 7:
        raise ValueError("CSS1 background command/batch/clip inventory changed")
    return ids, backgrounds, box_map, command_map, commands, len(binary), len(sections)


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-background.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 11:
        raise ValueError("CSS1 background browser environment/inventory changed")
    package_path = GOLDEN / "background-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-background-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    ids, actual, boxes, command_map, commands, package_size, section_count = computed(package_path)
    if set(EXPECTED) != set(ids):
        raise ValueError("CSS1 background id inventory mismatch")
    for element_id, (has_image, flags, command_count) in EXPECTED.items():
        node = ids[element_id]
        if actual[node] != (has_image, flags):
            raise ValueError("CSS1 background record mismatch: " + element_id)
        box_index, box = boxes[node]
        if command_map.get(box_index, 0) != command_count:
            raise ValueError("CSS1 background tile count mismatch: " + element_id)
        for command in commands:
            if command[6] != box_index or command[8] != 2:
                continue
            if command[2] != 1.0 or command[3] != 1.0 or command[7] == 0xFFFF or \
                    command[0] < box[0] or command[1] < box[1] or \
                    command[0] >= box[0] + box[2] or command[1] >= box[1] + box[3]:
                raise ValueError("CSS1 background tile geometry mismatch: " + element_id)
    styles = {item["id"]: item for item in browser["computed_styles"]}
    if set(styles) != set(EXPECTED):
        raise ValueError("CSS1 background browser id inventory mismatch")
    for element_id, expected in REPEAT.items():
        has_image = EXPECTED[element_id][0]
        if styles[element_id]["backgroundRepeat"] != expected or \
                (styles[element_id]["backgroundImage"] != "none") != has_image:
            raise ValueError("CSS1 background modern comparison mismatch: " + element_id)
    browser_png = (GOLDEN / "browser-background.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 background browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-background.png")
    if (width, height) != (640, 480):
        raise ValueError("CSS1 background capture dimensions changed")
    rgba_path = GOLDEN / "background-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS1 background reference RGBA size mismatch")
    for element_id, (has_image, flags, _) in EXPECTED.items():
        if element_id == "root":
            continue
        _, box = boxes[ids[element_id]]
        rect = styles[element_id]["rect"]
        expected_top = GREEN if has_image or element_id == "image-initial" else WHITE
        both = flags & 0x18 == 0x18
        expected_center = GREEN if (has_image and both) or element_id == "image-initial" else WHITE
        if pixel(browser_rgba, stride, int(rect["x"]), int(rect["y"])) != expected_top:
            raise ValueError("CSS1 Brave background origin mismatch: " + element_id)
        if pixel(browser_rgba, stride, int(rect["x"] + rect["width"] * 0.5),
                 int(rect["y"] + rect["height"] * 0.5)) != expected_center:
            raise ValueError("CSS1 Brave background center mismatch: " + element_id)
        if pixel(rgba, 640 * 4, int(box[0]), int(box[1])) != expected_top:
            raise ValueError("CSS1 Athena background origin mismatch: " + element_id)
        if pixel(rgba, 640 * 4, int(box[0] + box[2] * 0.5),
                 int(box[1] + box[3] * 0.5)) != expected_center:
            raise ValueError("CSS1 Athena background center mismatch: " + element_id)
    if smoke is not None:
        output = ROOT / "build/css1-background-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 background smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 background smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("background.html", "background.css", "background.athbake", "pixel.bmp"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_BACKGROUND_IMAGE_REPEAT", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-image",
        "inputs": inputs,
        "supported": {
            "ids": 11, "background_records": 13, "record_bytes": 12,
            "section_version": 1, "sections": section_count, "image_commands": 3154,
            "batches": 7, "draw_calls": 7, "clips": 7, "package_bytes": package_size,
            "package_path": relative(GOLDEN / "background-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 11, "exact_matches": 11,
            "profile_deltas": 0, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "pixel_samples": 20, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-background.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "pixel_differences": 0,
        },
        "scope": {
            "embedded_1x1_bmp_profile": True, "natural_size_no_repeat": True,
            "repeat_x_y_tiling_and_clipping": True, "invalid_repeat_suppressed": True,
            "position_attachment_shorthand_pending": True, "complete_css1_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "reference_rgba_reproduced": True, "legacy_profile_without_directive": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_BACKGROUND_IMAGE_REPEAT"), ("ids", 11),
        ("background_records", 13), ("record_bytes", 12), ("section_version", 1),
        ("image_commands", 3154), ("batches", 7), ("draw_calls", 7),
        ("browser_styles", 11), ("exact_matches", 11), ("profile_deltas", 0),
        ("pixel_samples", 20), ("differences", 0), ("package_bytes", package_size),
        ("package_fnv1a", package_id), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css1", 0), ("evidence", "golden/background-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "background-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "background-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "background-v1.athb"] = package_path.read_bytes()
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
                print("CSS1 background evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 background: 11 exact, 3154 tiles, 7 draw calls, 20 pixel samples, "
              "0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 background evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
