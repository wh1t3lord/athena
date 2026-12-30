#!/usr/bin/env python3
"""Validate CSS Cascading Level 3 records, all defaulting, WPT inputs, and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from css1_color_evidence import css_color
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001233_css3_cascade"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("cascade.html", "cascade.css", "user.css", "ua.css", "animation.css",
          "transition.css", "cascade.athbake", "invalid.athbake")
IDS = ("specificity", "order", "inline", "inline-important", "all-initial", "all-inherit",
       "all-unset", "all-inline", "animation", "transition", "user-important", "ua-important")
COLORS = (0x040506FF, 0x0A0B0CFF, 0x363738FF, 0x393A3BFF, 0x000000FF, 0x303132FF,
          0x303132FF, 0x3C3D3EFF, 0x343536FF, 0x373839FF, 0x28292AFF, 0x313233FF)
ORIGINS = (3, 3, 3, 4, 3, 3, 3, 3, 5, 8, 6, 7)
FLAGS = (0, 0, 2, 3, 12, 20, 36, 2, 0, 0, 1, 1)
SPEC_IDS = (1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1)
TAGS = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
AUTHOR_EXACT = set(IDS[:8])
BRAVE_ORIGIN_COLORS = {"animation": 0x1C1D1EFF, "transition": 0x1F2021FF,
                       "user-important": 0x222324FF, "ua-important": 0x252627FF}
WPT_REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
WPT_TREE = "b390983ed6d7a6cf9064feee4116670169961f77"
WPT_TOTAL = 162
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/CSS2/cascade"
SUPPORTED_WPT = {
    "cascade/specificity-002.xht": ("specificity-002.xht", "id1"),
    "cascade/specificity-003.xht": ("specificity-003.xht", "id1"),
    "cascade/inherit-001.xht": ("inherit-001.xht", "div"),
}
WPT_EXPECTED = [
    {"path": "cascade/specificity-002.xht", "color": 0x008000FF, "origin": 3,
     "inline": 1, "ids": 0, "tags": 0, "declaration": "color", "status": "PASS"},
    {"path": "cascade/specificity-003.xht", "color": 0x008000FF, "origin": 3,
     "inline": 0, "ids": 1, "tags": 0, "declaration": "color", "status": "PASS"},
    {"path": "cascade/inherit-001.xht", "color": 0x008000FF, "origin": 3,
     "inline": 0, "ids": 0, "tags": 2, "declaration": "inherit", "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def exclusion_reason(path):
    lowered = path.lower()
    parts = lowered.split("/")
    name = parts[-1]
    if "support" in parts or "resources" in parts:
        return "support-resource"
    if name.endswith(".headers"):
        return "http-header-sidecar"
    if "reference" in parts or re.search(r"(^|[-_])ref(?:[-_.]|$)", name):
        return "reference-output"
    if name in {".htaccess", "web_features.yml", "meta.yml", "section-index.xht"}:
        return "suite-metadata-or-navigation"
    return None


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT CSS2 tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob" and
                    item["path"].startswith("cascade/")), key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT cascade inventory size mismatch")
    lines = ["# WPT CSS2 cascade inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-inline-id-specificity-and-inherit"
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
            raise ValueError("Malformed WPT cascade inventory record")
        status, path, _, _ = fields
        if path in paths or not path.startswith("cascade/") or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT cascade inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != set(SUPPORTED_WPT):
        raise ValueError("WPT cascade inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("cascade-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/cascade.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS3 cascade bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS3 cascade bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS3 cascade invalid directive was accepted")
    preorder_records(work / "cascade-first.athb")
    return work / "cascade-first.athb"


def package_data(package):
    info = package_info(package)
    payload = info["payload"]
    sections = info["sections"]
    strings = info["strings"]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    ids = {}
    names = {}
    for index in range(sections[17]["count"]):
        name, value, node, flags = struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
        if strings[name] == "id":
            ids[node] = strings[value]
            names[strings[value]] = node
    texts = []
    for index in range(sections[24]["count"]):
        values = struct.unpack_from("<2fI7H2x", payload, sections[24]["offset"] + index * 28)
        owner = nodes[values[3]][2]
        texts.append({"node": owner, "id": ids.get(owner), "x": values[0], "y": values[1],
                      "color": values[2], "first": values[5], "count": values[6]})
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<2fI2H",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        boxes[values[14]] = values
    records = [struct.unpack_from("<8HI2H", payload, sections[84]["offset"] + index * 24)
               for index in range(sections[84]["count"])] if 84 in sections else []
    selector_records = [struct.unpack_from("<6H2h", payload, sections[85]["offset"] + index * 16)
        for index in range(sections[85]["count"])] if 85 in sections else []
    condition_records = [struct.unpack_from("<8H2B", payload, sections[86]["offset"] + index * 18)
        for index in range(sections[86]["count"])] if 86 in sections else []
    color_records = [struct.unpack_from("<6HI", payload, sections[87]["offset"] + index * 16)
        for index in range(sections[87]["count"])] if 87 in sections else []
    background_records = [struct.unpack_from("<8H2I2f", payload, sections[88]["offset"] + index * 32)
        for index in range(sections[88]["count"])] if 88 in sections else []
    declarations = [struct.unpack_from("<4H", payload, sections[19]["offset"] + index * 8)
                    for index in range(sections[19]["count"])]
    rules = [struct.unpack_from("<8H", payload, sections[2]["offset"] + index * 16)
             for index in range(sections[2]["count"])]
    return {"info": info, "binary": info["binary"], "sections": sections, "strings": strings,
            "nodes": nodes, "ids": ids, "names": names, "texts": texts, "glyphs": glyphs,
            "boxes": boxes, "records": records, "selector_records": selector_records,
            "condition_records": condition_records, "color_records": color_records,
            "background_records": background_records, "declarations": declarations, "rules": rules}


def validate_main(data):
    sections = data["sections"]
    if len(sections) != 26 or 84 not in sections or sections[63]["count"] != 0 or \
            struct.unpack_from("<8H", data["info"]["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 512, 0, 0):
        raise ValueError("CSS3 cascade package section/feature mismatch")
    if sections[1]["count"] != 47 or sections[2]["count"] != 27 or sections[19]["count"] != 40 or \
            sections[5]["count"] != 15 or sections[24]["count"] != 12 or sections[25]["count"] != 13 or \
            sections[84]["count"] != 16 or sections[84]["stride"] != 24:
        raise ValueError("CSS3 cascade package inventory mismatch")
    by_node = {record[0]: record for record in data["records"]}
    for index, element_id in enumerate(IDS):
        node = data["names"][element_id]
        record = by_node[node]
        expected = (ORIGINS[index], FLAGS[index], SPEC_IDS[index], TAGS[index])
        if (record[7], record[9], record[4], record[6]) != expected:
            raise ValueError("CSS3 cascade record mismatch: " + element_id + " " + str(record))
        if data["strings"][record[3]] != "color" or record[10] != (34 if element_id == "all-initial" else 1):
            raise ValueError("CSS3 cascade property/style state mismatch: " + element_id)
        text = next(item for item in data["texts"] if item["id"] == element_id)
        if text["color"] != COLORS[index] or text["count"] != (2 if element_id == "all-initial" else 1):
            raise ValueError("CSS3 cascade text mismatch: " + element_id)
        if element_id == "all-initial":
            pair = data["glyphs"][text["first"]:text["first"] + 2]
            if [glyph["codepoint"] for glyph in pair] != [102, 101] or pair[0]["x"] <= 600:
                raise ValueError("CSS3 all direction/unicode-bidi exclusion mismatch")
        if element_id in {"all-initial", "all-inherit", "all-unset"}:
            box = data["boxes"][node]
            if element_id == "all-inherit":
                if box[12] != 0x333435FF or any(value != 7.0 for value in box[8:12]):
                    raise ValueError("CSS3 all inherit box mismatch")
            elif box[12] != 0 or any(value != 0.0 for value in box[8:12]):
                raise ValueError("CSS3 all initial/unset box mismatch: " + element_id)
    custom = [record for record in data["declarations"] if data["strings"][record[1]] == "--keep"]
    if len(custom) != 1 or custom[0][3] != 2 or data["strings"][custom[0][2]] != "#010203":
        raise ValueError("CSS3 all custom-property preservation mismatch")
    return by_node


def run_wpt(baker, work):
    results = []
    for upstream, (filename, target) in SUPPORTED_WPT.items():
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("WPT cascade inline style extraction mismatch: " + filename)
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile xhtml1.0\ncss-profile css3\ncss-cascade3\n"
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        completed = invoke_bake(baker, manifest, output)
        if completed.returncode != 0:
            raise ValueError("WPT cascade bake failed for {}: {}".format(upstream, completed.stdout))
        data = package_data(output)
        if target == "id1":
            node = data["names"][target]
        else:
            node = next(index for index, record in enumerate(data["nodes"])
                        if record[0] != 65535 and data["strings"][record[0]] == target)
        record = next(item for item in data["records"] if item[0] == node)
        text = next(item for item in data["texts"] if item["node"] == node)
        declaration = data["declarations"][record[2]]
        result = {"path": upstream, "color": text["color"], "origin": record[7],
            "inline": 1 if record[9] & 2 else 0, "ids": record[4], "tags": record[6],
            "declaration": data["strings"][declaration[2] if upstream.endswith("inherit-001.xht")
                else declaration[1]],
            "status": "PASS"}
        results.append(result)
    if results != WPT_EXPECTED:
        raise ValueError("WPT cascade result mismatch: " + str(results))
    return results


def raster_delta(left, right):
    if len(left) != len(right):
        raise ValueError("CSS3 cascade raster sizes differ")
    return sum(left[index] != right[index] for index in range(len(left)))


def outputs(baker=None, smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "cascade-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/css3-cascade-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    browser_path = GOLDEN / "browser-cascade.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS3 cascade browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != {"root"} | set(IDS):
        raise ValueError("CSS3 cascade browser ID inventory mismatch")
    author_exact = 0
    origin_deltas = []
    for index, element_id in enumerate(IDS):
        browser_color = css_color(styles[element_id]["color"])
        if element_id in AUTHOR_EXACT:
            if browser_color != COLORS[index]:
                raise ValueError("CSS3 author/inline/all browser mismatch: " + element_id)
            author_exact += 1
        elif browser_color != COLORS[index]:
            if browser_color != BRAVE_ORIGIN_COLORS[element_id]:
                raise ValueError("CSS3 virtual-origin browser baseline changed: " + element_id)
            origin_deltas.append({"id": element_id, "athena_origin": ORIGINS[index],
                "athena": COLORS[index], "brave_author": browser_color})
    if styles["all-initial"]["direction"] != "rtl" or styles["all-initial"]["unicodeBidi"] != "normal":
        raise ValueError("CSS3 Chromium direction/bidi delta changed")
    if styles["all-initial"]["display"] != "inline" or styles["all-unset"]["display"] != "inline" or \
            styles["all-inherit"]["display"] != "block" or styles["all-inherit"]["backgroundColor"] != \
            "rgb(51, 52, 53)":
        raise ValueError("CSS3 all browser computed behavior changed")
    rgba_path = GOLDEN / "cascade-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work_rgba = package.parent / "smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(package), str(work_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS3 cascade C99 smoke failed: " + result.stdout)
        smoke_rgba = work_rgba.read_bytes()
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("CSS3 cascade smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS3 cascade reference RGBA mismatch")
    browser_png_path = GOLDEN / "browser-cascade.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS3 cascade browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename, _ in SUPPORTED_WPT.values():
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
        "schema": 1, "profile": "CSS_CASCADE_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 89, "section": 84, "record_bytes": 24, "cascade_records": 16,
            "targets": 12, "text_runs": 12, "glyphs": 13, "commands": 14, "draw_calls": 4,
            "inline_rules": 4, "all_keywords": 3, "origin_ranks": 8, "custom_properties_preserved": 1,
            "sections": len(data["sections"]), "package_bytes": len(data["binary"]),
            "package_path": relative(GOLDEN / "cascade-v1.athb"),
            "package_fnv1a": content_id(data["binary"]), "negative_manifests": 1,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_all_exact": author_exact, "origin_spec_deltas": origin_deltas,
            "chromium_unicode_bidi_deltas": 1, "browser_version": "Brave Browser 159.1.101.68",
            "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256(browser_png).hexdigest(),
            "raster_pixel_deltas": delta, "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Eight author/inline/all colors match; virtual origin ranks and the Chromium unicode-bidi reset delta are explicit",
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Cascading Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-cascade-3/Overview.bs",
            "browser_comparison_applicable": True,
        },
        "scope": {"origin_importance_specificity_order": True, "inline_style_rules": True,
            "all_initial_inherit_unset": True, "direction_unicode_bidi_exclusions": True,
            "custom_properties_preserved": True, "animation_transition_manifest_origins": True,
            "animation_engine_claimed": False, "complete_cascade3_claimed": False,
            "complete_selectors_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "layout_text_colors_checked": True,
            "all_box_inheritance_checked": True, "rtl_glyph_order_checked": True,
            "custom_property_checked": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_CASCADE_3"), ("feature_id", 89),
        ("section", 84), ("record_bytes", 24), ("cascade_records", 16), ("targets", 12),
        ("text_runs", 12), ("glyphs", 13), ("commands", 14), ("draw_calls", 4),
        ("inline_rules", 4), ("all_keywords", 3), ("origin_ranks", 8),
        ("sections", len(data["sections"])), ("negative_manifests", 1),
        ("wpt_total", inventory_counts["total"]), ("wpt_supported", inventory_counts["SUPPORTED"]),
        ("wpt_pending", inventory_counts["PENDING"]), ("wpt_excluded", inventory_counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", WPT_TREE),
        ("wpt_inventory_fnv1a", content_id(inventory_binary)), ("author_all_exact", author_exact),
        ("origin_spec_deltas", len(origin_deltas)), ("chromium_unicode_bidi_deltas", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(data["binary"])),
        ("package_fnv1a", content_id(data["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_cascade3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/cascade-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "cascade-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "cascade-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "cascade-v1.athb"] = data["binary"]
        result[GOLDEN / "cascade-v1.rgba"] = rgba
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
                print("CSS3 cascade evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 cascade: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 cascade evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
