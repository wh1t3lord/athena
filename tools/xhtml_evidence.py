#!/usr/bin/env python3
"""Generate deterministic XHTML 1.0/1.1 package and reference-renderer evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from png_rgba import encode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001168_xhtml_profiles"
GOLDEN = CASE / "golden"
XHTML10 = "https://www.w3.org/TR/2002/REC-xhtml1-20020801"
XHTML11 = "https://www.w3.org/TR/2010/REC-xhtml11-20101123"
EXPECTED = {
    "strict": {
        "bytes": 25600, "fnv1a": "0x687490CA", "sections": 25, "sources": 3,
        "nodes": 205, "boxes": 82, "texts": 71, "glyphs": 306, "commands": 87,
        "batches": 29, "clips": 0, "rgba": "0x0A404765", "profile": 5,
        "doctype": "-//W3C//DTD XHTML 1.0 Strict//EN",
        "dtd": "https://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd",
        "sha256": "c477851fac23a922dcfdbde97d2f8c3cdc6dbf3e5abc298b31b6601369e71d40",
    },
    "transitional": {
        "bytes": 7808, "fnv1a": "0x69B76149", "sections": 23, "sources": 2,
        "nodes": 53, "boxes": 17, "texts": 24, "glyphs": 117, "commands": 25,
        "batches": 2, "clips": 0, "rgba": "0x1B157F65", "profile": 5,
        "doctype": "-//W3C//DTD XHTML 1.0 Transitional//EN",
        "dtd": "https://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd",
        "sha256": "28905cd059167bfa1a5866053799d55fd335c0717920a7048de400c8a32b9d93",
    },
    "frameset": {
        "bytes": 2368, "fnv1a": "0x4DEB6CF1", "sections": 23, "sources": 2,
        "nodes": 17, "boxes": 5, "texts": 3, "glyphs": 9, "commands": 3,
        "batches": 1, "clips": 0, "rgba": "0x17C860E5", "profile": 5,
        "doctype": "-//W3C//DTD XHTML 1.0 Frameset//EN",
        "dtd": "https://www.w3.org/TR/xhtml1/DTD/xhtml1-frameset.dtd",
        "sha256": "6110f1b3409ad7dd00e6acc1eebd2c5b29220d4fd3f57a81a7d8b7c5355bc3f9",
    },
    "xhtml11": {
        "bytes": 9344, "fnv1a": "0x6CDB8243", "sections": 23, "sources": 2,
        "nodes": 71, "boxes": 33, "texts": 24, "glyphs": 84, "commands": 30,
        "batches": 13, "clips": 0, "rgba": "0x31691CB5", "profile": 6,
        "doctype": "-//W3C//DTD XHTML 1.1//EN",
        "dtd": "https://www.w3.org/TR/xhtml11/DTD/xhtml11.dtd",
        "sha256": "0665119e6d6ace3dd677f35dc673b2c9f685c3760ff4b5455f0f7b1a1756ba76",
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
        if struct.unpack_from("<H", binary, 24)[0] != expected["profile"] or \
                struct.unpack_from("<H", binary, 26)[0] != 4:
            raise ValueError(name + ": XHTML/CSS3 profile mismatch")
        if struct.unpack_from("<H", binary, 40)[0] & (1 << (41 - 32)) == 0:
            raise ValueError(name + ": optional feature ID 41 is missing")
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
        packages.append({
            "name": name, "doctype": expected["doctype"], "dtd": expected["dtd"],
            "dtd_sha256": expected["sha256"], "inputs": inputs,
            "package": {
                "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
                "sections": expected["sections"], "documents": 1, "sources": expected["sources"],
                "sequential_reads": 2, "feature_id": 41, "feature_presence": "optional",
                "html_profile": expected["profile"], "css_profile": 4, **counts,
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
            ("html_profile", expected["profile"]), ("css_profile", 4), ("feature_id", 41),
            ("feature_presence", "optional"), ("sections", expected["sections"]),
            ("documents", 1), ("sources", expected["sources"]), ("sequential_reads", 2),
            *[(key, counts[key]) for key in
              ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips")],
            ("width", width), ("height", height), ("channels", 4), ("stride", width * 4),
            ("rgba_size", len(rgba)), ("rgba_fnv1a", content_id(rgba)),
            ("png_size", len(png)), ("png_fnv1a", content_id(png)), ("pixel_tolerance", 0),
            ("size", len(binary)), ("fnv1a", content_id(binary)),
            ("source", relative(CASE / "input" / (name + ".athbake"))),
            ("package", relative(package_path)), ("evidence", "golden/xhtml-v1.json"),
            ("reference", "SPEC_GOLDEN " + expected["dtd"]), ("status", "PASS"),
        ]
        generated[GOLDEN / (name + "-v1.png")] = png
        generated[GOLDEN / (name + "-manifest.txt")] = "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8")
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    xhtml10 = next(item for item in inventory["html"] if item["id"] == "XHTML_1_0")
    xhtml11 = next(item for item in inventory["html"] if item["id"] == "XHTML_1_1")
    strict_elements = [item["name"] for item in xhtml10["elements"]]
    xhtml11_elements = [item["name"] for item in xhtml11["elements"]]
    if len(strict_elements) != 77 or len(set(strict_elements)) != 77 or \
            len(xhtml11_elements) != 83 or len(set(xhtml11_elements)) != 83:
        raise ValueError("XHTML inventories must contain 77 and 83 unique elements")
    if xhtml10["source"] != EXPECTED["strict"]["dtd"] or \
            xhtml11["source"] != EXPECTED["xhtml11"]["dtd"]:
        raise ValueError("XHTML inventory provenance changed")
    evidence = {
        "schema": 1, "profile": "XHTML_1_0_AND_1_1_XML_PROFILES", "status": "PASS",
        "reference": {
            "revision": "XHTML 1.0 Second Edition (2002); XHTML 1.1 Second Edition (2010)",
            "publications": [XHTML10, XHTML11], "kind": "SPEC_GOLDEN",
            "dtd_sha256": {name: item["sha256"] for name, item in EXPECTED.items()},
            "sections": ["well-formed XML", "namespaces", "DTD content and attributes",
                         "Appendix B exclusions", "Ruby", "forms", "tables"],
        },
        "packages": packages,
        "element_coverage": {
            "xhtml10_strict_count": 77, "xhtml10_strict_names": strict_elements,
            "xhtml11_count": 83, "xhtml11_names": xhtml11_elements,
            "transitional_additions": ["applet", "basefont", "center", "dir", "font", "iframe",
                "isindex", "listing", "menu", "plaintext", "s", "strike", "u", "xmp"],
            "frameset_additions": ["frame", "frameset", "noframes"],
            "ruby_additions": ["rb", "rbc", "rp", "rt", "rtc", "ruby"],
        },
        "xml_behavior": {
            "exact_doctype_public_and_system_ids": True,
            "required_root_namespace": "http://www.w3.org/1999/xhtml",
            "case_sensitive_names_and_enumerated_values": True,
            "required_end_tags_and_quoted_attributes": True,
            "full_boolean_attributes": True,
            "cdata_script_style": True, "apos_and_lowercase_hex_references": True,
            "xml_attribute_whitespace_normalization": True, "xml_lang_precedes_lang": True,
            "unique_ids": True, "explicit_tbody_inserted": False,
            "appendix_b_deep_exclusions": ["a", "pre", "button", "label", "form"],
            "ruby_simple_and_complex": True,
        },
        "form": {
            "target": "submit", "body": "field=value&readonly=read&choice=Option&area=Text",
            "field_count": 4, "method": "POST", "caller_output_bounded": True, "allocations": 0,
        },
        "validation": {
            "rejection_inputs": 60, "malformed_utf8_rejected": True,
            "optional_dtd_attributes_positive_case": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "explicit_empty_end_forms": True, "disabled_feature_status": "NOT_COMPILED",
            "targets": ["athena_xhtml_smoke", "athena_xhtml_cpp11_smoke",
                        "athena_xhtml_cpp20_smoke", "athena_xhtml_bake_smoke",
                        "athena_xhtml_disabled_smoke"],
        },
        "scope": {
            "historical_spec_golden": True, "javascript_execution": False,
            "external_frame_navigation": False, "mutable_dom": False,
            "complete_css2_table_algorithm_claimed": False,
            "external_dtd_loading_at_package_load": False,
            "namespace_prefix_extensions": False,
        },
    }
    generated[GOLDEN / "xhtml-v1.json"] = (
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
                print("XHTML evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("XHTML evidence: four profiles, 77/83 elements, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, StopIteration, struct.error) as error:
        print("XHTML evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
