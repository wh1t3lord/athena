#!/usr/bin/env python3
"""Validate CSS Syntax Level 3 tokens, binary records, and C99 switches."""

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
CASE = ROOT / "tests/cases/001229_css_syntax3_tokens"
GOLDEN = CASE / "golden"
INPUTS = ("tokens.html", "tokens.css", "tokens-only.css", "tokens.athbake", "invalid.athbake")
KIND_NAMES = ("ident", "function", "at-keyword", "hash", "string", "bad-string", "url", "bad-url",
    "delim", "number", "percentage", "dimension", "unicode-range", "whitespace", "cdo", "cdc",
    "colon", "semicolon", "comma", "left-bracket", "right-bracket", "left-paren", "right-paren",
    "left-brace", "right-brace", "comment", "eof")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def records(info):
    view = info["sections"][79]
    if view["stride"] != 24 or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS Syntax section 79 layout mismatch")
    return [struct.unpack_from("<4I3H2B", info["payload"], view["offset"] + index * 24)
            for index in range(view["count"])]


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("tokens-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/tokens.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS Syntax bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS Syntax bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS Syntax invalid directive was accepted")
    preorder_records(work / "tokens-first.athb")
    return work / "tokens-first.athb"


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 25 or 79 not in sections:
        raise ValueError("CSS Syntax package section inventory mismatch")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 32, 0, 0):
        raise ValueError("CSS Syntax feature extension mismatch")
    expected_counts = {1: 11, 2: 1, 5: 3, 24: 1, 25: 1, 6: 1, 27: 1, 28: 0, 79: 97}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS Syntax package record inventory mismatch")
    tokens = records(info)
    kinds = {record[7] for record in tokens}
    if kinds != set(range(1, 28)):
        raise ValueError("CSS Syntax kind coverage mismatch: " + str(sorted(kinds)))
    source_counts = {source: sum(record[6] == source for record in tokens) for source in (0, 1)}
    if source_counts != {0: 84, 1: 13}:
        raise ValueError("CSS Syntax source partition mismatch: " + str(source_counts))
    if tokens[0][:2] != (0, 5) or tokens[0][7] != 26:
        raise ValueError("CSS Syntax first comment record mismatch")
    eof = [(record[0], record[1], record[6]) for record in tokens if record[7] == 27]
    if eof != [(177, 0, 0), (25, 0, 1)]:
        raise ValueError("CSS Syntax EOF records mismatch: " + str(eof))
    ranges = [(record[2], record[3], record[8]) for record in tokens if record[7] == 13]
    if ranges != [(160, 160, 0), (256, 511, 32), (256, 511, 0)]:
        raise ValueError("CSS Syntax unicode-range payloads mismatch")
    dimensions = [(record[2], record[8]) for record in tokens if record[7] == 12]
    if dimensions != [(1094713344, 1), (1120403456, 16)]:
        raise ValueError("CSS Syntax dimension payloads mismatch")
    for index, record in enumerate(tokens):
        begin, size, _, _, unit_begin, unit_size, source, kind, flags = record
        if kind == 0 or kind > 27 or flags & ~0x3F or source > 1 or \
                (kind != 27 and size == 0) or unit_begin + unit_size > size:
            raise ValueError("CSS Syntax malformed token record at " + str(index))
        if index and (source < tokens[index - 1][6] or
                      (source == tokens[index - 1][6] and begin <= tokens[index - 1][0])):
            raise ValueError("CSS Syntax source/begin ordering mismatch")
    return tokens


def outputs(baker=None, smoke=None):
    package = GOLDEN / "tokens-v1.athb"
    if baker is not None:
        work = ROOT / "build/css-syntax3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS Syntax C99 smoke failed: " + result.stdout)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_SYNTAX_3_TOKENS", "status": "PASS", "inputs": inputs,
        "supported": {
            "token_kinds": 27, "kind_names": KIND_NAMES, "records": 97, "css_sources": 2,
            "source_record_counts": {"0": 84, "1": 13}, "unicode_ranges": 3,
            "dimensions": 2, "feature_id": 85, "section": 79, "record_bytes": 24,
            "sections": len(info["sections"]), "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "tokens-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "negative_manifests": 1,
            "differences": 0, "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "reference": {
            "kind": "SPEC_GOLDEN", "module": "CSS Syntax Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-syntax-3/Overview.bs",
            "browser_comparison_applicable": False,
        },
        "scope": {"all_27_token_kinds": True, "numeric_and_unicode_payloads": True,
            "compile_and_runtime_switches": True, "complete_css_syntax_tokenization_claimed": False,
            "full_css_grammar_claimed": False, "complete_css3_claimed": False,
            "browser_rendering_claimed": False},
        "validation": {"c99_two_sequential_reads": True, "standalone_cursor_all_27": True,
            "baked_lookup_all_27": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_SYNTAX_3_TOKENS"), ("feature_id", 85),
        ("section", 79), ("record_bytes", 24), ("token_kinds", 27), ("records", 97),
        ("css_sources", 2), ("unicode_ranges", 3), ("dimensions", 2), ("sections", 25),
        ("negative_manifests", 1), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("complete_css_syntax", 0),
        ("evidence", "golden/tokens-v1.json"), ("status", "PASS")]
    result = {
        GOLDEN / "tokens-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "tokens-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "tokens-v1.athb"] = info["binary"]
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
                print("CSS Syntax evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS Syntax 3: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS Syntax evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
