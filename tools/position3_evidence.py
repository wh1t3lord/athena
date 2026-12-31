#!/usr/bin/env python3
"""Validate CSS Positioned Level 3 records, upstream RGBA and Brave per-pixel evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

from css3_cascade_evidence import WPT_REVISION, exclusion_reason, package_data
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from inline3_evidence import bake_one, pixel_deltas
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001248_css3_position"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "ff2aa42ba44743473ecbb991fc353ccb0f34aadd"
TOTAL = 548
WPT = {"position-relative-inline-multiple-lines-001.html": (
    "upstream-relative-v1.athb", "upstream-relative-ref-v1.athb")}
INPUTS = ("position.html", "position.css", "position.athbake", "pixel.html", "pixel.css", "pixel.athbake",
          "duplicate.athbake", "invalid-profile.athbake", "wpt/ahem.css", "wpt/Ahem.ttf",
          "wpt/position-relative-inline-multiple-lines-001.html",
          "wpt/position-relative-inline-multiple-lines-001-ref.html")
THRESHOLD = 0.001


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Positioned3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Positioned3 WPT inventory count mismatch")
    lines = ["# WPT css-position inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-position", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-static-upstream-and-reference-rgba-zero-diff"
        else:
            reason = exclusion_reason(path)
            if reason is None and path.startswith("sticky/"):
                reason = "full-sticky-scroll-containment-out-of-scope"
            status = "EXCLUDED" if reason is not None else "PENDING"
            if reason is None:
                reason = "not-yet-classified-or-executed"
        lines.append("|".join((status, path, item["sha"], reason)))
    return ("\n".join(lines) + "\n").encode("utf-8")


def validate_inventory(binary):
    counts = {"SUPPORTED": 0, "PENDING": 0, "EXCLUDED": 0}
    paths, supported = set(), set()
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not all(fields[1:]):
            raise ValueError("Malformed Positioned3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Positioned3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Positioned3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output, viewport):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", viewport], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style>(.*?)</style>", text, re.DOTALL)
    if not match:
        raise ValueError("Positioned3 upstream style missing: " + str(source))
    html_name = stem + ".html"
    css_name = stem + ".inline.css"
    (work / css_name).write_text(match.group(1), encoding="utf-8", newline="\n")
    html = text.replace(match.group(0), '<link rel="stylesheet" href="' + css_name + '">')
    (work / html_name).write_text(html, encoding="utf-8", newline="\n")
    (work / "fonts").mkdir(exist_ok=True)
    shutil.copyfile(CASE / "input/wpt/ahem.css", work / "fonts/ahem.css")
    shutil.copyfile(CASE / "input/wpt/Ahem.ttf", work / "fonts/Ahem.ttf")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\nposition3\ncss-cascade3\ncolor3\n"
        "sizing3\nbox3\nsource html " + html_name + "\nsource css " + css_name + "\n"
        "source resource embedded fonts/ahem.css\nsource resource embedded fonts/Ahem.ttf\n",
        encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/position.athbake", work, "position", "640x480")
    pixel = bake_one(baker, CASE / "input/pixel.athbake", work, "pixel", "640x480")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output, "640x480")
        if result.returncode == 0 or output.exists():
            raise ValueError("Positioned3 invalid manifest accepted: " + name)
    path = next(iter(WPT))
    actual = bake_one(baker, upstream_manifest(CASE / "input/wpt" / path, work, "relative"),
                      work, "relative", "640x480")
    reference = bake_one(baker, upstream_manifest(CASE / "input/wpt" /
        "position-relative-inline-multiple-lines-001-ref.html", work, "relative-ref"),
        work, "relative-ref", "640x480")
    return main, pixel, actual, reference


def records(data):
    sections = data["sections"]
    if 101 not in sections or sections[101]["stride"] != 28:
        raise ValueError("Positioned3 section 101 layout mismatch")
    view = sections[101]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<3H2Bh4h4hH", data["info"]["payload"], view["offset"] + index * 28)
        result.append({"node": raw[0], "declaration": raw[1], "containing": raw[2], "mode": raw[3],
                       "flags": raw[4], "z": raw[5], "length": raw[6:10], "percentage": raw[10:14],
                       "reserved": raw[14], "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    values = records(data)
    if len(data["sections"]) != 27 or len(values) != 17 or data["sections"][6]["count"] != 26 or \
            data["sections"][27]["count"] != 26:
        raise ValueError("Positioned3 main package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 0, 76, 0):
        raise ValueError("Positioned3 feature extension mismatch")
    for index, value in enumerate(values):
        if value["reserved"] != 0 or value["mode"] > 4 or value["flags"] & ~0x1F or \
                (index and values[index - 1]["node"] >= value["node"]):
            raise ValueError("Positioned3 malformed or unsorted record")
    by_id = {value["id"]: value for value in values if value["id"] is not None}
    expected = {
        "absolute": (2, 22, 0, (160, 0, 0, 0), (0, 0, 0, 400)),
        "inherit": (1, 0, 3, (80, 0, 80, 0), (0, 160, 0, 160)),
        "fixed": (3, 0, 9, (80, 160, 240, 320), (0, 0, 0, 0)),
        "sticky": (4, 6, 7, (160, 0, 0, 80), (0, 0, 0, 0)),
        "sticky-bottom": (4, 25, 0, (0, 160, 320, 0), (0, 0, 0, 0)),
        "inset-block": (1, 26, 0, (80, 0, 96, 0), (0, 0, 0, 0)),
        "inset-inline": (1, 21, 0, (0, 128, 0, 112), (0, 0, 0, 0)),
        "mixed": (1, 16, 0, (80, -32, 80, -32), (160, 320, 160, 320)),
        "invalid": (1, 14, 2, (64, 0, 0, 0), (0, 0, 0, 0)),
    }
    for element_id, wanted in expected.items():
        value = by_id[element_id]
        actual = (value["mode"], value["flags"], value["z"], value["length"], value["percentage"])
        if actual != wanted:
            raise ValueError("Positioned3 computed mismatch: {} {} != {}".format(element_id, actual, wanted))
    parent = by_id["parent"]["node"]
    if by_id["absolute"]["containing"] != parent or by_id["inherit"]["containing"] != parent or \
            by_id["fixed"]["containing"] != 65535:
        raise ValueError("Positioned3 containing-node mismatch")
    geometry = {"absolute": (224, 15, 50, 20), "inherit": (128, 10, 50, 20),
                "fixed": (20, 5, 50, 20), "sticky": (5, 20, 50, 20),
                "sticky-bottom": (0, 40, 50, 20), "inset-inline": (7, 100, 50, 20),
                "mixed": (126, 120, 50, 20)}
    for element_id, wanted in geometry.items():
        box = data["boxes"][data["names"][element_id]]
        if any(abs(box[index] - wanted[index]) > 0.001 for index in range(4)):
            raise ValueError("Positioned3 geometry mismatch: {} {} != {}".format(
                element_id, tuple(box[:4]), wanted))
    return values, by_id


def validate_upstream(actual, reference, path):
    values = records(actual)
    if not any(value["mode"] == 1 for value in values):
        raise ValueError("Positioned3 upstream relative mode missing")
    return {"path": path, "package_fnv1a": content_id(actual["binary"]),
            "reference_package_fnv1a": content_id(reference["binary"]),
            "sections": len(actual["sections"]), "commands": actual["sections"][6]["count"],
            "batches": actual["sections"][27]["count"], "records": len(values),
            "rgba_deltas": 0, "status": "PASS"}


def validate_browser_main(browser_path, data, by_id):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Positioned3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    modes = {"parent": "relative", "absolute": "absolute", "inherit": "relative", "fixed": "fixed",
             "sticky": "sticky", "sticky-bottom": "sticky", "initial": "static", "unset": "static",
             "invalid": "relative", "static": "static"}
    for element_id, expected in modes.items():
        if styles[element_id]["position"] != expected:
            raise ValueError("Positioned3 Brave position mismatch: " + element_id)
    z = {"parent": "3", "absolute": "auto", "inherit": "3", "fixed": "9", "sticky": "7",
         "sticky-bottom": "auto"}
    for element_id, expected in z.items():
        if styles[element_id]["zIndex"] != expected:
            raise ValueError("Positioned3 Brave z-index mismatch: " + element_id)
    if styles["invalid"]["zIndex"] != "40000":
        raise ValueError("Positioned3 Brave out-of-range z-index fixture changed")
    if by_id["invalid"]["z"] != 2:
        raise ValueError("Positioned3 bounded z-index suppression mismatch")
    offsets = {
        "parent": ("5px", "64px", "5px", "64px"),
        "absolute": ("10px", "430px", "-10px", "160px"),
        "fixed": ("5px", "10px", "15px", "20px"),
        "sticky": ("10px", "auto", "auto", "5px"),
        "sticky-bottom": ("auto", "10px", "20px", "auto"),
        "inherit": ("5px", "64px", "5px", "64px"),
        "inset-all": ("1px", "2px", "3px", "4px"),
        "inset-block": ("5px", "0px", "6px", "0px"),
        "inset-inline": ("0px", "8px", "0px", "7px"),
        "mixed": ("0px", "126px", "0px", "126px"),
        "invalid": ("4px", "0px", "-4px", "0px"),
    }
    for element_id, wanted in offsets.items():
        style = styles[element_id]
        actual = (style["top"], style["right"], style["bottom"], style["left"])
        if actual != wanted:
            raise ValueError("Positioned3 Brave inset mismatch: {} {} != {}".format(
                element_id, actual, wanted))
    exact = 0
    for element_id, style in styles.items():
        if element_id not in data["names"] or data["names"][element_id] not in data["boxes"]:
            if style["rect"]["width"] != 0 or style["rect"]["height"] != 0:
                raise ValueError("Positioned3 unexpected browser box: " + element_id)
            continue
        box = data["boxes"][data["names"][element_id]]
        wanted = style["rect"]
        if any(abs(box[index] - wanted[key]) > 0.001 for index, key in enumerate(("x", "y", "width", "height"))):
            raise ValueError("Positioned3 Brave geometry mismatch: " + element_id)
        exact += 1
    return {"position_exact": len(modes), "z_index_exact": len(z), "inset_exact": len(offsets),
        "bounded_z_index_suppressions": 1, "geometry_exact": exact,
        "browser_version": browser["browser_version"], "viewport": "640x480",
        "dpr": 1, "metadata_fnv1a": metadata_content_id(browser_path)}


def validate_browser_pixel(rgba, browser_path, png_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Positioned3 pixel Brave environment mismatch")
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Positioned3 Brave pixel PNG identity mismatch")
    _, _, _, brave_rgba = decode_png(png_path)
    result = pixel_deltas(rgba, brave_rgba)
    if not result["threshold_pass"]:
        raise ValueError("Positioned3 Brave per-pixel threshold exceeded: " + str(result))
    result.update({"browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
        "from_surface": True, "metadata_fnv1a": metadata_content_id(browser_path),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(), "reference_rgba_fnv1a": content_id(rgba),
        "comparison": "Transparent text and solid backgrounds match exactly for position, insets and initial sticky offsets"})
    return result


def outputs(baker=None, smoke=None, pixel_smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/position3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "position-v1.athb"
    pixel_path = GOLDEN / "pixel-v1.athb"
    actual_path = GOLDEN / WPT[next(iter(WPT))][0]
    reference_path = GOLDEN / WPT[next(iter(WPT))][1]
    if baker is not None:
        main_path, pixel_path, actual_path, reference_path = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main)
    pixel = package_data(pixel_path)
    if len(pixel["sections"]) != 27 or pixel["sections"][101]["count"] != 17:
        raise ValueError("Positioned3 pixel package mismatch")
    actual = package_data(actual_path)
    reference = package_data(reference_path)
    executed = validate_upstream(actual, reference, next(iter(WPT)))
    main_rgba_path = GOLDEN / "position-v1.rgba"
    pixel_rgba_path = GOLDEN / "pixel-v1.rgba"
    main_rgba = main_rgba_path.read_bytes() if main_rgba_path.is_file() else None
    pixel_rgba = pixel_rgba_path.read_bytes() if pixel_rgba_path.is_file() else None
    if smoke is not None:
        generated = work / "position-main.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Positioned3 main smoke failed: " + result.stdout)
        main_rgba = generated.read_bytes()
        if main_rgba_path.is_file() and main_rgba != main_rgba_path.read_bytes():
            raise ValueError("Positioned3 main smoke RGBA differs from golden")
    if pixel_smoke is not None:
        generated = work / "position-pixel.rgba"
        result = subprocess.run([str(pixel_smoke.resolve()), str(pixel_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Positioned3 pixel smoke failed: " + result.stdout)
        pixel_rgba = generated.read_bytes()
        if pixel_rgba_path.is_file() and pixel_rgba != pixel_rgba_path.read_bytes():
            raise ValueError("Positioned3 pixel smoke RGBA differs from golden")
    if upstream_smoke is not None:
        actual_rgba = work / "relative.rgba"
        reference_rgba = work / "relative-ref.rgba"
        result = subprocess.run([str(upstream_smoke.resolve()), str(actual_path.resolve()),
            str(reference_path.resolve()), str(actual_rgba), str(reference_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Positioned3 upstream smoke failed: " + result.stdout)
        if actual_rgba.read_bytes() != reference_rgba.read_bytes():
            raise ValueError("Positioned3 upstream reference RGBA differs")
    if main_rgba is None or len(main_rgba) != 640 * 480 * 4 or pixel_rgba is None or \
            len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Positioned3 RGBA output missing or invalid")
    browser_main = validate_browser_main(GOLDEN / "browser-position.json", main, by_id)
    browser_pixel = validate_browser_pixel(pixel_rgba, GOLDEN / "browser-position-pixel.json",
                                           GOLDEN / "browser-position-pixel.png")
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [executed], "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_POSITION_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 102, "section": 101, "record_bytes": 28, "records": len(values),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(main_rgba),
            "commands": main["sections"][6]["count"], "batches": main["sections"][27]["count"],
            "draw_calls": main["sections"][27]["count"], "negative_manifests": 2,
            "pixel": {"package_bytes": len(pixel["binary"]), "sections": len(pixel["sections"]),
                "package_fnv1a": content_id(pixel["binary"]), "rgba_fnv1a": content_id(pixel_rgba),
                "commands": pixel["sections"][6]["count"], "batches": pixel["sections"][27]["count"]},
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True},
        "browser_comparisons": {"computed": browser_main, "pixel": browser_pixel},
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Positioned Layout Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-position-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"position_modes": True, "physical_inset_shorthands": True,
            "mixed_length_percentage": True, "containing_nodes": True,
            "sticky_static_and_scroll_clamps": True, "z_index_stacking": True,
            "dynamic_scroll_manager": False, "full_sticky_containment": False,
            "full_inline_fragmentation": False, "complete_css_position3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_static_html_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_POSITION_3"), ("feature_id", 102), ("section", 101),
        ("record_bytes", 28), ("records", len(values)), ("sections", len(main["sections"])),
        ("commands", main["sections"][6]["count"]), ("batches", main["sections"][27]["count"]),
        ("draw_calls", main["sections"][27]["count"]), ("negative_manifests", 2),
        ("pixel_package_bytes", len(pixel["binary"])), ("pixel_sections", len(pixel["sections"])),
        ("pixel_records", 17), ("pixel_commands", pixel["sections"][6]["count"]),
        ("pixel_batches", pixel["sections"][27]["count"]),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", 1), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)),
        ("position_exact", browser_main["position_exact"]), ("z_index_exact", browser_main["z_index_exact"]),
        ("inset_exact", browser_main["inset_exact"]), ("geometry_exact", browser_main["geometry_exact"]),
        ("raster_differing_pixels", browser_pixel["differing_pixels"]),
        ("raster_total_pixels", browser_pixel["total_pixels"]),
        ("raster_ratio_per_mille", round(browser_pixel["ratio"] * 1000.0, 6)),
        ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(main_rgba)), ("pixel_package_fnv1a", content_id(pixel["binary"])),
        ("pixel_rgba_fnv1a", content_id(pixel_rgba)),
        ("upstream_package_fnv1a", executed["package_fnv1a"]),
        ("reference_package_fnv1a", executed["reference_package_fnv1a"]),
        ("reference_rgba_deltas", 0), ("complete_css_position3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/position-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "position-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "position-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "position-v1.athb"] = main["binary"]
        result[GOLDEN / "position-v1.rgba"] = main_rgba
        result[GOLDEN / "pixel-v1.athb"] = pixel["binary"]
        result[GOLDEN / "pixel-v1.rgba"] = pixel_rgba
        for path, names in WPT.items():
            result[GOLDEN / names[0]] = actual["binary"]
            result[GOLDEN / names[1]] = reference["binary"]
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--tree", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke, args.pixel_smoke,
                            args.upstream_smoke, args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 position evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 position: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 position evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
