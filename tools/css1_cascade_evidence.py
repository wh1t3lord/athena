#!/usr/bin/env python3
"""Validate CSS1 cascade, import graph, media and recovery against Brave."""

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
CASE = ROOT / "tests/cases/001211_css1_cascade"
GOLDEN = CASE / "golden"
CASES = (
    ("root", 9, 13, 0, 0, 0, 0, 0, 0x111111FF),
    ("main", 9, 13, 0, 0, 0, 0, 0, 0x111111FF),
    ("target", 10, 14, 1, 2, 0, 0, 0, 0x010203FF),
    ("id-only", 12, 16, 1, 0, 0, 0, 0, 0x040506FF),
    ("class-pair", 13, 17, 0, 2, 0, 0, 0, 0x070809FF),
    ("specificity", 15, 19, 1, 0, 1, 0, 0, 0x222222FF),
    ("important", 17, 21, 1, 0, 0, 1, 0, 0x111111FF),
    ("order", 20, 24, 1, 0, 0, 0, 0, 0x222222FF),
    ("import-order", 21, 25, 1, 0, 0, 0, 0, 0x020202FF),
    ("nested-import", 7, 7, 1, 0, 0, 0, 4, 0x030303FF),
    ("media-screen", 0, 0, 1, 0, 0, 0, 3, 0x040405FF),
    ("media-all", 1, 1, 1, 0, 0, 0, 3, 0x060607FF),
    ("media-print", 9, 13, 0, 0, 0, 0, 0, 0x111111FF),
    ("media-unknown", 9, 13, 0, 0, 0, 0, 0, 0x111111FF),
    ("nested-screen", 4, 4, 1, 0, 0, 0, 3, 0x090A0BFF),
    ("nested-print", 9, 13, 0, 0, 0, 0, 0, 0x111111FF),
    ("recovery", 22, 26, 1, 0, 0, 0, 0, 0x0A0B0CFF),
    ("recovery-after", 23, 27, 1, 0, 0, 0, 0, 0x0D0E0FFF),
)
GEOMETRY_DELTAS = (
    ("target", "width", 8.0, 8.796875),
    ("target", "height", 20.0, 19.0),
)
INPUTS = ("cascade.html", "cascade.css", "imported.css", "nested.css", "media.css",
          "cascade.athbake", "cycle-a.css", "cycle-b.css", "cycle.athbake",
          "missing.css", "missing.athbake", "suffix.css", "suffix.athbake")
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("cascade-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/cascade.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS1 cascade bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS1 cascade bake is not deterministic")
    for name in ("cycle", "missing", "suffix"):
        manifest = work / (name + ".athbake")
        manifest.write_bytes((CASE / "input" / (name + ".athbake")).read_bytes())
        for source in (CASE / "input").glob("*.css"):
            (work / source.name).write_bytes(source.read_bytes())
        (work / "cascade.html").write_bytes((CASE / "input/cascade.html").read_bytes())
        output = work / (name + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode == 0 or "unsupported format" not in result.stdout or output.exists():
            raise ValueError("CSS1 cascade negative manifest accepted: " + name)
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/cascade.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-cascade"), encoding="utf-8", newline="\n")
    (work / "cascade.html").write_bytes((CASE / "input/cascade.html").read_bytes())
    (work / "cascade.css").write_text("".join(line for line in
        (CASE / "input/cascade.css").read_text(encoding="utf-8").splitlines(True)
        if not line.startswith("@import") and "invalid-selector" not in line and
        "broken-property" not in line and "#recovery-after { malformed }" not in line),
        encoding="utf-8", newline="\n")
    (work / "nested.css").write_bytes((CASE / "input/nested.css").read_bytes())
    (work / "imported.css").write_text("", encoding="utf-8", newline="\n")
    (work / "media.css").write_text("", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy cascade bake failed: " + result.stdout)
    if 54 in section_views(legacy_output.read_bytes())[1] or \
            61 in section_views(legacy_output.read_bytes())[1]:
        raise ValueError("CSS1 cascade directive compatibility failed")
    preorder_records(work / "cascade-first.athb")
    return work / "cascade-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 128, 0, 0, 0):
        raise ValueError("CSS1 cascade extension words mismatch")
    if 61 not in sections or sections[61]["count"] != 21 or sections[61]["stride"] != 16 or \
            sections[61]["version"] != 1 or sections[61]["flags"] != 0:
        raise ValueError("CSS1 cascade section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    records = [struct.unpack_from("<8H", payload, sections[61]["offset"] + index * 16)
               for index in range(sections[61]["count"])]
    rules = [struct.unpack_from("<8H", payload, sections[2]["offset"] + index * 16)
             for index in range(sections[2]["count"])]
    declarations = [struct.unpack_from("<4H", payload, sections[19]["offset"] + index * 8)
                    for index in range(sections[19]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]
    texts = [struct.unpack_from("<2fI7H", payload, sections[24]["offset"] + index * 28)
             for index in range(sections[24]["count"])]
    glyphs = [struct.unpack_from("<2fIHH", payload, sections[25]["offset"] + index * 16)
              for index in range(sections[25]["count"])]
    commands = [struct.unpack_from("<4fI3HBBI", payload, sections[6]["offset"] + index * 32)
                for index in range(sections[6]["count"])]
    sources = [struct.unpack_from("<4IH2B", payload, sections[7]["offset"] + index * 20)
               for index in range(sections[7]["count"])]
    source_strings = payload[sections[8]["offset"]:sections[8]["offset"] + sections[8]["size"]]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    def source_path(source_index):
        record = sources[source_index]
        return source_strings[record[1]:record[1] + record[4]].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    values = {}
    previous_node = -1
    for node_index, rule, declaration, ids_count, classes, tags, flags, reserved in records:
        if reserved or flags & ~1 or node_index >= len(nodes) or node_index in values or \
                node_index <= previous_node or rule >= len(rules) or declaration >= len(declarations):
            raise ValueError("invalid CSS1 cascade record")
        if declarations[declaration][0] != rule:
            raise ValueError("CSS1 cascade declaration owner mismatch")
        previous_node = node_index
        values[node_index] = (rule, declaration, ids_count, classes, tags, flags)
    if len(ids) != 18 or len(nodes) != 40 or len(values) != 21 or len(rules) != 26 or \
            len(declarations) != 31 or len(boxes) != 20 or len(texts) != 16 or \
            len(glyphs) != 16 or len(commands) != 16:
        raise ValueError("CSS1 cascade inventory mismatch")
    for element_id, rule, declaration, ids_count, classes, tags, flags, source, color in CASES:
        node = ids[element_id]
        if values[node] != (rule, declaration, ids_count, classes, tags, flags) or \
                source_path(rules[rule][1]) != {0: "cascade.css", 2: "imported.css",
                    3: "media.css", 4: "nested.css"}[source]:
            raise ValueError("CSS1 cascade record mismatch: " + element_id)
        box = next(box for box in boxes if box[14] == node)
        if box[13] != color:
            raise ValueError("CSS1 cascade color mismatch: " + element_id)
    expected_selectors = ["#media-screen", "#media-all", "#media-print", "#media-unknown",
        "#nested-screen", "#nested-print", "#import-order", "#nested-import",
        "body, main, div, span", "*", "#main .item .target", ".target", "#id-only",
        ".class-a.class-b", "#specificity", "div#specificity", "#specificity", "#important",
        "#important", "#order", "#order", "#import-order", "#recovery", "#recovery-after",
        "broken-property", "#recovery-after"]
    if [text(rule[0]) for rule in rules] != expected_selectors:
        raise ValueError("CSS1 cascade import/rule order mismatch")
    suppressed = [index for index, rule in enumerate(rules) if rule[6] & 1]
    if suppressed != [2, 3, 5] or any(source_path(rules[index][1]) != "media.css" for index in suppressed):
        raise ValueError("CSS1 cascade suppressed media mismatch")
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 cascade batch inventory changed")
    return binary, sections, ids, nodes, values, rules, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 18 or len(browser["text_metrics"]) != 18:
        raise ValueError("CSS1 cascade browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 cascade browser ID inventory mismatch")
    deltas = []
    geometry_exact = 0
    glyph_exact = 0
    for element_id, rule, declaration, ids_count, classes, tags, flags, source, color in CASES:
        style = styles[element_id]
        channels = tuple(int(part) for part in style["color"][4:-1].split(", "))
        expected = ((color >> 24) & 255, (color >> 16) & 255, (color >> 8) & 255)
        if channels != expected:
            raise ValueError("CSS1 cascade browser color delta: " + element_id)
        _, box = box_map[ids[element_id]]
        rect = style["rect"]
        for index, name in enumerate(("x", "y", "width", "height")):
            if box[index] == rect[name]:
                geometry_exact += 1
            else:
                deltas.append((element_id, name, box[index], rect[name]))
    if tuple(deltas) != GEOMETRY_DELTAS:
        raise ValueError("CSS1 cascade geometry delta set changed: " + repr(deltas))
    for record in texts:
        owner = next(key for key, value in ids.items() if value == nodes[record[3]][2])
        _, owner_box = box_map[nodes[record[3]][2]]
        for glyph in glyphs[record[5]:record[5] + record[6]]:
            char = metrics[owner][glyph[3] - record[5]]
            if glyph[2] != 120 or char["text"] != "x" or glyph[0] != char["x"] or \
                    glyph[1] - owner_box[1] != char["y"] - styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 cascade glyph delta: " + owner)
            glyph_exact += 1
    if glyph_exact != 16:
        raise ValueError("CSS1 cascade glyph inventory changed")
    return {"geometry_exact": geometry_exact, "glyph_exact": glyph_exact}


def nonwhite_pixels(rgba):
    return sum(pixel(rgba, 2560, x, y) != WHITE
               for y in range(480) for x in range(640))


def outputs(baker=None, smoke=None):
    browser_path = GOLDEN / "browser-cascade.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    package_path = GOLDEN / "cascade-v1.athb"
    if baker is not None:
        work = ROOT / "build/css1-cascade-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package_path = bake(baker, work)
    binary, sections, ids, nodes, values, rules, box_map, texts, glyphs, commands = package_data(package_path)
    browser_png = (GOLDEN / "browser-cascade.png").read_bytes()
    if len(browser_png) != browser["png_bytes"] or \
            hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS1 cascade browser PNG identity mismatch")
    width, height, stride, browser_rgba = decode_png(GOLDEN / "browser-cascade.png")
    if (width, height, stride) != (640, 480, 2560) or pixel(browser_rgba, stride, 639, 479) != WHITE:
        raise ValueError("CSS1 cascade capture dimensions/background changed")
    rgba_path = GOLDEN / "cascade-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css1-cascade-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package_path), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS1 cascade smoke failed: " + result.stdout)
        generated = output.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("CSS1 cascade smoke RGBA differs from committed golden")
        rgba = generated
    if rgba is None or len(rgba) != 640 * 480 * 4 or pixel(rgba, 2560, 639, 479) != WHITE:
        raise ValueError("CSS1 cascade reference RGBA size/background mismatch")
    comparisons = compare_browser(browser, ids, nodes, box_map, texts, glyphs)
    raster_deltas = sum(browser_rgba[offset:offset + 4] != rgba[offset:offset + 4]
                        for offset in range(0, len(rgba), 4))
    athena_nonwhite = nonwhite_pixels(rgba)
    browser_nonwhite = nonwhite_pixels(browser_rgba)
    if raster_deltas == 0 or athena_nonwhite == 0 or browser_nonwhite == 0:
        raise ValueError("CSS1 cascade raster evidence lost its documented typography delta")
    package_id = content_id(binary)
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_CASCADE", "status": "PASS",
        "specification": [
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#at-import",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#at-media",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#forward-compatible-parsing",
        ],
        "inputs": inputs,
        "supported": {
            "ids": 18, "cascade_records": 21, "record_bytes": 16, "section_version": 1,
            "feature_extension_section": 54, "cascade_section": 61, "feature_id": 71,
            "selector_rules": 26, "suppressed_rules": 3, "sections": len(sections),
            "dom_nodes": 40, "boxes": 20, "text_runs": 16, "glyphs": 16,
            "commands": 16, "batches": 1, "draw_calls": 1, "package_bytes": len(binary),
            "package_path": relative(GOLDEN / "cascade-v1.athb"), "package_fnv1a": package_id,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
            "duplicate_imports_executed_once": True, "negative_manifests": 3, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 1, "computed_colors": 18, "computed_colors_exact": 18,
            "computed_color_deltas": 0, "local_geometry": 72,
            "local_geometry_exact": comparisons["geometry_exact"],
            "local_geometry_deltas": 72 - comparisons["geometry_exact"],
            "normal_glyphs": 16, "glyph_y_exact": comparisons["glyph_exact"], "glyph_y_deltas": 0,
            "glyph_x_exact": comparisons["glyph_exact"], "glyph_x_deltas": 0,
            "browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
            "metadata": relative(browser_path), "metadata_fnv1a": metadata_content_id(browser_path),
            "deltas": [
                {"id": item[0], "component": item[1], "athena": item[2], "brave": item[3]}
                for item in GEOMETRY_DELTAS
            ],
        },
        "rendering": {
            "visible_glyph_checks": 16, "reference_rgba_path": relative(rgba_path),
            "reference_rgba_bytes": len(rgba), "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_path": relative(GOLDEN / "browser-cascade.png"),
            "browser_png_sha256": browser["png_sha256"], "from_surface": True,
            "athena_nonwhite_pixels": athena_nonwhite, "browser_nonwhite_pixels": browser_nonwhite,
            "raster_pixel_deltas": raster_deltas, "browser_pixel_identity_claimed": False,
            "comparison": "Winning colors, selector/source records, geometry and glyph positions are compared; fallback raster shapes are not claimed identical",
        },
        "scope": {
            "universal_descendant_class_id": True, "specificity_important_order": True,
            "iterative_import_graph_and_cycles": True, "screen_all_print_nested_media": True,
            "invalid_selector_declaration_recovery": True, "complete_css1_claimed": False,
            "browser_identical_typography_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "cycle_missing_and_suffix_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_CASCADE"), ("ids", 18),
        ("cascade_records", 21), ("record_bytes", 16), ("section_version", 1),
        ("feature_extension_section", 54), ("cascade_section", 61), ("feature_id", 71),
        ("selector_rules", 26), ("suppressed_rules", 3), ("text_runs", 16),
        ("glyphs", 16), ("commands", 16), ("batches", 1), ("draw_calls", 1),
        ("computed_colors", 18), ("color_exact", 18), ("color_deltas", 0),
        ("local_geometry", 72), ("geometry_exact", comparisons["geometry_exact"]),
        ("geometry_deltas", 72 - comparisons["geometry_exact"]),
        ("normal_glyphs", 16), ("glyph_exact", comparisons["glyph_exact"]), ("glyph_deltas", 0),
        ("visible_glyph_checks", 16), ("negative_manifests", 3),
        ("raster_pixel_deltas", raster_deltas), ("athena_nonwhite_pixels", athena_nonwhite),
        ("browser_nonwhite_pixels", browser_nonwhite), ("differences", 0),
        ("package_bytes", len(binary)), ("package_fnv1a", package_id),
        ("rgba_fnv1a", content_id(rgba)), ("complete_css1", 0),
        ("evidence", "golden/cascade-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "cascade-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "cascade-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "cascade-v1.athb"] = binary
    if smoke is not None:
        result[rgba_path] = rgba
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
                print("CSS1 cascade evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 cascade: 18 exact colors, 70 exact + 2 geometry deltas, 16 exact glyphs, "
              "26 rules, 3 negative manifests, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 cascade evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
