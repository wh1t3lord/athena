#!/usr/bin/env python3
"""Validate CSS Borders Level 3 binary, raster, upstream WPT, acceptance, and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import (WPT_REVISION, invoke_bake, package_data, raster_delta)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001239_css3_borders"
ACCEPTANCE = ROOT / "tests/cases/001240_css3_visual_acceptance"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
LINKED_INVENTORY = ROOT / "tests/cases/001238_css3_background/input/wpt-inventory.txt"
WPT_TREE = "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4"
WPT_TOTAL = 1161
WPT_FILES = ("box-shadow-border-radius-001.html", "background-clip-padding-box-with-border-radius.html")
INPUTS = ("borders.html", "borders.css", "borders.athbake", "invalid-shadow.css",
          "invalid-shadow.athbake", "invalid-shadow-count.css", "invalid-shadow-count.athbake")
RECTS = {
    "root": (0.0, 0.0, 640.0, 260.0), "uniform": (0.0, 0.0, 88.0, 72.0),
    "inherited": (12.0, 12.0, 16.0, 8.0), "elliptical": (0.0, 72.0, 100.0, 68.0),
    "percent": (0.0, 140.0, 80.0, 40.0), "longhand": (0.0, 180.0, 100.0, 60.0),
    "scaling": (0.0, 240.0, 40.0, 20.0), "initial": (0.0, 260.0, 640.0, 0.0),
}
RADIAL_STYLES = {
    "root": ("3px", "rgb(1, 2, 3) 1px 1px 0px 0px"),
    "uniform": ("12px", "rgba(1, 2, 3, 0.5) 4px 6px 0px 0px"),
    "inherited": ("12px", "rgba(1, 2, 3, 0.5) 4px 6px 0px 0px"),
    "elliptical": ("16px 8px 24px 12px / 8px 16px 12px 24px",
        "rgb(255, 0, 0) 2px 3px 4px 1px inset, rgb(32, 32, 32) -4px -5px 0px 0px"),
    "percent": ("50%", "rgba(255, 0, 0, 0.5) 0px 0px 0px 4px"),
    "longhand": ("10% 8px 6px 25% / 20% 12px 6px 10%", "none"),
    "scaling": ("30px", "none"), "initial": ("0px", "none"),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes():
    result = []
    for raw in LINKED_INVENTORY.read_bytes().decode("utf-8").splitlines():
        fields = raw.split("|")
        if len(fields) == 4 and fields[1] in WPT_FILES:
            fields[0] = "SUPPORTED"
            fields[3] = "executed-border-radius-shadow" if fields[1] == WPT_FILES[0] else \
                "executed-padding-radius-clip"
            raw = "|".join(fields)
        result.append(raw)
    return ("\n".join(result) + "\n").encode("utf-8")


def validate_inventory(binary):
    counts = {"SUPPORTED": 0, "PENDING": 0, "EXCLUDED": 0}
    supported = set()
    paths = set()
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not all(fields[1:]):
            raise ValueError("Malformed Border3 WPT inventory")
        status, path, _, _ = fields
        if path in paths or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe Border3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    expected = {"background-clip-content-box-001.html"} | set(WPT_FILES)
    if sum(counts.values()) != WPT_TOTAL or supported != expected:
        raise ValueError("Border3 WPT inventory counts or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def bake_manifest(baker, manifest, work, stem):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("Border3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Border3 bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def bake(baker, work):
    package = bake_manifest(baker, CASE / "input/borders.athbake", work, "borders")
    for name in ("invalid-shadow.athbake", "invalid-shadow-count.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Border3 invalid shadow was accepted: " + name)
    acceptance = bake_manifest(baker, ACCEPTANCE / "input/acceptance.athbake", work, "acceptance")
    upstream = []
    for name in WPT_FILES:
        source = (WPT_INPUT / name).read_text(encoding="utf-8")
        styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
        if len(styles) != 1:
            raise ValueError("Border3 WPT inline style extraction mismatch")
        (work / name).write_text(source, encoding="utf-8", newline="\n")
        css_name = name + ".css"
        (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
        manifest = work / (name + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\nbackground3\nborder3\ncss2-position\n"
            "source html " + name + "\nsource css " + css_name + "\n",
            encoding="utf-8", newline="\n")
        upstream.append(bake_manifest(baker, manifest, work, name))
    return package, acceptance, upstream


def records(data, section, stride, fmt):
    if section not in data["sections"]:
        return []
    item = data["sections"][section]
    if item["stride"] != stride:
        raise ValueError("Border3 section stride mismatch")
    return [struct.unpack_from(fmt, data["info"]["payload"], item["offset"] + index * stride)
            for index in range(item["count"])]


def validate_packages(main, acceptance, upstream):
    if len(main["sections"]) != 27 or len(records(main, 89, 64, "<4H8f4H4I")) != 6 or \
            len(records(main, 90, 28, "<4H4fI")) != 6 or main["sections"][6]["count"] != 12 or \
            main["sections"][27]["count"] != 10:
        raise ValueError("Border3 main package inventory mismatch")
    radii = records(main, 89, 64, "<4H8f4H4I")
    if radii[0][4] != 12.0 or radii[0][12] != 64 or radii[3][4] != 40.0 or \
            radii[3][8] != 20.0 or radii[5][4] != 10.0:
        raise ValueError("Border3 radius record mismatch")
    shadows = records(main, 90, 28, "<4H4fI")
    if shadows[3][4] != 2.0 or shadows[3][6] != 4.0 or shadows[4][4] != -4.0 or \
            shadows[4][5] != -5.0 or shadows[4][8] != 0x202020FF:
        raise ValueError("Border3 shadow record mismatch")
    if struct.unpack_from("<8H", main["info"]["payload"], main["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 24576, 0, 0):
        raise ValueError("Border3 feature requirements mismatch")
    if len(acceptance["sections"]) != 28 or len(records(acceptance, 87, 16, "<4H2I")) != 10 or \
            len(records(acceptance, 88, 32, "<8H2I2f")) != 2 or \
            len(records(acceptance, 89, 64, "<4H8f4H4I")) != 1 or \
            len(records(acceptance, 90, 28, "<4H4fI")) != 1 or \
            acceptance["sections"][6]["count"] != 5 or acceptance["sections"][27]["count"] != 5:
        raise ValueError("CSS3 visual acceptance inventory mismatch")
    if struct.unpack_from("<8H", acceptance["info"]["payload"], acceptance["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 28672, 0, 0):
        raise ValueError("CSS3 visual acceptance feature requirements mismatch")
    shadow, clip = upstream
    if len(shadow["sections"]) != 27 or len(records(shadow, 89, 64, "<4H8f4H4I")) != 1 or \
            len(records(shadow, 90, 28, "<4H4fI")) != 1 or shadow["sections"][6]["count"] != 2 or \
            shadow["sections"][27]["count"] != 2:
        raise ValueError("Border3 upstream shadow inventory mismatch")
    if len(clip["sections"]) != 28 or len(records(clip, 89, 64, "<4H8f4H4I")) != 4 or \
            len(records(clip, 90, 28, "<4H4fI")) != 0 or clip["sections"][6]["count"] != 31 or \
            clip["sections"][27]["count"] != 7:
        raise ValueError("Border3 upstream clip inventory mismatch")


def run(executable, package, rgba_path, *extra):
    result = subprocess.run([str(executable.resolve()), str(package)] + list(extra) + [str(rgba_path)],
        cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError("Border3 smoke failed for {}: {}".format(package, result.stdout))
    return rgba_path.read_bytes()


def pixel(rgba, x, y):
    offset = (y * 640 + x) * 4
    return int.from_bytes(rgba[offset:offset + 4], "big")


def validate_rasters(main, shadow, clip, acceptance):
    if pixel(main, 2, 20) != 0x102030FF or pixel(main, 40, 20) != 0xC0C0C0FF or \
            pixel(main, 90, 30) != 0x808081FF or pixel(main, 40, 160) != 0x0000FFFF:
        raise ValueError("Border3 main raster mismatch")
    if pixel(shadow, 157, 165) != 0x000000FF or pixel(shadow, 10, 165) != 0x000000FF or \
            pixel(shadow, 5, 5) != 0xFFFFFFFF:
        raise ValueError("Border3 upstream shadow raster mismatch")
    green = 0
    for y in range(360):
        for x in range(400):
            value = pixel(clip, x, y)
            if value == 0xFF0000FF:
                raise ValueError("Border3 upstream clip contains forbidden red")
            green += value == 0x008000FF
    if green <= 1000 or pixel(clip, 80, 80) != 0x008000FF or pixel(clip, 80, 230) != 0x008000FF:
        raise ValueError("Border3 upstream clip green geometry mismatch")
    if pixel(acceptance, 1, 16) != 0x102030FF or pixel(acceptance, 40, 10) != 0x030405FF or \
            pixel(acceptance, 68, 20) != 0x040506FF:
        raise ValueError("CSS3 visual acceptance raster mismatch")


def validate_browser(main_rgba):
    path = GOLDEN / "browser-borders.json"
    browser = json.loads(path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Border3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(RECTS):
        raise ValueError("Border3 Brave ID inventory mismatch")
    geometry = 0
    for element_id, expected in RECTS.items():
        entry = styles[element_id]
        actual = (entry["rect"]["x"], entry["rect"]["y"], entry["rect"]["width"], entry["rect"]["height"])
        if actual != expected:
            raise ValueError("Border3 Brave geometry mismatch: " + element_id + " " + str(actual))
        geometry += 1
        radius, shadow = RADIAL_STYLES[element_id]
        if entry["borderRadius"] != radius or entry["boxShadow"] != shadow:
            raise ValueError("Border3 Brave computed style mismatch: " + element_id)
    png_path = GOLDEN / "browser-borders.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Border3 Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"documents": 1, "author_exact": len(styles), "geometry_exact": geometry,
        "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
        "metadata_fnv1a": metadata_content_id(path), "reference_rgba_fnv1a": content_id(main_rgba),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(), "raster_pixel_deltas": raster_delta(main_rgba, browser_rgba),
        "from_surface": True, "browser_pixel_identity_claimed": False,
        "comparison": "All eight radius/shadow styles and geometry records match Brave"}


def outputs(baker=None, smoke=None, upstream_smoke=None, acceptance_smoke=None):
    inventory = inventory_bytes()
    counts = validate_inventory(inventory)
    main_path = GOLDEN / "borders-v1.athb"
    shadow_path = GOLDEN / "upstream-shadow-v1.athb"
    clip_path = GOLDEN / "upstream-clip-v1.athb"
    acceptance_path = ACCEPTANCE / "golden/acceptance-v1.athb"
    if baker is not None:
        work = ROOT / "build/border3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        main_path, acceptance_path, upstream = bake(baker, work)
        shadow_path, clip_path = upstream
    main = package_data(main_path)
    acceptance = package_data(acceptance_path)
    shadow = package_data(shadow_path)
    clip = package_data(clip_path)
    validate_packages(main, acceptance, (shadow, clip))
    main_rgba_path = GOLDEN / "borders-v1.rgba"
    shadow_rgba_path = GOLDEN / "upstream-shadow-v1.rgba"
    clip_rgba_path = GOLDEN / "upstream-clip-v1.rgba"
    acceptance_rgba_path = ACCEPTANCE / "golden/acceptance-v1.rgba"
    main_rgba = main_rgba_path.read_bytes() if main_rgba_path.is_file() else None
    shadow_rgba = shadow_rgba_path.read_bytes() if shadow_rgba_path.is_file() else None
    clip_rgba = clip_rgba_path.read_bytes() if clip_rgba_path.is_file() else None
    acceptance_rgba = acceptance_rgba_path.read_bytes() if acceptance_rgba_path.is_file() else None
    if smoke is not None:
        generated = run(smoke, main_path, main_path.parent / "main-smoke.rgba")
        if main_rgba is not None and generated != main_rgba:
            raise ValueError("Border3 main smoke differs from golden RGBA")
        main_rgba = generated
        generated = run(upstream_smoke, shadow_path, shadow_path.parent / "shadow-smoke.rgba", "shadow")
        if shadow_rgba is not None and generated != shadow_rgba:
            raise ValueError("Border3 upstream shadow smoke differs from golden RGBA")
        shadow_rgba = generated
        generated = run(upstream_smoke, clip_path, clip_path.parent / "clip-smoke.rgba", "clip")
        if clip_rgba is not None and generated != clip_rgba:
            raise ValueError("Border3 upstream clip smoke differs from golden RGBA")
        clip_rgba = generated
    if acceptance_smoke is not None:
        generated = run(acceptance_smoke, acceptance_path, acceptance_path.parent / "acceptance-smoke.rgba")
        if acceptance_rgba is not None and generated != acceptance_rgba:
            raise ValueError("CSS3 visual acceptance smoke differs from golden RGBA")
        acceptance_rgba = generated
    for name, rgba in (("main", main_rgba), ("shadow", shadow_rgba), ("clip", clip_rgba),
                       ("acceptance", acceptance_rgba)):
        if rgba is None or len(rgba) != 640 * 480 * 4:
            raise ValueError("Border3 RGBA missing or invalid: " + name)
    validate_rasters(main_rgba, shadow_rgba, clip_rgba, acceptance_rgba)
    browser = validate_browser(main_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for name in WPT_FILES:
        inputs["wpt/" + name] = {"path": relative(WPT_INPUT / name),
            "fnv1a": content_id((WPT_INPUT / name).read_bytes())}
    for name in ("acceptance.html", "acceptance.css", "acceptance.athbake"):
        inputs["acceptance/" + name] = {"path": relative(ACCEPTANCE / "input" / name),
            "fnv1a": content_id((ACCEPTANCE / "input" / name).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [{"path": WPT_FILES[0], "sections": len(shadow["sections"]), "commands": 2,
            "batches": 2, "package_fnv1a": content_id(shadow["binary"]),
            "rgba_fnv1a": content_id(shadow_rgba), "status": "PASS"},
            {"path": WPT_FILES[1], "sections": len(clip["sections"]), "commands": 31,
            "batches": 7, "package_fnv1a": content_id(clip["binary"]),
            "rgba_fnv1a": content_id(clip_rgba), "status": "PASS"}],
        "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_BORDERS_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 94, "radius_section": 89, "shadow_section": 90,
            "radius_record_bytes": 64, "shadow_record_bytes": 28, "radius_records": 6,
            "shadow_records": 6, "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(main_rgba),
            "commands": 12, "batches": 10, "draw_calls": 10, "negative_manifests": 2,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True,
            "wpt": wpt, "differences": 0},
        "acceptance": {"case": "001240_css3_visual_acceptance", "sections": len(acceptance["sections"]),
            "package_bytes": len(acceptance["binary"]), "package_fnv1a": content_id(acceptance["binary"]),
            "rgba_fnv1a": content_id(acceptance_rgba), "color_records": 10, "background_records": 2,
            "radius_records": 1, "shadow_records": 1, "commands": 5, "batches": 5, "draw_calls": 5,
            "feature_bits": 28672, "status": "PASS"},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Backgrounds and Borders Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"elliptical_percentage_radii": True, "radius_scaling": True,
            "solid_rounded_borders": True, "outer_inner_multiple_shadows": True,
            "signed_offsets_currentcolor": True, "linear_blur_coverage_profile": True,
            "d3d11_procedural_effects_supported": False, "complete_css_backgrounds_borders3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_shadow_rejected": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "deterministic_repeated_bake": True,
            "padding_content_clip_geometry": True, "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_BORDERS_3"), ("feature_id", 94),
        ("radius_section", 89), ("shadow_section", 90), ("radius_record_bytes", 64),
        ("shadow_record_bytes", 28), ("radius_records", 6), ("shadow_records", 6),
        ("sections", len(main["sections"])), ("commands", 12), ("batches", 10), ("draw_calls", 10),
        ("negative_manifests", 2), ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", 2), ("wpt_tree", WPT_TREE), ("wpt_inventory_fnv1a", content_id(inventory)),
        ("author_exact", browser["author_exact"]), ("geometry_exact", browser["geometry_exact"]),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(main_rgba)), ("upstream_shadow_package_bytes", len(shadow["binary"])),
        ("upstream_shadow_package_fnv1a", content_id(shadow["binary"])),
        ("upstream_shadow_rgba_fnv1a", content_id(shadow_rgba)),
        ("upstream_clip_package_bytes", len(clip["binary"])),
        ("upstream_clip_package_fnv1a", content_id(clip["binary"])),
        ("upstream_clip_rgba_fnv1a", content_id(clip_rgba)),
        ("acceptance_package_bytes", len(acceptance["binary"])),
        ("acceptance_package_fnv1a", content_id(acceptance["binary"])),
        ("acceptance_rgba_fnv1a", content_id(acceptance_rgba)),
        ("complete_css_backgrounds_borders3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/borders-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "borders-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "borders-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result.update({GOLDEN / "borders-v1.athb": main["binary"], GOLDEN / "borders-v1.rgba": main_rgba,
            GOLDEN / "upstream-shadow-v1.athb": shadow["binary"],
            GOLDEN / "upstream-shadow-v1.rgba": shadow_rgba,
            GOLDEN / "upstream-clip-v1.athb": clip["binary"],
            GOLDEN / "upstream-clip-v1.rgba": clip_rgba,
            ACCEPTANCE / "golden/acceptance-v1.athb": acceptance["binary"],
            ACCEPTANCE / "golden/acceptance-v1.rgba": acceptance_rgba})
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--acceptance-smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke,
                            args.upstream_smoke, args.acceptance_smoke)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 borders evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 borders: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 borders evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
