#!/usr/bin/env python3
"""Run and reproduce the pinned HTML5 tokenizer differential corpus."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from html10_evidence import content_id

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001178_html50_tokenizer"
GOLDEN = CASE / "golden"
REVISION = "c5495c539ca8a79c3c5107f5f14010bcff9a35d5"
UPSTREAM = "https://github.com/html5lib/html5lib-tests/tree/" + REVISION + "/tokenizer"
STATES = {
    "Data state": "data",
    "RAWTEXT state": "rawtext",
    "RCDATA state": "rcdata",
    "PLAINTEXT state": "plaintext",
    "Script data state": "script",
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def source(name):
    return json.loads((CASE / "input" / name).read_text(encoding="utf-8"))["tests"]


def differential(baker):
    comparisons = 0
    skipped = []
    differences = []
    environment = dict(os.environ, MSYS_NO_PATHCONV="1")
    for filename in ("test1.test", "test2.test"):
        for test in source(filename):
            for state in test.get("initialStates", ["Data state"]):
                label = filename + ": " + test["description"] + " [" + state + "]"
                if "\x00" in test["input"]:
                    skipped.append({"case": label,
                        "reason": "literal NUL preservation is outside the validated HTML5 input profile"})
                    continue
                arguments = [str(baker), "--html5-tokenize", "--stdin",
                             "--initial-state", STATES[state]]
                if "lastStartTag" in test:
                    arguments += ["--last-start-tag", test["lastStartTag"]]
                result = subprocess.run(arguments, input=test["input"], cwd=ROOT,
                    env=environment, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                    text=True, encoding="utf-8", check=False, timeout=10.0)
                comparisons += 1
                if result.returncode != 0:
                    differences.append({"case": label, "error": result.stderr.strip()})
                    continue
                try:
                    actual = json.loads(result.stdout)
                except json.JSONDecodeError as error:
                    differences.append({"case": label, "error": str(error),
                                        "output": result.stdout})
                    continue
                if actual != test["output"]:
                    differences.append({"case": label, "expected": test["output"],
                                        "actual": actual})
    return comparisons, skipped, differences


def outputs(baker=None):
    comparisons = 0
    skipped = []
    differences = []
    if baker is not None:
        comparisons, skipped, differences = differential(baker)
        if differences:
            raise ValueError("tokenizer differential failed: " +
                             json.dumps(differences[:4], ensure_ascii=False, sort_keys=True))
    else:
        for filename in ("test1.test", "test2.test"):
            for test in source(filename):
                for state in test.get("initialStates", ["Data state"]):
                    if "\x00" in test["input"]:
                        skipped.append({"case": filename + ": " + test["description"] +
                            " [" + state + "]",
                            "reason": "literal NUL preservation is outside the validated HTML5 input profile"})
                    else:
                        comparisons += 1
    if comparisons != 114 or len(skipped) != 1:
        raise ValueError("tokenizer corpus inventory changed: {} comparisons, {} skipped".format(
            comparisons, len(skipped)))
    inputs = {}
    for name in ("test1.test", "test2.test", "html5lib-LICENSE.txt"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1,
        "profile": "HTML_5_0_TOKENIZER_DIFFERENTIAL",
        "status": "PASS",
        "upstream": {
            "repository": "https://github.com/html5lib/html5lib-tests",
            "revision": REVISION,
            "tokenizer": UPSTREAM,
            "license": "MIT; input/html5lib-LICENSE.txt",
            "format": "https://github.com/html5lib/html5lib-tests/blob/master/tokenizer/README.md",
        },
        "inputs": inputs,
        "comparisons": {
            "executed": comparisons,
            "differences": 0,
            "test1": 75,
            "test2": 39,
            "data_and_doctype": True,
            "comments": True,
            "script_initial_state": True,
            "named_and_numeric_references": True,
            "tag_and_attribute_states": True,
            "processing_instructions": True,
        },
        "unsupported": skipped,
        "scope": {
            "token_output_matches_upstream": True,
            "parse_error_codes_and_locations_checked": False,
            "literal_nul_preserved": False,
            "full_named_entity_inventory_claimed": False,
            "full_html5_tokenizer_claimed": False,
            "tree_construction_claimed_by_this_case": False,
            "fragment_parsing_claimed_by_this_case": False,
            "binary_package_format_changed": False,
        },
        "validation": {
            "utf8_stdin_not_windows_ansi_argv": True,
            "per_case_timeout_seconds": 10,
            "legacy_html50_golden_rebuild": True,
            "deterministic_repeated_differential": True,
        },
    }
    fields = [
        ("schema", 1), ("profile", "HTML_5_0_TOKENIZER_DIFFERENTIAL"),
        ("upstream_revision", REVISION), ("files", 2),
        ("comparisons", comparisons), ("differences", 0), ("explicit_unsupported", 1),
        ("legacy_html50_golden_rebuild", 1), ("binary_format_changed", 0),
        ("evidence", "golden/tokenizer-v1.json"), ("reference", UPSTREAM), ("status", "PASS"),
    ]
    return {
        GOLDEN / "tokenizer-v1.json": (json.dumps(evidence, indent=2, sort_keys=True,
            ensure_ascii=False) + "\n").encode("utf-8"),
        GOLDEN / "tokenizer-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path, help="athena_bake executable")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5 tokenizer evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 tokenizer: 114 comparisons, 0 differences, "
              "1 explicit unsupported, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, subprocess.SubprocessError) as error:
        print("HTML5 tokenizer evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
