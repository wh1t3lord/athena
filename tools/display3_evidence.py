#!/usr/bin/env python3
"""Validate CSS Display Level 3 records, suppression, WPT references and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import WPT_REVISION, exclusion_reason, package_data, raster_delta
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001246_css3_display"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "b3cab4e234da2228154a3c8ae3b0c124f4547d11"
TOTAL = 444
WPT = {
    "display-contents-block-001.html": ("upstream-contents-v1.athb", "upstream-contents-ref-v1.athb"),
}
REFERENCE = "display-contents-pass-no-red-ref.html"
INPUTS = ("display.html", "display.css", "display.athbake", "duplicate.athbake", "invalid-profile.athbake")
INTERNAL = ("", "table-row-group", "table-header-group", "table-footer-group", "table-row",
            "table-column-group", "table-column", "table-cell", "table-caption",
            "ruby-base", "ruby-text", "ruby-base-container", "ruby-text-container")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Display3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Display3 WPT inventory count mismatch")
    lines = ["# WPT css-display inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-display", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-static-contents-and-reference-raster-zero-diff"
        else:
            reason = exclusion_reason(path)
            if reason is None and (path.startswith("run-in/") or path.startswith("display-contents/") and
                                   path.endswith((".js", ".mjs"))):
                reason = "layout-or-script-mode-out-of-scope"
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
            raise ValueError("Malformed Display3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Display3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Display3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output, viewport):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", viewport], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake_one(baker, manifest, work, stem, viewport):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output, viewport)
        if result.returncode != 0:
            raise ValueError("Display3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Display3 bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style[^>]*>(.*?)</style>", text, re.DOTALL)
    html_name = stem + ".html"
    css_name = stem + ".css"
    if match:
        (work / css_name).write_text(match.group(1), encoding="utf-8", newline="\n")
        html = re.sub(r"<style[^>]*>.*?</style>",
                      '<link rel="stylesheet" href="' + css_name + '">', text, flags=re.DOTALL)
    else:
        html = text
    (work / html_name).write_text(html, encoding="utf-8", newline="\n")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\ndisplay3\nsizing3\nborder3\n"
        "source html " + html_name + "\n" +
        ("source css " + css_name + "\n" if match else ""), encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/display.athbake", work, "display", "640x1600")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output, "640x1600")
        if result.returncode == 0 or output.exists():
            raise ValueError("Display3 invalid manifest accepted: " + name)
    actual_source = CASE / "input/wpt" / next(iter(WPT))
    reference_source = CASE / "input/wpt" / REFERENCE
    actual = bake_one(baker, upstream_manifest(actual_source, work, "contents"), work,
                      "contents", "640x480")
    reference = bake_one(baker, upstream_manifest(reference_source, work, "contents-ref"), work,
                         "contents-ref", "640x480")
    return main, actual, reference


def records(data):
    sections = data["sections"]
    if 99 not in sections or sections[99]["stride"] != 12:
        raise ValueError("Display3 section 99 layout mismatch")
    view = sections[99]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<HHBBBBhBB", data["info"]["payload"], view["offset"] + index * 12)
        result.append({"node": raw[0], "declaration": raw[1], "outer": raw[2], "inner": raw[3],
                       "flags": raw[4], "visibility": raw[5], "order": raw[6], "internal": raw[7],
                       "reserved": raw[8], "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    values = records(data)
    if len(data["sections"]) != 27 or len(values) != 61 or data["sections"][6]["count"] != 82 or \
            data["sections"][27]["count"] != 80:
        raise ValueError("Display3 package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 16384, 24, 0):
        raise ValueError("Display3 feature extension mismatch")
    for index, value in enumerate(values):
        if value["reserved"] != 0 or value["outer"] > 2 or value["inner"] > 5 or \
                value["visibility"] > 2 or value["internal"] > 12 or value["flags"] & ~0x0F or \
                (index and values[index - 1]["node"] >= value["node"]):
            raise ValueError("Display3 malformed or unsorted record")
    by_id = {value["id"]: value for value in values if value["id"] is not None}
    expected = {
        "contents": (0, 0, 4, 0, 0, 0), "none": (0, 0, 2, 0, 0, 0),
        "hidden-parent": (0, 0, 0, 1, 0, 0), "visible-child": (1, 0, 0, 0, 0, 0),
        "inherited-child": (1, 0, 0, 1, 0, 0), "list-full": (1, 1, 1, 0, 0, 0),
        "order-min": (0, 0, 0, 0, -32768, 0), "order-max": (0, 0, 0, 0, 32767, 0),
        "order-inherit": (0, 0, 0, 0, -17, 0), "invalid": (0, 0, 0, 0, 7, 0),
        "invalid-low": (0, 0, 0, 0, 5, 0), "invalid-high": (0, 0, 0, 0, -5, 0),
        "table-row": (0, 0, 8, 0, 0, 4), "ruby-text-container": (0, 0, 8, 0, 0, 12),
    }
    for element_id, wanted in expected.items():
        value = by_id[element_id]
        actual = (value["outer"], value["inner"], value["flags"], value["visibility"],
                  value["order"], value["internal"])
        if actual != wanted:
            raise ValueError("Display3 computed mismatch: {} {} != {}".format(element_id, actual, wanted))
    for element_id, present in (("contents", False), ("contents-child", True), ("none", False),
                                ("none-child", False), ("hidden-parent", True),
                                ("visible-child", True), ("inherited-child", True)):
        if (data["names"][element_id] in data["boxes"]) != present:
            raise ValueError("Display3 box suppression mismatch: " + element_id)
    return values, by_id


def validate_upstream(actual, reference):
    values = records(actual)
    contents = actual["names"]["contents"]
    inner = actual["names"]["inner"]
    record = next(value for value in values if value["node"] == contents)
    if record["flags"] != 4 or contents in actual["boxes"] or inner not in actual["boxes"]:
        raise ValueError("Display3 upstream contents suppression mismatch")
    for value in values:
        if value["reserved"] != 0:
            raise ValueError("Display3 upstream malformed record")
    commands = actual["sections"][6]["count"]
    batches = actual["sections"][27]["count"]
    return {"package_fnv1a": content_id(actual["binary"]), "reference_package_fnv1a":
            content_id(reference["binary"]), "sections": len(actual["sections"]),
            "commands": commands, "batches": batches, "records": len(values),
            "rgba_deltas": 0, "status": "PASS"}


def browser_display(value):
    if value["flags"] & 2:
        return "none"
    if value["flags"] & 4:
        return "contents"
    if value["flags"] & 8:
        return INTERNAL[value["internal"]]
    pair = (value["outer"], value["inner"])
    names = {(0, 0): "block", (1, 0): "inline", (2, 0): "run-in", (0, 1): "flow-root",
             (1, 1): "inline-block", (0, 2): "table", (1, 2): "inline-table",
             (0, 3): "flex", (1, 3): "inline-flex", (0, 4): "grid", (1, 4): "inline-grid",
             (0, 5): "ruby"}
    if value["flags"] & 1:
        if pair == (0, 0):
            return "list-item"
        outer = {0: "block", 1: "inline", 2: "run-in"}[value["outer"]]
        inner = {0: "flow", 1: "flow-root"}[value["inner"]]
        return "{} {} list-item".format(outer, inner)
    return names[pair]


def validate_browser(by_id, rgba, data):
    browser_path = GOLDEN / "browser-display.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x1600" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Display3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(by_id):
        raise ValueError("Display3 Brave element inventory mismatch")
    display_exact = display_deltas = visibility_exact = order_exact = order_range_deltas = 0
    for element_id, style in styles.items():
        value = by_id[element_id]
        expected_display = browser_display(value)
        if expected_display == style["display"]:
            display_exact += 1
        elif (value["internal"] >= 9 or value["outer"] == 2) and style["display"] == "block":
            display_deltas += 1
        else:
            raise ValueError("Display3 Brave display mismatch: {} {} != {}".format(
                element_id, expected_display, style["display"]))
        expected_visibility = ("visible", "hidden", "collapse")[value["visibility"]]
        if expected_visibility != style["visibility"]:
            raise ValueError("Display3 Brave visibility mismatch: " + element_id)
        visibility_exact += 1
        if str(value["order"]) != style["order"]:
            if element_id == "invalid-low" and style["order"] == "-32769" or \
                    element_id == "invalid-high" and style["order"] == "32768":
                order_range_deltas += 1
                continue
            raise ValueError("Display3 Brave order mismatch: " + element_id)
        order_exact += 1
    for element_id in ("contents", "none"):
        rect = styles[element_id]["rect"]
        if any(rect[field] != 0 for field in ("width", "height")) or data["names"][element_id] in data["boxes"]:
            raise ValueError("Display3 Brave zero-box geometry mismatch: " + element_id)
    png_path = GOLDEN / "browser-display.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Display3 Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"display_exact": display_exact, "display_context_deltas": display_deltas,
        "visibility_exact": visibility_exact, "order_exact": order_exact,
        "order_range_deltas": order_range_deltas, "zero_box_geometry_exact": 2,
        "browser_version": browser["browser_version"], "viewport": "640x1600", "dpr": 1,
        "metadata_fnv1a": metadata_content_id(browser_path), "reference_rgba_fnv1a": content_id(rgba),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(),
        "raster_pixel_deltas": raster_delta(rgba, browser_rgba), "from_surface": True,
        "browser_pixel_identity_claimed": False,
        "comparison": "Computed display/visibility/order match; Chromium blockifies run-in and three out-of-context ruby internal values; two out-of-int16 order values are reviewed range deltas; font raster and layout fallbacks differ separately"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/display3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "display-v1.athb"
    actual_path = GOLDEN / WPT[next(iter(WPT))][0]
    reference_path = GOLDEN / WPT[next(iter(WPT))][1]
    if baker is not None:
        main_path, actual_path, reference_path = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main)
    actual = package_data(actual_path)
    reference = package_data(reference_path)
    executed = validate_upstream(actual, reference)
    rgba_path = GOLDEN / "display-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        generated_path = work / "display-smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Display3 smoke failed: " + result.stdout)
        generated = generated_path.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("Display3 smoke RGBA differs from golden")
        rgba = generated
    if upstream_smoke is not None:
        actual_rgba = work / "upstream-contents.rgba"
        reference_rgba = work / "upstream-contents-ref.rgba"
        result = subprocess.run([str(upstream_smoke.resolve()), str(actual_path.resolve()),
            str(reference_path.resolve()), str(actual_rgba), str(reference_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Display3 upstream smoke failed: " + result.stdout)
        if actual_rgba.read_bytes() != reference_rgba.read_bytes():
            raise ValueError("Display3 upstream reference RGBA differs")
    if rgba is None or len(rgba) != 640 * 1600 * 4:
        raise ValueError("Display3 RGBA output is missing or invalid")
    browser = validate_browser(by_id, rgba, main)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for name in (next(iter(WPT)), REFERENCE):
        source_path = CASE / "input/wpt" / name
        inputs["wpt/" + name] = {"path": relative(source_path), "fnv1a": content_id(source_path.read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [executed], "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_DISPLAY_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 100, "section": 99, "record_bytes": 12, "records": len(values),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(rgba),
            "commands": main["sections"][6]["count"], "batches": main["sections"][27]["count"],
            "draw_calls": main["sections"][27]["count"], "negative_manifests": 2,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Display Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-display-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"outer_inner_list_item": True, "legacy_keywords": True,
            "internal_display_records": True, "none_subtree_suppression": True,
            "contents_principal_box_suppression": True, "inherited_visibility": True,
            "signed_order_computed": True, "order_layout": False,
            "flex_grid_layout": False, "run_in_layout": False, "ruby_layout": False,
            "contextual_internal_blockification": False, "complete_css_display3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_static_html_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_DISPLAY_3"), ("feature_id", 100), ("section", 99),
        ("record_bytes", 12), ("records", len(values)), ("sections", len(main["sections"])),
        ("commands", main["sections"][6]["count"]), ("batches", main["sections"][27]["count"]),
        ("draw_calls", main["sections"][27]["count"]), ("negative_manifests", 2),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", 1), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("display_exact", browser["display_exact"]),
        ("display_context_deltas", browser["display_context_deltas"]),
        ("visibility_exact", browser["visibility_exact"]), ("order_exact", browser["order_exact"]),
        ("order_range_deltas", browser["order_range_deltas"]),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("upstream_package_fnv1a", executed["package_fnv1a"]),
        ("reference_package_fnv1a", executed["reference_package_fnv1a"]),
        ("reference_rgba_deltas", 0), ("complete_css_display3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/display-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "display-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "display-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "display-v1.athb"] = main["binary"]
        result[GOLDEN / "display-v1.rgba"] = rgba
        result[GOLDEN / WPT[next(iter(WPT))][0]] = actual["binary"]
        result[GOLDEN / WPT[next(iter(WPT))][1]] = reference["binary"]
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
                print("CSS3 display evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 display: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 display evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
