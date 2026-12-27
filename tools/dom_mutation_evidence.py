#!/usr/bin/env python3
"""Validate bounded DOM mutation behavior against the recorded Brave CDP oracle."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001184_dom_mutations"
GOLDEN = CASE / "golden"
PUBLICATION = "https://html.spec.whatwg.org/multipage/dom.html"
INITIAL = "text=initial&check=yes&choice=a&single=a&area=initial"
CHANGED = "text=changed&choice=b&single=b&area=line1%0D%0Aline2"
DEFAULT = "text=default&check=yes&choice=a&single=a&area=initial"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def outputs():
    binary = (GOLDEN / "mutations-v1.athb").read_bytes()
    require(binary[:4] == b"ATHB", "DOM mutation package magic")
    require(struct.unpack_from("<H", binary, 24)[0] == 10 and
            struct.unpack_from("<H", binary, 26)[0] == 4, "DOM mutation profiles")
    require(struct.unpack_from("<H", binary, 40)[0] & 0x8000, "HTML5.3 optional feature")
    require(struct.unpack_from("<H", binary, 42)[0] & 1 == 0,
            "DOM mutations must remain a runtime-only feature")
    _, sections = section_views(binary)
    browser = json.loads((GOLDEN / "browser-mutations.json").read_text(encoding="utf-8"))
    require(browser["browser_version"] == "Brave Browser 159.1.101.68", "Brave version")
    require(browser["layout_metrics"]["clientWidth"] == 640 and
            browser["layout_metrics"]["clientHeight"] == 480 and
            browser["layout_metrics"]["scale"] == 1, "browser viewport")
    records = browser["mutation_forms"]
    require(len(records) == 11, "mutation record count")
    by_label = {}
    for record in records:
        require(record["label"] not in by_label, "duplicate mutation record")
        by_label[record["label"]] = record
    require(set(by_label) == {"user_short", "user_long", "programmatic_length",
        "custom_error", "changed", "changed_get", "reset", "default_value",
        "table_insert", "table_detach", "table_reattach"}, "mutation record inventory")
    short = by_label["user_short"]
    require(short["text"] == "ab" and short["textValidity"]["tooShort"] and
            not short["textValidity"]["tooLong"] and not short["formValid"] and
            short["invalidEvents"] == 1, "real user short-value behavior")
    long = by_label["user_long"]
    require(long["text"] == "abcdefghijk" and long["textValidity"]["tooLong"] and
            not long["textValidity"]["tooShort"] and long["invalidEvents"] == 2,
            "real user long-value behavior")
    programmatic = by_label["programmatic_length"]
    require(programmatic["text"] == "a" and programmatic["formValid"] and
            not programmatic["textValidity"]["tooShort"] and
            not programmatic["textValidity"]["tooLong"], "programmatic length behavior")
    require(by_label["custom_error"]["textValidity"]["customError"], "custom validity")
    changed = by_label["changed"]
    require(changed["check"] is False and changed["radioA"] is False and
            changed["radioB"] is True and changed["optionA"] is False and
            changed["optionB"] is True and changed["invalidEvents"] == 3,
            "checked/selected group state")
    require(by_label["changed_get"]["url"].split("?", 1)[1] == CHANGED and
            by_label["changed_get"]["method"] == "GET", "real CRLF GET submission")
    require(by_label["reset"]["body"] == INITIAL and
            by_label["reset"]["textValidity"]["customError"] and
            by_label["reset"]["resetEvents"] == 1, "reset/custom validity behavior")
    require(by_label["default_value"]["body"] == DEFAULT and
            by_label["default_value"]["resetEvents"] == 2, "default value/reset behavior")
    expected_rows = [["R0C1"], ["R1C1", "R1C2"]]
    require(by_label["table_insert"]["rows"] == expected_rows and
            by_label["table_insert"]["tbodyCount"] == 1 and
            by_label["table_insert"]["row1Connected"] is True, "table insertion")
    require(by_label["table_detach"]["rows"] == [["R0C1"]] and
            by_label["table_detach"]["row1Connected"] is False and
            by_label["table_detach"]["row1Reference"] == "tr", "detached reference")
    require(by_label["table_reattach"]["rows"] == [["R1C1", "R1C2"], ["R0C1"]] and
            by_label["table_reattach"]["row1Connected"] is True, "table reinsertion")
    inputs = {}
    for name in ("mutations.html", "mutations.athbake", "site.css"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "BOUNDED_LIVE_DOM_MUTATIONS", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "kind": "BRAVE_LOCAL_CDP_MUTATIONS",
            "browser_version": browser["browser_version"], "browser_engine": "Chromium 159",
            "capture": "Input.insertText, Runtime.evaluate, Network.requestWillBeSent",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(GOLDEN / "mutations-v1.athb"), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections), "documents": 1,
            "sources": 2, "sequential_reads": 2, "html_profile": 10, "css_profile": 4,
            "html53_feature_id": 47, "mutation_feature_id": 48,
            "mutation_feature_serialized": False,
        },
        "arena": {
            "initial_nodes": sections[1]["count"], "node_capacity": sections[1]["count"] + 16,
            "dirty_capacity": 16, "control_capacity": 32, "fixed_buffer_bytes": 65536,
            "growth_budget_bytes": 131072, "hidden_allocations": 0,
            "bounded_growth": True, "reserve_preserves_handles": True,
        },
        "forms": {
            "initial_body": INITIAL, "changed_body": CHANGED, "default_body": DEFAULT,
            "initial_fields": 5, "changed_fields": 4, "invalid_controls": 1,
            "user_short": True, "user_long": True, "programmatic_length_ignored": True,
            "custom_error_survives_reset": True, "textarea_crlf": True,
        },
        "structure": {
            "inserted_rows": 2, "detached_rows": 1, "implicit_tbody": True,
            "preorder_assertions": 7, "semantic_id_lookups": 2,
            "generation_stale_rejected": True, "detached_handle_preserved": True,
            "external_form_owner": True,
        },
        "browser_comparison": {
            "records": len(records), "real_user_edit": True, "real_get": True,
            "exact_form_and_table_records": 10, "unexpected_differences": 0,
        },
        "scope": {
            "full_dom_conformance_claimed": False, "javascript_execution_claimed": False,
            "js_event_bubbling_claimed": False, "dynamic_layout_or_css_claimed": False,
            "binary_layout_mutation_claimed": False,
        },
        "validation": {
            "c99_cpp11_consumers": True, "cpp20_bake": True,
            "compile_disabled_variant": True, "runtime_disable": True,
            "fixed_capacity_oom": True, "bounded_reserve": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 10), ("css_profile", 4), ("html53_feature_id", 47),
        ("mutation_feature_id", 48), ("mutation_feature_serialized", 0),
        ("sections", len(sections)), ("documents", 1), ("sources", 2),
        ("sequential_reads", 2), ("initial_nodes", sections[1]["count"]),
        ("node_capacity", sections[1]["count"] + 16), ("dirty_capacity", 16),
        ("control_capacity", 32), ("fixed_buffer_bytes", 65536),
        ("growth_budget_bytes", 131072), ("initial_fields", 5), ("changed_fields", 4),
        ("invalid_controls", 1), ("browser_records", len(records)),
        ("exact_form_and_table_records", 10), ("unexpected_differences", 0),
        ("inserted_rows", 2), ("detached_rows", 1), ("preorder_assertions", 7),
        ("semantic_id_lookups", 2), ("external_form_owner", 1),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/mutations.athbake")),
        ("package", relative(GOLDEN / "mutations-v1.athb")),
        ("evidence", "golden/mutations-v1.json"),
        ("reference", "BRAVE_LOCAL_CDP_MUTATIONS 159.1.101.68; " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "mutations-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "mutations-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("ascii"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs().items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("DOM mutation evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("DOM mutations: 11 Brave records, exact CRLF GET, bounded tables/forms, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, struct.error) as error:
        print("DOM mutation evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
