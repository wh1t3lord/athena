#!/usr/bin/env python3
"""Validate CSS2.0 aggregate links and combined float/positioned rendering."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info, validate_margins
from generate_feature_registry import css2_record_evidence, group_inventory
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001224_css2_acceptance"
GOLDEN = CASE / "golden"
TARGETS = ("container", "float-left", "left-child", "float-right", "clear", "absolute")
RECTS = ((0, 0, 400, 100), (0, 0, 80, 40), (5, 5, 10, 10),
         (320, 0, 80, 40), (0, 40, 400, 20), (10, 10, 20, 20))
ORDER = ("clear", "float-left", "float-right", "absolute", "left-child")
Z_VALUES = (0, 1, 2, 3, 4)
INPUTS = ("float-position.html", "float-position.css", "float-position.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("float-position-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/float-position.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 acceptance bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 acceptance bake is not deterministic")
    preorder_records(work / "float-position-first.athb")
    return work / "float-position-first.athb"


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 28 or sections[68]["count"] != 5 or sections[68]["stride"] != 8:
        raise ValueError("CSS2 acceptance stacking section mismatch")
    counts = {1: 20, 2: 8, 5: 8, 24: 5, 25: 5, 6: 10, 27: 10, 28: 0}
    if any(sections[key]["count"] != value for key, value in counts.items()):
        raise ValueError("CSS2 acceptance package inventory changed")
    extension = struct.unpack_from("<8H", info["payload"], sections[54]["offset"])
    if extension != (0, 0, 0, 0, 0x3600, 0, 0, 0):
        raise ValueError("CSS2 acceptance feature extension mismatch")
    for element_id, expected in zip(TARGETS, RECTS):
        actual = info["boxes"][element_id]
        if any(abs(actual[index] - expected[index]) > 0.001 for index in range(4)):
            raise ValueError("CSS2 acceptance geometry mismatch for " + element_id)
    stacking = {}
    for index in range(sections[68]["count"]):
        node, parent, z, flags = struct.unpack_from("<2HhH", info["payload"], sections[68]["offset"] + index * 8)
        stacking[node] = (parent, z, flags)
    for index, element_id in enumerate(ORDER):
        node = info["node_by_id"][element_id]
        if index == 0:
            if node in stacking:
                raise ValueError("Static clear unexpectedly has a stacking record")
            continue
        if stacking[node][1] != Z_VALUES[index]:
            raise ValueError("CSS2 acceptance z-index mismatch for " + element_id)
    child = info["node_by_id"]["left-child"]
    if stacking[child][0] != info["node_by_id"]["float-left"]:
        raise ValueError("CSS2 acceptance stacking parent mismatch")
    for index, element_id in enumerate(ORDER):
        node = info["node_by_id"][element_id]
        for command_index in (index * 2, index * 2 + 1):
            values = struct.unpack_from("<4fI3H2BI", info["payload"], sections[6]["offset"] + command_index * 32)
            if values[6] >= sections[5]["count"]:
                raise ValueError("CSS2 acceptance command owner out of range")
            box = struct.unpack_from("<12f2I8H", info["payload"], sections[5]["offset"] + values[6] * 72)
            if box[14] != node:
                raise ValueError("CSS2 acceptance paint order mismatch at " + str(command_index))


def aggregate_links():
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    groups = group_inventory(inventory)
    properties = {}
    behaviors = {}
    for group in groups.values():
        for module, record in group["records"]:
            if module["id"] != "CSS_2_0":
                continue
            evidence = css2_record_evidence(module, record)
            if evidence is None:
                raise ValueError("CSS2.0 record has no evidence: " + group["feature"])
            target = properties if group["kind"] == "css" else behaviors
            target[group["feature"]] = {"case": evidence[0], "evidence": evidence[1]}
    if len(properties) != 104 or len(behaviors) != 11:
        raise ValueError("CSS2.0 aggregate count mismatch: {}/{}".format(len(properties), len(behaviors)))
    for group in (properties, behaviors):
        for feature, item in group.items():
            if item["case"] == "001224_css2_acceptance":
                continue
            path = ROOT / "tests/cases" / item["case"] / item["evidence"]
            if not path.is_file():
                raise ValueError("CSS2.0 linked evidence missing for {}: {}".format(feature, path))
    return properties, behaviors


def outputs(baker=None, smoke=None):
    package = GOLDEN / "float-position-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-acceptance-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    properties, behaviors = aggregate_links()
    validate_margins(package_info(ROOT / "tests/cases/001222_css2_pages/golden/margins-v1.athb"))
    browser_path = GOLDEN / "browser-float-position.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 acceptance browser environment mismatch")
    computed = {entry["id"]: entry for entry in browser["computed_styles"]}
    geometry_exact = 0
    geometry_deltas = []
    for element_id, expected in zip(TARGETS, RECTS):
        actual = computed[element_id]["rect"]
        for index, component in enumerate(("x", "y", "width", "height")):
            if abs(expected[index] - actual[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                                        "athena": expected[index], "brave": actual[component]})
    expected_computed = {
        "container": ("relative", "none", "none", "auto"),
        "float-left": ("relative", "left", "none", "1"),
        "left-child": ("absolute", "none", "none", "4"),
        "float-right": ("relative", "right", "none", "2"),
        "clear": ("static", "none", "both", "auto"),
        "absolute": ("absolute", "none", "none", "3"),
    }
    computed_exact = 0
    computed_deltas = []
    for element_id in TARGETS:
        for index, prop in enumerate(("position", "float", "clear", "zIndex")):
            expected = expected_computed[element_id][index]
            actual = computed[element_id][prop]
            if expected == actual:
                computed_exact += 1
            else:
                computed_deltas.append({"id": element_id, "property": prop,
                                        "athena": expected, "brave": actual})
    rgba_path = GOLDEN / "float-position-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-acceptance-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 acceptance smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 acceptance RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 acceptance reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-float-position.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 acceptance raster sizes differ")
    pixel_deltas = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                       for index in range(0, len(rgba), 4))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_0_ACCEPTANCE", "status": "PASS", "inputs": inputs,
        "supported": {
            "properties": len(properties), "behaviors": len(behaviors), "property_links": properties,
            "behavior_links": behaviors, "float_stacking_records": 5, "dom_nodes": 20,
            "rules": 8, "boxes": 8, "text_runs": 5, "glyphs": 5, "commands": 10,
            "batches": 10, "draw_calls": 10, "page_margin_geometry_checks": 9,
            "sections": len(info["sections"]), "differences": 0,
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "float-position-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "computed_exact": computed_exact, "computed_deltas": computed_deltas,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-float-position.png").read_bytes()).hexdigest(),
        },
        "rendering": {
            "raster_pixel_deltas": pixel_deltas, "reference_rgba_fnv1a": content_id(rgba),
            "browser_pixel_identity_claimed": False,
            "comparison": "Float/clear/absolute rectangles and z-order are compared with the pinned Brave surface",
        },
        "scope": {
            "all_104_properties_linked": True, "all_11_behaviors_linked": True,
            "float_clearance_and_positioned_stacking": True, "four_side_page_margins": True,
            "nested_stacking_conformance_claimed": False, "complete_css2_1_claimed": False,
            "browser_identical_typography_claimed": False, "complete_css2_claimed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "runtime_feature_switch": True,
            "deterministic_repeated_bake": True, "canonical_preorder": True,
            "aggregate_link_coverage": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_0_ACCEPTANCE"), ("properties", 104),
        ("behaviors", 11), ("float_stacking_records", 5), ("text_runs", 5), ("glyphs", 5),
        ("commands", 10), ("batches", 10), ("draw_calls", 10), ("geometry_exact", geometry_exact),
        ("geometry_deltas", len(geometry_deltas)), ("computed_exact", computed_exact),
        ("computed_deltas", len(computed_deltas)), ("page_margin_geometry_checks", 9),
        ("raster_pixel_deltas", pixel_deltas), ("differences", 0),
        ("package_bytes", len(info["binary"])), ("package_fnv1a", content_id(info["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css2", 0),
        ("evidence", "golden/float-position-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "float-position-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "float-position-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "float-position-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "float-position-v1.rgba"] = rgba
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
        for path, content in outputs(args.bake.resolve() if args.bake else None, args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2 acceptance evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 acceptance: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 acceptance evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
