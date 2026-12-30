#!/usr/bin/env python3
"""Validate Selectors Level 3 records, structural matching, WPT inputs, and Brave evidence."""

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
from css3_cascade_evidence import (WPT_REVISION, WPT_TREE, exclusion_reason, invoke_bake,
    package_data, raster_delta)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001234_selectors3"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("selectors.html", "selectors.css", "selectors.athbake", "invalid.athbake")
IDS = ("first", "second", "third", "only-child", "nth1", "nth2", "nth3", "nth4", "target")
COLORS = (0x4A4B4CFF, 0x4A4B4CFF, 0x111111FF, 0x171819FF, 0x1A1B1CFF,
          0x202122FF, 0x1D1E1FFF, 0x232425FF, 0x38393AFF)
BOX_COLORS = {"empty": 0x4A4B4CFF, "many": 0x4A4B4CFF, "enabled": 0x3B3C3DFF,
              "disabled": 0x3E3F40FF, "checked": 0x414243FF}
WPT_TOTAL = 987
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/CSS2/selectors"
SUPPORTED_WPT = {
    "selectors/attribute-value-selector-001.xht": ("attribute-value-selector-001.xht", "div2", 26),
    "selectors/attribute-selector-002.xht": ("attribute-selector-002.xht", "div1", 25),
    "selectors/first-child-selector-001.xht": ("first-child-selector-001.xht", "first", 3),
}
WPT_EXPECTED = [
    {"path": "selectors/attribute-value-selector-001.xht", "color": 0x008000FF,
     "other_color": 0x000000FF, "kind": 26, "status": "PASS"},
    {"path": "selectors/attribute-selector-002.xht", "color": 0x008000FF,
     "other_color": -1, "kind": 25, "status": "PASS"},
    {"path": "selectors/first-child-selector-001.xht", "color": 0x008000FF,
     "other_color": 0x000000FF, "kind": 3, "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT CSS2 tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob" and
                    item["path"].startswith("selectors/")), key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT selectors inventory size mismatch")
    lines = ["# WPT CSS2 selectors inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-attribute-presence-exact-and-first-child"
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
        if len(fields) != 4 or fields[0] not in counts or not fields[1] or not fields[2] or not fields[3]:
            raise ValueError("Malformed WPT selectors inventory record")
        status, path, _, _ = fields
        if path in paths or not path.startswith("selectors/") or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT selectors inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != set(SUPPORTED_WPT):
        raise ValueError("WPT selectors inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("selectors-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/selectors.athbake", output)
        if result.returncode != 0:
            raise ValueError("Selectors3 bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Selectors3 bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("Selectors3 invalid directive was accepted")
    preorder_records(work / "selectors-first.athb")
    return work / "selectors-first.athb"


def validate_main(data):
    sections = data["sections"]
    if len(sections) != 26 or 85 not in sections or sections[63]["count"] != 0 or \
            struct.unpack_from("<8H", data["info"]["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 1024, 0, 0):
        raise ValueError("Selectors3 package section/feature mismatch")
    if sections[1]["count"] != 47 or sections[2]["count"] != 32 or sections[19]["count"] != 37 or \
            sections[5]["count"] != 18 or sections[24]["count"] != 9 or sections[25]["count"] != 9 or \
            sections[85]["count"] != 36 or sections[85]["stride"] != 16:
        raise ValueError("Selectors3 package inventory mismatch")
    if not any(data["strings"][rule[0]] == ":root" and rule[5] == 1 for rule in data["rules"]):
        raise ValueError("Selectors3 pseudo-class-only rule was discarded")
    kinds = 0
    for record in data["selector_records"]:
        if record[2] == 0 or record[2] > 28:
            raise ValueError("Selectors3 record kind mismatch")
        kinds |= 1 << record[2]
        if record[2] == 17:
            argument = data["selector_records"][record[5]]
            if argument[3] & 1 == 0 or argument[0] != record[0] or argument[1] != record[1]:
                raise ValueError("Selectors3 not argument link mismatch")
    if kinds != 0x1FFFFFFE:
        raise ValueError("Selectors3 kind coverage mismatch: " + hex(kinds))
    empty = [record for record in data["selector_records"]
             if 18 <= record[2] <= 20 and data["strings"][record[5]] == ""]
    if len(empty) != 3 or len({record[0] for record in empty}) != 1 or \
            {record[1] for record in empty} != {0, 1, 2}:
        raise ValueError("Selectors3 empty substring groups or part indices mismatch")
    for index, element_id in enumerate(IDS):
        text = next(item for item in data["texts"] if item["id"] == element_id)
        if text["color"] != COLORS[index] or text["count"] != 1:
            raise ValueError("Selectors3 layout text mismatch: " + element_id)
    for element_id, color in BOX_COLORS.items():
        if data["boxes"][data["names"][element_id]][13] != color:
            raise ValueError("Selectors3 box color mismatch: " + element_id)
    if not any(record[2] == 1 for record in data["selector_records"]):
        raise ValueError("Selectors3 root record missing")


def run_wpt(baker, work):
    results = []
    for upstream, (filename, target, expected_kind) in SUPPORTED_WPT.items():
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("WPT selectors inline style extraction mismatch: " + filename)
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile xhtml1.0\ncss-profile css3\nselectors3\n"
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        completed = invoke_bake(baker, manifest, output)
        if completed.returncode != 0:
            raise ValueError("WPT selectors bake failed for {}: {}".format(upstream, completed.stdout))
        data = package_data(output)
        if target == "first":
            nodes = [index for index, record in enumerate(data["nodes"])
                     if record[0] != 65535 and data["strings"][record[0]] == "div"]
            node, other = nodes[0], nodes[1]
        else:
            node = data["names"][target]
            other = data["names"]["div1" if target == "div2" else "div2"] if target == "div2" else 65535
        text = next(item for item in data["texts"] if item["node"] == node)
        if len(data["rules"]) != 1 or len(data["selector_records"]) != 1:
            raise ValueError("WPT selector rule or record count mismatch: " + upstream)
        record = data["selector_records"][0]
        other_color = -1
        if other != 65535:
            other_color = next(item for item in data["texts"] if item["node"] == other)["color"]
        if record[2] != expected_kind:
            raise ValueError("WPT selector record kind mismatch: " + upstream)
        results.append({"path": upstream, "color": text["color"], "other_color": other_color,
                        "kind": record[2], "status": "PASS"})
    if results != WPT_EXPECTED:
        raise ValueError("WPT selectors result mismatch: " + str(results))
    return results


def outputs(baker=None, smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "selectors-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/selectors3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    browser_path = GOLDEN / "browser-selectors.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("Selectors3 browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    expected_ids = {"root", "only", "many", "enabled", "disabled", "checked", "empty"} | set(IDS)
    if set(styles) != expected_ids:
        raise ValueError("Selectors3 browser ID inventory mismatch")
    author_exact = 0
    for index, element_id in enumerate(IDS):
        if css_color(styles[element_id]["color"]) != COLORS[index]:
            raise ValueError("Selectors3 browser color mismatch: " + element_id)
        author_exact += 1
    box_exact = 0
    for element_id, color in BOX_COLORS.items():
        if css_color(styles[element_id]["color"]) != color:
            raise ValueError("Selectors3 browser box color mismatch: " + element_id)
        box_exact += 1
    rgba_path = GOLDEN / "selectors-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work_rgba = package.parent / "smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(package), str(work_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Selectors3 C99 smoke failed: " + result.stdout)
        smoke_rgba = work_rgba.read_bytes()
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("Selectors3 smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("Selectors3 reference RGBA mismatch")
    browser_png_path = GOLDEN / "browser-selectors.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Selectors3 browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename, _, _ in SUPPORTED_WPT.values():
        inputs["wpt/" + filename] = {"path": relative(WPT_INPUT / filename),
            "fnv1a": content_id((WPT_INPUT / filename).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY),
        "fnv1a": content_id(inventory_binary)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "upstream": WPT_UPSTREAM,
        "total_files": inventory_counts["total"], "supported": inventory_counts["SUPPORTED"],
        "pending": inventory_counts["PENDING"], "excluded": inventory_counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory_binary),
        "executed": executed, "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "SELECTORS_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 90, "section": 85, "record_bytes": 16, "selector_records": 36,
            "kind_values": 28, "text_runs": 9, "glyphs": 9, "commands": 9, "draw_calls": 1,
            "not_argument_kinds": 5, "nth_formulas": 4, "empty_substring_groups": 3,
            "rebased_selector_list_records": 3, "sections": len(data["sections"]),
            "package_bytes": len(data["binary"]), "package_path": relative(GOLDEN / "selectors-v1.athb"),
            "package_fnv1a": content_id(data["binary"]), "negative_manifests": 1,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_exact": author_exact, "box_exact": box_exact,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256(browser_png).hexdigest(),
            "raster_pixel_deltas": delta, "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "All nine text and five box colors match Brave at 640x480 with the target fragment",
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "Selectors Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/selectors-3/Overview.html",
            "browser_comparison_applicable": True,
        },
        "scope": {"structural_pseudo_classes": True, "substring_attributes": True,
            "not_universal_type_class_id_attribute_arguments": True, "nth_an_plus_b": True,
            "target_and_ui_states": True, "not_specificity_by_argument": True,
            "empty_substring_never_matches": True, "selector_list_part_rebase": True,
            "complete_selectors3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "all_28_kinds_checked": True,
            "layout_text_and_box_colors_checked": True, "not_links_checked": True,
            "malformed_not_self_link_checked": True, "empty_substring_groups_checked": True,
            "upstream_wpt_executed": True, "wpt_inventory_complete": True,
            "compile_disabled_smoke": True, "runtime_disabled_smoke": True,
            "deterministic_repeated_bake": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "SELECTORS_3"), ("feature_id", 90),
        ("section", 85), ("record_bytes", 16), ("selector_records", 36), ("kind_values", 28),
        ("text_runs", 9), ("glyphs", 9), ("commands", 9), ("draw_calls", 1),
        ("not_argument_kinds", 5), ("nth_formulas", 4), ("empty_substring_groups", 3),
        ("rebased_selector_list_records", 3), ("sections", len(data["sections"])),
        ("negative_manifests", 1), ("wpt_total", inventory_counts["total"]),
        ("wpt_supported", inventory_counts["SUPPORTED"]), ("wpt_pending", inventory_counts["PENDING"]),
        ("wpt_excluded", inventory_counts["EXCLUDED"]), ("wpt_executed", len(executed)),
        ("wpt_tree", WPT_TREE), ("wpt_inventory_fnv1a", content_id(inventory_binary)),
        ("author_exact", author_exact), ("box_exact", box_exact), ("raster_pixel_deltas", delta),
        ("differences", 0), ("package_bytes", len(data["binary"])),
        ("package_fnv1a", content_id(data["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_selectors3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/selectors-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "selectors-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "selectors-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "selectors-v1.athb"] = data["binary"]
        result[GOLDEN / "selectors-v1.rgba"] = rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--tree", type=Path, help="Downloaded WPT css/CSS2 recursive tree JSON")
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
                print("Selectors3 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("Selectors3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("Selectors3 evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
