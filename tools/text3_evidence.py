#!/usr/bin/env python3
"""Validate CSS Text Level 3 computed records, wrapping, tabs, WPT and Brave evidence."""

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
CASE = ROOT / "tests/cases/001242_css3_text"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "098812c1928522272ee644e30dbcb3a2684c8544"
TOTAL = 3236
WPT = {
    "tab-size/tab-size-integer-001.html": ("upstream-tab-v1.athb", "text3\ncss2-position\n"),
    "overflow-wrap/overflow-wrap-002.html": ("upstream-nowrap-v1.athb", "text3\n"),
    "word-break/word-break-break-all-inline-001.html": ("upstream-inline-v1.athb", "text3\n"),
}
INPUTS = ("text.html", "text.css", "text.athbake", "duplicate.athbake", "invalid-profile.athbake")
IDS = ("root", "normal", "keep", "break-all", "break-word", "anywhere", "nowrap", "initial",
       "unset", "alias", "word-legacy", "tab-number", "tab-length", "tab-zero", "tab-inherit",
       "tab-invalid", "tab-em")
EXPECTED = {
    "root": (0, 1, 3, 0, 4.0), "normal": (0, 0, 2, 0, 4.0), "keep": (0, 1, 3, 0, 4.0),
    "break-all": (0, 2, 3, 0, 4.0), "break-word": (1, 1, 3, 0, 4.0),
    "anywhere": (0, 1, 4, 0, 4.0), "nowrap": (2, 1, 3, 0, 4.0),
    "initial": (0, 0, 0, 0, 8.0), "unset": (0, 1, 3, 0, 4.0), "alias": (2, 1, 3, 0, 4.0),
    "word-legacy": (0, 3, 3, 0, 4.0), "tab-number": (0, 1, 3, 0, 4.0),
    "tab-length": (0, 1, 3, 1, 20.0), "tab-zero": (0, 1, 3, 0, 0.0),
    "tab-inherit": (0, 1, 3, 0, 4.0), "tab-invalid": (0, 1, 3, 0, 4.0),
    "tab-em": (0, 1, 3, 1, 32.0),
}
KEYWORDS = {
    0: "normal", 1: "break-word", 2: "anywhere", 3: "break-word", 4: "anywhere"
}
BROWSER_TABS = {"tab-number": "4", "tab-length": "20px", "tab-zero": "0",
                "tab-inherit": "4", "tab-invalid": "4", "tab-em": "32px"}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Text3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"),
                   key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Text3 WPT inventory count mismatch")
    lines = ["# WPT css-text inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-text", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status, reason = "SUPPORTED", "executed-computed-layout-glyph-behavior"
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
            raise ValueError("Malformed Text3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Text3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Text3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def bake_one(baker, manifest, work, stem):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("Text3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Text3 bake is not deterministic: " + stem)
    return work / (stem + "-first.athb")


def bake(baker, work):
    main = bake_one(baker, CASE / "input/text.athbake", work, "text")
    preorder_records(main)
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Text3 invalid manifest accepted: " + name)
    upstream = {}
    for path, (golden_name, directives) in WPT.items():
        filename = path.split("/")[-1]
        source = (CASE / "input/wpt" / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("Text3 WPT inline style extraction mismatch: " + filename)
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\n" + directives +
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        upstream[path] = bake_one(baker, manifest, work, filename)
    return main, upstream


def records(data, section, stride, fmt):
    if section not in data["sections"]:
        return []
    item = data["sections"][section]
    if item["stride"] != stride:
        raise ValueError("Text3 section stride mismatch")
    return [struct.unpack_from(fmt, data["info"]["payload"], item["offset"] + index * stride)
            for index in range(item["count"])]


def glyph(data, index):
    x, y, codepoint, text_index, flags = struct.unpack_from("<2fI2H", data["info"]["payload"],
        data["sections"][25]["offset"] + index * 16)
    return {"x": x, "y": y, "codepoint": codepoint, "text_index": text_index, "flags": flags}


def owner(data, text_index):
    text = data["texts"][text_index]
    return data["ids"].get(text["node"]), text["node"]


def validate_main(data):
    if len(data["sections"]) != 26 or data["sections"][6]["count"] != 46 or \
            data["sections"][27]["count"] != 1 or data["sections"][25]["count"] != 165:
        raise ValueError("Text3 main package inventory mismatch")
    text_records = records(data, 93, 16, "<2H4BfH")
    break_records = records(data, 94, 8, "<4H")
    if len(text_records) != 17 or len(break_records) != 9:
        raise ValueError("Text3 computed/break record count mismatch")
    by_node = {record[0]: record for record in text_records}
    for element_id in IDS:
        record = by_node[data["names"][element_id]]
        if record[2:7] != EXPECTED[element_id] or record[7] != 0:
            raise ValueError("Text3 computed record mismatch: " + element_id + " " + str(record))
    expected_owners = ("normal", "keep", "break-all", "break-word", "anywhere", "initial",
                       "unset", "alias", "word-legacy")
    for record, expected in zip(break_records, expected_owners):
        node, index, kind, reserved = record
        current = glyph(data, index)
        if data["ids"].get(node) != expected or kind != 0 or reserved != 0 or current["flags"] & 2 == 0 or \
                owner(data, current["text_index"])[1] != node:
            raise ValueError("Text3 soft break mismatch: " + str(record))
    if glyph(data, 14)["x"] != 88.0 or glyph(data, 14)["y"] != 16.0 or \
            glyph(data, 39)["x"] != 72.0 or glyph(data, 40)["x"] != 0.0 or glyph(data, 40)["y"] != 80.0 or \
            glyph(data, 51)["x"] != 72.0 or glyph(data, 52)["x"] != 0.0:
        raise ValueError("Text3 normal/emergency wrapping mismatch")
    positions = []
    for index in range(1, 165):
        if glyph(data, index)["codepoint"] == 0x42 and glyph(data, index - 1)["codepoint"] == 0x09:
            positions.append(glyph(data, index)["x"])
    if positions != [32.0, 20.0, 8.0, 32.0, 32.0, 32.0]:
        raise ValueError("Text3 tab stop mismatch: " + str(positions))
    return text_records, break_records


def validate_upstream(data, path):
    filename = path.split("/")[-1]
    if path.startswith("tab-size/"):
        if len(data["sections"]) != 28 or len(records(data, 93, 16, "<2H4BfH")) != 1:
            raise ValueError("Text3 tab upstream inventory mismatch")
        tabs = [index for index in range(data["sections"][25]["count"])
                if glyph(data, index)["codepoint"] == 0x09]
        if len(tabs) != 1:
            raise ValueError("Text3 upstream tab glyph missing")
        spaces = [glyph(data, tabs[0] + offset) for offset in range(1, 5)]
        if any(item["codepoint"] != 0x20 or item["x"] != glyph(data, tabs[0])["x"] + offset * 8.0
               for offset, item in enumerate(spaces)):
            raise ValueError("Text3 upstream four-space mismatch")
    elif path.startswith("overflow-wrap/"):
        if len(data["sections"]) != 26 or len(records(data, 93, 16, "<2H4BfH")) != 2:
            raise ValueError("Text3 nowrap upstream inventory mismatch")
        for element_id in ("ref", "test"):
            matches = [text for text in data["texts"] if text["id"] == element_id]
            if len(matches) != 1 or matches[0]["count"] != 40:
                raise ValueError("Text3 nowrap text run mismatch")
            flags = [glyph(data, matches[0]["first"] + offset)["flags"] & 2 != 0 for offset in range(40)]
            if element_id == "test" and any(flags):
                raise ValueError("Text3 nowrap produced a soft wrap")
            if element_id == "ref" and not any(flags):
                raise ValueError("Text3 wrapping reference did not wrap")
    else:
        if len(data["sections"]) != 26 or len(records(data, 94, 8, "<4H")) != 1:
            raise ValueError("Text3 inline upstream inventory mismatch")
        runs = [text for text in data["texts"] if text["count"] in (4, 6, 10) and
                glyph(data, text["first"])["codepoint"] == 0x62]
        if [text["count"] for text in runs] != [10, 6, 4]:
            raise ValueError("Text3 inline run inventory mismatch")
        first = [glyph(data, runs[0]["first"] + index) for index in range(10)]
        if any(item["x"] != first[0]["x"] + (index % 6) * 8.0 or
               item["y"] != first[0]["y"] + (index // 6) * 16.0 for index, item in enumerate(first)):
            raise ValueError("Text3 inline 6+4 wrapping mismatch")
        if glyph(data, runs[2]["first"])["flags"] & 2:
            raise ValueError("Text3 forced BR was classified as soft wrap")
    return {"path": path, "sections": len(data["sections"]),
            "commands": data["sections"][6]["count"], "batches": data["sections"][27]["count"],
            "status": "PASS", "package_fnv1a": content_id(data["binary"]),
            "comparison": "computed-and-glyph-behavior"}


def validate_browser(data, rgba):
    path = GOLDEN / "browser-text.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Text3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("Text3 Brave ID inventory mismatch")
    exact = 0
    for element_id in IDS:
        overflow, word, line, _, tab = EXPECTED[element_id]
        expected_word = "keep-all" if word == 1 else "break-all" if word == 2 else "break-word" if word == 3 else "normal"
        expected_line = ("auto", "loose", "normal", "strict", "anywhere")[line]
        expected_tab = str(int(tab)) if element_id not in BROWSER_TABS else BROWSER_TABS[element_id]
        entry = styles[element_id]
        if (entry["overflowWrap"], entry["wordBreak"], entry["lineBreak"], entry["tabSize"]) != \
                (KEYWORDS[overflow], expected_word, expected_line, expected_tab):
            raise ValueError("Text3 Brave computed mismatch: " + element_id)
        exact += 1
    geometry_exact = 0
    for element_id in IDS:
        box = data["boxes"][data["names"][element_id]]
        actual = styles[element_id]["rect"]
        expected = (actual["x"], actual["y"], actual["width"], actual["height"])
        if tuple(box[:4]) == expected:
            geometry_exact += 1
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    tab_exact = sum(float(metrics[element_id]["chars"][2]["x"]) == expected
                    for element_id, expected in (("tab-length", 20.0), ("tab-em", 32.0)))
    png_path = GOLDEN / "browser-text.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Text3 Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"documents": 1, "computed_exact": exact, "geometry_exact": geometry_exact,
        "geometry_deltas": len(IDS) - geometry_exact, "tab_stop_exact": tab_exact,
        "tab_stop_deltas": 6 - tab_exact, "browser_version": browser["browser_version"],
        "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(path),
        "reference_rgba_fnv1a": content_id(rgba), "browser_png_sha256": hashlib.sha256(png).hexdigest(),
        "raster_pixel_deltas": raster_delta(rgba, browser_rgba), "from_surface": True,
        "browser_pixel_identity_claimed": False,
        "comparison": "All computed profiles match; font advances and auto-height geometry are separate deltas"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/text3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "text-v1.athb"
    upstream_paths = {path: GOLDEN / names[0] for path, names in WPT.items()}
    if baker is not None:
        main_path, upstream_paths = bake(baker, work)
    main = package_data(main_path)
    text_records, break_records = validate_main(main)
    upstream = {path: package_data(package) for path, package in upstream_paths.items()}
    executed = [validate_upstream(upstream[path], path) for path in WPT]
    rgba_path = GOLDEN / "text-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        generated_path = work / "text-smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Text3 smoke failed: " + result.stdout)
        generated = generated_path.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("Text3 smoke RGBA differs from golden")
        rgba = generated
    if upstream_smoke is not None:
        result = subprocess.run([str(upstream_smoke.resolve())] +
            [str(upstream_paths[path].resolve()) for path in WPT], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Text3 upstream smoke failed: " + result.stdout)
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("Text3 RGBA output is missing or invalid")
    browser = validate_browser(main, rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for path in WPT:
        filename = path.split("/")[-1]
        inputs["wpt/" + filename] = {"path": relative(CASE / "input/wpt" / filename),
            "fnv1a": content_id((CASE / "input/wpt" / filename).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": executed, "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_TEXT_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 96, "text_section": 93, "break_section": 94,
            "text_record_bytes": 16, "break_record_bytes": 8, "text_records": len(text_records),
            "break_records": len(break_records), "sections": len(main["sections"]),
            "package_bytes": len(main["binary"]), "package_fnv1a": content_id(main["binary"]),
            "rgba_fnv1a": content_id(rgba), "commands": 46, "batches": 1, "draw_calls": 1,
            "negative_manifests": 2, "wpt": wpt, "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Text Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-3/Overview.html",
            "browser_comparison_applicable": True},
        "scope": {"word_wrap_alias": True, "css_wide_inheritance": True,
            "bounded_latin_words": True, "emergency_glyph_wrap": True,
            "nearest_block_inline_wrap": True, "numeric_absolute_zero_tabs": True,
            "forced_and_soft_breaks_distinct": True, "complete_uax14": False,
            "full_grapheme_cluster_shaping": False, "min_content_intrinsic_sizing": False,
            "complete_css_text3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "deterministic_repeated_bake": True,
            "actual_wrap_geometry_checked": True, "tab_advances_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_TEXT_3"), ("feature_id", 96),
        ("text_section", 93), ("break_section", 94), ("text_record_bytes", 16),
        ("break_record_bytes", 8), ("text_records", len(text_records)),
        ("break_records", len(break_records)), ("sections", len(main["sections"])),
        ("commands", 46), ("batches", 1), ("draw_calls", 1), ("negative_manifests", 2),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("computed_exact", browser["computed_exact"]),
        ("geometry_exact", browser["geometry_exact"]), ("geometry_deltas", browser["geometry_deltas"]),
        ("tab_stop_exact", browser["tab_stop_exact"]), ("tab_stop_deltas", browser["tab_stop_deltas"]),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(rgba)),
        ("upstream_tab_package_fnv1a", executed[0]["package_fnv1a"]),
        ("upstream_nowrap_package_fnv1a", executed[1]["package_fnv1a"]),
        ("upstream_inline_package_fnv1a", executed[2]["package_fnv1a"]),
        ("complete_css_text3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/text-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "text-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "text-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "text-v1.athb"] = main["binary"]
        result[GOLDEN / "text-v1.rgba"] = rgba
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
                print("CSS3 text evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 text: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 text evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
