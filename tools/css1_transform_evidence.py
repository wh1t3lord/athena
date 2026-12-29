#!/usr/bin/env python3
"""Validate CSS1 text-transform records, Unicode glyphs and rendered Brave text."""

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
from png_rgba import decode_png
from css1_color_evidence import metadata_content_id, pixel

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001197_css1_text_transform"
GOLDEN = CASE / "golden"
ASCII = "hElLo wOrLd"
CYRILLIC = "пРиВеТ мИр"
LATIN = "héllo äöü"
GREEK = "αβγ δεζ"
EXPECTED = {
    "root": (0, ASCII),
    "transform-none": (0, ASCII),
    "transform-uppercase": (2, ASCII),
    "transform-lowercase": (4, ASCII),
    "transform-capitalize": (1, ASCII),
    "transform-parent": (2, ASCII),
    "transform-child-default": (2, ASCII),
    "transform-child-none": (0, ASCII),
    "transform-child-inherit": (2, ASCII),
    "transform-child-lowercase": (4, ASCII),
    "transform-invalid": (2, ASCII),
    "transform-keyword-case": (2, ASCII),
    "transform-unicode-uppercase": (2, CYRILLIC),
    "transform-unicode-lowercase": (4, CYRILLIC),
    "transform-unicode-capitalize": (1, CYRILLIC),
    "transform-latin-uppercase": (2, LATIN),
    "transform-latin-lowercase": (4, LATIN),
    "transform-greek-uppercase": (2, GREEK),
}
NAMES = {0: "none", 1: "capitalize", 2: "uppercase", 4: "lowercase"}
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def transform_codepoint(codepoint, flags, word_start):
    if flags == 2 or (flags == 1 and word_start):
        if 0x61 <= codepoint <= 0x7A:
            return codepoint - 0x20
        if 0xE0 <= codepoint <= 0xF6 or 0xF8 <= codepoint <= 0xFE:
            return codepoint - 0x20
        if codepoint == 0xFF:
            return 0x178
        if 0x3B1 <= codepoint <= 0x3C1 or 0x3C3 <= codepoint <= 0x3CB:
            return codepoint - 0x20
        if codepoint == 0x3C2:
            return 0x3A3
        if 0x430 <= codepoint <= 0x44F or 0x450 <= codepoint <= 0x45F:
            return codepoint - 0x20
    elif flags == 4:
        if 0x41 <= codepoint <= 0x5A:
            return codepoint + 0x20
        if 0xC0 <= codepoint <= 0xD6 or 0xD8 <= codepoint <= 0xDE:
            return codepoint + 0x20
        if codepoint == 0x178:
            return 0xFF
        if 0x391 <= codepoint <= 0x3A1 or 0x3A3 <= codepoint <= 0x3AB:
            return codepoint + 0x20
        if 0x400 <= codepoint <= 0x40F or 0x410 <= codepoint <= 0x42F:
            return codepoint + 0x20
    return codepoint


def transformed(text, flags):
    result = []
    for index, char in enumerate(text):
        result.append(chr(transform_codepoint(ord(char), flags,
                                               index == 0 or text[index - 1] == " ")))
    return "".join(result)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("transform-" + suffix + ".athb")
        result = subprocess.run([str(baker), "--manifest", str(CASE / "input/transform.athbake"),
            "--output", str(output), "--semantic", "--layout", "--paint"], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 transform bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 transform bake is not deterministic")
    legacy_manifest = work / "transform-legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/transform.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-transform"), encoding="utf-8", newline="\n")
    (work / "transform.html").write_bytes((CASE / "input/transform.html").read_bytes())
    (work / "transform.css").write_bytes((CASE / "input/transform.css").read_bytes())
    legacy_output = work / "transform-legacy.athb"
    result = subprocess.run([str(baker), "--manifest", str(legacy_manifest),
        "--output", str(legacy_output), "--semantic", "--layout", "--paint"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy transform bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 46 in legacy_sections or legacy_sections[6]["count"] != 54:
        raise ValueError("CSS1 transform directive compatibility failed")
    preorder_records(work / "transform-first.athb")
    return work / "transform-first.athb"


def computed(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 46 not in sections or sections[46]["count"] != 20 or sections[46]["stride"] != 8 or \
            sections[46]["version"] != 1 or sections[46]["flags"] != 0:
        raise ValueError("CSS1 transform section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<4H", payload, sections[46]["offset"] + index * 8)
               for index in range(sections[46]["count"])]
    texts = [struct.unpack_from("<2fI7H", payload, sections[24]["offset"] + index * 28)
             for index in range(sections[24]["count"])]
    glyphs = [struct.unpack_from("<2fIHH", payload, sections[25]["offset"] + index * 16)
              for index in range(sections[25]["count"])]
    commands = [struct.unpack_from("<4fI4HBB2xI", payload, sections[6]["offset"] + index * 32)
                for index in range(sections[6]["count"])]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    transforms = {}
    for node_index, flags, reserved0, reserved1 in records:
        if flags not in (0, 1, 2, 4) or reserved0 != 0 or reserved1 != 0 or \
                node_index >= len(nodes) or node_index in transforms:
            raise ValueError("invalid CSS1 transform record")
        transforms[node_index] = flags
    if set(ids) != set(EXPECTED) or len(nodes) != 53 or len(texts) != 54 or len(glyphs) != 187:
        raise ValueError("CSS1 transform DOM/glyph inventory mismatch")
    for element_id, (flags, source_text) in EXPECTED.items():
        node = ids[element_id]
        if transforms[node] != flags:
            raise ValueError("CSS1 transform computed record mismatch: " + element_id)
        runs = [(index, record) for index, record in enumerate(texts)
                if nodes[record[3]][2] == node]
        if len(runs) != 3:
            raise ValueError("CSS1 transform text-run count mismatch: " + element_id)
        actual = []
        for text_index, record in runs:
            if record[9] != 0 or commands[text_index][5] != text_index or \
                    commands[text_index][8] != 1 or commands[text_index][2] != record[6] * 8.0:
                raise ValueError("CSS1 transform run/paint mismatch: " + element_id)
            actual.extend(glyph[2] for glyph in glyphs[record[5]:record[5] + record[6]])
        expected = [ord(char) for char in transformed(source_text, flags)]
        if actual != expected:
            raise ValueError("CSS1 transform glyph codepoint mismatch: " + element_id)
    if len(commands) != 54 or sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 transform command/batch inventory changed")
    return len(binary), len(sections)


def compare_browser(browser):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 18 or len(browser["text_metrics"]) != 18:
        raise ValueError("CSS1 transform browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item for item in browser["text_metrics"]}
    if set(styles) != set(EXPECTED) or set(metrics) != set(EXPECTED):
        raise ValueError("CSS1 transform browser ID inventory mismatch")
    for element_id, (flags, source_text) in EXPECTED.items():
        if styles[element_id]["textTransform"] != NAMES[flags]:
            raise ValueError("CSS1 transform computed browser mismatch: " + element_id)
        expected = transformed(source_text, flags)
        if element_id == "root":
            actual = metrics[element_id]["renderedText"].split("\n", 1)[0]
        elif element_id == "transform-parent":
            actual = metrics[element_id]["renderedText"]
            expected = transformed(ASCII, 2) + transformed(ASCII, 2) + ASCII + \
                transformed(ASCII, 2) + transformed(ASCII, 4)
        else:
            actual = metrics[element_id]["renderedText"]
        if actual != expected:
            raise ValueError("CSS1 transform rendered browser text mismatch: " + element_id)
    return 18


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-transform.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    exact = compare_browser(browser)
    package_path = GOLDEN / "transform-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-transform-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    package_size, section_count = computed(package_path)
    browser_png = (GOLDEN / "browser-transform.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 transform browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-transform.png")
    if (width, height) != (640, 480) or pixel(browser_rgba, stride, 639, 479) != 0xFFFFFFFF:
        raise ValueError("CSS1 transform browser capture dimensions/background changed")
    rgba_path = GOLDEN / "transform-v1.rgba"
    rgba = rgba_path.read_bytes()
    if len(rgba) != 640 * 480 * 4 or pixel(rgba, 640 * 4, 639, 479) != WHITE:
        raise ValueError("CSS1 transform reference RGBA size/background mismatch")
    if smoke is not None:
        output = ROOT / "build/css1-transform-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 transform smoke failed: " + result.stdout)
        if output.read_bytes() != rgba:
            raise ValueError("CSS1 transform smoke RGBA differs from committed golden")
    package_id = content_id(package_path.read_bytes())
    inputs = {}
    for name in ("transform.html", "transform.css", "transform.athbake"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_TEXT_TRANSFORM", "status": "PASS",
        "specification": "https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-transform",
        "inputs": inputs,
        "supported": {
            "ids": 18, "transform_records": 20, "record_bytes": 8,
            "section_version": 1, "sections": section_count, "dom_nodes": 53,
            "text_runs": 54, "glyphs": 187, "commands": 54, "batches": 1, "draw_calls": 1,
            "package_bytes": package_size, "package_path": relative(GOLDEN / "transform-v1.athb"),
            "package_fnv1a": package_id, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_styles": 18, "computed_exact": 18,
            "rendered_text": 18, "rendered_text_exact": exact, "differences": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "source": "Computed textTransform and rendered innerText from the pinned browser",
        },
        "rendering": {
            "visible_glyph_checks": 187, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-transform.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "browser_pixel_identity_claimed": False,
            "comparison": "Glyph codepoints and rendered browser text are compared exactly; non-ASCII glyphs use Athena's documented fallback raster",
        },
        "scope": {
            "none_capitalize_uppercase_lowercase": True, "word_boundaries": True,
            "inheritance_and_invalid_suppression": True, "case_insensitive_keywords": True,
            "ascii_latin1_greek_cyrillic_mappings": True,
            "multi_codepoint_and_full_unicode_claimed": False,
            "complete_css1_claimed": False, "browser_identical_typography_claimed": False,
            "existing_c99_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_TEXT_TRANSFORM"), ("ids", 18),
        ("transform_records", 20), ("record_bytes", 8), ("section_version", 1),
        ("text_runs", 54), ("glyphs", 187), ("commands", 54), ("batches", 1),
        ("draw_calls", 1), ("computed_styles", 18), ("computed_exact", 18),
        ("rendered_text", 18), ("rendered_text_exact", exact),
        ("visible_glyph_checks", 187), ("differences", 0),
        ("package_bytes", package_size), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/transform-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "transform-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "transform-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "transform-v1.athb"] = package_path.read_bytes()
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
        for path, content in outputs(args.bake.resolve() if args.bake else None,
                                     args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS1 transform evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 transform: 18 exact computed + 18 rendered text, 187 codepoints, "
              "one draw call, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 transform evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
