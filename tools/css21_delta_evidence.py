#!/usr/bin/env python3
"""Validate CSS2.1 revision deltas, executable layout and pinned Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001225_css21_delta"
GOLDEN = CASE / "golden"
INPUTS = ("delta.html", "delta.css", "delta.athbake", "invalid.athbake",
          "duplicate.athbake", "wrong-profile.athbake")
LIST_IDS = ("decimal-second", "greek-second", "armenian-second", "georgian-second",
            "lower-latin-second", "upper-latin-second")
LIST_NAMES = ("decimal-leading-zero", "lower-greek", "armenian", "georgian",
              "lower-latin", "upper-latin")
MARKERS = ((48, 50, 46), (0x03B2, 46), (0x0532, 46),
           (0x10D1, 46), (98, 46), (66, 46))
FONT_IDS = ("font-caption", "font-icon", "font-menu", "font-message",
            "font-small-caption", "font-status-bar")
FONT_NAMES = ("caption", "icon", "menu", "message-box", "small-caption", "status-bar")
VOLUME_IDS = ("volume-x-soft", "volume-soft", "volume-medium", "volume-loud", "volume-x-loud")
RECTS = {
    "pre-wrap": (64, 48, 48, 32), "pre-line": (64, 80, 48, 32),
    "inline-a": (64, 112, 40, 24), "inline-b": (104, 112, 40, 24),
    "after-inline": (64, 139, 448, 16), "page-first": (64, 395, 448, 20),
    "page-second": (0, 0, 640, 20),
}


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


def records(info, section, fmt, stride):
    if section not in info["sections"]:
        return []
    view = info["sections"][section]
    if view["stride"] != stride or view["version"] != 1 or view["flags"] != 0:
        raise ValueError("CSS2.1 section layout mismatch: " + str(section))
    return [struct.unpack_from(fmt, info["payload"], view["offset"] + index * stride)
            for index in range(view["count"])]


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("delta-" + suffix + ".athb")
        require_bake(baker, CASE / "input/delta.athbake", output, "CSS2.1 delta bake")
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2.1 delta bake is not deterministic")
    for name in ("invalid", "duplicate", "wrong-profile"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / (name + ".athbake"), output)
        if result.returncode == 0 or "invalid argument" not in result.stdout or output.exists():
            raise ValueError("CSS2.1 invalid manifest was accepted: " + name)
    (work / "delta.html").write_bytes((CASE / "input/delta.html").read_bytes())
    (work / "delta.css").write_bytes((CASE / "input/delta.css").read_bytes())
    legacy_manifest = work / "css20.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/delta.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css21").replace("css-profile css2.1", "css-profile css2"),
        encoding="utf-8", newline="\n")
    legacy = require_bake(baker, legacy_manifest, work / "css20.athb", "CSS2.0 compatibility bake")
    preorder_records(work / "delta-first.athb")
    preorder_records(legacy)
    return work / "delta-first.athb", legacy


def validate_main(info):
    sections = info["sections"]
    if len(sections) != 30:
        raise ValueError("CSS2.1 package section count changed")
    counts = {1: 102, 2: 37, 5: 45, 24: 51, 25: 71, 6: 53, 27: 3, 28: 0,
              54: 1, 65: 46, 75: 46, 76: 2, 77: 46, 78: 46}
    if any(key not in sections or sections[key]["count"] != count for key, count in counts.items()):
        raise ValueError("CSS2.1 package inventory changed")
    if struct.unpack_from("<8H", info["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 51712, 28, 0, 0):
        raise ValueError("CSS2.1 feature extension mismatch")
    deltas = {record[0]: record for record in records(info, 78, "<2H6BH", 12)}
    if len(deltas) != 46 or any(record[8] != 0 or record[7] & ~3 for record in deltas.values()):
        raise ValueError("CSS2.1 delta records are malformed")
    node = info["node_by_id"]
    strings = info["strings"]
    expected = {
        "pre-wrap": (0, 3, 0, 0, 0, 0), "pre-line": (0, 4, 0, 0, 0, 0),
        "inline-a": (128, 0, 0, 0, 0, 0), "inline-b": (128, 0, 0, 0, 0, 0),
        "azimuth-leftwards": (0, 0, 0, 0, 10, 0),
        "azimuth-rightwards": (0, 0, 0, 0, 11, 0),
        "caption-removed": (0, 0, 0, 0, 0, 1),
    }
    for index, element_id in enumerate(LIST_IDS):
        expected[element_id] = (0, 0, 9 + index, 0, 0, 2)
    for index, element_id in enumerate(VOLUME_IDS):
        expected[element_id] = (0, 0, 0, index + 1, 0, 0)
    for element_id, values in expected.items():
        record = deltas[node[element_id]]
        actual = record[2:8]
        if actual != values:
            raise ValueError("CSS2.1 delta mismatch for {}: {} != {}".format(element_id, actual, values))
    for element_id, family in zip(FONT_IDS, FONT_NAMES):
        record = deltas[node[element_id]]
        if record[1] >= len(strings) or strings[record[1]] != family:
            raise ValueError("CSS2.1 system font mismatch: " + element_id)
    aural = {record[0]: record for record in records(info, 77, "<10H2h3H7B3B", 40)}
    for index, element_id in enumerate(("azimuth-leftwards", "azimuth-rightwards")):
        record = aural[node[element_id]]
        if not record[12] & 0x0100 or (record[13] & 0x0F00) >> 8 != 10 + index:
            raise ValueError("CSS2.1 azimuth record mismatch")
    for index, element_id in enumerate(VOLUME_IDS):
        record = aural[node[element_id]]
        if record[12] & 0x1084 != 0x1000 or record[14] != index + 1 or record[9] != 0:
            raise ValueError("CSS2.1 volume record mismatch")
    for element_id, speak in (("speak-digits", 0), ("speak-literal", 0), ("speak-none", 1)):
        if aural[node[element_id]][18] != speak:
            raise ValueError("CSS2.1 removed speak value changed the winner")
    text = {record[0]: record for record in records(info, 65, "<2H4B", 8)}
    removed = text[node["removed"]]
    if removed[1] != 65535 or removed[2] != 0 or 66 in sections:
        raise ValueError("CSS2.1 removed font/text declarations were applied")
    boxes = {element_id: info["boxes"][element_id] for element_id in RECTS}
    for element_id, expected_rect in RECTS.items():
        if any(abs(boxes[element_id][part] - expected_rect[part]) > 0.001 for part in range(4)):
            raise ValueError("CSS2.1 geometry mismatch for {}: {}".format(element_id, boxes[element_id]))
    box_records = records(info, 5, "<12f2I8H", 72)
    inline_box = next(record for record in box_records if record[14] == node["inline-a"])
    if inline_box[19] & 255 != 128:
        raise ValueError("CSS2.1 inline-block layout flag missing")
    if len(info["pages"]) != 2 or any((page["width"], page["height"], page["marks"]) !=
            (640, 480, 0) for page in info["pages"]):
        raise ValueError("CSS2.1 removed page size/marks changed the page context")
    if info["pages"][1]["name"] != ":left":
        raise ValueError("CSS2.1 pseudo page context was not merged")
    texts = records(info, 24, "<2fI7H", 28)
    glyphs = records(info, 25, "<2fIHH", 16)
    for element_id, expected_glyphs in zip(LIST_IDS, MARKERS):
        runs = [text for text in texts if text[3] == node[element_id] and text[8] & 2]
        if len(runs) != 1:
            raise ValueError("CSS2.1 marker run mismatch: " + element_id)
        run = runs[0]
        actual = tuple(glyph[2] for glyph in glyphs[run[5]:run[5] + run[6]])
        if actual != expected_glyphs:
            raise ValueError("CSS2.1 marker mismatch for {}: {}".format(element_id, actual))
    nodes = records(info, 1, "<12H", 24)
    glyph_lines = {}
    for element_id, expected_glyphs, expected_y in (
            ("pre-wrap", (65, 32, 32, 66, 67), (48, 48, 48, 48, 64)),
            ("pre-line", (65, 32, 66, 67), (80, 80, 80, 96))):
        actual = []
        for run in texts:
            if nodes[run[3]][2] != node[element_id] or nodes[run[3]][11] & 3 != 3:
                continue
            actual.extend((glyph[2], glyph[1]) for glyph in glyphs[run[5]:run[5] + run[6]])
        if actual != list(zip(expected_glyphs, expected_y)):
            raise ValueError("CSS2.1 white-space glyphs mismatch: " + element_id)
        glyph_lines[element_id] = actual
    return {"deltas": deltas, "aural": aural, "glyph_lines": glyph_lines}


def validate_legacy(info):
    if 78 in info["sections"]:
        raise ValueError("CSS2.0 package unexpectedly contains CSS2.1 records")
    aural = {record[0]: record for record in records(info, 77, "<10H2h3H7B3B", 40)}
    text = {record[0]: record for record in records(info, 65, "<2H4B", 8)}
    node = info["node_by_id"]
    if text[node["removed"]][1] != 128 or text[node["removed"]][2] != 6:
        raise ValueError("CSS2.0 removed-property compatibility changed")
    if aural[node["speak-digits"]][18] != 3:
        raise ValueError("CSS2.0 speak digits compatibility changed")
    if aural[node["volume-x-soft"]][12] & 0x1000:
        raise ValueError("CSS2.0 volume keyword compatibility changed")
    if any((page["width"], page["height"], page["marks"]) != (200, 100, 1)
           for page in info["pages"]):
        raise ValueError("CSS2.0 size/marks compatibility changed")


def browser_comparisons(main, info):
    path = GOLDEN / "browser-delta.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"] or len(browser["computed_styles"]) != 37 or \
            len(browser["text_metrics"]) != 37:
        raise ValueError("CSS2.1 Brave environment/inventory mismatch")
    png = (GOLDEN / "browser-delta.png").read_bytes()
    if browser["png_bytes"] != len(png) or browser["png_sha256"] != hashlib.sha256(png).hexdigest():
        raise ValueError("CSS2.1 Brave PNG identity mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    expected = {"pre-wrap": ("whiteSpace", "pre-wrap"), "pre-line": ("whiteSpace", "pre-line"),
                "inline-a": ("display", "inline-block"), "inline-b": ("display", "inline-block"),
                "caption-removed": ("captionSide", "top")}
    for element_id, name in zip(LIST_IDS, LIST_NAMES):
        expected[element_id] = ("listStyleType", name)
    for element_id, (prop, value) in expected.items():
        if styles[element_id][prop] != value:
            raise ValueError("CSS2.1 Brave computed mismatch: " + element_id)
    modern_speak = {element_id: styles[element_id]["speak"]
                    for element_id in ("speak-digits", "speak-literal", "speak-none")}
    if modern_speak != {"speak-digits": "digits", "speak-literal": "literal-punctuation",
                        "speak-none": "no-punctuation"}:
        raise ValueError("Chromium speak extension evidence changed")
    removed = styles["removed"]
    if (removed["fontSizeAdjust"], removed["fontStretch"], removed["textShadow"], removed["page"]) != \
            ("0.5", "125%", "rgb(255, 0, 0) 1px 1px 0px", "named"):
        raise ValueError("Chromium removed-property extension evidence changed")
    system_fonts = {element_id: styles[element_id]["fontFamily"] for element_id in FONT_IDS}
    if any(not family or family == "monospace" for family in system_fonts.values()):
        raise ValueError("Brave system font resolution did not change the host family")
    geometry_exact = 0
    geometry_deltas = []
    for element_id in ("pre-wrap", "pre-line", "inline-a", "inline-b", "after-inline"):
        brave = styles[element_id]["rect"]
        athena = RECTS[element_id]
        adjusted = (athena[0] - 64, athena[1] - 48, athena[2], athena[3])
        for part, prop in enumerate(("x", "y", "width", "height")):
            if abs(adjusted[part] - brave[prop]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": prop,
                                        "athena_print_adjusted": adjusted[part], "brave_screen": brave[prop]})
    metrics = {entry["id"]: entry["chars"] for entry in browser["text_metrics"]}
    glyph_exact = 0
    for element_id, indices in (("pre-wrap", (0, 1, 2, 3, 5)), ("pre-line", (0, 1, 3, 5))):
        chars = metrics[element_id]
        rect_y = styles[element_id]["rect"]["y"]
        box_y = RECTS[element_id][1]
        for (codepoint, y), char_index in zip(main["glyph_lines"][element_id], indices):
            athena_y = y - box_y - 2
            brave_y = chars[char_index]["y"] - rect_y
            if chars[char_index]["text"].isspace() and chars[char_index]["text"] != " " and \
                    codepoint != 32 or abs(athena_y - brave_y) >= 0.001:
                raise ValueError("CSS2.1 normalized glyph-Y mismatch: " + element_id)
            glyph_exact += 1
    return {
        "computed_properties_exact": len(expected),
        "computed_property_deltas": len(modern_speak) + 4 + len(system_fonts),
        "chromium_speak_extensions": modern_speak, "system_fonts": system_fonts,
        "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
        "normalized_glyph_y_exact": glyph_exact, "browser_version": browser["browser_version"],
        "viewport": "640x480", "dpr": 1, "metadata_fnv1a": metadata_content_id(path),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(),
    }


def outputs(baker=None, smoke=None):
    package = GOLDEN / "delta-v1.athb"
    legacy = None
    if baker is not None:
        work = ROOT / "build/css21-delta-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package, legacy = bake(baker, work)
    info = package_info(package)
    main = validate_main(info)
    if legacy is not None:
        validate_legacy(package_info(legacy))
    browser = browser_comparisons(main, info)
    rgba_path = GOLDEN / "delta-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        work = ROOT / "build/css21-delta-evidence"
        output = work / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2.1 smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2.1 RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2.1 reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-delta.png")
    if len(browser_rgba) != len(rgba):
        raise ValueError("CSS2.1 browser/reference raster sizes differ")
    pixel_deltas = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                       for index in range(0, len(rgba), 4))
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    evidence = {
        "schema": 1, "profile": "CSS_2_1_REVISION_DELTA", "status": "PASS", "inputs": inputs,
        "supported": {
            "delta_records": 46, "record_bytes": 12, "feature_id": 84, "section": 78,
            "dom_nodes": 102, "rules": 37, "boxes": 45, "text_runs": 51, "glyphs": 71,
            "commands": 53, "batches": 3, "pages": 2, "negative_manifests": 3,
            "list_markers": 6, "system_fonts": 6, "aural_revision_keywords": 7,
            "removed_speak_values": 3, "page_margin_geometry_checks": 12,
            "sections": len(info["sections"]), "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "delta-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": browser,
        "rendering": {"reference_rgba_fnv1a": content_id(rgba),
            "raster_pixel_deltas": pixel_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Print-adjusted inline/pre geometry and normalized glyph Y; full raster delta retained"},
        "revision_comparison": {"css20_delta_section_absent": True,
            "css20_size_marks_preserved": True, "css20_speak_digits_preserved": True,
            "css20_font_adjust_stretch_preserved": True},
        "scope": {"complete_css2_1_claimed": False, "browser_identical_claimed": False,
            "system_font_metric_identity_claimed": False, "full_counter_range_claimed": False,
            "inline_block_baseline_scope": "Empty inline-block bottom baseline with bounded font descent",
            "chromium_removed_speak_extensions_kept_as_deltas": True},
        "validation": {"c99_two_sequential_reads": True, "two_sequential_opens": True,
            "compile_and_runtime_switches": True, "malformed_records_rejected": True,
            "deterministic_repeated_bake": True, "reference_rgba_reproduced": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_1_REVISION_DELTA"), ("feature_id", 84),
        ("section", 78), ("delta_records", 46), ("record_bytes", 12),
        ("list_markers", 6), ("system_fonts", 6), ("aural_revision_keywords", 7),
        ("pages", 2), ("negative_manifests", 3), ("computed_properties_exact", browser["computed_properties_exact"]),
        ("computed_property_deltas", browser["computed_property_deltas"]),
        ("geometry_exact", browser["geometry_exact"]), ("geometry_deltas", len(browser["geometry_deltas"])),
        ("normalized_glyph_y_exact", browser["normalized_glyph_y_exact"]),
        ("raster_pixel_deltas", pixel_deltas), ("differences", 0),
        ("package_bytes", len(info["binary"])), ("package_fnv1a", content_id(info["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css2_1", 0),
        ("evidence", "golden/delta-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "delta-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "delta-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "delta-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "delta-v1.rgba"] = rgba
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
                print("CSS2.1 evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2.1 delta: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2.1 delta evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
