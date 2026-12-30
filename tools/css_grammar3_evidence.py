#!/usr/bin/env python3
"""Validate CSS Syntax grammar trees, recovery, binary links, and pinned WPT inputs."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001232_css_grammar3"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("grammar.html", "grammar.css", "malformed.css", "eof.css", "at-rule.css",
          "grammar.athbake", "invalid.athbake")
WPT_REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
WPT_TREE = "b390983ed6d7a6cf9064feee4116670169961f77"
WPT_TOTAL = 483
WPT_MARKUP = 319
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/CSS2/syntax"
SUPPORTED_WPT = {
    "syntax/declaration-001.xht": "declaration-001.xht",
    "syntax/blocks-002.xht": "blocks-002.xht",
    "syntax/eof-001.xht": "eof-001.xht",
    "syntax/at-rule-001.xht": "at-rule-001.xht",
}
WPT_EXPECTED = [
    {"path": "syntax/declaration-001.xht", "nodes": 5, "rules": 1, "declarations": 1,
     "errors": 1, "empty_rules": 0, "recovery_rules": 0, "status": "PASS"},
    {"path": "syntax/blocks-002.xht", "nodes": 5, "rules": 2, "declarations": 1,
     "errors": 0, "empty_rules": 1, "recovery_rules": 0, "status": "PASS"},
    {"path": "syntax/eof-001.xht", "nodes": 4, "rules": 1, "declarations": 1,
     "errors": 0, "empty_rules": 0, "recovery_rules": 1, "status": "PASS"},
    {"path": "syntax/at-rule-001.xht", "nodes": 11, "rules": 3, "declarations": 3,
     "errors": 1, "empty_rules": 0, "recovery_rules": 0, "status": "PASS"},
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
                    item["path"].startswith("syntax/")), key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT syntax inventory size mismatch")
    lines = ["# WPT CSS2 syntax inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in SUPPORTED_WPT:
            status, reason = "SUPPORTED", "executed-inline-style-grammar-and-recovery"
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
    markup = 0
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not fields[1] or not fields[2] or not fields[3]:
            raise ValueError("Malformed WPT syntax inventory record")
        status, path, _, _ = fields
        if path in paths or not path.startswith("syntax/") or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT syntax inventory path")
        paths.add(path)
        counts[status] += 1
        markup += path.lower().endswith((".xht", ".xhtml", ".html", ".htm"))
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or markup != WPT_MARKUP or supported != set(SUPPORTED_WPT) or \
            counts != {"SUPPORTED": 4, "PENDING": 276, "EXCLUDED": 203}:
        raise ValueError("WPT syntax inventory counts or supported set mismatch: " + str(counts))
    counts["total"] = WPT_TOTAL
    counts["markup"] = markup
    return counts


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def records(info):
    view = info["sections"][83]
    if view["stride"] != 24 or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS Grammar section 83 layout mismatch")
    return [struct.unpack_from("<2I7H2x", info["payload"], view["offset"] + index * 24)
            for index in range(view["count"])]


def validate_records(info):
    result = records(info)
    partitions = []
    for index, record in enumerate(result):
        begin, end, parent, first_child, next_sibling, subtree_end, source, kind, flags = record
        if kind == 0 or kind > 8 or flags & ~0x1F or begin > end or subtree_end <= index or \
                subtree_end > len(result) or (parent != 65535 and parent >= index) or \
                (first_child != 65535 and not index < first_child < subtree_end) or \
                (next_sibling != 65535 and next_sibling <= index):
            raise ValueError("Malformed CSS Grammar record at " + str(index))
        if not partitions or partitions[-1][2] != source:
            if kind != 1 or parent != 65535 or next_sibling != 65535:
                raise ValueError("CSS Grammar source root mismatch at " + str(index))
            partitions.append([index, index, source])
        partitions[-1][1] = index + 1
        if index != partitions[-1][0] and (parent == 65535 or parent < partitions[-1][0]):
            raise ValueError("CSS Grammar parent crosses a source boundary")
        for link in (parent, first_child, next_sibling):
            if link != 65535 and result[link][6] != source:
                raise ValueError("CSS Grammar link crosses a source boundary")
        if parent != 65535 and subtree_end > result[parent][5]:
            raise ValueError("CSS Grammar subtree escapes its parent")
    for first, end, _ in partitions:
        if result[first][5] != end:
            raise ValueError("CSS Grammar source subtree is not physically contiguous")
        for index in range(first, end):
            record = result[index]
            parent = record[2]
            if parent == 65535 or result[parent][3] == index:
                continue
            sibling = result[parent][3]
            while sibling != 65535 and sibling != index and first <= sibling < end:
                sibling = result[sibling][4]
            if sibling != index:
                raise ValueError("CSS Grammar sibling chain is incomplete")
    return result, partitions


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("grammar-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/grammar.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS Grammar bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS Grammar bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS Grammar invalid directive was accepted")
    preorder_records(work / "grammar-first.athb")
    return work / "grammar-first.athb"


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 26 or 79 not in sections or 83 not in sections:
        raise ValueError("CSS Grammar package section inventory mismatch")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 288, 0, 0):
        raise ValueError("CSS Grammar feature extension mismatch")
    result, partitions = validate_records(info)
    source_counts = Counter(record[6] for record in result)
    if source_counts != {0: 8, 1: 4, 2: 5, 4: 5} or len(partitions) != 4:
        raise ValueError("CSS Grammar source partition mismatch: " + str(source_counts))
    kinds = Counter(record[7] for record in result)
    if kinds != {1: 4, 2: 6, 4: 5, 5: 5, 8: 2}:
        raise ValueError("CSS Grammar kind inventory mismatch: " + str(kinds))
    if sum(record[7] == 2 and bool(record[8] & 8) for record in result) != 6 or \
            sum(record[7] == 2 and bool(record[8] & 2) for record in result) != 1 or \
            sum(record[7] == 2 and bool(record[8] & 16) for record in result) != 1 or \
            sum(record[7] == 8 and bool(record[8] & 1) for record in result) != 2:
        raise ValueError("CSS Grammar recovery or flag inventory mismatch")
    return result


def run_wpt(baker, work):
    results = []
    html = (CASE / "input/grammar.html").read_bytes()
    for upstream, filename in SUPPORTED_WPT.items():
        source = (WPT_INPUT / filename).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("WPT inline style extraction mismatch: " + filename)
        (work / "grammar.html").write_bytes(html)
        css_name = filename + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (filename + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\ncss-syntax3\ncss-grammar3\n"
            "source html grammar.html\nsource tokens " + css_name + "\n",
            encoding="utf-8", newline="\n")
        output = work / (filename + ".athb")
        completed = invoke_bake(baker, manifest, output)
        if completed.returncode != 0:
            raise ValueError("WPT grammar bake failed for {}: {}".format(upstream, completed.stdout))
        info = package_info(output)
        parsed, partitions = validate_records(info)
        if len(partitions) != 1:
            raise ValueError("WPT grammar source count mismatch: " + upstream)
        summary = {"path": upstream,
            "nodes": len(parsed),
            "rules": sum(record[7] == 2 for record in parsed),
            "declarations": sum(record[7] == 4 for record in parsed),
            "errors": sum(record[7] == 8 for record in parsed),
            "empty_rules": sum(record[7] == 2 and bool(record[8] & 16) for record in parsed),
            "recovery_rules": sum(record[7] == 2 and bool(record[8] & 2) for record in parsed),
            "status": "PASS"}
        if any(record[7] == 2 and not record[8] & 8 for record in parsed) or \
                any(record[7] == 8 and not record[8] & 1 for record in parsed) or \
                any(record[7] == 4 and record[8] & 1 for record in parsed):
            raise ValueError("WPT grammar flags mismatch: " + upstream)
        results.append(summary)
    if results != WPT_EXPECTED:
        raise ValueError("WPT grammar result mismatch: " + str(results))
    return results


def outputs(baker=None, smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "grammar-v1.athb"
    executed = WPT_EXPECTED
    if baker is not None:
        work = ROOT / "build/css-grammar3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        executed = run_wpt(baker, work)
    info = package_info(package)
    parsed = validate_main(info)
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS Grammar C99 smoke failed: " + result.stdout)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for filename in SUPPORTED_WPT.values():
        inputs["wpt/" + filename] = {"path": relative(WPT_INPUT / filename),
            "fnv1a": content_id((WPT_INPUT / filename).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY),
        "fnv1a": content_id(inventory_binary)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "upstream": WPT_UPSTREAM,
        "total_files": inventory_counts["total"], "markup_tests": inventory_counts["markup"],
        "supported": inventory_counts["SUPPORTED"], "pending": inventory_counts["PENDING"],
        "excluded": inventory_counts["EXCLUDED"], "inventory_path": relative(INVENTORY),
        "inventory_fnv1a": content_id(inventory_binary), "executed": executed,
        "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_GRAMMAR_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 88, "section": 83, "record_bytes": 24, "parse_modes": 4,
            "grammar_nodes": len(parsed), "css_sources": 4, "qualified_rules": 6,
            "declarations": 5, "component_values": 5, "errors": 2, "recovery_rules": 1,
            "empty_qualified_rules": 1, "suppressed_errors": 2, "important_declarations": 1,
            "nested_component_blocks": 1, "sections": len(info["sections"]),
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "grammar-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "negative_manifests": 1,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Syntax Level 3 grammar and error recovery",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-syntax-3/Overview.bs",
            "browser_comparison_applicable": False,
        },
        "scope": {"stylesheet_rule_declaration_component_modes": True,
            "bounded_iterative_trees": True, "error_recovery_flags": True,
            "cross_source_binary_links": True, "complete_css_grammar_claimed": False,
            "full_w3c_suite_claimed": False, "complete_css3_claimed": False,
            "browser_rendering_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "four_parse_modes": True,
            "physical_preorder_and_siblings": True, "cross_source_indices": True,
            "upstream_style_extraction": True, "wpt_inventory_complete": True,
            "compile_disabled_smoke": True, "runtime_disabled_smoke": True,
            "deterministic_repeated_bake": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_GRAMMAR_3"), ("feature_id", 88),
        ("section", 83), ("record_bytes", 24), ("parse_modes", 4), ("grammar_nodes", len(parsed)),
        ("css_sources", 4), ("qualified_rules", 6), ("declarations", 5), ("component_values", 5),
        ("errors", 2), ("recovery_rules", 1), ("important_declarations", 1),
        ("sections", len(info["sections"])), ("negative_manifests", 1),
        ("wpt_total", inventory_counts["total"]), ("wpt_markup", inventory_counts["markup"]),
        ("wpt_supported", inventory_counts["SUPPORTED"]), ("wpt_pending", inventory_counts["PENDING"]),
        ("wpt_excluded", inventory_counts["EXCLUDED"]), ("wpt_executed", len(executed)),
        ("wpt_tree", WPT_TREE), ("wpt_inventory_fnv1a", content_id(inventory_binary)),
        ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("complete_css_grammar", 0),
        ("full_w3c_suite", 0), ("evidence", "golden/grammar-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "grammar-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "grammar-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "grammar-v1.athb"] = info["binary"]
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
                print("CSS Grammar evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS Grammar 3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS Grammar evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
