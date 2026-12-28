#!/usr/bin/env python3
"""Generate deterministic HTML 1.0 package, coverage, and RGBA8 evidence."""

import argparse
import json
from pathlib import Path
import struct
import sys

from png_rgba import encode_png, fnv1a

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001157_html10_draft"
PUBLICATION = "https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt"
SOURCE_SHA256 = "77e9ffd0d0433da9e4f7c525c6ed7f204ad804d877063e3c8eceaca09d1c8908"
HIDDEN = {"head", "title", "isindex", "nextid", "link", "base"}
INLINE = {"a", "img", "em", "tt", "strong", "b", "i", "u", "code", "samp",
          "kbd", "key", "var", "dfn", "cite"}
EMPTY = {"isindex", "nextid", "link", "base", "img", "p", "dt", "dd", "li", "plaintext"}


def content_id(data):
    return "0x{:08X}".format(fnv1a(data))


def relative(path):
    return path.relative_to(ROOT).as_posix()


def section_views(binary):
    directory_size = struct.unpack_from("<H", binary, 60)[0]
    payload = binary[64:]
    result = {}
    for offset in range(0, directory_size, 24):
        record = payload[offset:offset + 24]
        section_id = struct.unpack_from("<H", record, 0)[0]
        result[section_id] = {
            "flags": struct.unpack_from("<H", record, 2)[0],
            "version": struct.unpack_from("<H", record, 4)[0],
            "offset": struct.unpack_from("<I", record, 8)[0],
            "size": struct.unpack_from("<I", record, 12)[0],
            "count": struct.unpack_from("<H", record, 16)[0],
            "stride": struct.unpack_from("<H", record, 6)[0],
        }
    return payload, result


def outputs(rgba):
    package_path = CASE / "golden/html10-v1.athb"
    binary = package_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != 17024:
        raise ValueError("unexpected HTML 1.0 package identity or size")
    payload, sections = section_views(binary)
    if len(sections) != 25 or struct.unpack_from("<H", binary, 44)[0] != 25:
        raise ValueError("HTML 1.0 package must contain 25 sections")
    if struct.unpack_from("<H", binary, 24)[0] != 1 or \
            struct.unpack_from("<H", binary, 26)[0] != 1:
        raise ValueError("HTML1/CSS1 profile mismatch")
    if (struct.unpack_from("<H", binary, 40)[0] & 1) == 0:
        raise ValueError("optional HTML 1.0 feature bit 32 is missing")
    if struct.unpack_from("<H", binary, 46)[0] != 1:
        raise ValueError("document count mismatch")
    profile_offset = sections[26]["offset"]
    version, profile, width, height, font_size = struct.unpack_from("<5H", payload, profile_offset)
    if (version, profile, width, height, font_size) != (1, 1, 640, 480, 16):
        raise ValueError("layout environment mismatch")
    if len(rgba) != width * height * 4:
        raise ValueError("RGBA8 byte count mismatch")
    png = encode_png(width, height, rgba)
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    html1 = next(item for item in inventory["html"] if item["id"] == "HTML_1_0")
    elements = [item["name"] for item in html1["elements"]]
    if len(elements) != 44 or len(set(elements)) != 44:
        raise ValueError("HTML 1.0 inventory must contain 44 unique elements")
    counts = {name: sections[section_id]["count"] for name, section_id in
              (("nodes", 1), ("boxes", 5), ("texts", 24), ("glyphs", 25),
               ("commands", 6), ("batches", 27), ("clips", 28))}
    if counts != {"nodes": 121, "boxes": 45, "texts": 43, "glyphs": 297,
                  "commands": 49, "batches": 12, "clips": 0}:
        raise ValueError("unexpected semantic, layout, or paint counts")
    inputs = {}
    for name in ("index.html", "site.css", "html10.athbake", "pixel.rgba"):
        data = (CASE / "input" / name).read_bytes()
        inputs[name] = {"path": relative(CASE / "input" / name), "fnv1a": content_id(data)}
    evidence = {
        "schema": 1,
        "profile": "HTML_1_0",
        "status": "PASS",
        "reference": {
            "revision": "draft-ietf-iiir-html-01; June 1993; draft version 1.2",
            "publication": PUBLICATION,
            "source_sha256": SOURCE_SHA256,
            "kind": "SPEC_GOLDEN",
        },
        "inputs": inputs,
        "element_coverage": {
            "count": 44,
            "names": elements,
            "assertions": ["case-insensitive tokenization", "linear preorder and sibling DOM links",
                           "DTD attributes and content models", "historical EMPTY declarations",
                           "hidden, inline, or block defaults"],
            "hidden": sorted(name for name in elements if name in HIDDEN),
            "inline": sorted(name for name in elements if name in INLINE),
            "block": sorted(name for name in elements if name not in HIDDEN | INLINE),
            "empty": sorted(name for name in elements if name in EMPTY),
        },
        "attribute_coverage": {
            "a": ["name", "href", "rel", "rev", "urn", "title", "methods"],
            "link": ["name", "href", "rel", "rev", "urn", "title", "methods"],
            "base": ["href"], "img": ["src"], "nextid": ["n"], "pre": ["width"],
            "ul": ["compact"], "ol": ["compact"], "dir": ["compact"], "menu": ["compact"],
        },
        "document_behaviors": {
            "document-parsing": "000322",
            "dom-tree": "000323",
            "encoding": "000324",
            "navigation": "000325",
        },
        "package": {
            "path": relative(package_path), "bytes": len(binary),
            "fnv1a": content_id(binary), "sections": len(sections),
            "documents": 1, "sources": 3, "sequential_reads": 2,
            "feature_id": 32, "feature_presence": "optional",
            "html_profile": 1, "css_profile": 1,
            **counts,
        },
        "render": {
            "backend": "reference", "width": width, "height": height,
            "channels": 4, "stride": width * 4, "rgba_bytes": len(rgba),
            "rgba_fnv1a": content_id(rgba), "png": "html10-v1.png",
            "png_bytes": len(png), "png_fnv1a": content_id(png),
            "pixel_tolerance": 0,
        },
        "embedded_image": {
            "path": relative(CASE / "input/pixel.rgba"),
            "rgba": "0x41424344", "intrinsic_width": 1, "intrinsic_height": 1,
            "dependency": "index.html -> pixel.rgba (uses, prefetch)",
        },
        "validation": {
            "rejection_inputs": 22,
            "matrix_rejection_inputs": 19,
            "nul_rejection": True,
            "latin1_decode": True,
            "image_pixel": True,
            "old_style_nodes": 14,
            "old_style_texts": 6,
            "navigation_documents": 2,
            "targets": ["athena_html10_smoke", "athena_html10_cpp11_smoke",
                        "athena_html10_cpp20_smoke", "athena_html10_bake_smoke"],
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 1), ("css_profile", 1), ("feature_id", 32),
        ("feature_presence", "optional"), ("sections", 25), ("documents", 1),
        ("sources", 3), ("sequential_reads", 2),
        ("nodes", counts["nodes"]), ("boxes", counts["boxes"]),
        ("texts", counts["texts"]), ("glyphs", counts["glyphs"]),
        ("commands", counts["commands"]), ("batches", counts["batches"]),
        ("clips", counts["clips"]),
        ("width", width), ("height", height), ("channels", 4),
        ("stride", width * 4), ("rgba_size", len(rgba)),
        ("rgba_fnv1a", content_id(rgba)), ("png_size", len(png)),
        ("png_fnv1a", content_id(png)), ("pixel_tolerance", 0),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/html10.athbake")),
        ("package", relative(package_path)),
        ("evidence", "golden/html10-v1.json"),
        ("reference", "SPEC_GOLDEN " + PUBLICATION),
        ("status", "PASS"),
    ]
    manifest = "".join("{}={}\n".format(key, value) for key, value in fields).encode("utf-8")
    return {
        CASE / "golden/html10-v1.png": png,
        CASE / "golden/html10-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        CASE / "golden/manifest.txt": manifest,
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
                print("HTML 1.0 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 1.0 evidence: 44 elements, 4 document behaviors, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, StopIteration, struct.error) as error:
        print("HTML 1.0 evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
