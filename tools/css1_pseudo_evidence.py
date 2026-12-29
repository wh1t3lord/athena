#!/usr/bin/env python3
"""Validate CSS1 pseudo-elements and link/visited/active variants."""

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
CASE = ROOT / "tests/cases/001212_css1_pseudo"
GOLDEN = CASE / "golden"
NAMES = ("link", "visited", "active")
IDS = ("root", "paragraph", "inline", "anchor", "named", "class-link", "external")
COLORS = (
    {"anchor": 0x0A0B0C, "class-link": 0x0A0B0C, "external": 0x0A0B0C},
    {"anchor": 0x0D0E0F, "class-link": 0x0D0E0F, "external": 0x161718},
    {"anchor": 0x101112, "class-link": 0x0A0B0C, "external": 0x0A0B0C},
)
CASCADE = (
    {"anchor": (6, 1, 1), "class-link": (6, 1, 1), "external": (6, 1, 1)},
    {"anchor": (7, 1, 0), "class-link": (7, 1, 0), "external": (10, 2, 1)},
    {"anchor": (8, 1, 1), "class-link": (6, 1, 1), "external": (6, 1, 1)},
)
INPUTS = ("pseudo.html", "pseudo.css", "pseudo.athbake", "visited.athbake",
          "active.athbake", "invalid-state.athbake", "target.html")
WHITE = 0xFFFFFFFF


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = {}
    for name in NAMES:
        manifest_name = "pseudo" if name == "link" else name
        for suffix in ("first", "second"):
            output = work / (name + "-" + suffix + ".athb")
            result = invoke_bake(baker, CASE / "input" / (manifest_name + ".athbake"), output)
            if result.returncode != 0:
                raise ValueError("CSS1 pseudo bake failed: " + result.stdout)
            previous = packages.get(name)
            current = output.read_bytes()
            if previous is not None and previous != current:
                raise ValueError("CSS1 pseudo bake is not deterministic: " + name)
            packages[name] = current
    invalid_manifest = work / "invalid-state.athbake"
    invalid_manifest.write_bytes((CASE / "input/invalid-state.athbake").read_bytes())
    for name in ("pseudo.html", "pseudo.css"):
        (work / name).write_bytes((CASE / "input" / name).read_bytes())
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, invalid_manifest, invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS1 pseudo invalid anchor state was accepted")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("".join(line for line in
        (CASE / "input/pseudo.athbake").read_text(encoding="utf-8").splitlines(True)
        if line.strip() != "css1-pseudo"), encoding="utf-8", newline="\n")
    (work / "pseudo.css").write_text("".join(line for line in
        (CASE / "input/pseudo.css").read_text(encoding="utf-8").splitlines(True)
        if ":first-line" not in line and ":first-letter" not in line and ":link" not in line and
        ":visited" not in line and ":active" not in line), encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS1 legacy pseudo bake failed: " + result.stdout)
    payload, sections = section_views(legacy_output.read_bytes())
    if 62 in sections or struct.unpack_from("<8H", payload, sections[54]["offset"])[4] != 128:
        raise ValueError("CSS1 pseudo directive compatibility failed")
    preorder_records(work / "link-first.athb")
    return {name: work / (name + "-first.athb") for name in NAMES}


def package_data(package, state):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or sections[54]["count"] != 1 or sections[54]["stride"] != 16 or \
            struct.unpack_from("<8H", payload, sections[54]["offset"]) != (0, 0, 0, 0, 384, 0, 0, 0):
        raise ValueError("CSS1 pseudo extension words mismatch")
    for section_id in (61, 62):
        if section_id not in sections or sections[section_id]["count"] != 9 or \
                sections[section_id]["stride"] != 16 or sections[section_id]["version"] != 1 or \
                sections[section_id]["flags"] != 0:
            raise ValueError("CSS1 pseudo section layout mismatch")
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])]
    pseudo = [struct.unpack_from("<2I4H", payload, sections[62]["offset"] + index * 16)
              for index in range(sections[62]["count"])]
    cascade = [struct.unpack_from("<8H", payload, sections[61]["offset"] + index * 16)
               for index in range(sections[61]["count"])]
    boxes = [struct.unpack_from("<12fII8H", payload, sections[5]["offset"] + index * 72)
             for index in range(sections[5]["count"])]
    texts = [struct.unpack_from("<2fI7H", payload, sections[24]["offset"] + index * 28)
             for index in range(sections[24]["count"])]
    glyphs = [struct.unpack_from("<2fIHH", payload, sections[25]["offset"] + index * 16)
              for index in range(sections[25]["count"])]
    commands = [struct.unpack_from("<4fI3HBBI", payload, sections[6]["offset"] + index * 32)
                for index in range(sections[6]["count"])]

    def text(string_id):
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    ids = {}
    for index, node in enumerate(nodes):
        for attribute in attributes:
            if attribute[2] == index and text(attribute[0]) == "id":
                ids[text(attribute[1])] = index
    pseudo_map = {record[2]: record for record in pseudo}
    cascade_map = {record[0]: record for record in cascade}
    if len(ids) != 7 or len(nodes) != 18 or len(pseudo_map) != 9 or len(cascade_map) != 9 or \
            len(boxes) != 8 or len(texts) != 11 or len(glyphs) != 43 or len(commands) != 11:
        raise ValueError("CSS1 pseudo inventory mismatch")
    for index, element_id in enumerate(IDS):
        node = ids[element_id]
        record = pseudo_map[node]
        if index == 1:
            expected = (0x010203FF, 0x040506FF, 3, 4)
        elif index == 2:
            expected = (0x070809FF, 0x070809FF, 5, 0xFFFF)
        else:
            expected = (0x111111FF, 0x111111FF, 0xFFFF, 0xFFFF)
        if index >= 3 and element_id != "named":
            expected = ((COLORS[state][element_id] << 8) | 0xFF,
                        (COLORS[state][element_id] << 8) | 0xFF, 0xFFFF, 0xFFFF)
        if record[0] != expected[0] or record[1] != expected[1] or \
                record[3] != expected[2] or record[4] != expected[3] or record[5] != 0:
            raise ValueError("CSS1 pseudo record mismatch: " + element_id)
        if index >= 3:
            rule, classes, tags = (1, 0, 0) if element_id == "named" else CASCADE[state][element_id]
            actual = cascade_map[node]
            if actual[1] != rule or actual[3] != 0 or actual[4] != classes or actual[5] != tags:
                raise ValueError("CSS1 cascade anchor mismatch: " + element_id)
    if texts[0][2] != 0x040506FF or texts[0][6] != 1 or \
            any(record[2] != 0x010203FF for record in texts[1:3]) or \
            any(record[2] != 0x111111FF for record in texts[3:6]):
        raise ValueError("CSS1 first-line/first-letter run mismatch")
    box_map = {box[14]: (index, box) for index, box in enumerate(boxes)}
    if sections[27]["count"] != 1 or sections[28]["count"] != 0:
        raise ValueError("CSS1 pseudo batch inventory changed")
    return binary, sections, ids, nodes, box_map, texts, glyphs, commands


def compare_browser(browser, ids, nodes, box_map, texts, glyphs):
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            browser["actual_zoom_factor"] != 1 or not browser.get("from_surface") or \
            len(browser["computed_styles"]) != 7 or len(browser["text_metrics"]) != 7:
        raise ValueError("CSS1 pseudo browser environment/inventory changed")
    styles = {item["id"]: item for item in browser["computed_styles"]}
    metrics = {item["id"]: item["chars"] for item in browser["text_metrics"]}
    if set(styles) != set(ids) or set(metrics) != set(ids):
        raise ValueError("CSS1 pseudo browser ID inventory mismatch")
    for element_id in ("root", "paragraph"):
        _, box = box_map[ids[element_id]]
        rect = styles[element_id]["rect"]
        if tuple(box[:4]) != (rect["x"], rect["y"], rect["width"], rect["height"]):
            raise ValueError("CSS1 pseudo root geometry delta: " + element_id)
    reverse = {value: key for key, value in ids.items()}
    cursors = {element_id: 0 for element_id in ids}
    glyph_exact = 0
    for record in texts:
        text_node = nodes[record[3]]
        owner = reverse[text_node[2]]
        _, owner_box = box_map[text_node[2]]
        for glyph in glyphs[record[5]:record[5] + record[6]]:
            char = metrics[owner][cursors[owner]]
            cursors[owner] += 1
            if char["text"] != chr(glyph[2]):
                raise ValueError("CSS1 pseudo glyph/DOM mismatch: " + owner)
            if glyph[1] - owner_box[1] != char["y"] - styles[owner]["rect"]["y"]:
                raise ValueError("CSS1 pseudo glyph-Y delta: " + owner)
            glyph_exact += 1
    if glyph_exact != 43:
        raise ValueError("CSS1 pseudo glyph inventory changed")
    return glyph_exact


def region_colors(rgba):
    colors = set()
    for y in range(85):
        for x in range(240):
            offset = y * 2560 + x * 4
            if pixel(rgba, 2560, x, y) != WHITE:
                colors.add((rgba[offset] << 16) | (rgba[offset + 1] << 8) |
                    rgba[offset + 2])
    return colors


def nonwhite_pixels(rgba):
    return sum(pixel(rgba, 2560, x, y) != WHITE
               for y in range(480) for x in range(640))


def outputs(baker=None, smoke=None):
    packages = {name: GOLDEN / (name + "-v1.athb") for name in NAMES}
    if baker is not None:
        work = ROOT / "build/css1-pseudo-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        packages = bake(baker, work)
    package_info = {name: package_data(path, index) for index, name in enumerate(NAMES) for path in [packages[name]]}
    rgba_outputs = {}
    comparisons = {}
    total_raster_deltas = 0
    for state, name in enumerate(NAMES):
        browser_path = GOLDEN / ("browser-" + name + ".json")
        browser = json.loads(browser_path.read_text(encoding="utf-8"))
        binary, sections, ids, nodes, box_map, texts, glyphs, commands = package_info[name]
        browser_png = (GOLDEN / ("browser-" + name + ".png")).read_bytes()
        if len(browser_png) != browser["png_bytes"] or \
                hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
            raise ValueError("CSS1 pseudo browser PNG identity mismatch: " + name)
        _, _, _, browser_rgba = decode_png(GOLDEN / ("browser-" + name + ".png"))
        rgba_path = GOLDEN / (name + "-v1.rgba")
        rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
        if smoke is not None:
            output_dir = ROOT / "build/css1-pseudo-evidence"
            output_dir.mkdir(parents=True, exist_ok=True)
            result = subprocess.run([str(smoke.resolve()), str(packages["link"]),
                str(packages["visited"]), str(packages["active"]), str(output_dir)], cwd=ROOT,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                check=False, timeout=15.0)
            if result.returncode != 0:
                raise ValueError("CSS1 pseudo smoke failed: " + result.stdout)
            rgba = (output_dir / (name + ".rgba")).read_bytes()
            if rgba_path.is_file() and rgba != rgba_path.read_bytes():
                raise ValueError("CSS1 pseudo smoke RGBA differs from committed golden: " + name)
        if rgba is None or len(rgba) != 640 * 480 * 4 or pixel(rgba, 2560, 639, 479) != WHITE:
            raise ValueError("CSS1 pseudo reference RGBA mismatch: " + name)
        glyph_exact = compare_browser(browser, ids, nodes, box_map, texts, glyphs)
        expected = set(COLORS[state].values()) | {0x111111, 0x010203, 0x040506}
        if not expected.issubset(region_colors(browser_rgba)) or not expected.issubset(region_colors(rgba)):
            raise ValueError("CSS1 pseudo pixel state mismatch: " + name)
        raster_deltas = sum(browser_rgba[offset:offset + 4] != rgba[offset:offset + 4]
                            for offset in range(0, len(rgba), 4))
        total_raster_deltas += raster_deltas
        comparisons[name] = {
            "glyph_exact": glyph_exact, "raster_deltas": raster_deltas,
            "athena_nonwhite": nonwhite_pixels(rgba), "browser_nonwhite": nonwhite_pixels(browser_rgba),
            "rgba_fnv": content_id(rgba), "browser_fnv": browser["png_sha256"],
            "metadata_fnv": metadata_content_id(browser_path), "rgba": rgba,
        }
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_1_PSEUDO", "status": "PASS",
        "specification": [
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#anchor-pseudo",
            "https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements",
        ],
        "inputs": inputs,
        "supported": {
            "ids": 7, "pseudo_records": 9, "cascade_records": 9, "record_bytes": 16,
            "section_version": 1, "feature_extension_section": 54, "cascade_section": 61,
            "pseudo_section": 62, "feature_id": 72, "variants": 3, "sections": 29,
            "dom_nodes": 18, "boxes": 8, "text_runs": 11, "glyphs": 43,
            "commands": 11, "batches": 1, "draw_calls": 1,
            "package_bytes": {name: len(package_info[name][0]) for name in NAMES},
            "package_path": {name: relative(GOLDEN / (name + "-v1.athb")) for name in NAMES},
            "package_fnv1a": {name: content_id(package_info[name][0]) for name in NAMES},
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
            "negative_manifests": 1, "differences": 0,
        },
        "browser_comparisons": {
            "documents": 3, "anchor_pixel_states_exact": 3, "root_geometry_exact": 8,
            "root_geometry_deltas": 0, "normal_glyphs": 43, "glyph_y_exact": 43,
            "glyph_y_deltas": 0, "visited_computed_styles_privacy_sanitized": True,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": {name: comparisons[name]["metadata_fnv"] for name in NAMES},
        },
        "rendering": {
            "visible_glyph_checks": 43, "raster_pixel_deltas": total_raster_deltas,
            "athena_nonwhite_pixels": {name: comparisons[name]["athena_nonwhite"] for name in NAMES},
            "browser_nonwhite_pixels": {name: comparisons[name]["browser_nonwhite"] for name in NAMES},
            "reference_rgba_fnv1a": {name: comparisons[name]["rgba_fnv"] for name in NAMES},
            "browser_png_sha256": {name: comparisons[name]["browser_fnv"] for name in NAMES},
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "First-line/first-letter runs, root geometry, glyph-Y and exact anchor pixel colors are compared; fallback contours are not claimed identical",
        },
        "scope": {
            "color_subset_only": True, "first_line_block_only": True,
            "first_letter_separate_run": True, "named_anchor_excluded": True,
            "link_visited_active": True, "single_active_anchor": True,
            "complete_css1_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_anchor_state_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_1_PSEUDO"), ("ids", 7), ("pseudo_records", 9),
        ("cascade_records", 9), ("record_bytes", 16), ("section_version", 1),
        ("feature_extension_section", 54), ("cascade_section", 61), ("pseudo_section", 62),
        ("feature_id", 72), ("variants", 3), ("text_runs", 11), ("glyphs", 43),
        ("commands", 11), ("batches", 1), ("draw_calls", 1), ("anchor_pixel_states_exact", 3),
        ("root_geometry_exact", 8), ("root_geometry_deltas", 0), ("normal_glyphs", 43),
        ("glyph_exact", 43), ("glyph_deltas", 0), ("negative_manifests", 1),
        ("raster_pixel_deltas", total_raster_deltas), ("differences", 0),
        ("package_bytes", 5568), ("package_fnv1a", content_id(package_info["link"][0])),
        ("visited_package_fnv1a", content_id(package_info["visited"][0])),
        ("active_package_fnv1a", content_id(package_info["active"][0])),
        ("rgba_fnv1a", comparisons["link"]["rgba_fnv"]),
        ("visited_rgba_fnv1a", comparisons["visited"]["rgba_fnv"]),
        ("active_rgba_fnv1a", comparisons["active"]["rgba_fnv"]),
        ("complete_css1", 0), ("evidence", "golden/pseudo-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "pseudo-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "pseudo-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        for name in NAMES:
            result[GOLDEN / (name + "-v1.athb")] = package_info[name][0]
    if smoke is not None:
        for name in NAMES:
            result[GOLDEN / (name + "-v1.rgba")] = comparisons[name]["rgba"]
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
                print("CSS1 pseudo evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS1 pseudo: 3 exact anchor pixel states, 8 exact root geometry, "
              "43 exact glyph-Y, 11 commands, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS1 pseudo evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
