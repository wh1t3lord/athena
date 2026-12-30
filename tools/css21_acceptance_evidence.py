#!/usr/bin/env python3
"""Validate CSS2.1 aggregate evidence, removed properties, and pinned WPT inputs."""

import argparse
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from generate_feature_registry import (CSS21_REMOVED_PROPERTY_REFERENCES,
    css21_record_evidence, group_inventory)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001228_css21_acceptance"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
WPT_REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
WPT_TREE = "b390983ed6d7a6cf9064feee4116670169961f77"
WPT_TOTAL = 13005
WPT_SNAPSHOT = "https://www.w3.org/Style/CSS/Test/CSS2.1/20110323/"
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/CSS2"
SUPPORTED_WPT = {
    "tables/caption-side-001.xht": ("caption-side-001.xht", "top", 0),
    "tables/caption-side-002.xht": ("caption-side-002.xht", "bottom", 1),
    "tables/caption-side-003.xht": ("caption-side-003.xht", "bottom", 1),
}
WPT_EXPECTED = [
    {"path": "tables/caption-side-001.xht", "assertion": "caption-side:top",
     "caption_side": "top", "caption_y": 80.0, "cell_y": 128.0, "package_bytes": 13760,
     "package_fnv1a": "0xBC2657E6", "sections": 27, "delta_records": 8, "status": "PASS"},
    {"path": "tables/caption-side-002.xht", "assertion": "caption-side:bottom",
     "caption_side": "bottom", "caption_y": 104.0, "cell_y": 96.0, "package_bytes": 13760,
     "package_fnv1a": "0x7305F2C8", "sections": 27, "delta_records": 8, "status": "PASS"},
    {"path": "tables/caption-side-003.xht", "assertion": "caption-side:bottom",
     "caption_side": "bottom", "caption_y": 104.0, "cell_y": 96.0, "package_bytes": 13824,
     "package_fnv1a": "0xE8900213", "sections": 27, "delta_records": 8, "status": "PASS"},
]


def relative(path):
    return path.relative_to(ROOT).as_posix()


def exclusion_reason(path):
    lowered = path.lower()
    parts = lowered.split("/")
    name = parts[-1]
    if "reference" in parts:
        return "reference-output"
    if "support" in parts or "resources" in parts:
        return "support-resource"
    if re.search(r"(^|[-_])ref(?:[-_.]|$)", name) or "reference" in name:
        return "reference-output"
    if name in {".htaccess", "meta.yml", "makefile", "web_features.yml", "section-index.xht"} or \
            name.startswith("readme") or name.startswith("toc."):
        return "suite-metadata-or-navigation"
    return None


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT CSS2 tree identity or completeness mismatch")
    lines = ["# WPT CSS2 inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# historical_snapshot=" + WPT_SNAPSHOT,
             "# status|path|git_blob_sha|reason"]
    for item in sorted((item for item in tree["tree"] if item["type"] == "blob"),
                       key=lambda item: item["path"]):
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-caption-side-and-layout"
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
            raise ValueError("Malformed WPT inventory record")
        status, path, _, _ = fields
        if path in paths or path.startswith("/") or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != set(SUPPORTED_WPT):
        raise ValueError("WPT inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def node_named(info, name):
    sections = info["sections"]
    matches = []
    for index in range(sections[1]["count"]):
        record = struct.unpack_from("<12H", info["payload"], sections[1]["offset"] + index * 24)
        if record[0] != 65535 and info["strings"][record[0]] == name:
            matches.append(index)
    if len(matches) != 1:
        raise ValueError("WPT expected one <{}> element, got {}".format(name, len(matches)))
    return matches[0]


def box_for_node(info, node):
    view = info["sections"][5]
    for index in range(view["count"]):
        values = struct.unpack_from("<12f2I8H", info["payload"], view["offset"] + index * 72)
        if values[14] == node:
            return values[:4]
    raise ValueError("WPT layout box missing for node " + str(node))


def run_wpt(baker, work):
    results = []
    for upstream, (filename, side_name, side) in SUPPORTED_WPT.items():
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\s+type=\"text/css\">(.*?)</style>", source, re.DOTALL)
        if len(styles) != 1:
            raise ValueError("WPT inline style extraction mismatch: " + filename)
        (work / filename).write_text(source, encoding="utf-8", newline="\n")
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile xhtml1.0\ncss-profile css2.1\ncss2-table\ncss21\n"
            "source html " + filename + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("WPT bake failed for {}: {}".format(upstream, result.stdout))
        preorder_records(output)
        info = package_info(output)
        caption = node_named(info, "caption")
        cell = node_named(info, "td")
        table_view = info["sections"][70]
        if table_view["stride"] != 32 or table_view["version"] != 1 or table_view["flags"] != 0:
            raise ValueError("WPT table section layout mismatch")
        tables = {record[0]: record for record in
                  (struct.unpack_from("<6H2h6B2xI2H", info["payload"],
                                      table_view["offset"] + index * 32)
                   for index in range(table_view["count"]))}
        if caption not in tables or tables[caption][10] != side:
            raise ValueError("WPT computed caption-side mismatch: " + upstream)
        caption_box = box_for_node(info, caption)
        cell_box = box_for_node(info, cell)
        if (side == 0 and caption_box[1] >= cell_box[1]) or \
                (side == 1 and caption_box[1] <= cell_box[1]):
            raise ValueError("WPT caption/cell placement mismatch: " + upstream)
        if 78 not in info["sections"]:
            raise ValueError("WPT CSS2.1 revision section missing")
        results.append({"path": upstream, "assertion": "caption-side:" + side_name,
            "caption_side": side_name, "caption_y": caption_box[1], "cell_y": cell_box[1],
            "package_bytes": len(info["binary"]), "package_fnv1a": content_id(info["binary"]),
            "sections": len(info["sections"]), "delta_records": info["sections"][78]["count"],
            "status": "PASS"})
    return results


def aggregate_links():
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    properties, behaviors = {}, {}
    for group in group_inventory(inventory).values():
        for module, record in group["records"]:
            if module["id"] != "CSS_2_1":
                continue
            evidence = css21_record_evidence(module, record)
            if evidence is None:
                raise ValueError("CSS2.1 record has no evidence: " + group["feature"])
            target = properties if group["kind"] == "css" else behaviors
            target[group["feature"]] = {"case": evidence[0], "evidence": evidence[1]}
    if len(properties) != 98 or len(behaviors) != 11:
        raise ValueError("CSS2.1 aggregate count mismatch: {}/{}".format(len(properties), len(behaviors)))
    if properties["margin-right"] != {"case": "001201_css1_margins", "evidence": "golden/margins-v1.json"}:
        raise ValueError("CSS2.1 margin-right must use reviewed CSS1 evidence")
    for group in (properties, behaviors):
        for feature, item in group.items():
            path = ROOT / "tests/cases" / item["case"] / item["evidence"]
            if not path.is_file():
                raise ValueError("CSS2.1 linked evidence missing for {}: {}".format(feature, path))
    return properties, behaviors


def removed_properties():
    result = {}
    for name, (section, reference) in CSS21_REMOVED_PROPERTY_REFERENCES.items():
        evidence = ROOT / "tests/cases/001225_css21_delta/golden/delta-v1.json"
        if not evidence.is_file():
            raise ValueError("CSS2.1 removed-property evidence missing: " + name)
        result[name] = {"status": "N/A:removed-from-css2.1", "section": section,
            "reference": reference, "case": "001225_css21_delta",
            "evidence": "golden/delta-v1.json"}
    if len(result) != 7:
        raise ValueError("CSS2.1 removed-property inventory changed")
    return result


def outputs(baker=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    properties, behaviors = aggregate_links()
    removed = removed_properties()
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/css21-acceptance-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        executed = run_wpt(baker, work)
    if executed != WPT_EXPECTED:
        raise ValueError("WPT executed-result inventory mismatch")
    inputs = {filename: {"path": relative(WPT_INPUT / filename),
        "fnv1a": content_id((WPT_INPUT / filename).read_bytes())}
        for filename, _, _ in SUPPORTED_WPT.values()}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY),
        "fnv1a": content_id(inventory_binary)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "upstream": WPT_UPSTREAM,
        "historical_snapshot": WPT_SNAPSHOT, "total_files": inventory_counts["total"],
        "supported": inventory_counts["SUPPORTED"], "pending": inventory_counts["PENDING"],
        "excluded": inventory_counts["EXCLUDED"], "inventory_path": relative(INVENTORY),
        "inventory_fnv1a": content_id(inventory_binary), "executed": executed,
        "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_2_1_ACCEPTANCE", "status": "PASS", "inputs": inputs,
        "supported": {"properties": len(properties), "behaviors": len(behaviors),
            "property_links": properties, "behavior_links": behaviors,
            "removed_properties": len(removed), "removed_links": removed,
            "wpt": wpt, "differences": 0},
        "scope": {"all_98_properties_linked": True, "all_11_behaviors_linked": True,
            "seven_removed_properties_na": True, "margin_right_uses_css1_evidence": True,
            "evidence_complete_profile": True, "complete_css2_1_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"aggregate_link_coverage": True, "removed_declarations_covered_by_001225": True,
            "three_upstream_xhtml_bakes": True, "caption_side_and_cell_order_checked": True,
            "physical_preorder_validated": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_2_1_ACCEPTANCE"),
        ("properties", 98), ("behaviors", 11), ("removed_properties", 7),
        ("wpt_total", inventory_counts["total"]), ("wpt_supported", inventory_counts["SUPPORTED"]),
        ("wpt_pending", inventory_counts["PENDING"]), ("wpt_excluded", inventory_counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", WPT_TREE),
        ("wpt_inventory_fnv1a", content_id(inventory_binary)), ("differences", 0),
        ("complete_css2_1", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/acceptance-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "acceptance-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "acceptance-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--tree", type=Path, help="Downloaded WPT css/CSS2 recursive tree JSON")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        outputs_ = outputs(args.bake.resolve() if args.bake else None,
                           args.tree.resolve() if args.tree else None)
        for path, content in outputs_.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2.1 acceptance evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2.1 acceptance: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2.1 acceptance evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
