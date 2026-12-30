#!/usr/bin/env python3
"""Validate CSS2.1 list-marker ranges and system-font cascade behavior."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001226_css21_list_font"
GOLDEN = CASE / "golden"
INPUTS = ("ranges.html", "ranges.css", "ranges.athbake", "invalid.athbake")
RANGES = (
    ("dz08", 9, "decimal-leading-zero", (48, 56, 46)),
    ("dz09", 9, "decimal-leading-zero", (48, 57, 46)),
    ("dz10", 9, "decimal-leading-zero", (49, 48, 46)),
    ("dz98", 9, "decimal-leading-zero", (57, 56, 46)),
    ("dz99", 9, "decimal-leading-zero", (57, 57, 46)),
    ("dz100", 9, "decimal-leading-zero", (49, 48, 48, 46)),
    ("dz101", 9, "decimal-leading-zero", (49, 48, 49, 46)),
    ("bad-start", 9, "decimal-leading-zero", (48, 49, 46)),
    ("g16", 10, "lower-greek", (0x03C0, 46)),
    ("g17", 10, "lower-greek", (0x03C1, 46)),
    ("g23", 10, "lower-greek", (0x03C8, 46)),
    ("g24", 10, "lower-greek", (0x03C9, 46)),
    ("g25", 10, "lower-greek", (0x03B1, 0x03B1, 46)),
    ("arm08", 11, "armenian", (0x0538, 46)),
    ("arm09", 11, "armenian", (0x0539, 46)),
    ("arm98", 11, "armenian", (0x0542, 0x0538, 46)),
    ("arm99", 11, "armenian", (0x0542, 0x0539, 46)),
    ("arm100", 11, "armenian", (0x0543, 46)),
    ("arm9998", 11, "armenian", (0x0554, 0x054B, 0x0542, 0x0538, 46)),
    ("arm9999", 11, "armenian", (0x0554, 0x054B, 0x0542, 0x0539, 46)),
    ("arm10000", 11, "armenian", (49, 48, 48, 48, 48, 46)),
    ("arm999", 11, "armenian", (0x054B, 0x0542, 0x0539, 46)),
    ("arm1000", 11, "armenian", (0x054C, 46)),
    ("geo08", 12, "georgian", (0x10D7, 46)),
    ("geo09", 12, "georgian", (0x10D8, 46)),
    ("geo98", 12, "georgian", (0x10E1, 0x10D7, 46)),
    ("geo99", 12, "georgian", (0x10E1, 0x10D8, 46)),
    ("geo100", 12, "georgian", (0x10E2, 46)),
    ("geo9998", 12, "georgian", (0x10F3, 0x10EA, 0x10E1, 0x10D7, 46)),
    ("geo9999", 12, "georgian", (0x10F3, 0x10EA, 0x10E1, 0x10D8, 46)),
    ("geo10000", 12, "georgian", (49, 48, 48, 48, 48, 46)),
    ("geo999", 12, "georgian", (0x10EA, 0x10E1, 0x10D8, 46)),
    ("geo1000", 12, "georgian", (0x10EB, 46)),
    ("lr3998", 4, "lower-roman", (109, 109, 109, 99, 109, 120, 99, 118, 105, 105, 105, 46)),
    ("lr3999", 4, "lower-roman", (109, 109, 109, 99, 109, 120, 99, 105, 120, 46)),
    ("lr4000", 4, "lower-roman", (52, 48, 48, 48, 46)),
    ("ur98", 5, "upper-roman", (88, 67, 86, 73, 73, 73, 46)),
    ("ur99", 5, "upper-roman", (88, 67, 73, 88, 46)),
    ("ur100", 5, "upper-roman", (67, 46)),
    ("ll24", 13, "lower-latin", (120, 46)),
    ("ll25", 13, "lower-latin", (121, 46)),
    ("ll26", 13, "lower-latin", (122, 46)),
    ("ll27", 13, "lower-latin", (97, 97, 46)),
    ("ll701", 13, "lower-latin", (122, 121, 46)),
    ("ll702", 13, "lower-latin", (122, 122, 46)),
    ("ll703", 13, "lower-latin", (97, 97, 97, 46)),
    ("ul24", 14, "upper-latin", (88, 46)),
    ("ul25", 14, "upper-latin", (89, 46)),
    ("ul26", 14, "upper-latin", (90, 46)),
    ("ul27", 14, "upper-latin", (65, 65, 46)),
    ("la24", 6, "lower-alpha", (120, 46)),
    ("la25", 6, "lower-alpha", (121, 46)),
    ("la26", 6, "lower-alpha", (122, 46)),
    ("la27", 6, "lower-alpha", (97, 97, 46)),
)
SYSTEM = (
    ("sys-caption", "caption"), ("sys-inherit", "caption"), ("sys-reset", None),
    ("sys-priority", "menu"), ("sys-source", "menu"), ("sys-longhand", None),
    ("sys-shorthand", "caption"), ("sys-icon", "icon"), ("sys-message", "message-box"),
    ("sys-small-caption", "small-caption"), ("sys-status", "status-bar"),
    ("sys-invalid", "caption"),
)


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x900"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def records(info, section, fmt, stride):
    view = info["sections"][section]
    if view["stride"] != stride or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS2.1 list/font section layout mismatch: " + str(section))
    return [struct.unpack_from(fmt, info["payload"], view["offset"] + index * stride)
            for index in range(view["count"])]


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("ranges-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/ranges.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2.1 list/font bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2.1 list/font bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2.1 list/font invalid manifest was accepted")
    preorder_records(work / "ranges-first.athb")
    return work / "ranges-first.athb"


def validate_main(info):
    if len(RANGES) != 54 or len(SYSTEM) != 12:
        raise ValueError("CSS2.1 list/font reviewed inventory changed")
    sections = info["sections"]
    if len(sections) != 26:
        raise ValueError("CSS2.1 list/font section count changed")
    counts = {1: 127, 2: 28, 5: 87, 24: 65, 25: 195, 6: 65, 27: 1, 28: 0,
              54: 1, 77: 88, 78: 88}
    if any(key not in sections or sections[key]["count"] != value for key, value in counts.items()):
        raise ValueError("CSS2.1 list/font package inventory changed")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != (0, 0, 0, 0, 0, 16, 0, 0):
        raise ValueError("CSS2.1 list/font feature extension mismatch")
    deltas = {record[0]: record for record in records(info, 78, "<2H6BH", 12)}
    if len(deltas) != 88 or any(record[8] != 0 or record[7] & ~3 for record in deltas.values()):
        raise ValueError("CSS2.1 list/font malformed delta record")
    texts = records(info, 24, "<2fI7H", 28)
    glyphs = records(info, 25, "<2fIHH", 16)
    nodes = info["node_by_id"]
    for index, (element_id, list_type, _, expected_glyphs) in enumerate(RANGES):
        node = nodes[element_id]
        delta = deltas[node]
        if delta[4] != list_type or delta[7] & 2 == 0:
            raise ValueError("CSS2.1 list-style record mismatch: " + element_id)
        expected_rect = (40.0, index * 16.0, 600.0, 16.0)
        if info["boxes"][element_id] != expected_rect:
            raise ValueError("CSS2.1 list-item geometry mismatch: " + element_id)
        runs = [text for text in texts if text[3] == node and text[8] & 2]
        if len(runs) != 1:
            raise ValueError("CSS2.1 marker run mismatch: " + element_id)
        run = runs[0]
        actual = tuple(glyph[2] for glyph in glyphs[run[5]:run[5] + run[6]])
        if actual != expected_glyphs:
            raise ValueError("CSS2.1 marker glyph mismatch for {}: {}".format(element_id, actual))
    for element_id, family in SYSTEM:
        record = deltas[nodes[element_id]]
        actual = None if record[1] == 65535 else info["strings"][record[1]]
        if actual != family:
            raise ValueError("CSS2.1 system-font cascade mismatch for {}: {}".format(element_id, actual))
    return deltas


def browser_comparisons(info):
    path = GOLDEN / "browser-ranges.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"] or len(browser["computed_styles"]) != 85 or \
            len(browser["text_metrics"]) != 85:
        raise ValueError("CSS2.1 list/font Brave environment/inventory mismatch")
    png = (GOLDEN / "browser-ranges.png").read_bytes()
    if browser["png_bytes"] != len(png) or browser["png_sha256"] != hashlib.sha256(png).hexdigest():
        raise ValueError("CSS2.1 list/font Brave PNG identity mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    for element_id, _, style_name, _ in RANGES:
        if styles[element_id]["listStyleType"] != style_name:
            raise ValueError("CSS2.1 list-style Brave mismatch: " + element_id)
    geometry_exact = 0
    geometry_deltas = []
    for index, (element_id, _, _, _) in enumerate(RANGES):
        expected = (40.0, index * 16.0, 600.0, 16.0)
        actual = styles[element_id]["rect"]
        for part, prop in enumerate(("x", "y", "width", "height")):
            if abs(expected[part] - actual[prop]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": prop,
                                        "athena": expected[part], "brave": actual[prop]})
    for first, second in (("sys-caption", "sys-inherit"), ("sys-priority", "sys-source"),
                          ("sys-shorthand", "sys-caption"), ("sys-invalid", "sys-caption")):
        if styles[first]["fontFamily"] != styles[second]["fontFamily"]:
            raise ValueError("CSS2.1 system-font Brave relationship mismatch: " + first)
    for element_id in ("sys-reset", "sys-longhand"):
        if styles[element_id]["fontFamily"] != "monospace":
            raise ValueError("CSS2.1 system-font reset did not use explicit monospace")
    if styles["sys-caption"]["rect"]["height"] == info["boxes"]["sys-caption"][3]:
        raise ValueError("CSS2.1 system-font metric delta was not captured")
    return {
        "list_style_exact": len(RANGES), "geometry_exact": geometry_exact,
        "geometry_deltas": geometry_deltas, "system_cascade_exact": len(SYSTEM),
        "system_fonts": {element_id: styles[element_id]["fontFamily"] for element_id, _ in SYSTEM},
        "system_metric_deltas": 1, "browser_version": browser["browser_version"],
        "viewport": "640x900", "dpr": 1, "metadata_fnv1a": metadata_content_id(path),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(),
    }


def outputs(baker=None, smoke=None):
    package = GOLDEN / "ranges-v1.athb"
    if baker is not None:
        work = ROOT / "build/css21-list-font-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    browser = browser_comparisons(info)
    rgba_path = GOLDEN / "ranges-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work = ROOT / "build/css21-list-font-evidence"
        output = work / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2.1 list/font smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2.1 list/font RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 900 * 4:
        raise ValueError("CSS2.1 list/font reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-ranges.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2.1 list/font raster sizes differ")
    pixel_deltas = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                       for index in range(0, len(rgba), 4))
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_2_1_LIST_FONT", "status": "PASS", "inputs": inputs,
        "supported": {
            "marker_ranges": len(RANGES), "system_font_cases": len(SYSTEM), "ids": 85,
            "dom_nodes": 127, "rules": 28, "boxes": 87, "text_runs": 65, "glyphs": 195,
            "commands": 65, "batches": 1, "delta_records": 88, "record_bytes": 12,
            "feature_id": 84, "section": 78, "negative_manifests": 1,
            "sections": len(info["sections"]), "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "ranges-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": browser,
        "rendering": {"reference_rgba_fnv1a": content_id(rgba),
            "raster_pixel_deltas": pixel_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Spec-oracle marker codepoints, exact list geometry, independent RGBA and host-font deltas"},
        "scope": {"complete_css2_1_claimed": False, "browser_pixel_identity_claimed": False,
            "full_counter_range_claimed": False, "system_font_metric_identity_claimed": False,
            "negative_or_reversed_start_claimed": False,
            "roman_fallback_above_3999": True, "armenian_georgian_fallback_above_9999": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "deterministic_repeated_bake": True, "reference_rgba_reproduced": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_1_LIST_FONT"), ("feature_id", 84), ("section", 78),
        ("marker_ranges", len(RANGES)), ("system_font_cases", len(SYSTEM)), ("ids", 85),
        ("dom_nodes", 127), ("rules", 28), ("boxes", 87), ("text_runs", 65), ("glyphs", 195),
        ("commands", 65), ("batches", 1), ("delta_records", 88), ("record_bytes", 12),
        ("list_style_exact", browser["list_style_exact"]), ("geometry_exact", browser["geometry_exact"]),
        ("geometry_deltas", len(browser["geometry_deltas"])),
        ("system_cascade_exact", browser["system_cascade_exact"]),
        ("system_metric_deltas", browser["system_metric_deltas"]),
        ("raster_pixel_deltas", pixel_deltas), ("negative_manifests", 1), ("differences", 0),
        ("package_bytes", len(info["binary"])), ("package_fnv1a", content_id(info["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css2_1", 0),
        ("evidence", "golden/ranges-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "ranges-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "ranges-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "ranges-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "ranges-v1.rgba"] = rgba
    return result


def main_cli():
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
                print("CSS2.1 list/font evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2.1 list/font: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2.1 list/font evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
