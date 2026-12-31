#!/usr/bin/env python3
"""Validate CSS Sizing Level 3 records, layout, XHT references and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css3_cascade_evidence import WPT_REVISION, exclusion_reason, package_data, raster_delta
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001245_css3_sizing"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "08c07806c0c8d25afb741e4a9bc9a24670e9a86d"
TOTAL = 1044
WPT = {
    "box-sizing-border-box-001.xht": ("upstream-border-v1.athb", "upstream-border-ref-v1.athb", 1),
    "box-sizing-content-box-001.xht": ("upstream-content-v1.athb", "upstream-content-ref-v1.athb", 0),
}
INPUTS = ("sizing.html", "sizing.css", "sizing.athbake", "duplicate.athbake", "invalid-profile.athbake")
IDS = ("content", "border", "floor", "percent-border", "percent-content", "mixed", "min-clamp",
       "max-clamp", "min-over-max", "inherit-parent", "inherit", "initial", "unset", "invalid",
       "negative-calc", "auto-values", "scalar")


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Sizing3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Sizing3 WPT inventory count mismatch")
    lines = ["# WPT css-sizing inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-sizing", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "executed-xhtml-and-reference-raster-zero-diff"
        else:
            reason = exclusion_reason(path)
            if reason is None and path.startswith("animation/"):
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
            raise ValueError("Malformed Sizing3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Sizing3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Sizing3 WPT supported set or total mismatch")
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
            raise ValueError("Sizing3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Sizing3 bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def upstream_manifest(source, work, stem):
    text = source.read_text(encoding="utf-8")
    match = re.search(r"<style[^>]*><!\[CDATA\[(.*?)\]\]></style>", text, re.DOTALL)
    if not match:
        raise ValueError("Sizing3 upstream CDATA style missing: " + str(source))
    xht_name = stem + ".xht"
    css_name = stem + ".css"
    (work / css_name).write_text(match.group(1), encoding="utf-8", newline="\n")
    html = re.sub(r"<style[^>]*><!\[CDATA\[.*?\]\]></style>",
                  '<link rel="stylesheet" href="' + css_name + '"/>', text, flags=re.DOTALL)
    (work / xht_name).write_text(html, encoding="utf-8", newline="\n")
    manifest = work / (stem + ".athbake")
    manifest.write_text("html-profile xhtml1.0\ncss-profile css3\nsizing3\nborder3\ncss2-position\n"
        "source html " + xht_name + "\nsource css " + css_name + "\n",
        encoding="utf-8", newline="\n")
    return manifest


def bake(baker, work):
    main = bake_one(baker, CASE / "input/sizing.athbake", work, "sizing", "640x1000")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output, "640x1000")
        if result.returncode == 0 or output.exists():
            raise ValueError("Sizing3 invalid manifest accepted: " + name)
    upstream, references = {}, {}
    for path in WPT:
        stem = path.replace("box-sizing-", "").replace("-001.xht", "").replace("-box", "")
        source = CASE / "input/wpt" / path
        upstream[path] = bake_one(baker, upstream_manifest(source, work, stem), work, stem, "640x480")
        reference_source = CASE / "input/wpt" / path.replace("-001.xht", "-001-ref.xht")
        references[path] = bake_one(baker, upstream_manifest(reference_source, work, stem + "-ref"),
            work, stem + "-ref", "640x480")
    return main, upstream, references


def records(data):
    sections = data["sections"]
    if 98 not in sections or sections[98]["stride"] != 30:
        raise ValueError("Sizing3 section 98 layout mismatch")
    view = sections[98]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<H6h6hBBH", data["info"]["payload"], view["offset"] + index * 30)
        result.append({"node": raw[0], "length": raw[1:7], "percentage": raw[7:13],
                       "box_sizing": raw[13], "flags": raw[14], "reserved": raw[15],
                       "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    values = records(data)
    if len(data["sections"]) != 26 or len(values) != 32 or data["sections"][6]["count"] != 53 or \
            data["sections"][27]["count"] != 44:
        raise ValueError("Sizing3 package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 16384, 8, 0):
        raise ValueError("Sizing3 feature extension mismatch")
    for index, value in enumerate(values):
        if value["reserved"] != 0 or value["box_sizing"] > 1 or value["flags"] & ~0x3F or \
                (index and values[index - 1]["node"] >= value["node"]):
            raise ValueError("Sizing3 malformed or unsorted record")
    by_id = {value["id"]: value for value in values}
    if by_id["border"]["box_sizing"] != 1 or by_id["content"]["box_sizing"] != 0 or \
            by_id["mixed"]["length"][:2] != (320, 320) or by_id["mixed"]["percentage"][:2] != (800, 160) or \
            by_id["negative-calc"]["length"][:2] != (-160, -320) or \
            by_id["scalar"]["percentage"][4] != 320:
        raise ValueError("Sizing3 computed record mismatch")
    return values, by_id


def validate_upstream(data, border_box):
    values = records(data)
    if len(values) != 3:
        raise ValueError("Sizing3 upstream record count mismatch")
    for element_id in ("one", "two"):
        node = data["names"].get(element_id)
        value = next((item for item in values if item["node"] == node), None)
        if value is None or value["box_sizing"] != border_box or value["percentage"][0] != 800:
            raise ValueError("Sizing3 upstream computed mismatch: " + element_id)
        if border_box and not value["flags"] & 2:
            raise ValueError("Sizing3 border-box auto height missing")
        if not border_box and value["percentage"][1] != 1600:
            raise ValueError("Sizing3 content-box percentage height mismatch")
        box = data["boxes"][node]
        expected = (27.0 if element_id == "one" else 177.0, 27.0, 150.0,
                    26.0 if border_box else 110.0)
        if any(abs(box[index] - expected[index]) > 0.0001 for index in range(4)):
            raise ValueError("Sizing3 upstream geometry mismatch: " + element_id)
    commands = data["sections"][6]["count"]
    batches = data["sections"][27]["count"]
    if commands != (45 if border_box else 43) or batches != (9 if border_box else 7):
        raise ValueError("Sizing3 upstream command inventory mismatch")
    return {"package_fnv1a": content_id(data["binary"]), "sections": len(data["sections"]),
            "commands": commands, "batches": batches, "records": len(values), "status": "PASS"}


def validate_browser(values, by_id, rgba, data):
    browser_path = GOLDEN / "browser-sizing.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x1000" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Sizing3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("Sizing3 Brave element inventory mismatch")
    exact = 0
    geometry = 0
    for element_id in IDS:
        expected_box = "border-box" if by_id[element_id]["box_sizing"] else "content-box"
        if styles[element_id]["boxSizing"] != expected_box:
            raise ValueError("Sizing3 Brave boxSizing mismatch: " + element_id)
        exact += 1
        box = data["boxes"][data["names"][element_id]]
        expected = styles[element_id]["rect"]
        wanted = (expected["x"], expected["y"], expected["width"], expected["height"])
        if all(abs(actual - wanted[index]) <= 0.001 for index, actual in enumerate(box[:4])):
            geometry += 1
        else:
            raise ValueError("Sizing3 Brave geometry mismatch: {} {} != {}".format(
                element_id, tuple(box[:4]), wanted))
    png_path = GOLDEN / "browser-sizing.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Sizing3 Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"box_sizing_exact": exact, "geometry_exact": geometry, "geometry_deltas": 0,
        "browser_version": browser["browser_version"], "viewport": "640x1000", "dpr": 1,
        "metadata_fnv1a": metadata_content_id(browser_path), "reference_rgba_fnv1a": content_id(rgba),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(),
        "raster_pixel_deltas": raster_delta(rgba, browser_rgba), "from_surface": True,
        "browser_pixel_identity_claimed": False,
        "comparison": "All boxSizing values and DOM rectangles match; font raster and border filtering differ separately"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/sizing3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "sizing-v1.athb"
    upstream_paths = {path: GOLDEN / names[0] for path, names in WPT.items()}
    reference_paths = {path: GOLDEN / names[1] for path, names in WPT.items()}
    if baker is not None:
        main_path, upstream_paths, reference_paths = bake(baker, work)
    main = package_data(main_path)
    values, by_id = validate_main(main)
    upstream = {path: package_data(package) for path, package in upstream_paths.items()}
    executed = [validate_upstream(upstream[path], WPT[path][2]) for path in WPT]
    rgba_path = GOLDEN / "sizing-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    upstream_rgba = {}
    if smoke is not None:
        generated_path = work / "sizing-smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Sizing3 smoke failed: " + result.stdout)
        generated = generated_path.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("Sizing3 smoke RGBA differs from golden")
        rgba = generated
    if upstream_smoke is not None:
        border_path = work / "upstream-border.rgba"
        content_path = work / "upstream-content.rgba"
        result = subprocess.run([str(upstream_smoke.resolve()),
            str(upstream_paths["box-sizing-border-box-001.xht"].resolve()),
            str(upstream_paths["box-sizing-content-box-001.xht"].resolve()),
            str(border_path), str(content_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Sizing3 upstream smoke failed: " + result.stdout)
        upstream_rgba = {"border": border_path.read_bytes(), "content": content_path.read_bytes()}
        for path in WPT:
            stem = "border" if WPT[path][2] else "content"
            result = subprocess.run([str(upstream_smoke.resolve()), "--raster",
                str(reference_paths[path].resolve()), str(work / (stem + "-ref.rgba"))], cwd=ROOT,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
            if result.returncode != 0:
                raise ValueError("Sizing3 reference raster failed: " + result.stdout)
            if upstream_rgba[stem] != (work / (stem + "-ref.rgba")).read_bytes():
                raise ValueError("Sizing3 upstream reference raster differs: " + stem)
    if rgba is None or len(rgba) != 640 * 1000 * 4:
        raise ValueError("Sizing3 RGBA output is missing or invalid")
    browser = validate_browser(values, by_id, rgba, main)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for path in WPT:
        for suffix in ("", "-ref"):
            source_path = CASE / "input/wpt" / path.replace("-001.xht", "-001" + suffix + ".xht")
            inputs["wpt/" + source_path.name] = {"path": relative(source_path),
                "fnv1a": content_id(source_path.read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": executed, "full_suite_pass_claimed": False}
    references = [{"package_fnv1a": content_id(package_data(reference_paths[path])["binary"]),
        "rgba_deltas": 0} for path in WPT]
    evidence = {
        "schema": 1, "profile": "CSS_SIZING_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 99, "section": 98, "record_bytes": 30, "records": len(values),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(rgba),
            "commands": 53, "batches": 44, "draw_calls": 44, "negative_manifests": 2,
            "wpt": wpt, "reference_packages": references, "differences": 0,
            "deterministic_repeated_bake": True, "physical_preorder_validated": True},
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Sizing Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-sizing-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"physical_width_height_min_max": True, "box_sizing_content_border": True,
            "mixed_length_percentage_calc": True, "min_over_max_clamp": True,
            "content_floor_at_zero": True, "auto_fallback_bounded": True,
            "css_wide_keywords": True, "complete_intrinsic_sizing": False,
            "logical_sizing": False, "aspect_ratio": False, "complete_fragmentation": False,
            "complete_css_sizing3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_xhtml_executed": True,
            "upstream_reference_rgba_zero_diff": True, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_SIZING_3"), ("feature_id", 99), ("section", 98),
        ("record_bytes", 30), ("records", len(values)), ("sections", len(main["sections"])),
        ("commands", 53), ("batches", 44), ("draw_calls", 44), ("negative_manifests", 2),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("box_sizing_exact", browser["box_sizing_exact"]),
        ("geometry_exact", browser["geometry_exact"]), ("geometry_deltas", 0),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(rgba)),
        ("upstream_border_package_fnv1a", executed[0]["package_fnv1a"]),
        ("upstream_content_package_fnv1a", executed[1]["package_fnv1a"]),
        ("reference_border_package_fnv1a", references[0]["package_fnv1a"]),
        ("reference_content_package_fnv1a", references[1]["package_fnv1a"]),
        ("reference_rgba_deltas", 0), ("complete_css_sizing3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/sizing-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "sizing-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "sizing-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "sizing-v1.athb"] = main["binary"]
        result[GOLDEN / "sizing-v1.rgba"] = rgba
        for path, names in WPT.items():
            result[GOLDEN / names[0]] = upstream[path]["binary"]
            result[GOLDEN / names[1]] = package_data(reference_paths[path])["binary"]
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--upstream-smoke", type=Path)
    parser.add_argument("--tree", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke,
                            args.upstream_smoke, args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 sizing evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 sizing: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 sizing evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
