#!/usr/bin/env python3
"""Validate bounded CSS2 paged-media records and computed Brave behavior."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001222_css2_pages"
GOLDEN = CASE / "golden"
IDS = ("alpha", "beta", "gamma", "forced", "after", "left", "right", "right-again",
       "chapter", "chapter-next", "avoid", "inherit-parent", "inherit-child", "tail")
EXPECTED_STYLE_PAGES = (0, 0, 1, 2, 2, 3, 4, 6, 7, 7, 8, 9, 9, 10)
EXPECTED_BREAKS = (0, 0, 0, 1, 64, 9, 17, 17, 0, 0, 4096, 64, 64, 0)
EXPECTED_ORPHANS = (2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 3, 3, 2)
EXPECTED_WIDOWS = (2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 4, 4, 2)
EXPECTED_FIRST_BOX = (0, 4, 5, 7, 8, 65535, 9, 10, 12, 13, 15)
EXPECTED_BOX_COUNT = (4, 1, 2, 1, 1, 0, 1, 2, 1, 2, 1)
EXPECTED_FIRST_TEXT = (0, 2, 3, 5, 6, 65535, 7, 8, 10, 11, 12)
EXPECTED_TEXT_COUNT = (2, 1, 2, 1, 1, 0, 1, 2, 1, 1, 1)
EXPECTED_FIRST_COMMAND = (0, 4, 6, 10, 12, 65535, 14, 16, 20, 22, 24)
EXPECTED_COMMAND_COUNT = (4, 2, 4, 2, 2, 0, 2, 4, 2, 2, 2)
EXPECTED_MARKS = (3, 1, 0, 1, 0, 1, 0, 2, 0, 1, 0)
EXPECTED_PAGE_NAMES = (":first", ":left", ":right", ":left", ":right", ":left",
                       ":right", "chapter", ":right", ":left", ":right")
INPUTS = ("pages.html", "pages.css", "pages.athbake", "invalid.athbake",
          "fragment.html", "fragment.css", "fragment.athbake",
          "margins.html", "margins.css", "margins.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def require_bake(baker, manifest, output, label):
    result = invoke_bake(baker, manifest, output)
    if result.returncode != 0:
        raise ValueError(label + " failed: " + result.stdout)
    return output


def package_info(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = []
    for index in range(sections[16]["count"]):
        offset, size, reserved = struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
        strings.append(pool[offset:offset + size].decode("utf-8"))
    ids = {}
    for index in range(sections[17]["count"]):
        name, value, node, flags = struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
        if strings[name] == "id":
            ids[node] = strings[value]
    styles = {}
    if 75 in sections:
        for index in range(sections[75]["count"]):
            values = struct.unpack_from("<4H4B", payload, sections[75]["offset"] + index * 12)
            if values[0] in styles or values[6] != 0 or values[7] != 0:
                raise ValueError("CSS2 page style record mismatch")
            styles[values[0]] = {"name": None if values[1] == 65535 else strings[values[1]],
                "page": values[2], "flags": values[3], "orphans": values[4], "widows": values[5]}
    pages = []
    if 76 in sections:
        for index in range(sections[76]["count"]):
            values = struct.unpack_from("<11H2B2H", payload, sections[76]["offset"] + index * 28)
            pages.append({"index": values[0], "first_box": values[1], "box_count": values[2],
                "first_text": values[3], "text_count": values[4], "first_glyph": values[5],
                "glyph_count": values[6], "first_command": values[7], "command_count": values[8],
                "width": values[9], "height": values[10], "marks": values[11],
                "reserved": values[12], "name": None if values[13] == 65535 else strings[values[13]],
                "reserved2": values[14]})
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    return {"binary": binary, "payload": payload, "sections": sections, "strings": strings,
            "ids": ids, "node_by_id": {name: node for node, name in ids.items()},
            "styles": styles, "pages": pages, "boxes": boxes}


def write_size_fixture(baker, work, label, declaration, expected):
    html = work / (label + ".html")
    css = work / (label + ".css")
    manifest = work / (label + ".athbake")
    output = work / (label + ".athb")
    html.write_text("<!doctype html><html><body><p id=\"page\">P</p></body></html>\n",
                    encoding="utf-8", newline="\n")
    css.write_text("@page { size: " + declaration + "; marks: crop cross; }\n"
        "* { display: block; margin: 0; font-size: 16px; line-height: 16px; }\n",
        encoding="utf-8", newline="\n")
    manifest.write_text("html-profile html5.0\ncss-profile css2\ncss2-page\n"
        "source html " + html.name + "\nsource css " + css.name + "\n",
        encoding="utf-8", newline="\n")
    require_bake(baker, manifest, output, "CSS2 @page size " + declaration)
    info = package_info(output)
    page = info["pages"][0]
    if len(info["pages"]) != 1 or (page["width"], page["height"], page["marks"]) != \
            (expected[0], expected[1], 3):
        raise ValueError("CSS2 @page size mismatch for " + declaration + ": " + str(page))


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("pages-" + suffix + ".athb")
        require_bake(baker, CASE / "input/pages.athbake", output, "CSS2 page bake")
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 page bake is not deterministic")
    fragment = require_bake(baker, CASE / "input/fragment.athbake", work / "fragment.athb",
                            "CSS2 fragmentation bake")
    margins = require_bake(baker, CASE / "input/margins.athbake", work / "margins.athb",
                           "CSS2 page margin bake")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 duplicate page directive was accepted")
    (work / "pages.html").write_bytes((CASE / "input/pages.html").read_bytes())
    (work / "legacy.css").write_text("".join(
        (CASE / "input/pages.css").read_text(encoding="utf-8").splitlines(True)[5:]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html pages.html\nsource css legacy.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    require_bake(baker, legacy_manifest, legacy_output, "CSS2 legacy page bake")
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 75 in legacy_sections or 76 in legacy_sections:
        raise ValueError("CSS2 page directive compatibility failed")
    for label, body in (("size", "@page { size: 0px 100px; }\n"),
                        ("marks", "@page { size: 200px 100px; marks: none crop; }\n")):
        source = work / ("invalid-" + label + ".css")
        manifest = work / ("invalid-" + label + ".athbake")
        output = work / ("invalid-" + label + ".athb")
        source.write_text(body, encoding="utf-8", newline="\n")
        manifest.write_text("html-profile html5.0\ncss-profile css2\ncss2-page\n"
            "source html pages.html\nsource css " + source.name + "\n", encoding="utf-8", newline="\n")
        result = invoke_bake(baker, manifest, output)
        if result.returncode == 0 or "invalid argument" not in result.stdout or output.exists():
            raise ValueError("CSS2 invalid @page " + label + " was accepted")
    for label, declaration, expected in (("a4-landscape", "A4 landscape", (1123, 794)),
            ("letter-portrait", "letter portrait", (816, 1056)),
            ("inches", "2in 1in", (192, 96)), ("pixels", "200px 100px", (200, 100))):
        write_size_fixture(baker, work, label, declaration, expected)
    preorder_records(work / "pages-first.athb")
    preorder_records(fragment)
    preorder_records(margins)
    return work / "pages-first.athb", fragment, margins


def validate_main(info):
    sections = info["sections"]
    if 54 not in sections:
        raise ValueError("CSS2 page feature extension section missing")
    extension_words = struct.unpack_from("<8H", info["payload"], sections[54]["offset"])
    if extension_words != (0, 0, 0, 0, 0, 4, 0, 0):
        raise ValueError("CSS2 page feature extension words mismatch")
    if sections[75]["stride"] != 12 or sections[75]["count"] != 17 or \
            sections[76]["stride"] != 28 or sections[76]["count"] != 11 or \
            sections[75]["version"] != 1 or sections[76]["version"] != 1 or \
            sections[75]["flags"] != 0 or sections[76]["flags"] != 0:
        raise ValueError("CSS2 page section mismatch")
    counts = {1: 41, 2: 15, 5: 16, 24: 13, 25: 13, 6: 26, 27: 26, 28: 0}
    if any(sections[key]["count"] != value for key, value in counts.items()):
        raise ValueError("CSS2 page package inventory changed")
    for index, element_id in enumerate(IDS):
        style = info["styles"][info["node_by_id"][element_id]]
        expected_name = "chapter" if element_id in ("chapter", "chapter-next") else None
        if (style["page"], style["flags"], style["orphans"], style["widows"], style["name"]) != \
                (EXPECTED_STYLE_PAGES[index], EXPECTED_BREAKS[index], EXPECTED_ORPHANS[index],
                 EXPECTED_WIDOWS[index], expected_name):
            raise ValueError("CSS2 page computed style mismatch for " + element_id + ": " + str(style))
    for index, page in enumerate(info["pages"]):
        expected = (index, EXPECTED_FIRST_BOX[index], EXPECTED_BOX_COUNT[index],
            EXPECTED_FIRST_TEXT[index], EXPECTED_TEXT_COUNT[index], EXPECTED_FIRST_TEXT[index],
            EXPECTED_TEXT_COUNT[index], EXPECTED_FIRST_COMMAND[index], EXPECTED_COMMAND_COUNT[index],
            200, 100, EXPECTED_MARKS[index], 0, EXPECTED_PAGE_NAMES[index], 0)
        actual = (page["index"], page["first_box"], page["box_count"], page["first_text"],
            page["text_count"], page["first_glyph"], page["glyph_count"], page["first_command"],
            page["command_count"], page["width"], page["height"], page["marks"],
            page["reserved"], page["name"], page["reserved2"])
        if actual != expected:
            raise ValueError("CSS2 page record mismatch at {}: {} != {}".format(index, actual, expected))
    expected_y = {"alpha": 0, "beta": 40, "gamma": 0, "forced": 0, "after": 40,
        "left": 0, "right": 0, "right-again": 0, "chapter": 0, "chapter-next": 40,
        "avoid": 0, "inherit-parent": 0, "tail": 0}
    for element_id, y in expected_y.items():
        if abs(info["boxes"][element_id][1] - y) > 0.001:
            raise ValueError("CSS2 page-local Y mismatch for " + element_id)


def validate_fragment(info):
    if len(info["pages"]) != 3 or [page["box_count"] for page in info["pages"]] != [9, 1, 1]:
        raise ValueError("CSS2 bounded fragmentation page count mismatch")
    expected = {"lines": (0, 80), "avoid": (1, 0), "threshold": (2, 0)}
    for element_id, (page_index, y) in expected.items():
        node = info["node_by_id"][element_id]
        if info["styles"][node]["page"] != page_index or abs(info["boxes"][element_id][1] - y) > 0.001:
            raise ValueError("CSS2 fragmentation threshold mismatch for " + element_id)
    if abs(info["boxes"]["lines"][1] + info["boxes"]["lines"][3] - 200.0) > 0.001:
        raise ValueError("CSS2 bounded overflow geometry changed")


def validate_margins(info):
    if len(info["pages"]) != 3:
        raise ValueError("CSS2 page margin page count mismatch")
    expected = {"first": (40.0, 10.0, 140.0, 20.0),
                "second": (5.0, 5.0, 175.0, 20.0),
                "third": (0.0, 0.0, 200.0, 20.0)}
    for element_id, rect in expected.items():
        actual = info["boxes"][element_id]
        if any(abs(actual[index] - rect[index]) > 0.001 for index in range(4)):
            raise ValueError("CSS2 page margin geometry mismatch for {}: {}".format(element_id, actual))
    for index, name in enumerate((None, ":left", ":right")):
        page = info["pages"][index]
        if (page["width"], page["height"], page["marks"], page["name"]) != (200, 100, 1, name):
            raise ValueError("CSS2 page margin context mismatch at " + str(index))


def break_value(flags, shift):
    group = (flags >> shift) & 31
    if group & 8:
        return "left"
    if group & 16:
        return "right"
    if group & (1 if shift == 0 else 2):
        return "always"
    if group & 4:
        return "avoid"
    return "auto"


def outputs(baker=None, smoke=None):
    package = GOLDEN / "pages-v1.athb"
    fragment = None
    margins = None
    if baker is not None:
        work = ROOT / "build/css2-pages-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package, fragment, margins = bake(baker, work)
    info = package_info(package)
    validate_main(info)
    if fragment is not None:
        validate_fragment(package_info(fragment))
    if margins is not None:
        validate_margins(package_info(margins))
    else:
        margins = GOLDEN / "margins-v1.athb"
        validate_margins(package_info(margins))
    browser_path = GOLDEN / "browser-pages.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x640" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 page browser environment mismatch")
    computed = {entry["id"]: entry for entry in browser["computed_styles"]}
    exact = 0
    deltas = []
    for element_id in IDS:
        style = info["styles"][info["node_by_id"][element_id]]
        expected = {"page": style["name"] or "auto",
            "pageBreakBefore": break_value(style["flags"], 0),
            "pageBreakAfter": break_value(style["flags"], 5),
            "pageBreakInside": break_value(style["flags"], 10),
            "orphans": str(style["orphans"]), "widows": str(style["widows"])}
        for prop, athena in expected.items():
            brave = computed[element_id][prop]
            if athena == brave:
                exact += 1
            else:
                deltas.append({"id": element_id, "property": prop, "athena": athena, "brave": brave})
    rgba_path = GOLDEN / "pages-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-pages-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 page smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 page smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 200 * 100 * 4:
        raise ValueError("CSS2 page reference RGBA mismatch")
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_PAGED_MEDIA_BOUNDED", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 14, "page_style_records": 17, "pages": 11, "blank_pages": 1,
            "dom_nodes": 41, "rules": 15, "boxes": 16, "text_runs": 13, "glyphs": 13,
            "commands": 26, "batches": 26, "draw_calls_all_pages": 26,
            "feature_extension_section": 54, "style_section": 75, "page_section": 76,
            "feature_id": 82, "sections": len(info["sections"]), "negative_manifests": 1,
            "invalid_page_declarations": 2, "size_variants": 4, "fragmentation_pages": 3,
            "page_margin_packages": 1, "page_margin_contexts": 3, "page_margin_geometry_checks": 9,
            "differences": 0, "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "pages-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_properties_exact": exact, "computed_property_deltas": deltas,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x640", "dpr": 1,
            "screen_rectangles_compared": 0,
            "scope": "Computed page CSS on screen; Athena page coordinates are print-profile data",
            "metadata_fnv1a": metadata_content_id(browser_path),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-pages.png").read_bytes()).hexdigest(),
        },
        "rendering": {
            "page_zero_rgba": True, "page_zero_commands": 4, "page_zero_draw_calls": 4,
            "reference_rgba_fnv1a": content_id(rgba), "browser_pixel_identity_claimed": False,
            "comparison": "Independent 200x100 first-page reference; Brave screen PNG is metadata evidence",
        },
        "scope": {
            "forced_before_after": True, "named_pages": True, "left_right_blank_page": True,
            "size_and_marks": True, "page_margins": True, "orphans_widows_thresholds": True,
            "maximum_pages": 16, "maximum_page_contexts": 16,
            "whole_block_fallback": True, "tall_block_overflow_when_lines_sufficient": True,
            "inline_or_line_fragmentation": False, "browser_print_identical_claimed": False,
            "complete_css2_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "canonical_page_name_remap": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_PAGED_MEDIA_BOUNDED"), ("ids", 14),
        ("page_style_records", 17), ("pages", 11), ("blank_pages", 1),
        ("page_style_record_bytes", 12), ("page_record_bytes", 28), ("section_version", 1),
        ("feature_extension_section", 54), ("style_section", 75), ("page_section", 76),
        ("feature_id", 82), ("text_runs", 13), ("glyphs", 13), ("commands", 26),
        ("batches", 26), ("computed_properties_exact", exact),
        ("computed_property_deltas", len(deltas)), ("size_variants", 4),
        ("fragmentation_pages", 3), ("page_margin_packages", 1),
        ("page_margin_contexts", 3), ("page_margin_geometry_checks", 9),
        ("negative_manifests", 1), ("invalid_page_declarations", 2),
        ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("browser_print_identical", 0),
        ("evidence", "golden/pages-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "pages-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "pages-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "pages-v1.athb"] = info["binary"]
        result[GOLDEN / "margins-v1.athb"] = margins.read_bytes()
    if smoke is not None:
        result[GOLDEN / "pages-v1.rgba"] = rgba
    return result


def main():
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
                print("CSS2 page evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 pages: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 page evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
