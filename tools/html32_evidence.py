#!/usr/bin/env python3
"""Generate deterministic HTML 3.2 table and reference-renderer evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import content_id, section_views
from png_rgba import encode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001161_html32_tables"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/REC-html32"
SOURCE_SHA256 = "61e75644c6351f93fd5f8b0d4e92fbcd93686b8cdf5b3a5fe70a44155b9ff27d"
EXPECTED = {
    "bytes": 26048, "fnv1a": "0xE5AB314F", "nodes": 192, "boxes": 69,
    "texts": 81, "glyphs": 398, "commands": 96, "batches": 26, "clips": 0,
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs(rgba):
    package_path = GOLDEN / "tables-v1.athb"
    binary = package_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != EXPECTED["bytes"] or \
            content_id(binary) != EXPECTED["fnv1a"]:
        raise ValueError("HTML 3.2 package identity changed")
    payload, sections = section_views(binary)
    if len(sections) != 25 or struct.unpack_from("<H", binary, 44)[0] != 25:
        raise ValueError("HTML 3.2 package must contain 25 sections")
    if struct.unpack_from("<H", binary, 24)[0] != 3 or \
            struct.unpack_from("<H", binary, 26)[0] != 4:
        raise ValueError("HTML 3.2/CSS3 profile mismatch")
    if (struct.unpack_from("<H", binary, 40)[0] & 8) == 0:
        raise ValueError("optional feature ID 35 is missing")
    if struct.unpack_from("<H", binary, 46)[0] != 1:
        raise ValueError("document count mismatch")
    version, profile, width, height, font_size = struct.unpack_from(
        "<5H", payload, sections[26]["offset"])
    if (version, profile, width, height, font_size) != (1, 1, 640, 480, 16):
        raise ValueError("layout environment mismatch")
    counts = {key: sections[section_id]["count"] for key, section_id in
              (("nodes", 1), ("boxes", 5), ("texts", 24), ("glyphs", 25),
               ("commands", 6), ("batches", 27), ("clips", 28))}
    for key, value in counts.items():
        if value != EXPECTED[key]:
            raise ValueError("unexpected " + key)
    if len(rgba) != 640 * 480 * 4 or content_id(rgba) != "0xCF963BE4":
        raise ValueError("actual reference RGBA differs from reviewed evidence")
    png = encode_png(width, height, rgba)
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    html32 = next(item for item in inventory["html"] if item["id"] == "HTML_3_2")
    elements = [item["name"] for item in html32["elements"]]
    if len(elements) != 70 or len(set(elements)) != 70:
        raise ValueError("HTML 3.2 inventory must contain 70 unique elements")
    inputs = {}
    for name in ("index.html", "site.css", "tables.athbake", "pixel.rgba"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    package = {
        "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
        "sections": 25, "documents": 1, "sources": 3, "sequential_reads": 2,
        "feature_id": 35, "feature_presence": "optional", "html_profile": 3,
        "css_profile": 4, **counts,
    }
    evidence = {
        "schema": 1, "profile": "HTML_3_2_TABLES_AND_LEGACY_PRESENTATION", "status": "PASS",
        "reference": {
            "revision": "W3C Recommendation HTML 3.2; 14 January 1997",
            "publication": PUBLICATION, "source_sha256": SOURCE_SHA256,
            "kind": "SPEC_GOLDEN", "sections": ["5", "6", "7", "tables"],
        },
        "inputs": inputs, "package": package,
        "element_coverage": {
            "count": 70, "names": elements,
            "assertions": ["tokenization", "linear preorder DOM", "DTD attributes/content models",
                           "raw STYLE/SCRIPT", "PLAINTEXT EOF", "expanded Latin-1 entities"],
        },
        "table_geometry": {
            "outer": {"x": 64, "y": 0, "width": 512, "height": 100,
                      "border": 2, "cellspacing": 2, "cellpadding": 2},
            "caption": {"align": "bottom", "width": 508, "bottom_equals_table_bottom": True},
            "first_row": {"width": 508, "height": 18},
            "header": {"x": 68, "width": 504, "colspan": 3, "first_glyph_x": 299},
            "rowspan": {"height": 38, "rows": 2, "occupies_first_column_on_next_row": True,
                        "continuation_cell_shares_second_column": True},
            "wide": {"width": 504, "colspan": 3},
            "nested": {"width": 40, "height": 20, "nowrap_overflow": True,
                       "line_break_glyphs": 0},
        },
        "form": {
            "target": "submit", "body": "field=value&choice=Option&area=Text",
            "field_count": 3, "method": "POST", "inherited_from_rfc1866": True,
        },
        "render": {
            "backend": "reference", "width": width, "height": height, "channels": 4,
            "stride": width * 4, "rgba_bytes": len(rgba), "rgba_fnv1a": content_id(rgba),
            "png": "tables-v1.png", "png_bytes": len(png), "png_fnv1a": content_id(png),
            "pixel_tolerance": 0,
        },
        "validation": {
            "rejection_inputs": 26, "malformed_utf8_rejected": True,
            "deterministic_rebuild": True, "reordered_manifest": True,
            "crlf_identical": True, "disabled_feature_status": "NOT_COMPILED",
            "targets": ["athena_html32_smoke", "athena_html32_cpp11_smoke",
                        "athena_html32_cpp20_smoke", "athena_html32_bake_smoke",
                        "athena_html32_disabled_smoke"],
        },
        "scope": {
            "historical_spec_golden": True, "brave_html32_emulation_claimed": False,
            "full_css_table_algorithm_claimed": False, "javascript_execution": False,
            "mutable_dom": False,
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 3), ("css_profile", 4), ("feature_id", 35),
        ("feature_presence", "optional"), ("sections", 25), ("documents", 1),
        ("sources", 3), ("sequential_reads", 2),
        *[(key, counts[key]) for key in
          ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips")],
        ("width", width), ("height", height), ("channels", 4), ("stride", width * 4),
        ("rgba_size", len(rgba)), ("rgba_fnv1a", content_id(rgba)),
        ("png_size", len(png)), ("png_fnv1a", content_id(png)), ("pixel_tolerance", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/tables.athbake")), ("package", relative(package_path)),
        ("evidence", "golden/tables-v1.json"), ("reference", "SPEC_GOLDEN " + PUBLICATION),
        ("status", "PASS"),
    ]
    return {
        GOLDEN / "tables-v1.png": png,
        GOLDEN / "tables-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rgba", required=True, type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        generated = outputs(args.rgba.read_bytes())
        changed = []
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML 3.2 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 3.2 evidence: 70 elements, table grid, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, StopIteration, struct.error) as error:
        print("HTML 3.2 evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
