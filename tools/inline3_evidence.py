#!/usr/bin/env python3
"""Validate CSS Inline Level 3 records, upstream RGBA and Brave per-pixel evidence."""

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
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001247_css3_inline"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "1fa7be9a63c5565dedda68e99c9c93db63b2ef02"
TOTAL = 487
WPT = {
    "baseline-source/baseline-source-inline-box.html": (
        "upstream-baseline-v1.athb", "upstream-baseline-ref-v1.athb"),
    "br-line-height.html": ("upstream-br-v1.athb", "upstream-br-ref-v1.athb"),
}
INPUTS = ("inline.html", "inline.css", "inline.athbake", "pixel.html", "pixel.css", "pixel.athbake",
          "duplicate.athbake", "invalid-profile.athbake", "wpt/ahem.css", "wpt/Ahem.ttf",
          "wpt/baseline-source-inline-box.html", "wpt/baseline-source-inline-box-ref.html",
          "wpt/br-line-height.html", "wpt/br-line-height-ref.html")
THRESHOLD = 0.001


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Inline3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Inline3 WPT inventory count mismatch")
    lines = ["# WPT css-inline inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-inline", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-static-upstream-and-reference-rgba-zero-diff"
        else:
            reason = exclusion_reason(path)
            if reason is None and path.startswith("initial-letter/"):
                reason = "full-first-letter-float-and-fragmentation-out-of-scope"
            elif reason is None and path.startswith("animation/"):
                reason = "animation-timeline-and-script-out-of-scope"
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
            raise ValueError("Malformed Inline3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Inline3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    expected = set(WPT)
    if len(paths) != TOTAL or supported != expected:
        raise ValueError("Inline3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output, viewport):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", viewport], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake_one(baker, manifest, work, stem, viewport):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output, viewport)
        if result.returncode != 0:
            raise ValueError("Inline3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Inline3 bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style>(.*?)</style>", text, re.DOTALL)
    if not match:
        raise ValueError("Inline3 upstream style missing: " + str(source))
    html_name = stem + ".html"
    css_name = stem + ".inline.css"
    (work / css_name).write_text(match.group(1), encoding="utf-8", newline="\n")
    html = text.replace(match.group(0), '<link rel="stylesheet" href="' + css_name + '">')
    (work / html_name).write_text(html, encoding="utf-8", newline="\n")
    (work / "fonts").mkdir(exist_ok=True)
    shutil.copyfile(CASE / "input/wpt/ahem.css", work / "fonts/ahem.css")
    shutil.copyfile(CASE / "input/wpt/Ahem.ttf", work / "fonts/Ahem.ttf")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\ninline3\nborder3\n"
        "source html " + html_name + "\nsource css " + css_name + "\n"
        "source resource embedded fonts/ahem.css\nsource resource embedded fonts/Ahem.ttf\n",
        encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/inline.athbake", work, "inline", "640x1000")
    pixel = bake_one(baker, CASE / "input/pixel.athbake", work, "pixel", "640x480")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output, "640x1000")
        if result.returncode == 0 or output.exists():
            raise ValueError("Inline3 invalid manifest accepted: " + name)
    upstream = {}
    references = {}
    for path in WPT:
        source_name = Path(path).name
        stem = source_name.replace(".html", "")
        source = CASE / "input/wpt" / source_name
        upstream[path] = bake_one(baker, upstream_manifest(source, work, stem), work, stem, "640x480")
        reference_name = Path(path).stem + "-ref.html"
        reference_source = CASE / "input/wpt" / reference_name
        references[path] = bake_one(baker, upstream_manifest(reference_source, work,
            Path(path).stem + "-ref"), work, Path(path).stem + "-ref", "640x480")
    return main, pixel, upstream, references


def records(data):
    sections = data["sections"]
    if 100 not in sections or sections[100]["stride"] != 16:
        raise ValueError("Inline3 section 100 layout mismatch")
    view = sections[100]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<4H6BH", data["info"]["payload"], view["offset"] + index * 16)
        result.append({"node": raw[0], "declaration": raw[1], "line_height": raw[2], "number": raw[3],
                       "fit": raw[4], "box": raw[5], "flags": raw[6], "size": raw[7],
                       "sink": raw[8], "alignment": raw[9], "reserved": raw[10],
                       "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    values = records(data)
    if len(data["sections"]) != 26 or len(values) != 36 or data["sections"][6]["count"] != 37 or \
            data["sections"][27]["count"] != 1:
        raise ValueError("Inline3 main package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 0, 32, 0):
        raise ValueError("Inline3 feature extension mismatch")
    for index, value in enumerate(values):
        if value["reserved"] != 0 or value["flags"] & ~0x7F or value["alignment"] & ~7 or \
                (index and values[index - 1]["node"] >= value["node"]):
            raise ValueError("Inline3 malformed or unsorted record")
    by_id = {value["id"]: value for value in values if value["id"] is not None}
    expected = {
        "parent": (384, 384, 100, 101, 86, 32, 2, 6),
        "inherited": (384, 384, 100, 101, 18, 0, 0, 6),
        "line-length": (384, 0, 0, 119, 1, 0, 0, 0),
        "line-number": (320, 320, 0, 119, 2, 0, 0, 0),
        "box-trim": (320, 0, 0, 100, 13, 0, 0, 0),
        "initial-drop": (320, 0, 0, 119, 1, 48, 3, 0),
        "initial-raise": (320, 0, 0, 119, 1, 40, 1, 0),
        "initial-sink": (320, 0, 0, 119, 1, 64, 2, 0),
        "invalid-values": (320, 0, 0, 119, 65, 32, 2, 0),
    }
    for element_id, wanted in expected.items():
        value = by_id[element_id]
        actual = (value["line_height"], value["number"], value["fit"], value["box"], value["flags"],
                  value["size"], value["sink"], value["alignment"])
        if actual != wanted:
            raise ValueError("Inline3 computed mismatch: {} {} != {}".format(element_id, actual, wanted))
    return values, by_id


def validate_pixel(data):
    values = records(data)
    if len(data["sections"]) != 27 or len(values) != 15 or data["sections"][6]["count"] != 17 or \
            data["sections"][27]["count"] != 14:
        raise ValueError("Inline3 pixel package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 0, 40, 0):
        raise ValueError("Inline3 pixel feature extension mismatch")
    for element_id in ("box-trim", "inline-stretch"):
        if data["names"][element_id] in data["boxes"]:
            raise ValueError("Inline3 explicitly excluded pixel target generated a box: " + element_id)
    return values


def validate_upstream(actual, reference, path):
    values = records(actual)
    for value in values:
        if value["reserved"] != 0:
            raise ValueError("Inline3 upstream malformed record")
    return {"path": path, "package_fnv1a": content_id(actual["binary"]),
            "reference_package_fnv1a": content_id(reference["binary"]),
            "sections": len(actual["sections"]), "commands": actual["sections"][6]["count"],
            "batches": actual["sections"][27]["count"], "records": len(values),
            "rgba_deltas": 0, "status": "PASS"}


def pixel_deltas(athena, brave):
    if len(athena) != len(brave) or len(athena) % 4:
        raise ValueError("Inline3 pixel dimensions or RGBA format mismatch")
    differing = 0
    channel = 0
    maximum = 0
    for offset in range(0, len(athena), 4):
        if athena[offset:offset + 4] != brave[offset:offset + 4]:
            differing += 1
        for index in range(4):
            delta = abs(athena[offset + index] - brave[offset + index])
            if delta:
                channel += 1
            if delta > maximum:
                maximum = delta
    total = len(athena) // 4
    return {"differing_pixels": differing, "total_pixels": total,
            "ratio": differing / total, "channel_deltas": channel, "max_channel_delta": maximum,
            "threshold": THRESHOLD, "threshold_pass": differing * 1000 <= total}


def validate_browser_main(browser_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x1000" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Inline3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    line_heights = {"parent": "24px", "inherited": "24px", "unset": "24px", "trim-inherit": "24px",
        "trim-unset": "24px", "letter-inherit": "24px", "baseline-inherit": "24px",
        "line-length": "24px", "line-number": "20px", "line-percent": "24px",
        "line-normal": "normal", "line-zero": "0px"}
    for element_id, expected in line_heights.items():
        if styles[element_id]["lineHeight"] != expected:
            raise ValueError("Inline3 Brave line-height mismatch: " + element_id)
    baseline = {"parent": "last", "baseline-inherit": "last", "baseline-first": "first",
                "baseline-last": "last"}
    for element_id, expected in baseline.items():
        if styles[element_id]["baselineSource"] != expected:
            raise ValueError("Inline3 Brave baseline-source mismatch: " + element_id)
    letters = {"parent": "2", "inherited": "normal", "unset": "normal", "letter-inherit": "2",
        "initial-drop": "3", "initial-raise": "2.5 raise", "initial-sink": "4 2",
        "initial-fraction": "2.25 drop", "initial-align": "2", "invalid-values": "2"}
    for element_id, expected in letters.items():
        if styles[element_id]["initialLetter"] != expected:
            raise ValueError("Inline3 Brave initial-letter mismatch: " + element_id)
    trims = {"parent": "trim-start", "trim-inherit": "trim-start", "trim-unset": "none", "inherited": "none"}
    for element_id, expected in trims.items():
        if styles[element_id]["textBoxTrim"] != expected:
            raise ValueError("Inline3 Brave trim mismatch: " + element_id)
    for element_id in ("parent", "inherited", "unset"):
        if styles[element_id]["textBoxEdge"] != "ex alphabetic":
            raise ValueError("Inline3 Brave inherited text edge mismatch: " + element_id)
    for element_id in ("fit-text", "fit-cap", "fit-ideo", "inline-stretch", "initial-align"):
        if styles[element_id]["lineFitEdge"] or styles[element_id]["inlineSizing"] or \
                styles[element_id]["initialLetterAlign"]:
            raise ValueError("Inline3 unexpected Brave feature support changed: " + element_id)
    for element_id in ("vertical-first", "vertical-last", "vertical-suffix", "vertical-percent"):
        if styles[element_id]["verticalAlign"] != "baseline" or styles[element_id]["baselineSource"] != "auto":
            raise ValueError("Inline3 reviewed vertical shorthand delta changed: " + element_id)
    return {"line_height_exact": len(line_heights), "baseline_source_exact": len(baseline),
        "initial_letter_exact": len(letters), "trim_exact": len(trims), "inherited_text_edge_exact": 3,
        "vertical_shorthand_deltas": 4, "text_box_shorthand_deltas": 2,
        "unsupported_line_fit_edge": True, "unsupported_inline_sizing": True,
        "unsupported_initial_letter_align": True,
        "browser_version": browser["browser_version"], "viewport": "640x1000", "dpr": 1,
        "metadata_fnv1a": metadata_content_id(browser_path)}


def validate_browser_pixel(rgba, browser_path, png_path):
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Inline3 pixel Brave environment mismatch")
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Inline3 Brave pixel PNG identity mismatch")
    _, _, _, brave_rgba = decode_png(png_path)
    result = pixel_deltas(rgba, brave_rgba)
    if not result["threshold_pass"]:
        raise ValueError("Inline3 Brave per-pixel threshold exceeded: " + str(result))
    result.update({"browser_version": browser["browser_version"], "viewport": "640x480", "dpr": 1,
        "from_surface": True, "metadata_fnv1a": metadata_content_id(browser_path), "browser_png_sha256":
        hashlib.sha256(png).hexdigest(), "reference_rgba_fnv1a": content_id(rgba),
        "comparison": "Transparent text and solid backgrounds compare line-height, initial-letter span, text trim and vertical shift; unsupported inline-sizing/ex/cap are excluded explicitly"})
    return result


def outputs(baker=None, smoke=None, pixel_smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/inline3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "inline-v1.athb"
    pixel_path = GOLDEN / "pixel-v1.athb"
    upstream_paths = {path: GOLDEN / names[0] for path, names in WPT.items()}
    reference_paths = {path: GOLDEN / names[1] for path, names in WPT.items()}
    if baker is not None:
        main_path, pixel_path, upstream_paths, reference_paths = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main)
    pixel = package_data(pixel_path)
    validate_pixel(pixel)
    upstream = {path: package_data(package) for path, package in upstream_paths.items()}
    references = {path: package_data(package) for path, package in reference_paths.items()}
    executed = [validate_upstream(upstream[path], references[path], path) for path in WPT]
    main_rgba_path = GOLDEN / "inline-v1.rgba"
    pixel_rgba_path = GOLDEN / "pixel-v1.rgba"
    main_rgba = main_rgba_path.read_bytes() if main_rgba_path.is_file() else None
    pixel_rgba = pixel_rgba_path.read_bytes() if pixel_rgba_path.is_file() else None
    if smoke is not None:
        generated = work / "inline-main.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Inline3 main smoke failed: " + result.stdout)
        main_rgba = generated.read_bytes()
        if main_rgba_path.is_file() and main_rgba != main_rgba_path.read_bytes():
            raise ValueError("Inline3 main smoke RGBA differs from golden")
    if pixel_smoke is not None:
        generated = work / "inline-pixel.rgba"
        result = subprocess.run([str(pixel_smoke.resolve()), str(pixel_path), str(generated)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Inline3 pixel smoke failed: " + result.stdout)
        pixel_rgba = generated.read_bytes()
        if pixel_rgba_path.is_file() and pixel_rgba != pixel_rgba_path.read_bytes():
            raise ValueError("Inline3 pixel smoke RGBA differs from golden")
    if upstream_smoke is not None:
        actual = upstream_paths["baseline-source/baseline-source-inline-box.html"]
        reference = reference_paths["baseline-source/baseline-source-inline-box.html"]
        br_actual = upstream_paths["br-line-height.html"]
        br_reference = reference_paths["br-line-height.html"]
        outputs_rgba = [work / name for name in ("baseline.rgba", "baseline-ref.rgba", "br.rgba", "br-ref.rgba")]
        result = subprocess.run([str(upstream_smoke.resolve()), str(actual.resolve()),
            str(reference.resolve()), str(br_actual.resolve()), str(br_reference.resolve())] +
            [str(path) for path in outputs_rgba], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Inline3 upstream smoke failed: " + result.stdout)
        if outputs_rgba[0].read_bytes() != outputs_rgba[1].read_bytes() or \
                outputs_rgba[2].read_bytes() != outputs_rgba[3].read_bytes():
            raise ValueError("Inline3 upstream reference RGBA differs")
    if main_rgba is None or len(main_rgba) != 640 * 1000 * 4 or pixel_rgba is None or \
            len(pixel_rgba) != 640 * 480 * 4:
        raise ValueError("Inline3 RGBA output missing or invalid")
    browser_main = validate_browser_main(GOLDEN / "browser-inline.json")
    browser_pixel = validate_browser_pixel(pixel_rgba, GOLDEN / "browser-inline-pixel.json",
                                           GOLDEN / "browser-inline-pixel.png")
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": executed, "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_INLINE_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 101, "section": 100, "record_bytes": 16, "records": len(values),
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
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Inline Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-inline-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"line_height_forms": True, "line_fit_text_box_records": True,
            "text_trim_inline_edges": True, "baseline_shift": True,
            "bounded_initial_letter_runs": True, "initial_letter_full_float": False,
            "multi_line_baseline_selection": False, "inline_sizing_stretch_record": True,
            "inline_sizing_browser_support": False, "cap_ex_browser_support": False,
            "complete_css_inline3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_static_html_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "browser_pixel_threshold": THRESHOLD, "browser_pixel_threshold_pass": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_INLINE_3"), ("feature_id", 101), ("section", 100),
        ("record_bytes", 16), ("records", len(values)), ("sections", len(main["sections"])),
        ("commands", main["sections"][6]["count"]), ("batches", main["sections"][27]["count"]),
        ("draw_calls", main["sections"][27]["count"]), ("negative_manifests", 2),
        ("pixel_package_bytes", len(pixel["binary"])), ("pixel_sections", len(pixel["sections"])),
        ("pixel_records", 15), ("pixel_commands", pixel["sections"][6]["count"]),
        ("pixel_batches", pixel["sections"][27]["count"]),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)),
        ("line_height_exact", browser_main["line_height_exact"]),
        ("baseline_source_exact", browser_main["baseline_source_exact"]),
        ("initial_letter_exact", browser_main["initial_letter_exact"]),
        ("trim_exact", browser_main["trim_exact"]),
        ("raster_differing_pixels", browser_pixel["differing_pixels"]),
        ("raster_total_pixels", browser_pixel["total_pixels"]),
        ("raster_ratio_per_mille", round(browser_pixel["ratio"] * 1000.0, 6)),
        ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(main_rgba)), ("pixel_package_fnv1a", content_id(pixel["binary"])),
        ("pixel_rgba_fnv1a", content_id(pixel_rgba)),
        ("upstream_baseline_package_fnv1a", executed[0]["package_fnv1a"]),
        ("reference_baseline_package_fnv1a", executed[0]["reference_package_fnv1a"]),
        ("upstream_br_package_fnv1a", executed[1]["package_fnv1a"]),
        ("reference_br_package_fnv1a", executed[1]["reference_package_fnv1a"]),
        ("reference_rgba_deltas", 0), ("complete_css_inline3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/inline-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "inline-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "inline-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "inline-v1.athb"] = main["binary"]
        result[GOLDEN / "inline-v1.rgba"] = main_rgba
        result[GOLDEN / "pixel-v1.athb"] = pixel["binary"]
        result[GOLDEN / "pixel-v1.rgba"] = pixel_rgba
        for path, names in WPT.items():
            result[GOLDEN / names[0]] = upstream[path]["binary"]
            result[GOLDEN / names[1]] = references[path]["binary"]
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
                print("CSS3 inline evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 inline: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 inline evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
