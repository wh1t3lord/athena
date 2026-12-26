#!/usr/bin/env python3
"""Generate deterministic HTML 4.01 profile and reference-renderer evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from png_rgba import encode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001162_html401_profiles"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/1999/REC-html401-19991224"
EXPECTED = {
    "strict": {
        "bytes": 24640, "fnv1a": "0x05E9714F", "sections": 25, "sources": 3,
        "nodes": 208, "boxes": 83, "texts": 61, "glyphs": 292, "commands": 77,
        "batches": 29, "clips": 0, "rgba": "0xF6702265",
        "doctype": "-//W3C//DTD HTML 4.01//EN",
        "dtd": "strict.dtd", "sha256": "b286ff1eaa438fd4a8510000e0acb2e6568ecb8d1406157f509e957e6070f9cc",
    },
    "transitional": {
        "bytes": 8512, "fnv1a": "0x4C391442", "sections": 23, "sources": 2,
        "nodes": 52, "boxes": 17, "texts": 28, "glyphs": 151, "commands": 29,
        "batches": 2, "clips": 0, "rgba": "0x32DB6F45",
        "doctype": "-//W3C//DTD HTML 4.01 Transitional//EN",
        "dtd": "loose.dtd", "sha256": "193c294dd5df542297dd8f6109916776f7ef274691a3cb98c9fcc7a4a00cfb49",
    },
    "frameset": {
        "bytes": 2368, "fnv1a": "0x8CA04F76", "sections": 23, "sources": 2,
        "nodes": 19, "boxes": 5, "texts": 3, "glyphs": 9, "commands": 3,
        "batches": 1, "clips": 0, "rgba": "0x17C860E5",
        "doctype": "-//W3C//DTD HTML 4.01 Frameset//EN",
        "dtd": "frameset.dtd", "sha256": "5be98c2e61b4ebc90244cb8891c28764258406d0edbac56fc705dacaa2f56cef",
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
        if struct.unpack_from("<H", binary, 24)[0] != 4 or \
                struct.unpack_from("<H", binary, 26)[0] != 4:
            raise ValueError(name + ": HTML4.01/CSS3 profile mismatch")
        if struct.unpack_from("<H", binary, 40)[0] & 16 == 0:
            raise ValueError(name + ": optional feature ID 36 is missing")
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
        if name == "strict":
            input_names.append("pixel.rgba")
        for input_name in input_names:
            path = CASE / "input" / input_name
            inputs[input_name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
        package = {
            "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": expected["sections"], "documents": 1, "sources": expected["sources"],
            "sequential_reads": 2, "feature_id": 36, "feature_presence": "optional",
            "html_profile": 4, "css_profile": 4, **counts,
        }
        render = {
            "backend": "reference", "width": width, "height": height, "channels": 4,
            "stride": width * 4, "rgba_bytes": len(rgba), "rgba_fnv1a": content_id(rgba),
            "png": name + "-v1.png", "png_bytes": len(png), "png_fnv1a": content_id(png),
            "pixel_tolerance": 0,
        }
        packages.append({
            "name": name, "doctype": expected["doctype"], "dtd": PUBLICATION + "/" + expected["dtd"],
            "dtd_sha256": expected["sha256"], "inputs": inputs,
            "package": package, "render": render,
        })
        fields = [
            ("format_major", struct.unpack_from("<H", binary, 6)[0]),
            ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
            ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
            ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
            ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
            ("html_profile", 4), ("css_profile", 4), ("feature_id", 36),
            ("feature_presence", "optional"), ("sections", expected["sections"]),
            ("documents", 1), ("sources", expected["sources"]), ("sequential_reads", 2),
            *[(key, counts[key]) for key in
              ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips")],
            ("width", width), ("height", height), ("channels", 4), ("stride", width * 4),
            ("rgba_size", len(rgba)), ("rgba_fnv1a", content_id(rgba)),
            ("png_size", len(png)), ("png_fnv1a", content_id(png)), ("pixel_tolerance", 0),
            ("size", len(binary)), ("fnv1a", content_id(binary)),
            ("source", relative(CASE / "input" / (name + ".athbake"))),
            ("package", relative(package_path)), ("evidence", "golden/html401-v1.json"),
            ("reference", "SPEC_GOLDEN " + PUBLICATION + "/" + expected["dtd"]),
            ("status", "PASS"),
        ]
        generated[GOLDEN / (name + "-v1.png")] = png
        generated[GOLDEN / (name + "-manifest.txt")] = "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8")
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    html401 = next(item for item in inventory["html"] if item["id"] == "HTML_4_01")
    elements = [item["name"] for item in html401["elements"]]
    if len(elements) != 77 or len(set(elements)) != 77:
        raise ValueError("HTML 4.01 Strict inventory must contain 77 unique elements")
    evidence = {
        "schema": 1, "profile": "HTML_4_01_PROFILES_AND_TABLE_SECTIONS", "status": "PASS",
        "reference": {
            "revision": "W3C Recommendation HTML 4.01; 24 December 1999",
            "publication": PUBLICATION, "kind": "SPEC_GOLDEN",
            "dtd_sha256": {name: item["sha256"] for name, item in EXPECTED.items()},
            "sections": ["document structure", "forms", "tables", "frames"],
        },
        "packages": packages,
        "element_coverage": {
            "strict_count": 77, "strict_names": elements,
            "transitional_additions": ["applet", "basefont", "center", "dir", "font", "iframe",
                "isindex", "listing", "menu", "plaintext", "s", "strike", "u", "xmp"],
            "frameset_additions": ["frame", "frameset", "noframes"],
            "assertions": ["exact DOCTYPE selection", "linear preorder DOM", "raw STYLE/SCRIPT",
                           "optional ends and implied TBODY", "required attributes and unique IDs",
                           "disabled OPTION/OPTGROUP in initial FORM encoding"],
        },
        "table_geometry": {
            "outer": {"x": 0, "width": 512, "height": 132, "border": 2,
                      "cellspacing": 2, "cellpadding": 2},
            "caption": {"position": "top", "width": 508},
            "visual_group_order": ["thead", "tbody[0]", "tbody[1]", "tfoot"],
            "source_group_order": ["thead", "tfoot", "tbody[0]", "tbody[1]"],
            "rowspan": {"rows": 2, "height": 42, "same_section_only": True,
                        "next_cell_shares_second_column": True},
            "implied_tbody": True,
        },
        "form": {
            "target": "submit", "body": "field=value&readonly=read&choice=Option&area=Text",
            "field_count": 4, "method": "POST", "caller_output_bounded": True, "allocations": 0,
            "excluded": ["disabled input", "file input", "disabled select", "disabled option",
                         "option in disabled optgroup", "BUTTON initial submission"],
        },
        "validation": {
            "rejection_inputs": 38, "malformed_utf8_rejected": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "disabled_feature_status": "NOT_COMPILED",
            "targets": ["athena_html401_smoke", "athena_html401_cpp11_smoke",
                        "athena_html401_cpp20_smoke", "athena_html401_bake_smoke",
                        "athena_html401_disabled_smoke"],
        },
        "scope": {
            "historical_spec_golden": True, "javascript_execution": False,
            "event_attributes_preserved": True, "external_frame_navigation": False,
            "mutable_dom": False, "complete_css2_table_algorithm_claimed": False,
            "full_html401_attribute_and_error_recovery_conformance_claimed": False,
        },
    }
    generated[GOLDEN / "html401-v1.json"] = (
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
                print("HTML 4.01 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 4.01 evidence: three profiles, 77 Strict elements, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, StopIteration, struct.error) as error:
        print("HTML 4.01 evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
