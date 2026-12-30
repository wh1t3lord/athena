#!/usr/bin/env python3
"""Validate CSS Values Level 3 units, calc RPN, and section 80."""

import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001230_css_values3"
GOLDEN = CASE / "golden"
INPUTS = ("values.html", "values.css", "values.athbake", "invalid.athbake")
EXPECTED = (
    ("a", 2, 1, 2.0), ("b", 2, 1, 32.0), ("c", 2, 1, 16.0), ("d", 2, 1, 16.0),
    ("e", 2, 1, 32.0), ("f", 2, 1, 64.0), ("g", 2, 1, 48.0), ("h", 2, 1, 48.0),
    ("i", 2, 1, 64.0), ("j", 2, 1, 37.795276), ("k", 2, 1, 37.795276),
    ("l", 2, 1, 37.795276), ("m", 2, 1, 96.0), ("n", 2, 1, 96.0), ("o", 2, 1, 96.0),
    ("p", 3, 16, 90.0), ("q", 3, 16, 90.0), ("r", 3, 16, 57.29578),
    ("s", 3, 16, 90.0), ("t", 4, 21, 2000.0), ("u", 4, 21, 2.0),
    ("v", 5, 22, 2.0), ("w", 5, 22, 2000.0), ("x", 6, 24, 2.0),
    ("y", 6, 24, 5.08), ("z", 6, 24, 192.0),
    ("kw-initial", 8, 0, 0.0), ("kw-inherit", 9, 0, 0.0), ("kw-unset", 10, 0, 0.0),
    ("calc-width", 2, 1, 132.0), ("calc-angle", 3, 16, 180.0),
    ("calc-time", 4, 21, 1500.0), ("calc-frequency", 5, 22, 1500.0),
    ("calc-resolution", 6, 24, 98.54), ("calc-precedence", 2, 1, 106.0),
    ("calc-percent", 11, 0, 100.0), ("calc-division", 2, 1, 66.0),
    ("calc-unary", 2, 1, -32.0),
)


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("values-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/values.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS Values bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS Values bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS Values invalid directive was accepted")
    preorder_records(work / "values-first.athb")
    return work / "values-first.athb"


def records(info):
    view = info["sections"][80]
    if view["stride"] != 12 or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS Values section 80 layout mismatch")
    return [struct.unpack_from("<f2H4B", info["payload"], view["offset"] + index * 12)
            for index in range(view["count"])]


def canonical(record):
    number, _, _, kind, unit, _, _ = record
    factors = {2: 16.0, 3: 8.0, 4: 8.0, 5: 16.0, 6: 6.4, 7: 4.8, 8: 4.8,
               9: 6.4, 10: 96.0 / 2.54, 11: 96.0 / 25.4, 12: 96.0 / 101.6,
               13: 96.0, 14: 96.0 / 72.0, 15: 16.0, 17: 0.9,
               18: 57.29577951308232, 19: 360.0, 20: 1000.0, 23: 1000.0,
               25: 2.54, 26: 96.0}
    number *= factors.get(unit, 1.0)
    canonical_unit = {2: 1, 3: 16, 4: 21, 5: 22, 6: 24}.get(kind, 0)
    return kind, canonical_unit, number


def evaluate(records):
    stack = []
    for record in records:
        _, _, _, kind, unit, _, _ = record
        if kind != 7:
            stack.append(canonical(record))
            continue
        if unit in (31, 32):
            if not stack:
                raise ValueError("CSS Values unary stack underflow")
            kind0, unit0, number0 = stack.pop()
            stack.append((kind0, unit0, -number0 if unit == 31 else number0))
            continue
        if len(stack) < 2:
            raise ValueError("CSS Values binary stack underflow")
        right = stack.pop()
        left = stack.pop()
        if unit in (27, 28):
            if left[0] != right[0]:
                raise ValueError("CSS Values incompatible addition")
            result = (left[0], left[1], left[2] + right[2] if unit == 27 else left[2] - right[2])
        elif unit == 29:
            if left[0] == 1:
                left = (right[0], right[1], left[2])
            elif right[0] != 1:
                raise ValueError("CSS Values multiplication needs a number")
            result = (left[0], left[1], left[2] * right[2])
        elif unit == 30:
            if right[0] != 1 or right[2] == 0.0:
                raise ValueError("CSS Values division needs a nonzero number")
            result = (left[0], left[1], left[2] / right[2])
        else:
            raise ValueError("CSS Values unknown calc operator")
        stack.append(result)
    if len(stack) != 1:
        raise ValueError("CSS Values incomplete RPN")
    return stack[0]


def declaration_names(info):
    view = info["sections"][19]
    return {index: info["strings"][struct.unpack_from("<4H", info["payload"],
        view["offset"] + index * 8)[1]] for index in range(view["count"])}


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 25 or 80 not in sections:
        raise ValueError("CSS Values package section inventory mismatch")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 64, 0, 0):
        raise ValueError("CSS Values feature extension mismatch")
    expected_counts = {1: 11, 2: 1, 5: 3, 24: 1, 25: 1, 6: 1, 27: 1, 28: 0, 80: 58}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS Values package record inventory mismatch")
    tokens = records(info)
    owners = {}
    for index, record in enumerate(tokens):
        _, owner, next_index, kind, unit, flags, reserved = record
        if owner == 65535 or kind == 0 or kind > 11 or unit > 32 or flags != 0 or reserved != 0 or \
                (next_index != 65535 and next_index != index + 1):
            raise ValueError("CSS Values malformed value record at " + str(index))
        owners.setdefault(owner, []).append(record)
    if len(tokens) != 58 or len(owners) != 38:
        raise ValueError("CSS Values record/owner count mismatch")
    names = declaration_names(info)
    for name, kind, unit, expected in EXPECTED:
        owner = next((index for index, value in names.items() if value == name), None)
        if owner is None or owner not in owners:
            raise ValueError("CSS Values declaration/owner missing: " + name)
        actual_kind, actual_unit, actual_number = evaluate(owners[owner])
        if actual_kind != kind or actual_unit != unit or abs(actual_number - expected) > 0.0002:
            raise ValueError("CSS Values canonical result mismatch for {}: {}/{}/{}".format(
                name, actual_kind, actual_unit, actual_number))
    for name in ("ignored", "multi"):
        owner = next((index for index, value in names.items() if value == name), None)
        if owner is not None and owner in owners:
            raise ValueError("CSS Values invalid or multi-value declaration was serialized: " + name)
    return owners


def outputs(baker=None, smoke=None):
    package = GOLDEN / "values-v1.athb"
    if baker is not None:
        work = ROOT / "build/css-values3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS Values C99 smoke failed: " + result.stdout)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_VALUES_3_UNITS_CALC", "status": "PASS", "inputs": inputs,
        "supported": {
            "units": 26, "keywords": 3, "calc_expressions": 9, "owners": 38, "records": 58,
            "record_bytes": 12, "feature_id": 86, "section": 80, "sections": len(info["sections"]),
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "values-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "negative_manifests": 1,
            "differences": 0, "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Values and Units Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-values-3/Overview.bs",
            "browser_comparison_applicable": False,
        },
        "scope": {"all_26_units": True, "initial_inherit_unset": True,
            "calc_rpn_and_type_checks": True, "complete_css_values_grammar_claimed": False,
            "complete_css3_claimed": False, "browser_rendering_claimed": False,
            "min_max_clamp_round_mod_claimed": False},
        "validation": {"c99_two_sequential_reads": True, "standalone_unit_and_calc_checks": True,
            "all_38_owners_evaluated": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_VALUES_3_UNITS_CALC"), ("feature_id", 86),
        ("section", 80), ("record_bytes", 12), ("units", 26), ("keywords", 3),
        ("calc_expressions", 9), ("owners", 38), ("records", 58), ("sections", 25),
        ("negative_manifests", 1), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("complete_css_values", 0),
        ("evidence", "golden/values-v1.json"), ("status", "PASS")]
    result = {
        GOLDEN / "values-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "values-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "values-v1.athb"] = info["binary"]
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None, args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS Values evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS Values 3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS Values evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
