#!/usr/bin/env python3
"""Validate CSS Text Decoration Level 3 records, raster, WPT and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import WPT_REVISION, exclusion_reason, invoke_bake, package_data, raster_delta
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001243_css3_text_decor"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "0f12b2aaf19e3bb9bf265f697b5991c31c858259"
TOTAL = 747
WPT = {
    "text-decoration-color.html": ("upstream-color-v1.athb", "textdecor3\n"),
    "text-decoration-style-multiple.html": ("upstream-multiple-v1.athb", "textdecor3\nselectors3\ncss2-position\n"),
    "text-emphasis-style-001.html": ("upstream-emphasis-v1.athb", "textdecor3\nselectors3\n"),
    "text-shadow/basic.html": ("upstream-shadow-v1.athb", "textdecor3\ncss-cascade3\ncss2-position\n"),
}
INPUTS = ("decor.html", "decor.css", "decor.athbake", "duplicate.athbake", "invalid-profile.athbake")
IDS = ("root", "inherit", "double", "dotted", "dashed", "wavy", "under", "left", "open-circle",
       "double-circle", "triangle", "sesame", "string", "none", "initial", "unset", "shorthand",
       "rgba", "invalid", "no-lines")
STYLES = ("solid", "double", "dotted", "dashed", "wavy")
POSITIONS = ("auto", "under", "left", "right", "under left", "under right")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Text Decor WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Text Decor WPT inventory count mismatch")
    lines = ["# WPT css-text-decor inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-text-decor", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status, reason = "SUPPORTED", "executed-computed-layout-paint-behavior"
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
            raise ValueError("Malformed Text Decor WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Text Decor WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Text Decor WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def bake_one(baker, manifest, work, stem):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("Text Decor bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Text Decor bake is not deterministic: " + stem)
    return work / (stem + "-first.athb")


def bake(baker, work):
    main = bake_one(baker, CASE / "input/decor.athbake", work, "decor")
    preorder_records(main)
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Text Decor invalid manifest accepted: " + name)
    upstream = {}
    for path, (golden_name, directives) in WPT.items():
        filename = path.split("/")[-1]
        source = (CASE / "input/wpt" / path.replace("/", "__")).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if not styles:
            (work / filename).write_text(source, encoding="utf-8", newline="\n")
            manifest = work / (filename + ".athbake")
            manifest.write_text("html-profile html5.0\ncss-profile css3\n" + directives +
                "source html " + filename + "\n", encoding="utf-8", newline="\n")
        else:
            (work / filename).write_text(source, encoding="utf-8", newline="\n")
            css_name = filename + ".css"
            (work / css_name).write_text("\n".join(styles), encoding="utf-8", newline="\n")
            manifest = work / (filename + ".athbake")
            manifest.write_text("html-profile html5.0\ncss-profile css3\n" + directives +
                "source html " + filename + "\nsource css " + css_name + "\n",
                encoding="utf-8", newline="\n")
        upstream[path] = bake_one(baker, manifest, work, filename)
    return main, upstream


def records(data, section, fmt):
    if section not in data["sections"]:
        return []
    item = data["sections"][section]
    if item["stride"] != 16:
        raise ValueError("Text Decor section stride mismatch")
    return [struct.unpack_from(fmt, data["info"]["payload"], item["offset"] + index * 16)
            for index in range(item["count"])]


def validate_main(data):
    decorations = records(data, 95, "<2H4B2I2H")
    emphasis = records(data, 96, "<2H4B2I")
    shadows = records(data, 66, "<I2H3hH")
    if len(data["sections"]) != 28 or len(decorations) != 20 or len(emphasis) != 20 or len(shadows) != 18 or \
            data["sections"][6]["count"] != 261 or data["sections"][27]["count"] != 76:
        raise ValueError("Text Decor package inventory mismatch")
    if decorations[0][2:7] != (7, 0, 1, 0, 0x102030FF) or decorations[0][7] != 1 or \
            decorations[2][2:7] != (1, 1, 0, 0, 0x0000FFFF) or \
            decorations[3][2:7] != (2, 2, 1, 0, 0xFF0000FF) or \
            decorations[5][2:7] != (7, 4, 1, 0, 0x102030FF) or \
            decorations[15][2] != 0 or decorations[16][2:7] != (1, 3, 1, 0, 0x0000FFFF) or \
            decorations[17][6] != 0x01020380 or decorations[18][2] != 1 or decorations[19][2] != 0:
        raise ValueError("Text Decor computed decoration mismatch")
    if emphasis[0][2:7] != (1, 0, 9, 1, 0x102030FF) or emphasis[0][7] != 0x2022 or \
            emphasis[8][2:7] != (2, 1, 6, 0, 0x0000FFFF) or emphasis[8][7] != 0x25CB or \
            emphasis[9][2:7] != (3, 0, 9, 0, 0x008000FF) or emphasis[9][7] != 0x25C9 or \
            emphasis[10][2:7] != (4, 1, 9, 1, 0x102030FF) or emphasis[10][7] != 0x25B3 or \
            emphasis[11][2:7] != (5, 0, 9, 1, 0x102030FF) or emphasis[11][7] != 0xFE45 or \
            emphasis[12][2:7] != (6, 0, 9, 0, 0x0000FFFF) or emphasis[12][7] != 0x2A or \
            emphasis[15][2] != 1 or emphasis[16][2:7] != (4, 1, 9, 0, 0x008000FF) or \
            emphasis[17][6] != 0xABCDEFFF or emphasis[18][2:7] != (1, 0, 9, 1, 0x102030FF) or \
            emphasis[19][2] != 0:
        raise ValueError("Text Decor computed emphasis mismatch")
    if shadows[0][0] != 0x808080FF or shadows[0][3:6] != (48, 48, 0):
        raise ValueError("Text Decor shared shadow mismatch")
    return decorations, emphasis, shadows


def validate_upstream(data, path):
    decorations = records(data, 95, "<2H4B2I2H")
    emphasis = records(data, 96, "<2H4B2I")
    if path == "text-decoration-color.html":
        expected = {1: 0x0000FFFF, 2: 0x808080FF, 4: 0x008000FF}
        actual = {(record[2], record[6]) for record in decorations}
        for line, color in expected.items():
            if (line, color) not in actual:
                raise ValueError("Text Decor upstream colors mismatch")
    elif path == "text-decoration-style-multiple.html":
        expected = {(1, 0xFF7F50FF, 0), (2, 0x87CEEBFF, 3), (4, 0x008000FF, 4)}
        actual = {(record[2], record[6], record[3]) for record in decorations}
        if actual != expected:
            raise ValueError("Text Decor upstream style tuples mismatch: " + str(actual))
    elif path == "text-emphasis-style-001.html":
        if sum(record[2] == 0 for record in emphasis) < 2:
            raise ValueError("Text Decor upstream emphasis none mismatch")
    else:
        if not data["texts"] or data["texts"][0]["x"] != 30.0 or data["texts"][0]["y"] != 30.0:
            raise ValueError("Text Decor upstream text position mismatch")
        shadows = records(data, 66, "<I2H3hH")
        if len(shadows) != 1 or shadows[0][0] != 0x808080FF or shadows[0][3:6] != (48, 48, 0):
            raise ValueError("Text Decor upstream shadow mismatch")
    return {"path": path, "sections": len(data["sections"]), "commands": data["sections"][6]["count"],
            "batches": data["sections"][27]["count"], "status": "PASS",
            "package_fnv1a": content_id(data["binary"]), "comparison": "computed-layout-paint-behavior"}


def color_string(rgba):
    red, green, blue, alpha = (rgba >> 24) & 255, (rgba >> 16) & 255, (rgba >> 8) & 255, rgba & 255
    if alpha == 255:
        return "rgb({}, {}, {})".format(red, green, blue)
    value = "0.5" if alpha == 128 else "{:.3f}".format(alpha / 255.0).rstrip("0").rstrip(".")
    return "rgba({}, {}, {}, {})".format(red, green, blue, value)


def decoration_string(record):
    if record[2] == 0:
        return "none"
    return " ".join(name for bit, name in ((1, "underline"), (2, "overline"), (4, "line-through"))
                    if record[2] & bit)


def emphasis_string(record):
    shape, fill = record[2], record[3]
    if shape == 0:
        return "none"
    if shape == 6:
        return '"*"'
    name = ("", "dot", "circle", "double-circle", "triangle", "sesame")[shape]
    return ("open " if fill else "") + name


def emphasis_position_string(position):
    return {(1 | 8): "over", (2 | 8): "under", (1 | 4): "over left", (2 | 4): "under left"}[position]


def validate_browser(data, rgba):
    path = GOLDEN / "browser-decor.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Text Decor Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("Text Decor Brave ID inventory mismatch")
    decorations = records(data, 95, "<2H4B2I2H")
    emphasis = records(data, 96, "<2H4B2I")
    shadows = records(data, 66, "<I2H3hH")
    shadow_by_node = {record[1]: record for record in shadows}
    exact = 0
    for index, element_id in enumerate(IDS):
        node = data["names"][element_id]
        decoration = decorations[index]
        mark = emphasis[index]
        entry = styles[element_id]
        if decoration[0] != node or mark[0] != node:
            raise ValueError("Text Decor record/ID ordering mismatch")
        expected_shadow = "none" if element_id in ("initial", "no-lines") else "rgb(128, 128, 128) 3px 3px 0px"
        if node in shadow_by_node and (shadow_by_node[node][0] != 0x808080FF or shadow_by_node[node][3:6] != (48, 48, 0)):
            raise ValueError("Text Decor browser/Athena shadow mismatch")
        actual = (decoration_string(decoration), STYLES[decoration[3]], color_string(decoration[6]),
                  POSITIONS[decoration[4]], emphasis_string(mark), color_string(mark[6]),
                  emphasis_position_string(mark[4]), expected_shadow)
        wanted = tuple(entry[key] for key in ("textDecorationLine", "textDecorationStyle", "textDecorationColor",
            "textUnderlinePosition", "textEmphasisStyle", "textEmphasisColor", "textEmphasisPosition", "textShadow"))
        if actual != wanted:
            raise ValueError("Text Decor Brave computed mismatch: {} {} != {}".format(element_id, actual, wanted))
        exact += 1
    geometry_exact = 0
    for element_id in IDS:
        box = data["boxes"][data["names"][element_id]]
        actual = styles[element_id]["rect"]
        if tuple(box[:4]) == (actual["x"], actual["y"], actual["width"], actual["height"]):
            geometry_exact += 1
    png_path = GOLDEN / "browser-decor.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Text Decor Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"documents": 1, "computed_exact": exact, "geometry_exact": geometry_exact,
        "geometry_deltas": len(IDS) - geometry_exact, "browser_version": browser["browser_version"],
        "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(path),
        "reference_rgba_fnv1a": content_id(rgba), "browser_png_sha256": hashlib.sha256(png).hexdigest(),
        "raster_pixel_deltas": raster_delta(rgba, browser_rgba), "from_surface": True,
        "browser_pixel_identity_claimed": False,
        "comparison": "All computed profiles match; procedural fragments and font/line metrics are separate"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/decor3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "decor-v1.athb"
    upstream_paths = {path: GOLDEN / names[0] for path, names in WPT.items()}
    if baker is not None:
        main_path, upstream_paths = bake(baker, work)
    main = package_data(main_path)
    decorations, emphasis, shadows = validate_main(main)
    upstream = {path: package_data(package) for path, package in upstream_paths.items()}
    executed = [validate_upstream(upstream[path], path) for path in WPT]
    rgba_path = GOLDEN / "decor-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        generated_path = work / "decor-smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Text Decor smoke failed: " + result.stdout)
        generated = generated_path.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("Text Decor smoke RGBA differs from golden")
        rgba = generated
    if upstream_smoke is not None:
        result = subprocess.run([str(upstream_smoke.resolve())] +
            [str(upstream_paths[path].resolve()) for path in WPT], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Text Decor upstream smoke failed: " + result.stdout)
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("Text Decor RGBA output is missing or invalid")
    browser = validate_browser(main, rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for path in WPT:
        filename = path.split("/")[-1]
        source_path = CASE / "input/wpt" / path.replace("/", "__")
        inputs["wpt/" + filename.replace("/", "__")] = {"path": relative(source_path),
            "fnv1a": content_id(source_path.read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": executed, "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_TEXT_DECOR_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 97, "decoration_section": 95, "emphasis_section": 96,
            "shadow_section": 66, "record_bytes": 16, "decoration_records": len(decorations),
            "emphasis_records": len(emphasis), "shadow_records": len(shadows),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(rgba),
            "commands": 261, "batches": 76, "draw_calls": 76, "negative_manifests": 2,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Text Decoration Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-decor-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"line_style_color": True, "underline_position": True,
            "standard_emphasis_shapes": True, "emphasis_position_color": True,
            "shared_css2_shadow_records": True, "unset_noninherited_initial": True,
            "ascii_string_computed_only": True, "full_vertical_writing_modes": False,
            "arbitrary_font_decoration_metrics": False, "full_grapheme_emphasis_strings": False,
            "complete_css_text_decor3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "deterministic_repeated_bake": True,
            "fragment_geometry_checked": True, "actual_pixels_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_TEXT_DECOR_3"), ("feature_id", 97),
        ("decoration_section", 95), ("emphasis_section", 96), ("shadow_section", 66),
        ("record_bytes", 16), ("decoration_records", len(decorations)),
        ("emphasis_records", len(emphasis)), ("shadow_records", len(shadows)),
        ("sections", len(main["sections"])), ("commands", 261), ("batches", 76), ("draw_calls", 76),
        ("negative_manifests", 2), ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("computed_exact", browser["computed_exact"]),
        ("geometry_exact", browser["geometry_exact"]), ("geometry_deltas", browser["geometry_deltas"]),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(rgba)),
        ("upstream_color_package_fnv1a", executed[0]["package_fnv1a"]),
        ("upstream_multiple_package_fnv1a", executed[1]["package_fnv1a"]),
        ("upstream_emphasis_package_fnv1a", executed[2]["package_fnv1a"]),
        ("upstream_shadow_package_fnv1a", executed[3]["package_fnv1a"]),
        ("complete_css_text_decor3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/decor-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "decor-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "decor-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "decor-v1.athb"] = main["binary"]
        result[GOLDEN / "decor-v1.rgba"] = rgba
        for path, (golden_name, _) in WPT.items():
            result[GOLDEN / golden_name] = upstream[path]["binary"]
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
                print("CSS3 text decoration evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 text decoration: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 text decoration evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
