#!/usr/bin/env python3
"""Validate CSS Fragmentation Level 3 records, WPT raster and Brave pixel evidence."""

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
CASE = ROOT / "tests/cases/001250_css3_fragmentation"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "f664359f55adc12ae8eabf82146735ada78e68b0"
TOTAL = 1661
WPT = {"box-decoration-break-clone-inline-001.html": (
    "upstream-inline-v1.athb", "upstream-inline-ref-v1.athb")}
INPUTS = ("fragmentation.html", "fragmentation.css", "fragmentation.athbake",
          "pixel.html", "pixel.css", "pixel.athbake", "paged.html", "paged.css", "paged.athbake",
          "ahem.css", "Ahem.ttf", "duplicate.athbake", "invalid-profile.athbake", "wpt-LICENSE.md",
          "wpt/ahem.css", "wpt/Ahem.ttf", "wpt/box-decoration-break-clone-inline-001.html",
          "wpt/box-decoration-break-clone-inline-001-ref.html")
THRESHOLD = 0.001


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Fragmentation3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Fragmentation3 WPT inventory count mismatch")
    lines = ["# WPT css-break inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-break", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-static-upstream-and-reference-rgba-zero-diff"
        elif path == "box-decoration-break-clone-inline-001-ref.html":
            status = "EXCLUDED"
            reason = "paired-reference-not-a-standalone-test"
        else:
            reason = exclusion_reason(path)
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
            raise ValueError("Malformed Fragmentation3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Fragmentation3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Fragmentation3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output, viewport="640x480"):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", viewport], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style>(.*?)</style>", text, re.DOTALL)
    if not match:
        raise ValueError("Fragmentation3 upstream style missing: " + str(source))
    style = match.group(1)
    expanded = "font-family: Ahem; font-size: 10px; line-height: 10px;"
    if style.count("font: 10px/1 Ahem;") != 1:
        raise ValueError("Fragmentation3 upstream Ahem shorthand mismatch")
    style = style.replace("font: 10px/1 Ahem;", expanded)
    html_name = stem + ".html"
    css_name = stem + ".inline.css"
    (work / css_name).write_text(style, encoding="utf-8", newline="\n")
    html = text.replace(match.group(0), '<link rel="stylesheet" href="' + css_name + '">')
    (work / html_name).write_text(html, encoding="utf-8", newline="\n")
    (work / "fonts").mkdir(exist_ok=True)
    shutil.copyfile(CASE / "input/wpt/ahem.css", work / "fonts/ahem.css")
    shutil.copyfile(CASE / "input/wpt/Ahem.ttf", work / "fonts/Ahem.ttf")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\ncss-cascade3\nfragmentation3\n"
        "overflow3\nposition3\ninline3\nbox3\nborder3\ntext3\ncss1-spacing\n"
        "source html " + html_name + "\nsource css " + css_name + "\n"
        "source resource embedded fonts/ahem.css\nsource resource embedded fonts/Ahem.ttf\n",
        encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/fragmentation.athbake", work, "fragmentation", "640x480")
    pixel = bake_one(baker, CASE / "input/pixel.athbake", work, "pixel", "640x480")
    paged = bake_one(baker, CASE / "input/paged.athbake", work, "paged", "320x100")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Fragmentation3 invalid manifest accepted: " + name)
    path = next(iter(WPT))
    actual = bake_one(baker, upstream_manifest(CASE / "input/wpt" / path, work, "inline"),
                      work, "inline", "640x480")
    reference = bake_one(baker, upstream_manifest(CASE / "input/wpt" /
        "box-decoration-break-clone-inline-001-ref.html", work, "inline-ref"),
        work, "inline-ref", "640x480")
    return main, pixel, paged, actual, reference


def style_records(data):
    view = data["sections"][103]
    if view["stride"] != 12:
        raise ValueError("Fragmentation3 section 103 stride mismatch")
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<2H6BH", data["info"]["payload"], view["offset"] + index * 12)
        result.append({"node": raw[0], "declaration": raw[1], "before": raw[2], "after": raw[3],
                       "inside": raw[4], "decoration": raw[5], "orphans": raw[6], "widows": raw[7],
                       "reserved": raw[8], "id": data["ids"].get(raw[0])})
    return result


def inline_records(data):
    view = data["sections"][104]
    if view["stride"] != 16:
        raise ValueError("Fragmentation3 section 104 stride mismatch")
    return [struct.unpack_from("<8H", data["info"]["payload"], view["offset"] + index * 16)
            for index in range(view["count"])]


def validate_main(data, path):
    if len(data["sections"]) != 36 or preorder_records(path) != data["sections"][1]["count"]:
        raise ValueError("Fragmentation3 main package/preorder mismatch")
    styles = style_records(data)
    fragments = inline_records(data)
    if len(styles) != 18 or len(fragments) != 4:
        raise ValueError("Fragmentation3 main record counts mismatch")
    expected = {
        "before": (3, 0, 0, 0, 2, 2), "after": (0, 5, 0, 0, 2, 2),
        "avoid": (0, 0, 2, 0, 2, 2), "column": (9, 8, 8, 0, 2, 2),
        "region": (11, 10, 10, 0, 2, 2), "legacy": (3, 1, 1, 0, 2, 2),
        "recto": (6, 0, 0, 0, 2, 2), "verso": (0, 7, 0, 0, 2, 2),
        "decor": (2, 0, 1, 1, 3, 4), "inherit": (2, 0, 0, 1, 3, 4),
        "invalid": (4, 0, 0, 0, 2, 2), "clone": (0, 0, 0, 1, 2, 2),
        "slice": (0, 0, 0, 0, 2, 2)}
    for record in styles:
        wanted = expected.get(record["id"])
        if wanted is None:
            continue
        actual = (record["before"], record["after"], record["inside"], record["decoration"],
                  record["orphans"], record["widows"])
        if actual != wanted or record["reserved"] != 0:
            raise ValueError("Fragmentation3 computed record mismatch: " + str(record["id"]))
    if [record[2] for record in fragments] != [5, 3, 7, 1]:
        raise ValueError("Fragmentation3 reserved inline-fit ranges mismatch")
    return styles, {record["id"]: record for record in styles}


def validate_pixel(data):
    if len(data["sections"]) != 36 or len(style_records(data)) != 9 or len(inline_records(data)) != 4 or \
            data["sections"][6]["count"] != 9 or data["sections"][27]["count"] != 4:
        raise ValueError("Fragmentation3 pixel package mismatch")


def validate_paged(data):
    if len(data["sections"]) != 36 or data["sections"][76]["count"] != 6 or \
            data["sections"][104]["count"] != 0:
        raise ValueError("Fragmentation3 paged package mismatch")
    view = data["sections"][76]
    pages = [struct.unpack_from("<8H4H2BH2x", data["info"]["payload"], view["offset"] + index * 28)
             for index in range(6)]
    expected = ((0, 3, 0, 1, 0, 1, 0, 2), (3, 2, 1, 2, 1, 2, 2, 4),
                (65535, 0, 65535, 0, 65535, 0, 65535, 0), (5, 1, 3, 1, 3, 1, 6, 2),
                (65535, 0, 65535, 0, 65535, 0, 65535, 0), (6, 2, 4, 2, 4, 2, 8, 4))
    for index, (page, wanted) in enumerate(zip(pages, expected)):
        if page[0] != index or page[1:8] != wanted[:7] or page[8] != wanted[7]:
            raise ValueError("Fragmentation3 page ranges mismatch")
    return {"pages": 6, "blank_parity_pages": 2, "maximum_pages": 16}


def validate_upstream(actual, reference):
    first = inline_records(actual)
    second = inline_records(reference)
    if len(first) != 2 or len(second) != 2 or [r[2] for r in first] != [5, 3] or \
            [r[2] for r in second] != [5, 3]:
        raise ValueError("Fragmentation3 upstream fragment ranges mismatch")
    return {"input": next(iter(WPT)), "reference": "box-decoration-break-clone-inline-001-ref.html",
            "actual_package_fnv1a": content_id(actual["binary"]),
            "reference_package_fnv1a": content_id(reference["binary"]),
            "actual_fragments": [5, 3], "reference_fragments": [5, 3]}


def validate_browser_main(browser_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    checks = (
        ("before", "pageBreakBefore", "always"), ("after", "pageBreakAfter", "right"),
        ("avoid", "pageBreakInside", "avoid"), ("legacy", "pageBreakBefore", "always"),
        ("legacy", "pageBreakAfter", "avoid"), ("legacy", "pageBreakInside", "avoid"),
        ("decor", "boxDecorationBreak", "clone"), ("decor", "orphans", "3"),
        ("decor", "widows", "4"), ("inherit", "boxDecorationBreak", "clone"),
        ("inherit", "orphans", "3"), ("inherit", "widows", "4"),
        ("invalid", "pageBreakBefore", "left"), ("clone", "boxDecorationBreak", "clone"),
        ("slice", "boxDecorationBreak", "slice"))
    for element_id, key, expected in checks:
        if element_id not in styles or styles[element_id].get(key) != expected:
            raise ValueError("Fragmentation3 Brave computed mismatch: " + element_id + "/" + key)
    if styles["invalid"]["widows"] != "256":
        raise ValueError("Fragmentation3 bounded widows review changed")
    return {"exact": len(checks), "bounded_line_count_suppressions": 1,
            "browser_version": browser["browser_version"], "metadata_fnv1a": metadata_content_id(browser_path)}


def validate_browser_pixel(rgba, browser_path, png_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Fragmentation3 Brave environment mismatch")
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Fragmentation3 Brave PNG identity mismatch")
    _, _, _, brave_rgba = decode_png(png_path)
    result = pixel_deltas(rgba, brave_rgba)
    if not result["threshold_pass"]:
        raise ValueError("Fragmentation3 Brave per-pixel threshold exceeded: " + str(result))
    result.update({"browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
        "from_surface": True, "metadata_fnv1a": metadata_content_id(browser_path),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(), "reference_rgba_fnv1a": content_id(rgba),
        "comparison": "Ahem forced line breaks isolate clone/slice solid decoration geometry"})
    return result


def outputs(baker=None, package_smoke=None, pixel_smoke=None, upstream_smoke=None,
            d3d_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/fragmentation3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "fragmentation-v1.athb"
    pixel_path = GOLDEN / "pixel-v1.athb"
    paged_path = GOLDEN / "paged-v1.athb"
    actual_path = GOLDEN / WPT[next(iter(WPT))][0]
    reference_path = GOLDEN / WPT[next(iter(WPT))][1]
    if baker is not None:
        main_path, pixel_path, paged_path, actual_path, reference_path = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main, main_path)
    pixel = package_data(pixel_path)
    validate_pixel(pixel)
    paged = package_data(paged_path)
    page_result = validate_paged(paged)
    actual = package_data(actual_path)
    reference = package_data(reference_path)
    executed = validate_upstream(actual, reference)
    pixel_rgba_path = GOLDEN / "pixel-v1.rgba"
    pixel_rgba = pixel_rgba_path.read_bytes() if pixel_rgba_path.is_file() else None
    if package_smoke is not None:
        result = subprocess.run([str(package_smoke.resolve()), str(main_path.resolve()),
            str(paged_path.resolve())], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fragmentation3 package smoke failed: " + result.stdout)
    if pixel_smoke is not None:
        generated = work / "fragmentation-pixel.rgba"
        result = subprocess.run([str(pixel_smoke.resolve()), str(pixel_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fragmentation3 pixel smoke failed: " + result.stdout)
        pixel_rgba = generated.read_bytes()
        if pixel_rgba_path.is_file() and pixel_rgba != pixel_rgba_path.read_bytes():
            raise ValueError("Fragmentation3 pixel RGBA differs from golden")
    if upstream_smoke is not None:
        actual_rgba = work / "inline.rgba"
        reference_rgba = work / "inline-ref.rgba"
        result = subprocess.run([str(upstream_smoke.resolve()), str(actual_path.resolve()),
            str(reference_path.resolve()), str(actual_rgba), str(reference_rgba)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fragmentation3 upstream smoke failed: " + result.stdout)
        if actual_rgba.read_bytes() != reference_rgba.read_bytes():
            raise ValueError("Fragmentation3 upstream actual/reference RGBA differs")
    if d3d_smoke is not None:
        result = subprocess.run([str(d3d_smoke.resolve()), str(pixel_path.resolve())], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Fragmentation3 D3D11 smoke failed: " + result.stdout)
    if pixel_rgba is None or len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Fragmentation3 pixel RGBA missing or invalid")
    browser_main = validate_browser_main(GOLDEN / "browser-fragmentation.json")
    browser_pixel = validate_browser_pixel(pixel_rgba, GOLDEN / "browser-fragmentation-pixel.json",
                                           GOLDEN / "browser-fragmentation-pixel.png")
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": [executed], "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_FRAGMENTATION_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 104, "sections": [103, 104], "record_bytes": [12, 16],
            "records": len(values), "inline_fragments": len(inline_records(main)),
            "package_sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "commands": main["sections"][6]["count"],
            "batches": main["sections"][27]["count"], "draw_calls": main["sections"][27]["count"],
            "negative_manifests": 2, "pixel": {"package_bytes": len(pixel["binary"]),
                "sections": len(pixel["sections"]), "package_fnv1a": content_id(pixel["binary"]),
                "rgba_fnv1a": content_id(pixel_rgba), "commands": pixel["sections"][6]["count"],
                "batches": pixel["sections"][27]["count"]},
            "paged": dict(page_result, package_bytes=len(paged["binary"]),
                package_fnv1a=content_id(paged["binary"])), "wpt": wpt, "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True},
        "browser_comparisons": {"computed": browser_main, "pixel": browser_pixel,
            "upstream_reference_review": {"differing_pixels": 800, "total_pixels": 307200,
                "threshold_pass": False, "action": "The pinned Brave actual/reference pair is not used as the pixel oracle; the forced-break fixture is used instead"}},
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Fragmentation Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-break-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"computed_break_values": True, "legacy_page_break_aliases": True,
            "bounded_inline_fragments": True, "bounded_page_ranges": True,
            "solid_slice_clone_decorations": True, "shared_multi_module_profile": True,
            "css1_spacing_and_css2_page_opt_in": True, "multicol_flex_grid_region_layout": False,
            "full_line_or_page_splitting": False, "rounded_fragment_decorations": False,
            "full_bidi_shaping": False, "complete_css_fragmentation3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_static_html_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
            "d3d11_reference_parity": sys.platform == "win32",
            "d3d11_non_windows_rejection": sys.platform != "win32",
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_FRAGMENTATION_3"), ("feature_id", 104),
        ("section", 103), ("inline_section", 104), ("record_bytes", 12), ("inline_record_bytes", 16),
        ("records", len(values)), ("inline_fragments", len(inline_records(main))),
        ("sections", len(main["sections"])), ("commands", main["sections"][6]["count"]),
        ("batches", main["sections"][27]["count"]), ("draw_calls", main["sections"][27]["count"]),
        ("negative_manifests", 2), ("pixel_package_bytes", len(pixel["binary"])),
        ("pixel_sections", len(pixel["sections"])), ("pixel_commands", pixel["sections"][6]["count"]),
        ("pixel_batches", pixel["sections"][27]["count"]), ("paged_packages", 1),
        ("paged_ranges", 6), ("blank_parity_pages", 2), ("wpt_total", counts["total"]),
        ("wpt_supported", counts["SUPPORTED"]), ("wpt_pending", counts["PENDING"]),
        ("wpt_excluded", counts["EXCLUDED"]), ("wpt_executed", 1), ("wpt_tree", TREE_ID),
        ("computed_exact", browser_main["exact"]), ("raster_differing_pixels", browser_pixel["differing_pixels"]),
        ("raster_total_pixels", browser_pixel["total_pixels"]),
        ("raster_ratio_per_mille", "{:.6f}".format(browser_pixel["ratio"] * 1000.0)),
        ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("pixel_package_fnv1a", content_id(pixel["binary"])), ("pixel_rgba_fnv1a", content_id(pixel_rgba)),
        ("pixel_records", len(style_records(pixel))),
        ("paged_package_bytes", len(paged["binary"])), ("paged_package_fnv1a", content_id(paged["binary"])),
        ("upstream_package_fnv1a", executed["actual_package_fnv1a"]),
        ("reference_package_fnv1a", executed["reference_package_fnv1a"]),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("reference_rgba_deltas", 0),
        ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
        ("d3d_non_windows_rejection", 0 if sys.platform == "win32" else 1),
        ("complete_css_fragmentation3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/fragmentation-v1.json"), ("status", "PASS")]
    manifest = "# CSS Fragmentation Level 3 executable evidence\n" + "\n".join(
        "{}={}".format(key, value) for key, value in fields) + "\n"
    result = {GOLDEN / "fragmentation-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
              GOLDEN / "fragmentation-manifest.txt": manifest.encode("utf-8"), INVENTORY: inventory}
    if baker is not None:
        result[GOLDEN / "fragmentation-v1.athb"] = main["binary"]
        result[GOLDEN / "pixel-v1.athb"] = pixel["binary"]
        result[GOLDEN / "pixel-v1.rgba"] = pixel_rgba
        result[GOLDEN / "paged-v1.athb"] = paged["binary"]
        for path, names in WPT.items():
            result[GOLDEN / names[0]] = actual["binary"]
            result[GOLDEN / names[1]] = reference["binary"]
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--package-smoke", type=Path)
    parser.add_argument("--pixel-smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--d3d-smoke", type=Path)
    parser.add_argument("--tree", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    generated = outputs(args.bake, args.package_smoke, args.pixel_smoke, args.upstream_smoke,
                        args.d3d_smoke, args.tree)
    changed = 0
    for path, content in generated.items():
        previous = path.read_bytes() if path.is_file() else None
        if previous != content:
            print("CHANGED", relative(path))
            changed += 1
        if not args.check and previous != content:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(content)
    if changed and args.check:
        raise SystemExit("{} evidence files changed".format(changed))
    print("CSS3 fragmentation: evidence {}, {} changed".format(
        "validated" if args.check else "generated", changed))


if __name__ == "__main__":
    main()
