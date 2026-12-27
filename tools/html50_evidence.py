#!/usr/bin/env python3
"""Generate deterministic HTML 5.0 parser, DOM-parity, and reference-renderer evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from png_rgba import encode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001169_html50_parser"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/"
EXPECTED = {
    "index": {
        "bytes": 25856, "fnv1a": "0x41D4BDFC", "sections": 25, "sources": 3,
        "nodes": 179, "boxes": 104, "texts": 70, "glyphs": 335, "commands": 70,
        "batches": 1, "clips": 0, "rgba": "0x5F474A15",
    },
    "implied": {
        "bytes": 2048, "fnv1a": "0xDB6D3B41", "sections": 23, "sources": 2,
        "nodes": 7, "boxes": 3, "texts": 7, "glyphs": 11, "commands": 7,
        "batches": 1, "clips": 0, "rgba": "0xE97FB9D5",
    },
    "recovery": {
        "bytes": 3712, "fnv1a": "0xA0D9833D", "sections": 23, "sources": 2,
        "nodes": 25, "boxes": 15, "texts": 6, "glyphs": 11, "commands": 6,
        "batches": 1, "clips": 0, "rgba": "0x4BF99BA5",
    },
    "tokens": {
        "bytes": 3136, "fnv1a": "0x1C9B378F", "sections": 23, "sources": 2,
        "nodes": 12, "boxes": 6, "texts": 12, "glyphs": 36, "commands": 12,
        "batches": 1, "clips": 0, "rgba": "0x9071C7E5",
    },
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs(rgba_inputs):
    generated = {}
    packages = []
    for name, expected in EXPECTED.items():
        package_path = GOLDEN / (name + "-v1.athb")
        binary = package_path.read_bytes()
        if binary[:4] != b"ATHB" or len(binary) != expected["bytes"] or \
                content_id(binary) != expected["fnv1a"]:
            raise ValueError(name + ": package identity changed")
        payload, sections = section_views(binary)
        if len(sections) != expected["sections"] or \
                struct.unpack_from("<H", binary, 44)[0] != expected["sections"]:
            raise ValueError(name + ": section count mismatch")
        if struct.unpack_from("<H", binary, 24)[0] != 7 or \
                struct.unpack_from("<H", binary, 26)[0] != 4:
            raise ValueError(name + ": HTML5.0/CSS3 profile mismatch")
        if struct.unpack_from("<H", binary, 40)[0] & (1 << (42 - 32)) == 0:
            raise ValueError(name + ": optional feature ID 42 is missing")
        version, profile, width, height, font_size = struct.unpack_from(
            "<5H", payload, sections[26]["offset"])
        if (version, profile, width, height, font_size) != (1, 1, 640, 480, 16):
            raise ValueError(name + ": layout environment mismatch")
        counts = {key: sections[section_id]["count"] for key, section_id in
                  (("nodes", 1), ("boxes", 5), ("texts", 24), ("glyphs", 25),
                   ("commands", 6), ("batches", 27), ("clips", 28))}
        for key, value in counts.items():
            if value != expected[key]:
                raise ValueError(name + ": unexpected " + key)
        rgba = rgba_inputs[name]
        if len(rgba) != 640 * 480 * 4 or content_id(rgba) != expected["rgba"]:
            raise ValueError(name + ": reference RGBA differs from reviewed evidence")
        png = encode_png(width, height, rgba)
        inputs = {}
        input_names = [name + ".html", name + ".athbake", "site.css"]
        if name == "index":
            input_names.append("pixel.rgba")
        for input_name in input_names:
            path = CASE / "input" / input_name
            inputs[input_name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
        packages.append({
            "name": name, "inputs": inputs,
            "package": {
                "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
                "sections": expected["sections"], "documents": 1, "sources": expected["sources"],
                "sequential_reads": 2, "feature_id": 42, "feature_presence": "optional",
                "html_profile": 7, "css_profile": 4, **counts,
            },
            "render": {
                "backend": "reference", "width": width, "height": height, "channels": 4,
                "stride": width * 4, "rgba_bytes": len(rgba), "rgba_fnv1a": content_id(rgba),
                "png": name + "-v1.png", "png_bytes": len(png), "png_fnv1a": content_id(png),
                "pixel_tolerance": 0,
            },
        })
        fields = [
            ("format_major", struct.unpack_from("<H", binary, 6)[0]),
            ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
            ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
            ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
            ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
            ("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("feature_presence", "optional"), ("sections", expected["sections"]),
            ("documents", 1), ("sources", expected["sources"]), ("sequential_reads", 2),
            *[(key, counts[key]) for key in
              ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips")],
            ("width", width), ("height", height), ("channels", 4), ("stride", width * 4),
            ("rgba_size", len(rgba)), ("rgba_fnv1a", content_id(rgba)),
            ("png_size", len(png)), ("png_fnv1a", content_id(png)), ("pixel_tolerance", 0),
            ("size", len(binary)), ("fnv1a", content_id(binary)),
            ("source", relative(CASE / "input" / (name + ".athbake"))),
            ("package", relative(package_path)), ("evidence", "golden/html50-v1.json"),
            ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
        ]
        generated[GOLDEN / (name + "-v1.png")] = png
        generated[GOLDEN / (name + "-manifest.txt")] = "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8")
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    html50 = next(item for item in inventory["html"] if item["id"] == "HTML_5_0")
    elements = [item["name"] for item in html50["elements"]]
    if len(elements) != 101 or len(set(elements)) != 101:
        raise ValueError("HTML 5.0 inventory must contain 101 unique elements")
    versions = set()
    for name in EXPECTED:
        browser = json.loads((GOLDEN / ("browser-" + name + ".json")).read_text(encoding="utf-8"))
        versions.add(browser["browser_version"])
        if not browser.get("dom") or browser["layout_metrics"]["clientWidth"] != 640 or \
                browser["layout_metrics"]["clientHeight"] != 480 or \
                browser["layout_metrics"]["scale"] != 1:
            raise ValueError(name + ": invalid browser DOM environment")
    if versions != {"Brave Browser 159.1.101.68"}:
        raise ValueError("unexpected pinned Brave versions: " + repr(versions))
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 4, "differences": []}:
        raise ValueError("Brave DOM parity is not zero-difference")
    evidence = {
        "schema": 1, "profile": "HTML_5_0_TOKENIZATION_AND_TREE_CONSTRUCTION", "status": "PASS",
        "reference": {
            "revision": "W3C HTML 5.0; 28 October 2014", "publication": PUBLICATION,
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": next(iter(versions)),
            "browser_engine": "Chromium 159", "capture": "Runtime.evaluate canonical DOM",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "packages": packages,
        "element_coverage": {"count": 101, "names": elements},
        "dom_comparison": {
            "documents": 4, "differences": 0,
            "whitespace_only_text_nodes_ignored": True,
            "comments_and_doctype_outside_semantic_node_kinds": True,
            "template_children_read_from_content": True,
            "browser_metadata": ["browser-" + name + ".json" for name in EXPECTED],
            "summary": "dom-summary.json",
        },
        "tree_behavior": {
            "implied_html_head_body": True, "attribute_first_wins_on_duplicates": True,
            "non_void_self_closing_ignored": True, "rcdata_entity_decoding": True,
            "raw_text_preserved": True, "plaintext_literal_end_tag": True,
            "invalid_numeric_reference_replaced": True,
            "formatting_reconstructed_before_text_and_inline_start": True,
            "caption_text_not_foster_parented": True,
            "direct_rows_have_implied_tbody": True,
            "foster_text_precedes_table": True,
        },
        "validation": {
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "malformed_utf8_rejected": True, "nul_rejected": True,
            "recovery_inputs_accepted": True, "disabled_feature_status": "NOT_COMPILED",
            "targets": ["athena_html50_smoke", "athena_html50_cpp11_smoke",
                        "athena_html50_cpp20_smoke", "athena_html50_bake_smoke",
                        "athena_html50_disabled_smoke"],
        },
        "scope": {
            "full_html50_conformance_claimed": False,
            "html5lib_corpus_pending": True,
            "fragment_parsing_pending": True,
            "forms_media_and_playback_pending": True,
            "browser_pixel_parity_claimed": False,
            "javascript_execution": False,
            "runtime_xml_or_html_parsing_at_matched_load": False,
        },
    }
    generated[GOLDEN / "html50-v1.json"] = (
        json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8")
    return generated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in EXPECTED:
        parser.add_argument("--" + name + "-rgba", required=True, type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        rgba = {name: getattr(args, name + "_rgba").read_bytes() for name in EXPECTED}
        generated = outputs(rgba)
        changed = []
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML 5.0 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 evidence: 101 elements, four DOM-parity documents, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, StopIteration, struct.error) as error:
        print("HTML 5.0 evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
