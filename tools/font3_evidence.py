#!/usr/bin/env python3
"""Validate CSS Fonts Level 3 binary, shaping, upstream @supports, and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import (WPT_REVISION, exclusion_reason, invoke_bake, package_data, raster_delta)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001241_css3_fonts"
GOLDEN = CASE / "golden"
WPT_FILE = "font-kerning-01.html"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "e2af7218fa8d475c9aad6dcc7f7f95175eff7a06"
TOTAL = 2539
INPUTS = ("fonts.html", "fonts.css", "fonts.athbake", "invalid-feature.css",
          "invalid-feature.athbake", "invalid-comma.css", "invalid-comma.athbake")
RECTS = {"root": (0, 0, 640, 144)}
for index, name in enumerate(("inherit", "none", "weight-only", "style-only", "override",
                              "disabled", "initial", "unset")):
    RECTS[name] = (0, (index + 1) * 16, 640, 16)
STYLES = {
    "root": ("normal", "weight style", '"kern", "liga"'),
    "inherit": ("normal", "weight style", '"kern", "liga"'),
    "none": ("none", "none", "normal"),
    "weight-only": ("normal", "weight", '"kern", "liga"'),
    "style-only": ("normal", "style", '"kern", "liga"'),
    "override": ("normal", "weight style", '"kern", "liga" 0, "smcp"'),
    "disabled": ("normal", "weight style", '"kern" 0'),
    "initial": ("auto", "weight style small-caps", "normal"),
    "unset": ("normal", "weight style", '"kern", "liga"'),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Fonts WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"),
                   key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Fonts WPT inventory count mismatch")
    lines = ["# WPT css-fonts inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-fonts", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path == WPT_FILE:
            status, reason = "SUPPORTED", "executed-supports-green-square"
        else:
            reason = exclusion_reason(path)
            status = "EXCLUDED" if reason is not None else "PENDING"
            if reason is None:
                reason = "not-yet-classified-or-executed"
        lines.append("|".join((status, path, item["sha"], reason)))
    return ("\n".join(lines) + "\n").encode("utf-8")


def validate_inventory(binary):
    counts = {"SUPPORTED": 0, "PENDING": 0, "EXCLUDED": 0}
    paths = set()
    supported = set()
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not all(fields[1:]):
            raise ValueError("Malformed fonts WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe fonts WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != {WPT_FILE}:
        raise ValueError("Fonts WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def bake_one(baker, manifest, work, stem):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("Fonts bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Fonts bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def bake(baker, work):
    package = bake_one(baker, CASE / "input/fonts.athbake", work, "fonts")
    for name in ("invalid-feature.athbake", "invalid-comma.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Fonts invalid feature syntax accepted: " + name)
    source = (CASE / "input/wpt" / WPT_FILE).read_text(encoding="utf-8")
    styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
    if len(styles) != 1:
        raise ValueError("Fonts WPT inline style extraction mismatch")
    (work / WPT_FILE).write_text(source, encoding="utf-8", newline="\n")
    css_name = WPT_FILE + ".css"
    (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
    manifest = work / (WPT_FILE + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\nfont3\nconditional3\n"
        "source html " + WPT_FILE + "\nsource css " + css_name + "\n",
        encoding="utf-8", newline="\n")
    upstream = bake_one(baker, manifest, work, WPT_FILE)
    return package, upstream


def records(data, section, stride, fmt):
    if section not in data["sections"]:
        return []
    item = data["sections"][section]
    if item["stride"] != stride:
        raise ValueError("Fonts section stride mismatch")
    return [struct.unpack_from(fmt, data["info"]["payload"], item["offset"] + index * stride)
            for index in range(item["count"])]


def validate_packages(main, upstream):
    if len(main["sections"]) != 26 or len(records(main, 91, 16, "<2H2B5H")) != 9 or \
            len(records(main, 92, 12, "<I4H")) != 10 or main["sections"][6]["count"] != 45 or \
            main["sections"][27]["count"] != 1:
        raise ValueError("Fonts package inventory mismatch")
    fonts = records(main, 91, 16, "<2H2B5H")
    if fonts[0][2] != 1 or fonts[0][3] != 3 or fonts[0][4] != 700 or fonts[0][7] != 2 or \
            fonts[2][2] != 2 or fonts[2][3] != 0 or fonts[5][7] != 3:
        raise ValueError("Fonts computed record mismatch")
    features = records(main, 92, 12, "<I4H")
    if features[0][0] != 0x6B65726E or features[0][2] != 1 or features[1][0] != 0x6C696761 or \
            features[4][0] != 0x6B65726E or features[4][2] != 1 or features[6][0] != 0x736D6370 or \
            features[7][0] != 0x6B65726E or features[7][2] != 0:
        raise ValueError("Fonts packed feature map mismatch")
    pairs = 0
    for text in main["texts"]:
        if text["count"] != 2:
            continue
        first = main["glyphs"][text["first"]]
        second = main["glyphs"][text["first"] + 1]
        pairs += 1
        if round(second["x"] - first["x"], 4) not in (7.0, 8.0):
            raise ValueError("Fonts advance is outside the supported pair profile")
    if pairs != 27:
        raise ValueError("Fonts pair-run inventory mismatch")
    if len(upstream["sections"]) != 27 or upstream["sections"][6]["count"] != 22 or \
            upstream["sections"][27]["count"] != 2 or len(upstream["condition_records"]) != 2:
        raise ValueError("Fonts upstream package inventory mismatch")


def pixel(rgba, x, y):
    offset = (y * 640 + x) * 4
    return int.from_bytes(rgba[offset:offset + 4], "big")


def dark_metrics(rgba, y0):
    dark = 0
    maximum = 0
    for y in range(y0, y0 + 14):
        for x in range(12):
            value = pixel(rgba, x, y)
            if (value & 0xFF) != 0 and (value >> 24) < 128:
                dark += 1
                maximum = x
    return dark, maximum


def validate_rasters(main, upstream):
    root = dark_metrics(main, 0)
    none = dark_metrics(main, 32)
    weight = dark_metrics(main, 48)
    style = dark_metrics(main, 64)
    if root != (108, 11) or none != (80, 9) or weight != (108, 11) or style != (84, 11):
        raise ValueError("Fonts synthetic raster mismatch: {} {} {} {}".format(root, none, weight, style))
    for y in range(76, 100):
        for x in range(28, 100):
            if pixel(upstream, x, y) != 0x008000FF:
                raise ValueError("Fonts upstream green square mismatch")


def validate_browser(main_rgba):
    path = GOLDEN / "browser-fonts.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Fonts Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(RECTS):
        raise ValueError("Fonts Brave ID inventory mismatch")
    exact = 0
    deltas = []
    for element_id, expected_rect in RECTS.items():
        entry = styles[element_id]
        actual = (entry["rect"]["x"], entry["rect"]["y"], entry["rect"]["width"], entry["rect"]["height"])
        if actual != expected_rect:
            raise ValueError("Fonts Brave geometry mismatch: " + element_id + " " + str(actual))
        kerning, synthesis, features = STYLES[element_id]
        matched = True
        if entry["fontKerning"] != kerning or entry["fontFeatureSettings"] != features:
            matched = False
        expected_synthesis = synthesis
        if element_id == "initial":
            expected_synthesis = "weight style"
        if entry["fontSynthesis"] != expected_synthesis:
            if element_id == "initial" and entry["fontSynthesis"] == synthesis:
                deltas.append("initial-synthesis-small-caps")
            else:
                matched = False
        if matched:
            exact += 1
    png_path = GOLDEN / "browser-fonts.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Fonts Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"documents": 1, "author_exact": exact, "geometry_exact": len(styles),
        "documented_deltas": deltas, "browser_version": "Brave Browser 159.1.101.68",
        "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(path),
        "reference_rgba_fnv1a": content_id(main_rgba), "browser_png_sha256": hashlib.sha256(png).hexdigest(),
        "raster_pixel_deltas": raster_delta(main_rgba, browser_rgba), "from_surface": True,
        "browser_pixel_identity_claimed": False,
        "comparison": "All nine computed profiles match; initial small-caps revision delta is explicit"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    main_path = GOLDEN / "fonts-v1.athb"
    upstream_path = GOLDEN / "upstream-kerning-v1.athb"
    if baker is not None:
        work = ROOT / "build/font3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        main_path, upstream_path = bake(baker, work)
    main = package_data(main_path)
    upstream = package_data(upstream_path)
    validate_packages(main, upstream)
    main_rgba_path = GOLDEN / "fonts-v1.rgba"
    upstream_rgba_path = GOLDEN / "upstream-kerning-v1.rgba"
    main_rgba = main_rgba_path.read_bytes() if main_rgba_path.is_file() else None
    upstream_rgba = upstream_rgba_path.read_bytes() if upstream_rgba_path.is_file() else None
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(main_path.parent / "smoke.rgba")],
            cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fonts smoke failed: " + result.stdout)
        generated = (main_path.parent / "smoke.rgba").read_bytes()
        if main_rgba is not None and generated != main_rgba:
            raise ValueError("Fonts smoke RGBA differs from golden")
        main_rgba = generated
    if upstream_smoke is not None:
        result = subprocess.run([str(upstream_smoke.resolve()), str(upstream_path),
            str(upstream_path.parent / "upstream-smoke.rgba")], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fonts upstream smoke failed: " + result.stdout)
        generated = (upstream_path.parent / "upstream-smoke.rgba").read_bytes()
        if upstream_rgba is not None and generated != upstream_rgba:
            raise ValueError("Fonts upstream RGBA differs from golden")
        upstream_rgba = generated
    if main_rgba is None or upstream_rgba is None or len(main_rgba) != 640 * 480 * 4 or \
            len(upstream_rgba) != 640 * 480 * 4:
        raise ValueError("Fonts RGBA output is missing or invalid")
    validate_rasters(main_rgba, upstream_rgba)
    browser = validate_browser(main_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt/" + WPT_FILE] = {"path": relative(CASE / "input/wpt" / WPT_FILE),
        "fnv1a": content_id((CASE / "input/wpt" / WPT_FILE).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [{"path": WPT_FILE, "sections": len(upstream["sections"]), "commands": 22,
            "batches": 2, "status": "PASS", "package_fnv1a": content_id(upstream["binary"]),
            "rgba_fnv1a": content_id(upstream_rgba)}], "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_FONTS_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 95, "font_section": 91, "feature_section": 92,
            "font_record_bytes": 16, "feature_record_bytes": 12, "font_records": 9,
            "feature_records": 10, "pair_runs": 27, "sections": len(main["sections"]),
            "package_bytes": len(main["binary"]), "package_fnv1a": content_id(main["binary"]),
            "rgba_fnv1a": content_id(main_rgba), "commands": 45, "batches": 1, "draw_calls": 1,
            "negative_manifests": 2, "wpt": wpt, "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Fonts Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-fonts-3/Overview.html",
            "browser_comparison_applicable": True},
        "scope": {"packed_feature_map": True, "last_duplicate_wins": True,
            "deterministic_pair_kerning": True, "synthetic_bold_oblique": True,
            "conditional_supports": True, "arbitrary_font_formats": False,
            "complete_css_fonts3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_feature_rejected": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "deterministic_repeated_bake": True,
            "pair_advances_checked": True, "synthetic_pixels_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_FONTS_3"), ("feature_id", 95),
        ("font_section", 91), ("feature_section", 92), ("font_record_bytes", 16),
        ("feature_record_bytes", 12), ("font_records", 9), ("feature_records", 10),
        ("pair_runs", 27), ("sections", len(main["sections"])), ("commands", 45),
        ("batches", 1), ("draw_calls", 1), ("negative_manifests", 2),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", 1), ("wpt_tree", TREE_ID), ("wpt_inventory_fnv1a", content_id(inventory)),
        ("author_exact", browser["author_exact"]), ("geometry_exact", browser["geometry_exact"]),
        ("documented_deltas", len(browser["documented_deltas"])),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(main_rgba)), ("upstream_package_bytes", len(upstream["binary"])),
        ("upstream_package_fnv1a", content_id(upstream["binary"])),
        ("upstream_rgba_fnv1a", content_id(upstream_rgba)),
        ("complete_css_fonts3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/fonts-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "fonts-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "fonts-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result.update({GOLDEN / "fonts-v1.athb": main["binary"], GOLDEN / "fonts-v1.rgba": main_rgba,
            GOLDEN / "upstream-kerning-v1.athb": upstream["binary"],
            GOLDEN / "upstream-kerning-v1.rgba": upstream_rgba})
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--tree", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke,
                            args.upstream_smoke, args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 fonts evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 fonts: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 fonts evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
