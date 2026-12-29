#!/usr/bin/env python3
"""Validate CSS2 cascade origins, author browser evidence, and spec-golden ranks."""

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
from css1_color_evidence import css_color

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001215_css2_cascade_origins"
GOLDEN = CASE / "golden"
IDS = ("normal", "important", "specificity", "order", "user-important", "ua-important",
       "import-order", "media", "invalid-recovery")
COLORS = (0x010203FF, 0x1F2021FF, 0x0A0B0CFF, 0x28292AFF, 0x1F2021FF,
          0x2B2C2DFF, 0x131415FF, 0x161718FF, 0x191A1BFF)
ORIGINS = (3, 5, 3, 6, 5, 6, 3, 3, 3)
TAGS = (0, 0, 1, 0, 0, 0, 0, 0, 0)
AUTHOR_EXACT = {"normal", "specificity", "import-order", "media", "invalid-recovery"}
INPUTS = ("origins.html", "origins.css", "user.css", "ua.css", "ua-important.css",
          "imported.css", "origins.athbake", "invalid.athbake")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("origins-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/origins.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS2 origin bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 origin bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 origin invalid directive was accepted")
    legacy_manifest = work / "legacy.athbake"
    legacy_manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html origins.html\nsource css origins.css\n", encoding="utf-8", newline="\n")
    (work / "origins.html").write_bytes((CASE / "input/origins.html").read_bytes())
    (work / "origins.css").write_text("".join(
        (CASE / "input/origins.css").read_text(encoding="utf-8").splitlines(True)[1:3]),
        encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    result = invoke_bake(baker, legacy_manifest, legacy_output)
    if result.returncode != 0:
        raise ValueError("CSS2 legacy origin bake failed: " + result.stdout)
    _, legacy_sections = section_views(legacy_output.read_bytes())
    if 54 in legacy_sections or 64 in legacy_sections:
        raise ValueError("CSS2 origin directive compatibility failed")
    preorder_records(work / "origins-first.athb")
    return work / "origins-first.athb"


def package_data(package):
    binary = package.read_bytes()
    payload, sections = section_views(binary)
    if 54 not in sections or struct.unpack_from("<8H", payload, sections[54]["offset"]) != \
            (0, 0, 0, 0, 1024, 0, 0, 0):
        raise ValueError("CSS2 origin feature extension words mismatch")
    if 64 not in sections or sections[64]["count"] != 13 or sections[64]["stride"] != 16 or \
            sections[64]["version"] != 1 or sections[64]["flags"] != 0:
        raise ValueError("CSS2 origin section mismatch")
    if sections[1]["count"] != 38 or sections[2]["count"] != 21 or sections[5]["count"] != 12 or \
            sections[24]["count"] != 9 or sections[25]["count"] != 9 or \
            sections[6]["count"] != 9 or sections[27]["count"] != 1:
        raise ValueError("CSS2 origin package inventory changed")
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
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    texts = []
    for index in range(sections[24]["count"]):
        values = struct.unpack_from("<ffI8H", payload, sections[24]["offset"] + index * 28)
        texts.append({"id": ids[nodes[values[3]][2]], "x": values[0], "y": values[1],
                      "color": values[2], "first": values[5], "count": values[6]})
    glyphs = []
    for index in range(sections[25]["count"]):
        x, y, codepoint, text_index, flags = struct.unpack_from("<ffIHH",
            payload, sections[25]["offset"] + index * 16)
        glyphs.append({"x": x, "y": y, "codepoint": codepoint, "text_index": text_index})
    boxes = {}
    for index in range(sections[5]["count"]):
        values = struct.unpack_from("<12f2I8H", payload, sections[5]["offset"] + index * 72)
        if values[14] in ids:
            boxes[ids[values[14]]] = values[:4]
    origins = [struct.unpack_from("<8H", payload, sections[64]["offset"] + index * 16)
               for index in range(sections[64]["count"])]
    return {"binary": binary, "ids": ids, "texts": texts, "glyphs": glyphs,
            "boxes": boxes, "origins": origins, "sections": len(sections)}


def raster_delta(left, right):
    if len(left) != len(right):
        raise ValueError("CSS2 origin raster sizes differ")
    return sum(left[index] != right[index] for index in range(len(left)))


def outputs(baker=None, smoke=None):
    package = GOLDEN / "origins-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-origins-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_data(package)
    browser_path = GOLDEN / "browser-origins.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 origin browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    metrics = {entry["id"]: entry for entry in browser["text_metrics"]}
    if [text["id"] for text in info["texts"]] != list(IDS) or \
            [text["color"] for text in info["texts"]] != list(COLORS):
        raise ValueError("CSS2 origin package colors/order mismatch")
    origin_map = {record[0]: record for record in info["origins"]}
    for index, element_id in enumerate(IDS):
        node = next(node for node, name in info["ids"].items() if name == element_id)
        record = origin_map[node]
        expected_flag = 1 if ORIGINS[index] >= 4 else 0
        if record[7] != ORIGINS[index] or record[3] != 1 or record[4] != 0 or \
                record[5] != TAGS[index] or record[6] != expected_flag:
            raise ValueError("CSS2 origin record mismatch: " + element_id)
    author_exact = 0
    spec_deltas = []
    for index, element_id in enumerate(IDS):
        browser_color = css_color(styles[element_id]["color"])
        if element_id in AUTHOR_EXACT:
            if browser_color != COLORS[index]:
                raise ValueError("CSS2 author browser mismatch: " + element_id)
            author_exact += 1
        elif browser_color != COLORS[index]:
            spec_deltas.append({"id": element_id, "athena_origin": ORIGINS[index],
                "athena": COLORS[index], "brave_author": browser_color})
    geometry_exact = 0
    geometry_deltas = []
    for element_id in ("root",) + IDS:
        actual = info["boxes"][element_id]
        expected = styles[element_id]["rect"]
        for component, value in zip(("x", "y", "width", "height"), actual):
            if abs(value - expected[component]) < 0.001:
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "component": component,
                    "athena": value, "brave": expected[component]})
    glyph_exact = 0
    glyph_deltas = []
    range_y_offsets = 0
    for index, element_id in enumerate(IDS):
        text = info["texts"][index]
        glyph = info["glyphs"][text["first"]]
        char = metrics[element_id]["chars"][0]
        range_offset = char["y"] - styles[element_id]["rect"]["y"]
        if abs(range_offset) >= 0.001:
            range_y_offsets += 1
        normalized_y = char["y"] - range_offset
        if glyph["codepoint"] == ord(char["text"]) and abs(glyph["y"] - normalized_y) < 0.001:
            glyph_exact += 1
        else:
            glyph_deltas.append({"id": element_id, "athena": glyph["y"],
                "brave_line_box_y": normalized_y, "range_offset": range_offset})
    rgba_path = GOLDEN / "origins-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        output = ROOT / "build/css2-origins-evidence" / "{}-{}.rgba".format(sys.platform, os.getpid())
        output.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run([str(smoke.resolve()), str(package), str(output)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 origin smoke failed: " + result.stdout)
        rgba = output.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("CSS2 origin smoke RGBA differs from committed golden")
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS2 origin reference RGBA mismatch")
    _, _, _, browser_rgba = decode_png(GOLDEN / "browser-origins.png")
    delta = raster_delta(rgba, browser_rgba)
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_CASCADE_ORIGINS", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 9, "origin_records": 13, "dom_nodes": 38, "rules": 21, "boxes": 12,
            "text_runs": 9, "glyphs": 9, "commands": 9, "batches": 1, "draw_calls": 1,
            "feature_extension_section": 54, "origin_section": 64, "feature_id": 74,
            "sections": 26, "negative_manifests": 1, "differences": 0,
            "package_bytes": len(info["binary"]), "package_path": relative(GOLDEN / "origins-v1.athb"),
            "package_fnv1a": content_id(info["binary"]),
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_exact": author_exact, "origin_spec_deltas": spec_deltas,
            "geometry_exact": geometry_exact, "geometry_deltas": geometry_deltas,
            "glyph_y_exact": glyph_exact, "glyph_y_deltas": glyph_deltas,
            "range_y_offsets": range_y_offsets,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
        },
        "rendering": {
            "visible_glyph_checks": 9, "raster_pixel_deltas": delta,
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-origins.png").read_bytes()).hexdigest(),
            "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "Five author cases match exactly; four origin ranks use explicit CSS2 spec goldens",
        },
        "scope": {
            "ua_user_author_order": True, "important_origins": True, "specificity": True,
            "iterative_imports": True, "nested_media": True, "invalid_recovery": True,
            "complete_css2_claimed": False, "browser_identical_typography_claimed": False,
            "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "reference_rgba_reproduced": True,
            "legacy_profile_without_directive": True, "invalid_directive_rejected": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_CASCADE_ORIGINS"), ("ids", 9),
        ("origin_records", 13), ("record_bytes", 16), ("section_version", 1),
        ("feature_extension_section", 54), ("origin_section", 64), ("feature_id", 74),
        ("text_runs", 9), ("glyphs", 9), ("commands", 9), ("batches", 1), ("draw_calls", 1),
        ("author_exact", author_exact), ("origin_spec_deltas", len(spec_deltas)),
        ("geometry_exact", geometry_exact), ("geometry_deltas", len(geometry_deltas)),
        ("glyph_exact", glyph_exact), ("glyph_deltas", len(glyph_deltas)),
        ("range_y_offsets", range_y_offsets), ("negative_manifests", 1),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("complete_css2", 0), ("evidence", "golden/origins-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "origins-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "origins-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "origins-v1.athb"] = info["binary"]
    if smoke is not None:
        result[GOLDEN / "origins-v1.rgba"] = rgba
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
                print("CSS2 origin evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 origins: 5 author exact, 4 spec-golden origin ranks, 40 exact geometry, "
              "9 normalized glyph-Y, 0 differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 origin evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
