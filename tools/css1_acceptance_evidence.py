#!/usr/bin/env python3
"""Validate complete CSS1 inventory linkage and focused executable evidence."""

import argparse
import json
from pathlib import Path
import sys

from generate_feature_registry import (
    CSS1_BEHAVIOR_EVIDENCE, CSS1_CASE_EVIDENCE, CSS1_PROPERTY_EVIDENCE,
    build_outputs, case_status, css1_evidence, group_inventory,
)
from png_rgba import fnv1a

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001213_css1_acceptance"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2008/REC-CSS1-20080411/"
CSS3_BORDER_LONGHANDS = (
    "border-top-color", "border-right-color", "border-bottom-color", "border-left-color",
    "border-top-style", "border-right-style", "border-bottom-style", "border-left-style",
)


def rows(path, count):
    result = []
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if line and not line.startswith("#"):
            parts = [part.strip() for part in line.split("|")]
            if len(parts) != count:
                raise ValueError("invalid record in {}: {}".format(path, line))
            result.append(parts)
    return result


def case_fields(path):
    result = {}
    for raw in path.read_text(encoding="utf-8").splitlines():
        if raw:
            name, value = raw.split("=", 1)
            if name in result:
                raise ValueError("duplicate case field {} in {}".format(name, path))
            result[name] = value
    return result


def content_id(data):
    return "0x{:08X}".format(fnv1a(data))


def collect(check_generator=True):
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    module = next(item for item in inventory["css"] if item["id"] == "CSS_1")
    properties = {record["name"] for record in module["properties"]}
    if properties != set(CSS1_PROPERTY_EVIDENCE) or len(properties) != 53:
        raise ValueError("CSS1 property inventory and focused evidence lookup differ")
    inventory["rml_module_records"] = rows(ROOT / "tests/standards/rml.txt", 6)
    groups = group_inventory(inventory)
    coverage = rows(ROOT / "tests/standards/coverage.txt", 8)
    registry = rows(ROOT / "tests/standards/feature-cases.txt", 6)
    links = []
    for key, case_id, directory, _, _, _ in registry:
        group = groups[key]
        evidence = css1_evidence(group)
        if evidence is None:
            continue
        fields = case_fields(ROOT / "tests/cases" / directory / "case.txt")
        if fields.get("evidence_case") != evidence[0] or fields.get("evidence") != evidence[1]:
            raise ValueError("CSS1 case evidence link mismatch: " + directory)
        if group["kind"] == "behavior" and case_status(group) != "PASS":
            raise ValueError("CSS1 behavior registry case is not PASS: " + directory)
        for record_module, record in group["records"]:
            if record_module["id"] != "CSS_1":
                continue
            standard = "CSS_1" if group["kind"] == "css" else group["family"]
            prop = group["feature"] if group["kind"] == "css" else "N/A:behavior-only"
            matches = [entry for entry in coverage if entry[0] == standard and
                       entry[2] == group["feature"] and entry[3] == prop and entry[5] == case_id]
            prefix = "SPEC_GOLDEN tests/cases/{}/{}; ".format(evidence[0], evidence[1])
            if len(matches) != 1 or matches[0][6] != "PASS" or not matches[0][7].startswith(prefix):
                raise ValueError("CSS1 baseline coverage is not linked to executable evidence: " + key)
            links.append({
                "key": key, "case_id": case_id, "standard": standard,
                "feature": group["feature"], "evidence_case": evidence[0],
                "evidence": evidence[1], "status": "PASS",
            })
    if len(links) != 59:
        raise ValueError("CSS1 requires 59 linked registry mappings, got {}".format(len(links)))

    focused = []
    for case, evidence in sorted(CSS1_CASE_EVIDENCE.items()):
        path = ROOT / "tests/cases" / case / evidence
        data = path.read_bytes()
        document = json.loads(data.decode("utf-8"))
        supported = document["supported"]
        browser_differences = document.get("browser_comparisons", {}).get("differences", 0)
        if document["schema"] != 1 or document["status"] != "PASS" or \
                supported["differences"] != 0 or browser_differences != 0 or \
                not supported["deterministic_repeated_bake"] or \
                not supported["physical_preorder_validated"]:
            raise ValueError("CSS1 focused evidence contract failed: " + case)
        focused.append({
            "case": case, "evidence": "tests/cases/{}/{}".format(case, evidence),
            "fnv1a": content_id(data), "supported_differences": 0,
            "browser_differences": browser_differences,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        })
    focused_mappings = [entry for entry in coverage if entry[0] == "CSS_1" and
                        1190 <= int(entry[5]) <= 1212]
    if len(focused_mappings) != 55:
        raise ValueError("CSS1 focused coverage must contain 55 mappings, got {}".format(
            len(focused_mappings)))
    for feature in CSS3_BORDER_LONGHANDS:
        matches = [entry for entry in coverage if entry[0] == "CSS3" and entry[1].startswith(
            "css-backgrounds-3@") and entry[2] == feature and entry[3] == feature and
            entry[5] in ("001204", "001205")]
        if len(matches) != 1 or matches[0][6] != "PASS" or \
                "https://www.w3.org/TR/css-backgrounds-3/#border-" not in matches[0][7]:
            raise ValueError("later-profile border longhand attribution is invalid: " + feature)

    if check_generator:
        generated, _ = build_outputs()
        changed = [path for path, content in generated.items()
                   if not path.is_file() or path.read_text(encoding="utf-8") != content]
        if changed:
            raise ValueError("CSS1 feature registry is not reproducible: " + str(changed[0]))
    return {
        "schema": 1,
        "profile": "CSS_1_ACCEPTANCE",
        "status": "PASS",
        "reference": {
            "revision": "1 revised 11 Apr 2008", "publication": PUBLICATION,
            "browser": "Brave Browser 159.1.101.68",
        },
        "inventory": {
            "properties": 53, "property_names": sorted(properties),
            "behavior_records": 6, "behavior_names": sorted(CSS1_BEHAVIOR_EVIDENCE),
            "focused_cases": 23, "focused_coverage_mappings": 55,
            "registry_profile_mappings": 59, "later_profile_border_longhands": 8,
        },
        "focused_cases": focused,
        "registry_links": links,
        "validation": {
            "all_focused_status_pass": True, "supported_differences": 0,
            "browser_differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "registry_links_valid": True,
            "registry_generator_reproducible": True, "later_profile_attribution_valid": True,
            "unexpected_differences": 0,
        },
        "scope": {
            "css1_profile_inventory_complete": True, "other_css_profiles_claimed": False,
            "browser_identical_rasterization_claimed": False,
            "full_browser_conformance_claimed": False,
            "documented_deltas_preserved": True,
        },
    }


def outputs(check_generator=True):
    evidence = collect(check_generator)
    encoded = (json.dumps(evidence, ensure_ascii=False, indent=2, sort_keys=True) + "\n").encode("utf-8")
    fields = [
        ("schema", 1), ("profile", "CSS_1_ACCEPTANCE"), ("properties", 53),
        ("behavior_records", 6), ("focused_cases", 23), ("focused_coverage_mappings", 55),
        ("registry_profile_mappings", 59), ("later_profile_border_longhands", 8),
        ("differences", 0), ("profile_acceptance", 1), ("complete_css1", 0),
        ("evidence_fnv1a", content_id(encoded)), ("evidence", "golden/acceptance-v1.json"),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "acceptance-v1.json": encoded,
        GOLDEN / "acceptance-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs().items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS1 acceptance evidence differs: " + str(path), file=sys.stderr)
            return 1
        print("CSS1 acceptance: 53 properties, 6 behaviors, 59 registry links, "
              "23 focused cases, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration) as error:
        print("CSS1 acceptance evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
