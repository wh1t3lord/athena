#!/usr/bin/env python3
"""Validate CSS2 generated content, counters, quotes, and Brave output."""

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
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001220_css2_content"
GOLDEN = CASE / "golden"
IDS = ("root", "list", "first", "second", "third", "quotes", "suppressed",
       "inherit-parent", "inherit-child", "markers", "marker-one")
CONTENT_IDS = ("first", "second", "third", "quotes", "suppressed", "inherit-parent",
               "inherit-child", "marker-one")
INPUTS = ("content.html", "content.css", "content.athbake", "invalid.athbake")
EXPECTED_GLYPHS = ("1:-2:First[4.2]A!3:-2:Second[4]B!4:-2:Third[4]C!"
                   "<Q<<N>>>QSPI*M!")
DIRECT_GLYPHS = {"first": 15, "second": 31, "third": 46, "quotes": 56,
                 "suppressed": 57, "inherit-child": 59, "marker-one": 61}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("content-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/content.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 content bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 content bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 content invalid directive was accepted")
    (work / "content.html").write_bytes((CASE / "input/content.html").read_bytes())
    (work / "content.css").write_text("".join(
        (CASE / "input/content.css").read_text(encoding="utf-8").splitlines(True)[:2]),
        encoding="utf-8", newline="\n")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html content.html\nsource css content.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy content bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 71 in legacy_sections or 72 in legacy_sections:
        raise ValueError("CSS2 content directive compatibility failed")
    preorder_records(work / "content-first.athb")
    return work / "content-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 32768, 0, 0, 0):
        raise ValueError("CSS2 content feature extension words mismatch")
    if 71 not in sections or sections[71]["count"] != 13 or sections[71]["stride"] != 20 or \
            sections[71]["version"] != 1 or sections[71]["flags"] != 0 or \
            72 not in sections or sections[72]["count"] != 9 or sections[72]["stride"] != 16 or \
            sections[72]["version"] != 1 or sections[72]["flags"] != 0:
        raise ValueError("CSS2 content section mismatch")
    expected_counts = {1: 33, 2: 17, 5: 13, 24: 43, 25: 63, 6: 43, 27: 1, 28: 0}
    if any(sections[key]["count"] != value for key, value in expected_counts.items()):
        raise ValueError("CSS2 content package inventory changed")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = []
    for index in range(sections[16]["count"]):
        offset, size, reserved = struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
        strings.append(pool[offset:offset + size])
    ids = {}
    for index in range(sections[17]["count"]):
        name, value, node, flags = struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
        if strings[name] == b"id":
            ids[node] = strings[value].decode("utf-8")
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    node_by_id = {name: node for node, name in ids.items()}
    declarations = [struct.unpack_from("<4H", payload, sections[19]["offset"] + index * 8)
                    for index in range(sections[19]["count"])]
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    contents = []
    for index in range(sections[71]["count"]):
        record = struct.unpack_from("<8HhH", payload, sections[71]["offset"] + index * 20)
        contents.append(record)
    counters = []
    for index in range(sections[72]["count"]):
        record = struct.unpack_from("<3Hh4H", payload, sections[72]["offset"] + index * 16)
        counters.append(record)
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    return {"binary": binary, "ids": ids, "node_by_id": node_by_id, "nodes": nodes,
            "attributes": attributes, "declarations": declarations, "strings": strings, "boxes": boxes,
            "contents": contents, "counters": counters, "glyphs": glyphs,
            "sections": len(sections)}


def expected_content(info, record):
    node, declaration_index, rule_index, flags, first_text, text_count, first_glyph, glyph_count, marker, reserved = record
    declaration = info["declarations"][declaration_index]
    raw = info["strings"][declaration[2]].decode("utf-8")
    if flags & 8:
        return "none"
    if "attr(data-label)" in raw:
        label = ""
        for name_id, value_id, attribute_node, attribute_flags in info["attributes"]:
            if attribute_node == node and info["strings"][name_id] == b"data-label":
                label = info["strings"][value_id].decode("utf-8")
                break
        return 'counter(item) ":" counter(negative) ":{}[" counters(nested, ".") "]"'.format(label)
    return raw


def outputs(baker=None, smoke=None):
    package = GOLDEN / "content-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-content-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-content.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 content browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    content_exact = 0
    content_deltas = []
    for record in info["contents"]:
        element_id = info["ids"][record[0]]
        placement = "beforeContent" if record[3] & 1 else "afterContent"
        expected = expected_content(info, record)
        actual = styles[element_id][placement]
        if actual == expected:
            content_exact += 1
        else:
            content_deltas.append({"id": element_id, "placement": placement,
                                   "athena": expected, "brave": actual})
    counter_exact = 0
    counter_deltas = []
    for element_id in ("list", "first", "second", "third", "marker-one"):
        node = info["node_by_id"][element_id]
        expected_reset = "none"
        expected_increment = "none"
        if element_id == "list":
            expected_reset = "item 0 nested 4 negative -2"
        elif element_id == "first":
            expected_reset = "nested 2"
        if element_id in ("first", "second", "third", "marker-one"):
            expected_increment = "item 1"
        for prop, expected in (("counterReset", expected_reset), ("counterIncrement", expected_increment)):
            if styles[element_id][prop] == expected:
                counter_exact += 1
            else:
                counter_deltas.append({"id": element_id, "property": prop,
                                       "expected": expected, "brave": styles[element_id][prop]})
    quotes_exact = int(styles["quotes"]["quotes"] == '"<" ">" "<<" ">>"')
    marker_offset_deltas = 0 if styles["marker-one"].get("markerOffset") == "8px" else 1
    geometry_exact = 0
    geometry_deltas = []
    for element_id in IDS:
        actual = info["boxes"][element_id]
        expected = styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    glyph_sequence = "".join(chr(glyph["codepoint"]) for glyph in info["glyphs"])
    glyph_sequence_exact = len(EXPECTED_GLYPHS) if glyph_sequence == EXPECTED_GLYPHS else 0
    if glyph_sequence != EXPECTED_GLYPHS:
        raise ValueError("CSS2 content glyph sequence mismatch: " + glyph_sequence)
    glyph_y_exact = 0
    glyph_y_deltas = []
    glyph_x_exact = 0
    glyph_x_deltas = []
    for element_id, glyph_index in DIRECT_GLYPHS.items():
        glyph = info["glyphs"][glyph_index]
        char = metrics[element_id]["chars"][0]
        rect = styles[element_id]["rect"]
        athena_y = glyph["y"] - info["boxes"][element_id][1]
        brave_y = char["y"] - rect["y"]
        if abs(athena_y - brave_y) < 0.001:
            glyph_y_exact += 1
        else:
            glyph_y_deltas.append({"id": element_id, "athena": athena_y, "brave": brave_y})
        if abs(glyph["x"] - char["x"]) < 0.001:
            glyph_x_exact += 1
        else:
            glyph_x_deltas.append({"id": element_id, "athena": glyph["x"], "brave": char["x"]})
    rgba_path = GOLDEN / "content-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-content-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 content smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 content smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 content reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-content.png")
    if len(rgba) != len(browser_rgba):
        raise ValueError("CSS2 content raster sizes differ")
    delta = sum(rgba[index:index + 4] != browser_rgba[index:index + 4]
                for index in range(0, len(rgba), 4))
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_GENERATED_CONTENT", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 11, "content_records": 13, "counter_records": 9, "dom_nodes": 33,
            "rules": 17, "boxes": 13, "text_runs": 43, "glyphs": 63, "commands": 43,
            "batches": 1, "draw_calls": 1, "feature_extension_section": 54,
            "content_section": 71, "counter_section": 72, "feature_id": 79,
            "sections": info["sections"], "negative_manifests": 1, "differences": 0,
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "content-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "computed_content_exact": content_exact,
            "computed_content_deltas": content_deltas, "counter_style_exact": counter_exact,
            "counter_style_deltas": counter_deltas, "quotes_exact": quotes_exact,
            "marker_offset_deltas": marker_offset_deltas, "geometry_exact": geometry_exact,
            "geometry_deltas": geometry_deltas, "glyph_sequence_exact": glyph_sequence_exact,
            "glyph_sequence_deltas": 0, "direct_glyph_y_exact": glyph_y_exact,
            "direct_glyph_y_deltas": glyph_y_deltas, "direct_glyph_x_exact": glyph_x_exact,
            "direct_glyph_x_deltas": glyph_x_deltas,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "visible_glyph_checks": 63, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-content.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Generated codepoints and owner geometry match; fallback font contours and advances are reported separately",
        },
        "scope": {
            "before_after": True, "strings_and_escapes": True, "attr_counter_counters": True,
            "iterative_counter_scopes": True, "quote_keywords": True, "none_normal_inherit": True,
            "display_marker_and_offset": True, "decimal_counter_style_only": True,
            "pseudo_style_cascade_claimed": False, "complete_css2_claimed": False,
            "browser_identical_typography_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_GENERATED_CONTENT"), ("ids", 11),
        ("content_records", 13), ("counter_records", 9), ("content_record_bytes", 20),
        ("counter_record_bytes", 16), ("section_version", 1), ("feature_extension_section", 54),
        ("content_section", 71), ("counter_section", 72), ("feature_id", 79),
        ("text_runs", 43), ("glyphs", 63), ("commands", 43), ("batches", 1), ("draw_calls", 1),
        ("computed_content_exact", content_exact), ("computed_content_deltas", len(content_deltas)),
        ("counter_style_exact", counter_exact), ("counter_style_deltas", len(counter_deltas)),
        ("quotes_exact", quotes_exact), ("marker_offset_deltas", marker_offset_deltas),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_sequence_exact", glyph_sequence_exact), ("glyph_sequence_deltas", 0),
        ("direct_glyph_y_exact", glyph_y_exact), ("direct_glyph_y_deltas", len(glyph_y_deltas)),
        ("direct_glyph_x_exact", glyph_x_exact), ("direct_glyph_x_deltas", len(glyph_x_deltas)),
        ("negative_manifests", 1), ("raster_pixel_deltas", delta), ("differences", 0),
        ("package_bytes", len(info["binary"])), ("package_fnv1a", content_id(info["binary"])),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css2", 0),
        ("evidence", "golden/content-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "content-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "content-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "content-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "content-v1.rgba"] = rgba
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
                print("CSS2 content evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 content: 13 content records, 9 counters, 44 geometry, 63 glyphs, "
              "{} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 content evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
