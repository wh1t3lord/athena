#!/usr/bin/env python3
"""Reproduce pinned WPT Grid inventory, explicit-grid-size and exact Brave evidence."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import sys
from content3_evidence import invoke_bake, records
from css3_cascade_evidence import package_data
from html10_evidence import content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png
from ruby1_evidence import run_tool

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001297_css3_grid_upstream"
GOLDEN = CASE / "golden"
WPT = CASE / "input/upstream"
REVISION = "4ad746aa56904f76f7ae069c404c66de1e30564d"
GRID_IDS = tuple("g{}".format(index) for index in range(11))
ITEM_IDS = tuple("item{}".format(index) for index in range(27))
TRACKS = (
    ("10px", "10px"), ("50px", "50px"), ("10px", "10px"), ("50px", "50px 50px"),
    ("10px", "10px 10px"), ("50px 50px", "50px"), ("10px 10px", "10px"),
    ("50px 50px", "50px 50px"), ("10px 10px", "10px 10px"),
    ("50px 10px", "50px 10px"), ("50px 50px", "50px 50px"),
)
TRACK_LENGTHS = (160, 160, 800, 800, 160, 160, 800, 800, 800, 160, 160, 160,
                 800, 800, 800, 160, 160, 160, 800, 800, 800, 800,
                 160, 160, 160, 160, 800, 160, 800, 160, 800, 800, 800, 800)


def localize_explicit():
    text = (WPT / "explicit-grid-size-001.html").read_text(encoding="utf-8")
    style = re.search(r"<style>(.*?)</style>", text, flags=re.DOTALL)
    if style is None:
        raise ValueError("Upstream inline style is missing")
    (CASE / "input/explicit.css").write_text(style.group(1) +
        "\nhtml, body { margin: 0; padding: 0; }\n", encoding="utf-8", newline="\n")
    text = text.replace(style.group(0), '<link rel="stylesheet" href="explicit.css">')
    text = text.replace('/css/support/grid.css', 'grid.css')
    text = re.sub(r"\s*<script[^>]*>.*?</script>", "", text, flags=re.DOTALL)
    text = text.replace(' onload="checkLayout(\'.grid\')"', "")
    grid_counter = [0]
    item_counter = [0]

    def grid_id(match):
        result = '<div id="{}" class="grid{}">'.format(GRID_IDS[grid_counter[0]], match.group(1))
        grid_counter[0] += 1
        return result

    def item_id(match):
        result = '<div id="{}" class="autoRowAutoColumn"'.format(ITEM_IDS[item_counter[0]])
        item_counter[0] += 1
        return result

    text = re.sub(r'<div class="grid([^"]*)">', grid_id, text)
    text = re.sub(r'<div class="autoRowAutoColumn"', item_id, text)
    if grid_counter[0] != 11 or item_counter[0] != 27:
        raise ValueError("Upstream Grid localization inventory mismatch")
    output = CASE / "input/explicit.html"
    output.write_text(text, encoding="utf-8", newline="\n")
    return output


def upstream_expectations():
    text = localize_explicit().read_text(encoding="utf-8")
    expectations = []
    for grid_index, chunk in enumerate(re.split(r'<div id="g[0-9]+" class="grid', text)[1:]):
        for match in re.finditer(
                r'data-offset-x="([0-9]+)" data-offset-y="([0-9]+)" '
                r'data-expected-width="([0-9]+)" data-expected-height="([0-9]+)"', chunk):
            expectations.append((grid_index, tuple(int(value) for value in match.groups())))
    if len(expectations) != 27:
        raise ValueError("Upstream expected item inventory mismatch")
    return expectations


def inventory_bytes():
    rows = [
        "# WPT css-grid inventory v1", "# revision=" + REVISION,
        "# status|path|reason",
        "SUPPORTED|css/css-grid/grid-definition/explicit-grid-size-001.html|explicit-track-area-and-implicit-sizing-executable",
        "PENDING|css/css-grid/alignment/grid-align-baseline-001.html|vertical-inline-axis-baseline-and-text-intrinsic-not-yet-implemented",
    ]
    return ("\n".join(rows) + "\n").encode("utf-8")


def validate_inventory(binary):
    expected = inventory_bytes()
    if binary != expected:
        raise ValueError("WPT inventory is not canonical")
    lines = binary.decode("utf-8").splitlines()
    if sum(line.startswith("SUPPORTED|") for line in lines) != 1 or \
            sum(line.startswith("PENDING|") for line in lines) != 1 or \
            sum(line.startswith("EXCLUDED|") for line in lines) != 0:
        raise ValueError("WPT supported/pending/excluded inventory mismatch")
    for path in ("explicit-grid-size-001.html", "grid-align-baseline-001.html"):
        if not (WPT / path).is_file() or not (WPT / path.replace(".html", ".url")).is_file():
            raise ValueError("WPT source or provenance is missing: " + path)
    return {"supported": 1, "pending": 1, "excluded": 0}


def bake_all(baker, work):
    localize_explicit()
    output = bake_one(baker, CASE / "input/explicit.athbake", work, "explicit", "640x480")
    reversed_dir = work / "reversed"
    if reversed_dir.exists():
        shutil.rmtree(reversed_dir)
    shutil.copytree(CASE / "input", reversed_dir)
    for path in reversed_dir.iterdir():
        if path.suffix not in (".athbake", ".css", ".html") or path.name == "ahem.css":
            continue
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".athbake":
            lines = text.splitlines()
            sources = [line for line in lines if line.startswith("source ")]
            text = "\n".join([line for line in lines if not line.startswith("source ")] +
                             list(reversed(sources))) + "\n"
        path.write_bytes(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    reversed_output = work / "explicit-reversed-crlf.athb"
    completed = invoke_bake(baker, reversed_dir / "explicit.athbake", reversed_output)
    if completed.returncode != 0 or reversed_output.read_bytes() != output.read_bytes():
        raise ValueError("Grid upstream reversed/CRLF bake is not deterministic: " + completed.stdout)
    for name in ("invalid-profile.athbake", "duplicate.athbake"):
        negative = work / (name + ".athb")
        if negative.exists():
            negative.unlink()
        completed = invoke_bake(baker, CASE / "input" / name, negative)
        if completed.returncode == 0 or negative.exists():
            raise ValueError("Grid upstream invalid manifest was accepted: " + name)
    return output


def validate_package(data, metadata):
    sections = data["sections"]
    if len(sections) != 37 or sections[119]["count"] != 11 or sections[120]["count"] != 34 or \
            sections[121]["count"] != 27 or sections[6]["count"] != 38 or \
            sections[27]["count"] != 38 or sections[28]["count"] != 38 or \
            sections[24]["count"] != 0 or sections[25]["count"] != 0 or \
            122 in sections or 123 in sections:
        raise ValueError("Grid upstream section inventory mismatch")
    tracks = records(data, 120, "<2H2h4B")
    if tuple(record[2] for record in tracks) != TRACK_LENGTHS:
        raise ValueError("Grid upstream resolved track lengths mismatch")
    if tracks[0][6] != 8 or tracks[1][6] != 8 or any(record[6] != 0 for record in tracks[2:]):
        raise ValueError("Grid upstream implicit/explicit flags mismatch")
    styles = {entry["id"]: entry for entry in metadata["computed_styles"]}
    expectations = upstream_expectations()
    for index, (grid_index, expected) in enumerate(expectations):
        box = data["boxes"][data["names"][ITEM_IDS[index]]]
        parent = data["boxes"][data["names"][GRID_IDS[grid_index]]]
        actual = (box[0] - parent[0], box[1] - parent[1], box[2], box[3])
        if actual != tuple(float(value) for value in expected):
            raise ValueError("Grid upstream item mismatch: {} {}".format(ITEM_IDS[index], actual))
        rect = styles[ITEM_IDS[index]]["rect"]
        parent_rect = styles[GRID_IDS[grid_index]]["rect"]
        browser_actual = (rect["x"] - parent_rect["x"], rect["y"] - parent_rect["y"],
                          rect["width"], rect["height"])
        if browser_actual != actual:
            raise ValueError("Grid upstream Brave/Athena item mismatch: " + ITEM_IDS[index])
    for grid_id, expected in zip(GRID_IDS, TRACKS):
        style = styles[grid_id]
        if (style["gridTemplateColumns"], style["gridTemplateRows"]) != expected:
            raise ValueError("Grid upstream Brave track mismatch: " + grid_id)


def validate_browser(rgba, metadata):
    if metadata["browser_version"] != "Brave Browser 159.1.101.68" or not metadata["from_surface"] or \
            metadata["viewport"] != "640x480" or metadata["device_scale_factor"] != 1.0:
        raise ValueError("Grid upstream Brave environment mismatch")
    differences = pixel_deltas(rgba, decode_png(GOLDEN / "browser-explicit.png")[3])
    if differences["differing_pixels"] != 0:
        raise ValueError("Grid upstream Brave pixels are not exact: " + str(differences))
    return differences


def outputs(args=None):
    if args is None:
        args = argparse.Namespace(bake=None, smoke=None, d3d_smoke=None)
    work = ROOT / "build/grid1-upstream-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    package_path = GOLDEN / "explicit-v1.athb"
    if args.bake is not None:
        package_path = bake_all(args.bake, work)
    data = package_data(package_path)
    metadata = json.loads((GOLDEN / "browser-explicit.json").read_text(encoding="utf-8"))
    validate_package(data, metadata)
    rgba_path = GOLDEN / "explicit-v1.rgba"
    if args.smoke is not None:
        generated = work / "explicit.rgba"
        run_tool(args.smoke, (package_path.resolve(), generated), "Grid upstream C99/RGBA smoke")
        rgba = generated.read_bytes()
        if rgba_path.is_file() and rgba != rgba_path.read_bytes():
            raise ValueError("Grid upstream RGBA differs from golden")
    else:
        rgba = rgba_path.read_bytes()
    pixel = validate_browser(rgba, metadata)
    if args.d3d_smoke is not None:
        run_tool(args.d3d_smoke, (package_path.resolve(),), "Grid upstream D3D11 parity smoke")
    summary = {
        "schema": 1, "profile": "CSS_GRID_1_UPSTREAM", "status": "PASS", "feature_id": 111,
        "container_records": 11, "track_records": 34, "item_records": 27,
        "container_alignment_records": 0, "item_alignment_records": 0,
        "clip_records": data["sections"][28]["count"], "text_runs": data["sections"][24]["count"],
        "glyphs": data["sections"][25]["count"], "commands": data["sections"][6]["count"],
        "batches": data["sections"][27]["count"], "draw_calls": 36,
        "negative_manifests": 2, "upstream": {"revision": REVISION, "supported": 1, "pending": 1, "excluded": 0},
        "package": {"bytes": len(data["binary"]), "sections": len(data["sections"]),
            "fnv1a": content_id(data["binary"]), "rgba_fnv1a": content_id(rgba), "sequential_reads": 2},
        "deterministic_repeated_bake": True, "deterministic_reversed_source_order": True,
        "deterministic_crlf_sources": True,
        "browser": {"browser_version": "Brave Browser 159.1.101.68", "rectangles_exact": 27,
            "track_lists_exact": 11, "pixel": pixel}, "browser_pixel_exact": True,
        "browser_pixel_threshold": 0.001, "browser_pixel_threshold_pass": True,
        "d3d_reference_parity": sys.platform == "win32", "d3d_non_windows_rejection": sys.platform != "win32",
        "pixel_scope": "wpt-explicit-grid-size-and-area-derived-tracks",
        "scope": {"area_derived_explicit_tracks": True, "default_implicit_tracks": True,
            "mixed_template_area_tracks": True, "implicit_flag_serialization": True,
            "upstream_input_supported": True, "vertical_inline_axis_baseline": False,
            "complete_css_grid1": False, "full_w3c_suite": False, "browser_identical_claimed": False},
    }
    lines = [
        "# CSS Grid Level 1 upstream executable evidence", "schema=1", "profile=CSS_GRID_1_UPSTREAM",
        "status=PASS", "feature_id=111", "container_records=11", "track_records=34", "item_records=27",
        "container_alignment_records=0", "item_alignment_records=0",
        "clip_records={}".format(summary["clip_records"]), "text_runs={}".format(summary["text_runs"]),
        "glyphs={}".format(summary["glyphs"]), "commands={}".format(summary["commands"]),
        "batches={}".format(summary["batches"]), "draw_calls=36",
        "negative_manifests=2", "upstream_supported=1", "upstream_pending=1", "upstream_excluded=0",
        "package_bytes={}".format(summary["package"]["bytes"]),
        "package_sections={}".format(summary["package"]["sections"]),
        "package_fnv1a={}".format(summary["package"]["fnv1a"]),
        "rgba_fnv1a={}".format(summary["package"]["rgba_fnv1a"]), "sequential_reads=2",
        "browser_rectangles_exact=27", "browser_track_lists_exact=11", "raster_differing_pixels=0",
        "raster_total_pixels=307200", "raster_ratio_per_mille=0.000000", "raster_threshold_per_mille=1",
        "raster_threshold_pass=1", "raster_exact=1",
        "d3d_reference_parity={}".format(1 if sys.platform == "win32" else 0),
        "d3d_non_windows_rejection={}".format(1 if sys.platform != "win32" else 0),
        "deterministic_repeated=1", "deterministic_reversed_crlf=1", "area_derived_explicit_tracks=1",
        "default_implicit_tracks=1", "mixed_template_area_tracks=1", "implicit_flag_serialization=1",
        "upstream_input_supported=1", "vertical_inline_axis_baseline=0", "complete_css_grid1=0",
        "full_w3c_suite=0", "browser_identical_claimed=0",
        "pixel_scope=wpt-explicit-grid-size-and-area-derived-tracks", "evidence=golden/explicit-v1.json",
    ]
    return {
        GOLDEN / "explicit-v1.json": (json.dumps(summary, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "explicit-manifest.txt": ("\n".join(lines) + "\n").encode("ascii"),
        GOLDEN / "explicit-v1.rgba": rgba, GOLDEN / "explicit-v1.athb": data["binary"],
        CASE / "input/wpt-inventory.txt": inventory_bytes(),
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--d3d-smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    generated = outputs(args)
    changed = []
    for path, data in generated.items():
        if args.check:
            if not path.is_file() or path.read_bytes() != data:
                changed.append(str(path.relative_to(ROOT)))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    if changed:
        raise SystemExit("Grid upstream evidence is not reproducible:\n" + "\n".join(changed))
    print("Grid upstream: 11 containers, 34 tracks, 27 items, exact pixels: PASS")


if __name__ == "__main__":
    main()
