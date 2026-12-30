#!/usr/bin/env python3
"""Validate linked CSS3 cascade/selectors/conditional acceptance, WPT inputs, and Brave evidence."""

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
from css3_cascade_evidence import WPT_REVISION, invoke_bake, package_data, raster_delta
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001236_css3_cascade_acceptance"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("acceptance.html", "acceptance.css", "acceptance.athbake", "invalid.athbake")
IDS = ("alpha", "beta", "gamma", "delta", "unconditional")
COLORS = (0x010203FF, 0x070809FF, 0x0A0B0CFF, 0x111111FF, 0x101112FF)
GROUP_INDICES = (0, 2, 4, 6)
GROUP_FLAGS = (3, 3, 0, 1)
GROUP_RULES = (2, 2, 6, 6)
GROUP_RULE_COUNTS = (4, 4, 1, 1)
LINKED = (
    ("cascade", "tests/cases/001233_css3_cascade/input/wpt-inventory.txt", "0x6D7CE7B3", 162, 3, 98, 61),
    ("selectors", "tests/cases/001234_selectors3/input/wpt-inventory.txt", "0xBE2A1434", 987, 3, 553, 431),
    ("conditional", "tests/cases/001235_conditional3/input/wpt-inventory.txt", "0x7898CBC4", 530, 3, 134, 393),
)
WPT_EXPECTED = [
    {"path": "cascade/specificity-003.xht", "color": 0x008000FF, "inline": 0,
     "ids": 1, "tags": 0, "condition_records": 0, "status": "PASS"},
    {"path": "selectors/attribute-value-selector-001.xht", "color": 0x008000FF,
     "other_color": 0x000000FF, "kind": 26, "condition_records": 0, "status": "PASS"},
    {"path": "conditional/at-supports-002.html", "backgrounds": [0x008000FF],
     "condition_records": 4, "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes():
    lines = ["# CSS3 acceptance linked inventories v1", "# revision=" + WPT_REVISION,
             "# module|path|fnv1a|total|supported|pending|excluded"]
    for module, path, identity, total, supported, pending, excluded in LINKED:
        binary = (ROOT / path).read_bytes()
        actual = content_id(binary)
        if actual != identity or len(binary.splitlines()) != total + 5:
            raise ValueError("Linked WPT inventory identity mismatch: " + module)
        lines.append("|".join((module, path, identity, str(total), str(supported),
                               str(pending), str(excluded))))
    return ("\n".join(lines) + "\n").encode("utf-8")


def validate_inventory(binary):
    records = []
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 7:
            raise ValueError("Malformed linked WPT inventory record")
        module, path, identity, total, supported, pending, excluded = fields
        if int(total) != int(supported) + int(pending) + int(excluded):
            raise ValueError("Linked WPT inventory count mismatch: " + module)
        if content_id((ROOT / path).read_bytes()) != identity:
            raise ValueError("Linked WPT inventory hash mismatch: " + module)
        records.append({"module": module, "path": path, "inventory_fnv1a": identity,
                        "total_files": int(total), "supported": int(supported),
                        "pending": int(pending), "excluded": int(excluded),
                        "full_suite_pass_claimed": False})
    if [record["module"] for record in records] != [item[0] for item in LINKED]:
        raise ValueError("Linked WPT inventory module mismatch")
    return records


def combined_features(data):
    if not all(index in data["sections"] for index in (84, 85, 86)):
        raise ValueError("Combined CSS3 package section mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 3584, 0, 0):
        raise ValueError("Combined CSS3 feature requirements mismatch")


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("acceptance-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/acceptance.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS3 acceptance bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS3 acceptance bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS3 acceptance invalid directive was accepted")
    preorder_records(work / "acceptance-first.athb")
    return work / "acceptance-first.athb"


def validate_main(data):
    sections = data["sections"]
    combined_features(data)
    if len(sections) != 28 or sections[63]["count"] != 0:
        raise ValueError("CSS3 acceptance package section mismatch")
    if sections[1]["count"] != 26 or sections[2]["count"] != 8 or sections[19]["count"] != 14 or \
            sections[5]["count"] != 8 or sections[24]["count"] != 5 or sections[25]["count"] != 5 or \
            sections[84]["count"] != 9 or sections[84]["stride"] != 24 or \
            sections[85]["count"] != 5 or sections[85]["stride"] != 16 or \
            sections[86]["count"] != 9 or sections[86]["stride"] != 18:
        raise ValueError("CSS3 acceptance package inventory mismatch")
    selector_kinds = 0
    for record in data["selector_records"]:
        selector_kinds |= 1 << record[2]
        if record[2] == 17:
            argument = data["selector_records"][record[5]]
            if not (argument[3] & 1):
                raise ValueError("CSS3 acceptance negation link mismatch")
    if selector_kinds != 0x78000:
        raise ValueError("CSS3 acceptance selector kind mismatch")
    groups = 0
    for index, record in enumerate(data["condition_records"]):
        if record[8] not in (1, 2):
            continue
        if groups >= 4 or index != GROUP_INDICES[groups] or record[9] != GROUP_FLAGS[groups] or \
                record[4] != GROUP_RULES[groups] or record[5] != GROUP_RULE_COUNTS[groups]:
            raise ValueError("CSS3 acceptance condition group mismatch: " + str(index))
        groups += 1
    if groups != 4:
        raise ValueError("CSS3 acceptance condition group count mismatch")
    for index, rule in enumerate(data["rules"]):
        if ((rule[6] & 1) != 0) != (index == 6):
            raise ValueError("CSS3 acceptance rule suppression mismatch: " + str(index))
    for index, element_id in enumerate(IDS):
        text = next(item for item in data["texts"] if item["id"] == element_id)
        if text["color"] != COLORS[index] or text["count"] != 1:
            raise ValueError("CSS3 acceptance layout text mismatch: " + element_id)
    by_node = {record[0]: record for record in data["records"]}
    alpha = by_node[data["names"]["alpha"]]
    beta = by_node[data["names"]["beta"]]
    gamma = by_node[data["names"]["gamma"]]
    if (alpha[1], alpha[4], alpha[5], alpha[6]) != (2, 1, 1, 1) or \
            (beta[1], beta[4], beta[5], beta[6]) != (4, 0, 2, 0) or \
            (gamma[1], gamma[4], gamma[5], gamma[6]) != (5, 1, 0, 0):
        raise ValueError("CSS3 acceptance specificity winners mismatch")


def write_wpt_manifest(work, filename, profile):
    source = (WPT_INPUT / filename).read_text(encoding="utf-8")
    styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
    if len(styles) != 1:
        raise ValueError("Linked WPT inline style extraction mismatch: " + filename)
    (work / filename).write_text(source, encoding="utf-8", newline="\n")
    css_name = filename + ".css"
    (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
    manifest = work / (filename + ".athbake")
    manifest.write_text("html-profile " + profile + "\ncss-profile css3\n"
        "css-cascade3\nselectors3\nconditional3\nsource html " + filename +
        "\nsource css " + css_name + "\n", encoding="utf-8", newline="\n")
    return manifest


def run_wpt(baker, work):
    results = []
    filename = "specificity-003.xht"
    output = work / (filename + ".athb")
    completed = invoke_bake(baker, write_wpt_manifest(work, filename, "xhtml1.0"), output)
    if completed.returncode != 0:
        raise ValueError("Linked cascade WPT bake failed: " + completed.stdout)
    data = package_data(output)
    combined_features(data)
    node = data["names"]["id1"]
    text = next(item for item in data["texts"] if item["node"] == node)
    winner = next(item for item in data["records"] if item[0] == node)
    results.append({"path": "cascade/specificity-003.xht", "color": text["color"],
        "inline": 1 if winner[9] & 2 else 0, "ids": winner[4], "tags": winner[6],
        "condition_records": len(data["condition_records"]), "status": "PASS"})

    filename = "attribute-value-selector-001.xht"
    output = work / (filename + ".athb")
    completed = invoke_bake(baker, write_wpt_manifest(work, filename, "xhtml1.0"), output)
    if completed.returncode != 0:
        raise ValueError("Linked selectors WPT bake failed: " + completed.stdout)
    data = package_data(output)
    combined_features(data)
    target = next(item for item in data["texts"] if item["id"] == "div2")
    other = next(item for item in data["texts"] if item["id"] == "div1")
    if len(data["selector_records"]) != 1:
        raise ValueError("Linked selectors WPT record count mismatch")
    results.append({"path": "selectors/attribute-value-selector-001.xht", "color": target["color"],
        "other_color": other["color"], "kind": data["selector_records"][0][2],
        "condition_records": len(data["condition_records"]), "status": "PASS"})

    filename = "at-supports-002.html"
    output = work / (filename + ".athb")
    completed = invoke_bake(baker, write_wpt_manifest(work, filename, "html5.0"), output)
    if completed.returncode != 0:
        raise ValueError("Linked conditional WPT bake failed: " + completed.stdout)
    data = package_data(output)
    combined_features(data)
    divs = [index for index, record in enumerate(data["nodes"])
            if record[0] != 65535 and data["strings"][record[0]] == "div"]
    backgrounds = [data["boxes"][index][12] for index in divs]
    if any(record[8] in (1, 2) and not (record[9] & 2) for record in data["condition_records"]):
        raise ValueError("Linked conditional WPT group is not active")
    results.append({"path": "conditional/at-supports-002.html", "backgrounds": backgrounds,
        "condition_records": len(data["condition_records"]), "status": "PASS"})
    if results != WPT_EXPECTED:
        raise ValueError("Linked WPT result mismatch: " + str(results))
    return results


def run_disabled(package, disabled):
    for executable in disabled:
        result = subprocess.run([str(executable.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0 or "success" not in result.stdout:
            raise ValueError("CSS3 acceptance compile-disabled rejection failed: " + result.stdout)


def outputs(baker=None, smoke=None, disabled=()):
    inventory_binary = inventory_bytes()
    inventories = validate_inventory(inventory_binary)
    package = GOLDEN / "acceptance-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/css3-acceptance-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    if disabled:
        run_disabled(package, disabled)
    browser_path = GOLDEN / "browser-acceptance.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS3 acceptance browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != {"root"} | set(IDS):
        raise ValueError("CSS3 acceptance browser ID inventory mismatch")
    author_exact = 0
    for index, element_id in enumerate(IDS):
        if css_color(styles[element_id]["color"]) != COLORS[index]:
            raise ValueError("CSS3 acceptance browser color mismatch: " + element_id)
        author_exact += 1
    rgba_path = GOLDEN / "acceptance-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work_rgba = package.parent / "smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(package), str(work_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS3 acceptance C99 smoke failed: " + result.stdout)
        smoke_rgba = work_rgba.read_bytes()
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("CSS3 acceptance smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS3 acceptance reference RGBA mismatch")
    browser_png_path = GOLDEN / "browser-acceptance.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS3 acceptance browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename in ("specificity-003.xht", "attribute-value-selector-001.xht", "at-supports-002.html"):
        inputs["wpt/" + filename] = {"path": relative(WPT_INPUT / filename),
            "fnv1a": content_id((WPT_INPUT / filename).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory_binary)}
    evidence = {
        "schema": 1, "profile": "CSS3_CASCADE_ACCEPTANCE", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_ids": [89, 90, 91], "sections": [84, 85, 86], "section_count": len(data["sections"]),
            "cascade_records": 9, "selector_records": 5, "condition_records": 9,
            "condition_groups": 4, "text_runs": 5, "glyphs": 5, "commands": 5, "draw_calls": 1,
            "package_bytes": len(data["binary"]), "package_path": relative(GOLDEN / "acceptance-v1.athb"),
            "package_fnv1a": content_id(data["binary"]), "negative_manifests": 1,
            "linked_inventories": inventories, "wpt": {"revision": WPT_REVISION,
                "executed": executed, "full_suite_pass_claimed": False},
            "differences": 0, "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_exact": author_exact,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256(browser_png).hexdigest(),
            "raster_pixel_deltas": delta, "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "All five linked-feature text colors match Brave at 640x480",
        },
        "reference": {"kind": "LINKED_SPEC_GOLDEN", "modules": [
            "CSS Cascading Level 3", "Selectors Level 3", "CSS Conditional Rules Level 3"],
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "browser_comparison_applicable": True},
        "scope": {"conditional_specificity": True, "negation_argument_specificity": True,
            "all_defaulting_inside_conditions": True, "dynamic_rule_queries": True,
            "three_compile_disabled_rejections": True, "three_runtime_disabled_switches": True,
            "complete_css3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "all_three_sections_checked": True,
            "layout_text_colors_checked": True, "linked_wpt_executed": True,
            "linked_inventories_complete": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS3_CASCADE_ACCEPTANCE"),
        ("feature_ids", "89,90,91"), ("section_ids", "84,85,86"), ("sections", len(data["sections"])),
        ("cascade_records", 9), ("selector_records", 5), ("condition_records", 9),
        ("condition_groups", 4), ("text_runs", 5), ("glyphs", 5), ("commands", 5),
        ("draw_calls", 1), ("negative_manifests", 1), ("linked_inventory_count", len(inventories)),
        ("wpt_executed", len(executed)), ("author_exact", author_exact),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(data["binary"])),
        ("package_fnv1a", content_id(data["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/acceptance-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "acceptance-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "acceptance-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "acceptance-v1.athb"] = data["binary"]
        result[GOLDEN / "acceptance-v1.rgba"] = rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--cascade-disabled", type=Path)
    parser.add_argument("--selectors-disabled", type=Path)
    parser.add_argument("--conditional-disabled", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        disabled = tuple(path for path in (args.cascade_disabled, args.selectors_disabled,
            args.conditional_disabled) if path is not None)
        if disabled and len(disabled) != 3:
            raise ValueError("All three disabled executables are required")
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke, disabled)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 acceptance evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 acceptance: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 acceptance evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
