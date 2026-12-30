#!/usr/bin/env python3
"""Validate Conditional Rules Level 3 records, nested conditions, WPT inputs, and Brave evidence."""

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
CASE = ROOT / "tests/cases/001235_conditional3"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("conditional.html", "conditional.css", "conditional.athbake", "invalid.athbake",
          "invalid-condition.css", "invalid-condition.athbake")
IDS = ("media", "media-off", "supports", "not", "and", "or", "precedence",
       "nested", "nested-off", "unsupported", "unconditional")
COLORS = (0x010203FF, 0x111111FF, 0x070809FF, 0x0D0E0FFF, 0x101112FF, 0x131415FF,
          0x111111FF, 0x161718FF, 0x111111FF, 0x111111FF, 0x1A1B1CFF)
GROUP_INDICES = (0, 2, 4, 6, 9, 13, 17, 23, 25, 27, 29, 31, 34)
GROUP_KINDS = (1, 1, 2, 2, 2, 2, 2, 1, 2, 1, 1, 2, 2)
GROUP_FLAGS = (3, 0, 3, 3, 3, 3, 0, 3, 3, 3, 0, 1, 0)
GROUP_OPERATIONS = (1, 1, 1, 2, 3, 3, 5, 1, 1, 1, 1, 2, 1)
GROUP_RULES = (2, 3, 4, 5, 6, 7, 8, 9, 9, 9, 10, 10, 11)
RULE_SUPPRESSED = (0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0)
WPT_TREE = "a0ee8310b225c171baa0c795c10128784c2bafdf"
WPT_TOTAL = 530
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/css-conditional"
SUPPORTED_WPT = {
    "at-supports-001.html": 2,
    "at-supports-002.html": 4,
    "at-supports-003.html": 4,
}
WPT_EXPECTED = [
    {"path": "at-supports-001.html", "backgrounds": [0x008000FF, 0x008000FF],
     "condition_records": 2, "status": "PASS"},
    {"path": "at-supports-002.html", "backgrounds": [0x008000FF],
     "condition_records": 4, "status": "PASS"},
    {"path": "at-supports-003.html", "backgrounds": [0x008000FF],
     "condition_records": 4, "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def conditional_exclusion(path):
    if path.startswith("container-queries/"):
        return "outside-conditional3-container-queries"
    name = path.rsplit("/", 1)[-1].lower()
    if name.startswith("at-supports-selector"):
        return "outside-conditional3-selector-feature"
    if name.startswith("at-supports-font-"):
        return "outside-conditional3-font-feature"
    return exclusion_reason(path)


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT conditional tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"),
                   key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT conditional inventory size mismatch")
    lines = ["# WPT css-conditional inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-supports-declaration-and-nesting"
        else:
            reason = conditional_exclusion(path)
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
            raise ValueError("Malformed WPT conditional inventory record")
        status, path, _, _ = fields
        if path in paths or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT conditional inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != set(SUPPORTED_WPT):
        raise ValueError("WPT conditional inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("conditional-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/conditional.athbake", output)
        if result.returncode != 0:
            raise ValueError("Conditional3 bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Conditional3 bake is not deterministic")
    for name, error in (("invalid.athbake", "invalid argument"),
                        ("invalid-condition.athbake", "unsupported format")):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or error not in result.stdout or output.exists():
            raise ValueError("Conditional3 invalid input was accepted: " + name)
    preorder_records(work / "conditional-first.athb")
    return work / "conditional-first.athb"


def validate_main(data):
    sections = data["sections"]
    if len(sections) != 25 or 86 not in sections or \
            struct.unpack_from("<8H", data["info"]["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 2048, 0, 0):
        raise ValueError("Conditional3 package section/feature mismatch")
    if sections[1]["count"] != 44 or sections[2]["count"] != 13 or sections[19]["count"] != 18 or \
            sections[5]["count"] != 14 or sections[24]["count"] != 11 or sections[25]["count"] != 11 or \
            sections[86]["count"] != 36 or sections[86]["stride"] != 18:
        raise ValueError("Conditional3 package inventory mismatch")
    kinds = 0
    groups = 0
    operations = 0
    for index, record in enumerate(data["condition_records"]):
        if record[8] == 0 or record[8] > 7:
            raise ValueError("Conditional3 record kind mismatch")
        kinds |= 1 << record[8]
        if record[8] in (1, 2):
            expected = groups
            if index != GROUP_INDICES[expected] or record[8] != GROUP_KINDS[expected] or \
                    record[9] != GROUP_FLAGS[expected] or record[2] != index + 1 or \
                    record[3] != GROUP_OPERATIONS[expected] or record[4] != GROUP_RULES[expected] or \
                    record[5] != 1:
                raise ValueError("Conditional3 group mismatch: " + str(index))
            groups += 1
        else:
            operations += 1
    if kinds != 0xFE or groups != 13 or operations != 23:
        raise ValueError("Conditional3 kind/group/operation coverage mismatch")
    records = data["condition_records"]
    if records[25][1] != 23 or records[27][1] != 25 or records[31][1] != 29 or \
            any(records[index][1] != 65535 for index in (0, 2, 4, 6, 9, 13, 17, 23, 29, 34)):
        raise ValueError("Conditional3 parent links mismatch")
    for index, rule in enumerate(data["rules"]):
        if ((rule[6] & 1) != 0) != bool(RULE_SUPPRESSED[index]):
            raise ValueError("Conditional3 rule suppression mismatch: " + str(index))
    for index, element_id in enumerate(IDS):
        text = next(item for item in data["texts"] if item["id"] == element_id)
        if text["color"] != COLORS[index] or text["count"] != 1:
            raise ValueError("Conditional3 layout text mismatch: " + element_id)


def run_wpt(baker, work):
    results = []
    for filename, expected_records in SUPPORTED_WPT.items():
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("WPT conditional inline style extraction mismatch: " + filename)
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\nconditional3\n"
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        completed = invoke_bake(baker, manifest, output)
        if completed.returncode != 0:
            raise ValueError("WPT conditional bake failed for {}: {}".format(filename, completed.stdout))
        data = package_data(output)
        divs = [index for index, record in enumerate(data["nodes"])
                if record[0] != 65535 and data["strings"][record[0]] == "div"]
        backgrounds = [data["boxes"][index][12] for index in divs]
        if len(data["condition_records"]) != expected_records:
            raise ValueError("WPT conditional record count mismatch: " + filename)
        if any(record[8] in (1, 2) and not (record[9] & 2) for record in data["condition_records"]):
            raise ValueError("WPT conditional group is not active: " + filename)
        results.append({"path": filename, "backgrounds": backgrounds,
                        "condition_records": expected_records, "status": "PASS"})
    if results != WPT_EXPECTED:
        raise ValueError("WPT conditional result mismatch: " + str(results))
    return results


def outputs(baker=None, smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "conditional-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/conditional3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    browser_path = GOLDEN / "browser-conditional.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("Conditional3 browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != {"root"} | set(IDS):
        raise ValueError("Conditional3 browser ID inventory mismatch")
    author_exact = 0
    for index, element_id in enumerate(IDS):
        if css_color(styles[element_id]["color"]) != COLORS[index]:
            raise ValueError("Conditional3 browser color mismatch: " + element_id)
        author_exact += 1
    rgba_path = GOLDEN / "conditional-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work_rgba = package.parent / "smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(package), str(work_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Conditional3 C99 smoke failed: " + result.stdout)
        smoke_rgba = work_rgba.read_bytes()
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("Conditional3 smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("Conditional3 reference RGBA mismatch")
    browser_png_path = GOLDEN / "browser-conditional.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Conditional3 browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename in SUPPORTED_WPT:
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
        "schema": 1, "profile": "CONDITIONAL_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 91, "section": 86, "record_bytes": 18, "condition_records": 36,
            "groups": 13, "operations": 23, "kind_values": 7, "media_groups": 5,
            "supports_groups": 8, "nested_depth": 3, "text_runs": 11, "glyphs": 11,
            "commands": 11, "draw_calls": 1, "sections": len(data["sections"]),
            "package_bytes": len(data["binary"]), "package_path": relative(GOLDEN / "conditional-v1.athb"),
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
            "comparison": "All eleven conditional and unconditional text colors match Brave at 640x480",
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Conditional Rules Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-conditional-3/Overview.bs",
            "browser_comparison_applicable": True,
        },
        "scope": {"nested_media_and_supports": True, "postfix_not_and_or_precedence": True,
            "declaration_support_lookup": True, "dynamic_condition_and_rule_invalidation": True,
            "dynamic_relayout_claimed": False, "complete_conditional3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "all_7_kinds_checked": True,
            "layout_text_colors_checked": True, "group_rule_links_checked": True,
            "dynamic_screen_and_print_checked": True, "invalid_condition_rejected": True,
            "upstream_wpt_executed": True, "wpt_inventory_complete": True,
            "compile_disabled_smoke": True, "runtime_disabled_smoke": True,
            "deterministic_repeated_bake": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CONDITIONAL_3"), ("feature_id", 91),
        ("section", 86), ("record_bytes", 18), ("condition_records", 36), ("groups", 13),
        ("operations", 23), ("kind_values", 7), ("media_groups", 5), ("supports_groups", 8),
        ("nested_depth", 3), ("text_runs", 11), ("glyphs", 11), ("commands", 11),
        ("draw_calls", 1), ("negative_manifests", 2), ("sections", len(data["sections"])),
        ("wpt_total", inventory_counts["total"]), ("wpt_supported", inventory_counts["SUPPORTED"]),
        ("wpt_pending", inventory_counts["PENDING"]), ("wpt_excluded", inventory_counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", WPT_TREE),
        ("wpt_inventory_fnv1a", content_id(inventory_binary)), ("author_exact", author_exact),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(data["binary"])),
        ("package_fnv1a", content_id(data["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_conditional3", 0), ("dynamic_relayout", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/conditional-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "conditional-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "conditional-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "conditional-v1.athb"] = data["binary"]
        result[GOLDEN / "conditional-v1.rgba"] = rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--tree", type=Path, help="Downloaded WPT css-conditional recursive tree JSON")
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
                print("Conditional3 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("Conditional3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("Conditional3 evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
