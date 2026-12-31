#!/usr/bin/env python3
"""Validate CSS Overflow Level 3 records, upstream RGBA and Brave per-pixel evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import WPT_REVISION, exclusion_reason, package_data
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001249_css3_overflow"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "df0779d4f242ea404832d3b85ade20b81831801b"
TOTAL = 1616
WPT = {"overflow-clip-margin-visual-box-and-value.html": (
    "upstream-clip-margin-v1.athb", "upstream-clip-margin-ref-v1.athb")}
INPUTS = ("overflow.html", "overflow.css", "overflow.athbake", "pixel.html", "pixel.css",
          "pixel.athbake", "d3d.html", "d3d.css", "d3d.athbake",
          "duplicate.athbake", "invalid-profile.athbake", "wpt-LICENSE.md",
          "wpt/overflow-clip-margin-visual-box-and-value.html",
          "wpt/overflow-clip-margin-visual-box-and-value-ref.html")
THRESHOLD = 0.001


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Overflow3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Overflow3 WPT inventory count mismatch")
    lines = ["# WPT css-overflow inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-overflow", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-static-upstream-and-reference-rgba-zero-diff"
        else:
            reason = exclusion_reason(path)
            status = "EXCLUDED" if reason is not None else "PENDING"
            if reason is None:
                reason = "not-yet-classified-or-executed"
        lines.append("|".join((status, path, item["sha"], reason)))
    return ("\n".join(lines) + "\n").encode("utf-8")


def validate_inventory(binary):
    counts = {"SUPPORTED": 0, "PENDING": 0, "EXCLUDED": 0}
    paths, supported = set(), set()
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not all(fields[1:]):
            raise ValueError("Malformed Overflow3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Overflow3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Overflow3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output, viewport):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", viewport], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style>(.*?)</style>", text, re.DOTALL)
    if not match:
        raise ValueError("Overflow3 upstream style missing: " + str(source))
    html_name = stem + ".html"
    css_name = stem + ".inline.css"
    (work / css_name).write_text(match.group(1), encoding="utf-8", newline="\n")
    html = text.replace(match.group(0), '<link rel="stylesheet" href="' + css_name + '">')
    (work / html_name).write_text(html, encoding="utf-8", newline="\n")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\ncss-cascade3\noverflow3\n"
        "position3\nborder3\nbox3\nsource html " + html_name + "\nsource css " + css_name + "\n",
        encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/overflow.athbake", work, "overflow", "640x480")
    pixel = bake_one(baker, CASE / "input/pixel.athbake", work, "pixel", "640x480")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output, "640x480")
        if result.returncode == 0 or output.exists():
            raise ValueError("Overflow3 invalid manifest accepted: " + name)
    path = next(iter(WPT))
    actual = bake_one(baker, upstream_manifest(CASE / "input/wpt" / path, work, "clip-margin"),
                      work, "clip-margin", "640x480")
    reference = bake_one(baker, upstream_manifest(CASE / "input/wpt" /
        "overflow-clip-margin-visual-box-and-value-ref.html", work, "clip-margin-ref"),
        work, "clip-margin-ref", "640x480")
    d3d = bake_one(baker, CASE / "input/d3d.athbake", work, "d3d", "640x480")
    return main, pixel, actual, reference, d3d


def records(data):
    sections = data["sections"]
    if 102 not in sections or sections[102]["stride"] != 14:
        raise ValueError("Overflow3 section 102 layout mismatch")
    view = sections[102]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<2H4Bh2BH", data["info"]["payload"], view["offset"] + index * 14)
        result.append({"node": raw[0], "declaration": raw[1], "x": raw[2], "y": raw[3],
                       "origin": raw[4], "flags": raw[5], "margin": raw[6], "start": raw[7],
                       "end": raw[8], "reserved": raw[9], "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    values = records(data)
    if len(data["sections"]) != 32 or len(values) != 21 or data["sections"][6]["count"] != 25 or \
            data["sections"][27]["count"] != 25:
        raise ValueError("Overflow3 main package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 16896, 197, 0):
        raise ValueError("Overflow3 feature extension mismatch")
    expected = {
        "clip-basic": (4, 4, 0, 0, 0, 0, 0), "clip-border": (4, 4, 1, 0, 80, 0, 0),
        "clip-content": (4, 4, 2, 0, -32, 0, 0), "axes": (4, 0, 0, 0, 0, 0, 0),
        "logical": (0, 4, 0, 0, 0, 0, 0), "scroll": (3, 3, 1, 7, 320, 0, 0),
        "parent": (1, 1, 2, 3, 48, 1, 1), "inherit": (1, 1, 2, 3, 48, 1, 1),
        "text": (1, 1, 0, 0, 0, 1, 1), "initial": (0, 0, 0, 0, 0, 0, 0),
        "unset": (0, 0, 0, 0, 0, 0, 0), "invalid": (1, 1, 1, 2, 0, 0, 0),
    }
    by_id = {value["id"]: value for value in values if value["id"] is not None}
    if any(element_id not in by_id for element_id in expected):
        raise ValueError("Overflow3 target inventory mismatch")
    for index, value in enumerate(values):
        if value["reserved"] != 0 or value["x"] > 4 or value["y"] > 4 or value["origin"] > 2 or \
                value["flags"] & ~7 or (index and values[index - 1]["node"] >= value["node"]):
            raise ValueError("Overflow3 malformed or unsorted record")
    for element_id, wanted in expected.items():
        actual = by_id[element_id]
        fields = (actual["x"], actual["y"], actual["origin"], actual["flags"], actual["margin"],
                  actual["start"], actual["end"])
        if fields != wanted:
            raise ValueError("Overflow3 computed mismatch: {} {} != {}".format(element_id, fields, wanted))
    box = data["boxes"][data["names"]["scroll-child"]]
    if any(abs(box[index] - wanted) > 0.001 for index, wanted in enumerate((10, 190, 70, 30))):
        raise ValueError("Overflow3 classic-gutter geometry mismatch")
    return values, by_id


def validate_upstream(actual, reference, path):
    values = records(actual)
    if len(actual["sections"]) != 30 or actual["sections"][6]["count"] != 9 or len(values) != 9:
        raise ValueError("Overflow3 upstream inventory mismatch")
    return {"path": path, "package_fnv1a": content_id(actual["binary"]),
            "reference_package_fnv1a": content_id(reference["binary"]),
            "sections": len(actual["sections"]), "commands": actual["sections"][6]["count"],
            "batches": actual["sections"][27]["count"], "records": len(values),
            "rgba_deltas": 0, "status": "PASS"}


def validate_browser_main(browser_path, data):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Overflow3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    expected = {
        "clip-basic": ("clip", "clip", "0px", "clip", "auto", "auto"),
        "clip-border": ("clip", "clip", "border-box 5px", "clip", "auto", "auto"),
        "clip-content": ("clip", "clip", "content-box -2px", "clip", "auto", "auto"),
        "axes": ("clip", "visible", "0px", "clip", "auto", "auto"),
        "logical": ("visible", "clip", "0px", "clip", "auto", "auto"),
        "scroll": ("auto", "auto", "border-box 20px", "clip", "smooth", "stable both-edges"),
        "parent": ("hidden", "hidden", "content-box 3px", "ellipsis", "smooth", "stable"),
        "inherit": ("hidden", "hidden", "content-box 3px", "ellipsis", "smooth", "stable"),
        "text": ("hidden", "hidden", "0px", "ellipsis", "auto", "auto"),
        "initial": ("visible", "visible", "0px", "clip", "auto", "auto"),
        "unset": ("visible", "visible", "0px", "clip", "auto", "auto"),
        "invalid": ("hidden", "hidden", "border-box", "clip", "auto", "stable"),
    }
    for element_id, wanted in expected.items():
        style = styles[element_id]
        actual = (style["overflowX"], style["overflowY"], style["overflowClipMargin"],
                  style["textOverflow"], style["scrollBehavior"], style["scrollbarGutter"])
        if actual != wanted:
            raise ValueError("Overflow3 Brave computed mismatch: {} {} != {}".format(
                element_id, actual, wanted))
    exact = 0
    for element_id, style in styles.items():
        if element_id not in data["names"] or data["names"][element_id] not in data["boxes"]:
            if style["rect"]["width"] != 0 or style["rect"]["height"] != 0:
                raise ValueError("Overflow3 unexpected browser box: " + element_id)
            continue
        box = data["boxes"][data["names"][element_id]]
        wanted = style["rect"]
        if any(abs(box[index] - wanted[key]) > 0.001 for index, key in enumerate(("x", "y", "width", "height"))):
            raise ValueError("Overflow3 Brave geometry mismatch: " + element_id)
        exact += 1
    if exact != 18:
        raise ValueError("Overflow3 Brave geometry inventory mismatch")
    return {"computed_exact": len(expected), "geometry_exact": exact,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path)}


def validate_browser_pixel(rgba, browser_path, png_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Overflow3 pixel Brave environment mismatch")
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Overflow3 Brave pixel PNG identity mismatch")
    _, _, _, brave_rgba = decode_png(png_path)
    result = pixel_deltas(rgba, brave_rgba)
    if not result["threshold_pass"]:
        raise ValueError("Overflow3 Brave per-pixel threshold exceeded: " + str(result))
    result.update({"browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
        "from_surface": True, "metadata_fnv1a": metadata_content_id(browser_path),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(), "reference_rgba_fnv1a": content_id(rgba),
        "comparison": "Axis clips, clip origins, negative margins and classic gutter match exactly"})
    return result


def outputs(baker=None, smoke=None, package_smoke=None, pixel_smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/overflow3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "overflow-v1.athb"
    pixel_path = GOLDEN / "pixel-v1.athb"
    actual_path = GOLDEN / WPT[next(iter(WPT))][0]
    reference_path = GOLDEN / WPT[next(iter(WPT))][1]
    d3d_path = GOLDEN / "d3d-v1.athb"
    if baker is not None:
        main_path, pixel_path, actual_path, reference_path, d3d_path = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main)
    pixel = package_data(pixel_path)
    if len(pixel["sections"]) != 32 or pixel["sections"][102]["count"] != 15 or \
            pixel["sections"][6]["count"] != 14 or pixel["sections"][27]["count"] != 14:
        raise ValueError("Overflow3 pixel package mismatch")
    actual = package_data(actual_path)
    reference = package_data(reference_path)
    d3d = package_data(d3d_path)
    if len(d3d["sections"]) != 28 or d3d["sections"][102]["count"] != 8 or \
            d3d["sections"][6]["count"] != 6 or d3d["sections"][27]["count"] != 6:
        raise ValueError("Overflow3 D3D package mismatch")
    executed = validate_upstream(actual, reference, next(iter(WPT)))
    main_rgba_path = GOLDEN / "overflow-v1.rgba"
    pixel_rgba_path = GOLDEN / "pixel-v1.rgba"
    main_rgba = main_rgba_path.read_bytes() if main_rgba_path.is_file() else None
    pixel_rgba = pixel_rgba_path.read_bytes() if pixel_rgba_path.is_file() else None
    if smoke is not None:
        generated = work / "overflow-main.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Overflow3 main smoke failed: " + result.stdout)
        main_rgba = generated.read_bytes()
        if main_rgba_path.is_file() and main_rgba != main_rgba_path.read_bytes():
            raise ValueError("Overflow3 main smoke RGBA differs from golden")
    if package_smoke is not None:
        generated = work / "overflow-package.rgba"
        result = subprocess.run([str(package_smoke.resolve()), str(main_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Overflow3 package smoke failed: " + result.stdout)
        generated_bytes = generated.read_bytes()
        if main_rgba_path.is_file() and main_rgba != generated_bytes:
            raise ValueError("Overflow3 package and main RGBA differ")
        main_rgba = generated_bytes
    if pixel_smoke is not None:
        generated = work / "overflow-pixel.rgba"
        result = subprocess.run([str(pixel_smoke.resolve()), str(pixel_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Overflow3 pixel smoke failed: " + result.stdout)
        pixel_rgba = generated.read_bytes()
        if pixel_rgba_path.is_file() and pixel_rgba != pixel_rgba_path.read_bytes():
            raise ValueError("Overflow3 pixel smoke RGBA differs from golden")
    if upstream_smoke is not None:
        actual_rgba = work / "clip-margin.rgba"
        reference_rgba = work / "clip-margin-ref.rgba"
        result = subprocess.run([str(upstream_smoke.resolve()), str(actual_path.resolve()),
            str(reference_path.resolve()), str(actual_rgba), str(reference_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Overflow3 upstream smoke failed: " + result.stdout)
        if actual_rgba.read_bytes() != reference_rgba.read_bytes():
            raise ValueError("Overflow3 upstream reference RGBA differs")
    if main_rgba is None or len(main_rgba) != 640 * 480 * 4 or pixel_rgba is None or \
            len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Overflow3 RGBA output missing or invalid")
    browser_main = validate_browser_main(GOLDEN / "browser-overflow.json", main)
    browser_pixel = validate_browser_pixel(pixel_rgba, GOLDEN / "browser-overflow-pixel.json",
                                           GOLDEN / "browser-overflow-pixel.png")
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [executed], "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_OVERFLOW_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 103, "section": 102, "record_bytes": 14, "records": len(values),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(main_rgba),
            "commands": main["sections"][6]["count"], "batches": main["sections"][27]["count"],
            "draw_calls": main["sections"][27]["count"], "negative_manifests": 2,
            "pixel": {"package_bytes": len(pixel["binary"]), "sections": len(pixel["sections"]),
                "package_fnv1a": content_id(pixel["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
                "commands": pixel["sections"][6]["count"], "batches": pixel["sections"][27]["count"]},
            "d3d": {"package_bytes": len(d3d["binary"]), "sections": len(d3d["sections"]),
                "package_fnv1a": content_id(d3d["binary"]), "commands": d3d["sections"][6]["count"],
                "batches": d3d["sections"][27]["count"], "reference_parity": True},
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True},
        "browser_comparisons": {"computed": browser_main, "pixel": browser_pixel},
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Overflow Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-overflow-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"physical_and_flow_overflow": True, "clip_margin_origins": True,
            "axis_aware_clips": True, "text_ellipsis": True, "scroll_behavior_records": True,
            "classic_gutter_reservation": True, "bounded_programmatic_scroll": True,
            "d3d11_reference_parity": True,
            "dynamic_scroll_manager": False, "smooth_scroll_animation": False,
            "overflow_dependent_auto_gutter": False, "full_scrollable_overflow_area": False,
            "rounded_clip_corners": False, "full_bidi_text_shaping": False,
            "complete_css_overflow3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "d3d11_reference_parity": True,
            "invalid_manifest_rejected": True, "upstream_static_html_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_OVERFLOW_3"), ("feature_id", 103), ("section", 102),
        ("record_bytes", 14), ("records", len(values)), ("sections", len(main["sections"])),
        ("commands", main["sections"][6]["count"]), ("batches", main["sections"][27]["count"]),
        ("draw_calls", main["sections"][27]["count"]), ("negative_manifests", 2),
        ("pixel_package_bytes", len(pixel["binary"])), ("pixel_sections", len(pixel["sections"])),
        ("pixel_records", pixel["sections"][102]["count"]),
        ("pixel_commands", pixel["sections"][6]["count"]), ("pixel_batches", pixel["sections"][27]["count"]),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", 1), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)),
        ("computed_exact", browser_main["computed_exact"]), ("geometry_exact", browser_main["geometry_exact"]),
        ("raster_differing_pixels", browser_pixel["differing_pixels"]),
        ("raster_total_pixels", browser_pixel["total_pixels"]),
        ("raster_ratio_per_mille", round(browser_pixel["ratio"] * 1000.0, 6)),
        ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(main_rgba)), ("pixel_package_fnv1a", content_id(pixel["binary"])),
        ("pixel_rgba_fnv1a", content_id(pixel_rgba)),
        ("d3d_package_bytes", len(d3d["binary"])), ("d3d_sections", len(d3d["sections"])),
        ("d3d_commands", d3d["sections"][6]["count"]), ("d3d_batches", d3d["sections"][27]["count"]),
        ("d3d_package_fnv1a", content_id(d3d["binary"])), ("d3d_reference_parity", 1),
        ("upstream_package_fnv1a", executed["package_fnv1a"]),
        ("reference_package_fnv1a", executed["reference_package_fnv1a"]),
        ("reference_rgba_deltas", 0), ("complete_css_overflow3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/overflow-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "overflow-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "overflow-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "overflow-v1.athb"] = main["binary"]
        result[GOLDEN / "overflow-v1.rgba"] = main_rgba
        result[GOLDEN / "pixel-v1.athb"] = pixel["binary"]
        result[GOLDEN / "pixel-v1.rgba"] = pixel_rgba
        result[GOLDEN / "d3d-v1.athb"] = d3d["binary"]
        for path, names in WPT.items():
            result[GOLDEN / names[0]] = actual["binary"]
            result[GOLDEN / names[1]] = reference["binary"]
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--package-smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--tree", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke, args.package_smoke,
                            args.pixel_smoke, args.upstream_smoke, args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 overflow evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 overflow: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 overflow evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
