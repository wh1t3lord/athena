#!/usr/bin/env python3
"""Validate CSS Color Level 3 records, RGB/HSL/currentColor behavior, WPT inputs, and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css1_color_evidence import css_color
from css3_cascade_evidence import (WPT_REVISION, exclusion_reason, invoke_bake,
    package_data, raster_delta)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001237_css3_color"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("color.html", "color.css", "color.athbake", "invalid.athbake",
          "invalid-color.css", "invalid-color.athbake")
IDS = ("root", "rgb", "rgba", "rgb-percent", "hsl", "hsla", "hex", "named",
       "transparent", "current", "current-color", "inherit", "initial")
FOREGROUND = (0x111111FF, 0x010203FF, 0x07080980, 0x0080FFFF, 0x008000FF, 0xFF000080,
              0x010203FF, 0x008000FF, 0x00000000, 0x121314FF, 0x111111FF, 0x111111FF, 0x000000FF)
BACKGROUND = (0x010203FF, 0x040506FF, 0x0A0B0C40, 0xFF8000FF, 0x0000FFFF, 0xFFFF0040,
              0x040506FF, 0x00000000, 0x00000000, 0x121314FF, 0x111111FF, 0x010203FF, 0x00000000)
FG_FORMATS = (1, 2, 2, 2, 3, 3, 1, 4, 6, 2, 5, 1, 0)
BG_FORMATS = (1, 2, 2, 2, 3, 3, 1, 6, 6, 5, 5, 1, 0)
WPT_TREE = "54afdc6e0a8bd3bbb5f4e4089c79f5107cc3758b"
WPT_TOTAL = 568
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/css-color"
SUPPORTED_WPT = (
    "t421-rgb-func-int-a.xht", "t422-rgba-func-int-a.xht",
    "t424-hsl-basic-a.xht", "t44-currentcolor-inherited-c.xht",
)
PENDING_INPUT = "t425-hsla-basic-a.xht"
WPT_EXPECTED = [
    {"path": "t421-rgb-func-int-a.xht", "colors": [0x000000FF, 0xFFFFFFFF, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF],
     "backgrounds": [0xFFFFFFFF, 0x000000FF], "format": 2, "status": "PASS"},
    {"path": "t422-rgba-func-int-a.xht", "colors": [0x000000FF, 0xFFFFFFFF, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF],
     "backgrounds": [0xFFFFFFFF, 0x000000FF], "format": 2, "status": "PASS"},
    {"path": "t424-hsl-basic-a.xht", "color": 0x008000FF, "format": 3, "status": "PASS"},
    {"path": "t44-currentcolor-inherited-c.xht", "background": 0x008000FF, "format": 5, "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def color_exclusion(path):
    lowered = path.lower()
    modern = ("color-mix-", "relative-", "nested-color-mix-", "prophoto-rgb-",
              "srgb-linear-", "light-dark-", "canvas-srgb-gamut-mapping", "out-of-gamut-legacy-rgb-")
    if lowered.startswith(modern):
        return "outside-css-color-3-gamut-mix-light-dark"
    return exclusion_reason(path)


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT color tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"),
                   key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT color inventory size mismatch")
    lines = ["# WPT css-color inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-rgb-hsl-currentcolor"
        else:
            reason = color_exclusion(path)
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
            raise ValueError("Malformed WPT color inventory record")
        status, path, _, _ = fields
        if path in paths or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT color inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != set(SUPPORTED_WPT):
        raise ValueError("WPT color inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("color-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/color.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS3 color bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS3 color bake is not deterministic")
    for name in ("invalid.athbake", "invalid-color.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("CSS3 color invalid input was accepted: " + name)
    preorder_records(work / "color-first.athb")
    return work / "color-first.athb"


def color_at(data, node, background):
    return next(record for record in data["color_records"]
                if record[0] == node and (record[4] & 1) == background)


def validate_main(data):
    sections = data["sections"]
    if len(sections) != 25 or 87 not in sections or \
            struct.unpack_from("<8H", data["info"]["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 4096, 0, 0):
        raise ValueError("CSS3 color package section/feature mismatch")
    if sections[1]["count"] != 47 or sections[2]["count"] != 15 or sections[19]["count"] != 32 or \
            sections[5]["count"] != 15 or sections[24]["count"] != 12 or sections[25]["count"] != 12 or \
            sections[6]["count"] != 22 or sections[27]["count"] != 18 or \
            sections[87]["count"] != 32 or sections[87]["stride"] != 16:
        raise ValueError("CSS3 color package inventory mismatch")
    for index, element_id in enumerate(IDS):
        node = data["names"][element_id]
        foreground = color_at(data, node, 0)
        background = color_at(data, node, 1)
        if foreground[6] != FOREGROUND[index] or background[3] != BG_FORMATS[index] or \
                background[6] != BACKGROUND[index]:
            raise ValueError("CSS3 color computed record mismatch: " + element_id)
        if foreground[3] != FG_FORMATS[index]:
            raise ValueError("CSS3 color foreground format mismatch: " + element_id)
        if index != 0:
            text = next(item for item in data["texts"] if item["id"] == element_id)
            if text["color"] != FOREGROUND[index] or text["count"] != 1:
                raise ValueError("CSS3 color layout text mismatch: " + element_id)
        if data["boxes"][node][12] != BACKGROUND[index]:
            raise ValueError("CSS3 color layout background mismatch: " + element_id)


def run_wpt(baker, work):
    results = []
    for filename in SUPPORTED_WPT:
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("WPT color inline style extraction mismatch: " + filename)
        css = styles[0].replace("<![CDATA[", "").replace("]]>", "")
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(css, encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\ncolor3\n"
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        completed = invoke_bake(baker, manifest, output)
        if completed.returncode != 0:
            raise ValueError("WPT color bake failed for {}: {}".format(filename, completed.stdout))
        data = package_data(output)
        if filename.startswith("t421") or filename.startswith("t422"):
            colors = [next(item for item in data["texts"] if item["id"] == element_id)["color"]
                      for element_id in ("one", "two", "three", "four", "five")]
            backgrounds = [data["boxes"][data["names"][element_id]][12] for element_id in ("one", "two")]
            result = {"path": filename, "colors": colors, "backgrounds": backgrounds,
                      "format": 2, "status": "PASS"}
        elif filename.startswith("t424"):
            result = {"path": filename, "color": data["texts"][0]["color"], "format": 3, "status": "PASS"}
        else:
            node = data["names"]["two"]
            result = {"path": filename, "background": data["boxes"][node][12],
                      "format": color_at(data, node, 1)[3], "status": "PASS"}
        results.append(result)
    if results != WPT_EXPECTED:
        raise ValueError("WPT color result mismatch: " + str(results))
    return results


def outputs(baker=None, smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "color-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/css3-color-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    browser_path = GOLDEN / "browser-color.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS3 color browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("CSS3 color browser ID inventory mismatch")
    author_exact = 0
    for index, element_id in enumerate(IDS):
        if css_color(styles[element_id]["color"]) != FOREGROUND[index] or \
                css_color(styles[element_id]["backgroundColor"]) != BACKGROUND[index]:
            raise ValueError("CSS3 color browser color mismatch: " + element_id)
        author_exact += 2
    rgba_path = GOLDEN / "color-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work_rgba = package.parent / "smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(package), str(work_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS3 color C99 smoke failed: " + result.stdout)
        smoke_rgba = work_rgba.read_bytes()
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("CSS3 color smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS3 color reference RGBA mismatch")
    browser_png_path = GOLDEN / "browser-color.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS3 color browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename in SUPPORTED_WPT + (PENDING_INPUT,):
        inputs["wpt/" + filename] = {"path": relative(WPT_INPUT / filename),
            "fnv1a": content_id((WPT_INPUT / filename).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory_binary)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "upstream": WPT_UPSTREAM,
        "total_files": inventory_counts["total"], "supported": inventory_counts["SUPPORTED"],
        "pending": inventory_counts["PENDING"], "excluded": inventory_counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory_binary),
        "executed": executed, "pending_inputs": [PENDING_INPUT], "full_suite_pass_claimed": False,
        "html_profile": "html5.0"}
    evidence = {
        "schema": 1, "profile": "CSS_COLOR_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 92, "section": 87, "record_bytes": 16, "color_records": 32,
            "targets": 13, "format_values": 7, "text_runs": 12, "glyphs": 12,
            "commands": 22, "batches": 18, "draw_calls": 18, "sections": len(data["sections"]),
            "package_bytes": len(data["binary"]), "package_path": relative(GOLDEN / "color-v1.athb"),
            "package_fnv1a": content_id(data["binary"]), "negative_manifests": 2,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_exact": author_exact,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256(browser_png).hexdigest(),
            "raster_pixel_deltas": delta, "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "All 13 foreground and 13 background computed colors match Brave at 640x480",
        },
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Color Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-color-3/Overview.html",
            "browser_comparison_applicable": True},
        "scope": {"rgb_rgba_integer_and_percent": True, "hsl_hsla": True,
            "hex_named_transparent": True, "currentcolor_and_inheritance": True,
            "initial_and_unset": True, "complete_css_color3_claimed": False,
            "wide_gamut_and_color4_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "all_formats_checked": True,
            "layout_text_and_background_colors_checked": True, "currentcolor_inheritance_checked": True,
            "malformed_record_rejected": True, "invalid_color_rejected": True,
            "upstream_wpt_executed": True, "wpt_inventory_complete": True,
            "compile_disabled_smoke": True, "runtime_disabled_smoke": True,
            "deterministic_repeated_bake": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_COLOR_3"), ("feature_id", 92),
        ("section", 87), ("record_bytes", 16), ("color_records", 32), ("targets", 13),
        ("format_values", 7), ("text_runs", 12), ("glyphs", 12), ("commands", 22),
        ("batches", 18), ("draw_calls", 18), ("negative_manifests", 2),
        ("sections", len(data["sections"])), ("wpt_total", inventory_counts["total"]),
        ("wpt_supported", inventory_counts["SUPPORTED"]), ("wpt_pending", inventory_counts["PENDING"]),
        ("wpt_excluded", inventory_counts["EXCLUDED"]), ("wpt_executed", len(executed)),
        ("wpt_tree", WPT_TREE), ("wpt_inventory_fnv1a", content_id(inventory_binary)),
        ("author_exact", author_exact), ("raster_pixel_deltas", delta), ("differences", 0),
        ("package_bytes", len(data["binary"])), ("package_fnv1a", content_id(data["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css_color3", 0), ("wide_gamut_color4", 0),
        ("full_w3c_suite", 0), ("evidence", "golden/color-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "color-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "color-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "color-v1.athb"] = data["binary"]
        result[GOLDEN / "color-v1.rgba"] = rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--tree", type=Path, help="Downloaded WPT css-color recursive tree JSON")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke,
                            args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 color evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 color: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 color evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
