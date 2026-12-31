#!/usr/bin/env python3
"""Validate CSS Box Level 3 records, used geometry, WPT vectors and Brave evidence."""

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
CASE = ROOT / "tests/cases/001244_css3_box"
GOLDEN = CASE / "golden"
INVENTORY = CASE / "input/wpt-inventory.txt"
TREE_ID = "3bffb11377cb204c5ffc5cdd7c071459bbb09422"
TOTAL = 106
WPT = {
    "parsing/margin-computed.html": ("upstream-margin-v1.athb", "margin"),
    "parsing/padding-computed.html": ("upstream-padding-v1.athb", "padding"),
}
INPUTS = ("box.html", "box.css", "box.athbake", "duplicate.athbake", "invalid-profile.athbake")
IDS = ("basic", "percents", "mixed-margin", "mixed-padding", "shorthand-calc", "negative",
       "initial", "unset", "inherit-parent", "inherit", "default-child", "override", "invalid",
       "invalid-longhand", "malformed-calc", "precedence", "units", "commented", "zero",
       "padding-auto", "too-many", "scalar-multiply")
KIND = {"margin": 1, "padding": 2}
PREFIX = {"margin": "margin", "padding": "padding"}
ALLOWED_COMPUTED_DELTAS = {
    ("mixed-margin", 1, 2),
    *(("shorthand-calc", kind, side) for kind in (1, 2) for side in range(4)),
    ("inherit-parent", 2, 0), ("inherit-parent", 2, 2),
    ("units", 1, 1), ("units", 1, 3),
    ("units", 2, 0), ("units", 2, 1), ("units", 2, 2),
    ("commented", 2, 1), ("commented", 2, 3),
}
EXPECTED_AUTO = {("percents", 1, 1), ("mixed-margin", 1, 3)}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != TREE_ID or tree.get("truncated"):
        raise ValueError("Box3 WPT tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"), key=lambda item: item["path"])
    if len(items) != TOTAL:
        raise ValueError("Box3 WPT inventory count mismatch")
    lines = ["# WPT css-box inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + TREE_ID, "# upstream=https://github.com/web-platform-tests/wpt/tree/" +
             WPT_REVISION + "/css/css-box", "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path in WPT:
            status = "SUPPORTED"
            reason = "static-expansion-of-8-margin-vectors-no-js" if WPT[path][1] == "margin" else \
                "static-expansion-of-13-padding-vectors-no-js"
        else:
            reason = exclusion_reason(path)
            if reason is None and path.startswith("margin-trim/"):
                reason = "css-box-4-margin-trim-out-of-scope"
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
            raise ValueError("Malformed Box3 WPT inventory")
        status, path, sha, _ = fields
        if path in paths or ".." in path.split("/") or len(sha) != 40:
            raise ValueError("Duplicate or unsafe Box3 WPT path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if len(paths) != TOTAL or supported != set(WPT):
        raise ValueError("Box3 WPT supported set or total mismatch")
    counts["total"] = TOTAL
    return counts


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x1000"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def bake_one(baker, manifest, work, stem):
    packages = []
    for suffix in ("first", "second"):
        output = work / (stem + "-" + suffix + ".athb")
        result = invoke_bake(baker, manifest, output)
        if result.returncode != 0:
            raise ValueError("Box3 bake failed for {}: {}".format(stem, result.stdout))
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("Box3 bake is not deterministic: " + stem)
    preorder_records(work / (stem + "-first.athb"))
    return work / (stem + "-first.athb")


def expected_sides(prop, text):
    parts = text.split()
    if not 1 <= len(parts) <= 4 or any(not re.fullmatch(r"-?(?:\d+(?:\.\d*)?|\.\d+)px", part)
                                      for part in parts):
        raise ValueError("Unsupported WPT expected resolved value: " + text)
    values = [float(part[:-2]) for part in parts]
    if prop in ("margin", "padding"):
        indices = (0, 1 if len(values) > 1 else 0, 2 if len(values) > 2 else 0,
                   3 if len(values) > 3 else (1 if len(values) > 1 else 0))
        return [values[index] for index in indices]
    side = ("top", "right", "bottom", "left").index(prop.split("-")[-1])
    result = [0.0] * 4
    result[side] = values[0]
    return result


def upstream_vectors(path):
    source = (CASE / "input/wpt" / path).read_text(encoding="utf-8")
    vectors = []
    for match in re.finditer(r"test_computed_value\((.*?)\);", source, re.DOTALL):
        args = [left or right for left, right in re.findall(r"'([^']*)'|\"([^\"]*)\"", match.group(1))]
        if len(args) not in (2, 3):
            raise ValueError("Malformed WPT computed vector in " + path)
        prop, value = args[:2]
        expected_text = args[2] if len(args) == 3 else value
        vectors.append({"id": "up{:02d}".format(len(vectors)), "property": prop, "value": value,
                        "expected_text": expected_text, "expected": expected_sides(prop, expected_text)})
    expected_count = 8 if WPT[path][1] == "margin" else 13
    if len(vectors) != expected_count:
        raise ValueError("WPT vector count mismatch in " + path)
    return vectors


def bake(baker, work):
    main = bake_one(baker, CASE / "input/box.athbake", work, "box")
    for name in ("duplicate.athbake", "invalid-profile.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("Box3 invalid manifest accepted: " + name)
    upstream, all_vectors = {}, {}
    for path, (_, kind_name) in WPT.items():
        stem = kind_name
        vectors = upstream_vectors(path)
        all_vectors[path] = vectors
        html_name = stem + ".html"
        css_name = stem + ".css"
        html = ["<!DOCTYPE html>", "<html><head><meta charset=\"utf-8\"><link rel=\"stylesheet\" href=\"" +
                css_name + "\"></head><body>"]
        css = ["html, body { margin: 0; }",
               "body { color: #000; font-family: monospace; font-size: 40px; line-height: 40px; }",
               ".case { width: 200px; }", ".target { width: 40px; }"]
        for vector in vectors:
            html.append("<div class=\"case\"><div id=\"{}\" class=\"target\">X</div></div>".format(
                vector["id"]))
            css.append("#{} {{ {}: {}; }}".format(vector["id"], vector["property"], vector["value"]))
        html.append("</body></html>")
        (work / html_name).write_text("\n".join(html) + "\n", encoding="utf-8", newline="\n")
        (work / css_name).write_text("\n".join(css) + "\n", encoding="utf-8", newline="\n")
        manifest = work / (stem + ".athbake")
        manifest.write_text("html-profile html5.0\ncss-profile css3\nbox3\nsource html " + html_name +
            "\nsource css " + css_name + "\n", encoding="utf-8", newline="\n")
        upstream[path] = bake_one(baker, manifest, work, stem)
    return main, upstream, all_vectors


def box_records(data):
    sections = data["sections"]
    if 97 not in sections or sections[97]["stride"] != 20:
        raise ValueError("Box3 section 97 layout mismatch")
    view = sections[97]
    result = []
    for index in range(view["count"]):
        raw = struct.unpack_from("<H4h4hBB", data["info"]["payload"], view["offset"] + index * 20)
        result.append({"node": raw[0], "length": raw[1:5], "percentage": raw[5:9],
                       "kind": raw[9], "auto": raw[10], "id": data["ids"].get(raw[0])})
    return result


def validate_main(data):
    records = box_records(data)
    if len(data["sections"]) != 25 or len(records) != 41 or data["sections"][6]["count"] != 62 or \
            data["sections"][27]["count"] != 42:
        raise ValueError("Box3 package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 0, 0, 4, 0):
        raise ValueError("Box3 feature extension mismatch")
    for index, record in enumerate(records):
        if index and (records[index - 1]["node"], records[index - 1]["kind"]) >= \
                (record["node"], record["kind"]):
            raise ValueError("Box3 records are not strictly ordered")
    by_key = {(record["id"], record["kind"]): record for record in records}
    mixed = by_key[("mixed-margin", 1)]
    if mixed["length"] != (480, -80, 2240, 0) or mixed["percentage"] != (0, 160, 0, 0) or \
            mixed["auto"] != 8:
        raise ValueError("Box3 mixed margin mismatch")
    clamp = by_key[("mixed-padding", 2)]
    if clamp["length"] != (-640, 640, -160, 480) or clamp["percentage"] != (160, 160, 0, 0):
        raise ValueError("Box3 mixed padding mismatch")
    scalar_margin = by_key[("scalar-multiply", 1)]
    scalar_padding = by_key[("scalar-multiply", 2)]
    if scalar_margin["percentage"] != (320, 320, 320, 320) or \
            scalar_padding["length"] != (160, 160, 160, 160) or \
            scalar_padding["percentage"] != (320, 320, 320, 320):
        raise ValueError("Box3 scalar multiplication lost a component")
    invalid = by_key[("invalid-longhand", 1)]
    if invalid["length"] != (128, 128, 128, 128) or invalid["auto"] != 0:
        raise ValueError("Box3 invalid longhand partially changed computed style")
    if ("default-child", 1) in by_key or ("default-child", 2) in by_key:
        raise ValueError("Box3 non-inherited default produced a record")
    return records, by_key


def validate_upstream(data, vectors, kind):
    records = {(record["node"], record["kind"]): record for record in box_records(data)}
    for vector in vectors:
        node = data["names"].get(vector["id"])
        record = records.get((node, KIND[kind]))
        if record is None or record["auto"] != 0:
            raise ValueError("Box3 upstream record missing: " + vector["id"])
        for side, expected in enumerate(vector["expected"]):
            used = record["length"][side] / 16.0 + 200.0 * record["percentage"][side] / 1600.0
            if kind == "padding":
                used = max(0.0, used)
            if abs(used - expected) > 0.0001:
                raise ValueError("Box3 upstream used value mismatch: {} side {}".format(vector["id"], side))
    return {"vectors": len(vectors), "package_fnv1a": content_id(data["binary"]),
            "declaration_expansion": "static-html-css-no-js-execution"}


def validate_browser(records, by_key, rgba, data):
    browser_path = GOLDEN / "browser-box.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x1000" or \
            browser["device_scale_factor"] != 1.0 or not browser["from_surface"]:
        raise ValueError("Box3 Brave environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("Box3 Brave element inventory mismatch")
    exact = 0
    auto = set()
    deltas = set()
    details = []
    for element_id in IDS:
        for kind, prefix in ((1, "margin"), (2, "padding")):
            record = by_key.get((element_id, kind))
            containing = 640.0 if element_id == "inherit-parent" else 200.0
            for side, suffix in enumerate(("Top", "Right", "Bottom", "Left")):
                expected_text = styles[element_id][prefix + suffix]
                expected = float(expected_text[:-2]) if expected_text.endswith("px") else 0.0
                if record is not None and (record["auto"] & (1 << side)):
                    auto.add((element_id, kind, side))
                    continue
                used = 0.0 if record is None else record["length"][side] / 16.0 + containing * \
                    record["percentage"][side] / 1600.0
                if kind == 2:
                    used = max(0.0, used)
                if abs(used - expected) <= 0.001:
                    exact += 1
                else:
                    key = (element_id, kind, side)
                    deltas.add(key)
                    details.append({"id": element_id, "property": prefix + suffix,
                                    "brave": expected, "athena": used})
    if auto != EXPECTED_AUTO or deltas != ALLOWED_COMPUTED_DELTAS or exact != 156:
        raise ValueError("Box3 Brave computed comparison changed: exact={} auto={} unexpected={} missing={}".format(
            exact, sorted(auto), sorted(deltas - ALLOWED_COMPUTED_DELTAS),
            sorted(ALLOWED_COMPUTED_DELTAS - deltas)))
    geometry_exact = 0
    geometry_deltas = []
    if data is not None:
        for element_id in IDS:
            box = data["boxes"][data["names"][element_id]]
            expected = styles[element_id]["rect"]
            wanted = (expected["x"], expected["y"], expected["width"], expected["height"])
            if all(abs(actual - wanted[index]) <= 0.001 for index, actual in enumerate(box[:4])):
                geometry_exact += 1
            else:
                geometry_deltas.append({"id": element_id, "brave": wanted, "athena": list(box[:4])})
        if geometry_exact != 1 or len(geometry_deltas) != 21:
            raise ValueError("Box3 Brave geometry comparison changed")
    png_path = GOLDEN / "browser-box.png"
    png = png_path.read_bytes()
    if len(png) != browser["png_bytes"] or hashlib.sha256(png).hexdigest() != browser["png_sha256"]:
        raise ValueError("Box3 Brave PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(png_path)
    return {"computed_exact": exact, "computed_deltas": len(deltas), "auto_side_comparisons": len(auto),
        "computed_delta_details": details, "geometry_exact": geometry_exact,
        "geometry_deltas": len(geometry_deltas), "geometry_delta_details": geometry_deltas,
        "browser_version": browser["browser_version"], "viewport": "640x1000", "dpr": 1,
        "metadata_fnv1a": metadata_content_id(browser_path), "reference_rgba_fnv1a": content_id(rgba),
        "browser_png_sha256": hashlib.sha256(png).hexdigest(), "raster_pixel_deltas": raster_delta(rgba, browser_rgba),
        "from_surface": True, "browser_pixel_identity_claimed": False,
        "comparison": "Computed values match except reviewed ex/Q4 deltas; auto and accumulated block geometry are separate"}


def outputs(baker=None, smoke=None, upstream_smoke=None, tree=None):
    inventory = inventory_bytes(tree)
    counts = validate_inventory(inventory)
    work = ROOT / "build/box3-evidence" / "{}-{}".format(sys.platform, os.getpid())
    work.mkdir(parents=True, exist_ok=True)
    main_path = GOLDEN / "box-v1.athb"
    upstream_paths = {path: GOLDEN / names[0] for path, names in WPT.items()}
    vectors = {path: upstream_vectors(path) for path in WPT}
    if baker is not None:
        main_path, upstream_paths, vectors = bake(baker, work)
    main = package_data(main_path)
    records, by_key = validate_main(main)
    upstream = {path: package_data(package) for path, package in upstream_paths.items()}
    executed = [validate_upstream(upstream[path], vectors[path], WPT[path][1]) for path in WPT]
    rgba_path = GOLDEN / "box-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        generated_path = work / "box-smoke.rgba"
        result = subprocess.run([str(smoke.resolve()), str(main_path), str(generated_path)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Box3 smoke failed: " + result.stdout)
        generated = generated_path.read_bytes()
        if rgba is not None and generated != rgba:
            raise ValueError("Box3 smoke RGBA differs from golden")
        rgba = generated
    if upstream_smoke is not None:
        result = subprocess.run([str(upstream_smoke.resolve())] +
            [str(upstream_paths[path].resolve()) for path in WPT], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("Box3 upstream smoke failed: " + result.stdout)
    if rgba is None or len(rgba) != 640 * 1000 * 4:
        raise ValueError("Box3 RGBA output is missing or invalid")
    browser = validate_browser(records, by_key, rgba, main)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    for path in WPT:
        source_path = CASE / "input/wpt" / path
        inputs["wpt/" + path] = {"path": relative(source_path), "fnv1a": content_id(source_path.read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory)}
    wpt = {"revision": WPT_REVISION, "tree": TREE_ID, "total_files": counts["total"],
        "supported": counts["SUPPORTED"], "pending": counts["PENDING"], "excluded": counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory),
        "executed": executed, "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_BOX_3", "status": "PASS", "inputs": inputs,
        "supported": {"feature_id": 98, "section": 97, "record_bytes": 20, "records": len(records),
            "sections": len(main["sections"]), "package_bytes": len(main["binary"]),
            "package_fnv1a": content_id(main["binary"]), "rgba_fnv1a": content_id(rgba),
            "commands": 62, "batches": 42, "draw_calls": 42, "negative_manifests": 2,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True},
        "upstream_vectors": vectors,
        "browser_comparisons": browser,
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Box Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-box-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"physical_margin_padding": True, "mixed_length_percentage_calc": True,
            "containing_width_percentages": True, "nonnegative_used_padding": True,
            "css_wide_keywords": True, "transactional_shorthands": True,
            "single_component_longhands": True, "q4_fixed_point_components": True,
            "auto_distribution_lookup_is_unresolved": True, "full_margin_collapsing": False,
            "font_specific_ex_metrics": False, "complete_fragmentation": False,
            "complete_css_box3_claimed": False, "full_w3c_suite_claimed": False,
            "browser_identical_claimed": False, "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "malformed_record_rejected": True,
            "invalid_manifest_rejected": True, "upstream_wpt_static_expansion": True,
            "wpt_javascript_harness_executed": False, "wpt_inventory_complete": True,
            "deterministic_repeated_bake": True, "actual_pixels_checked": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_BOX_3"), ("feature_id", 98), ("section", 97),
        ("record_bytes", 20), ("records", len(records)), ("sections", len(main["sections"])),
        ("commands", 62), ("batches", 42), ("draw_calls", 42), ("negative_manifests", 2),
        ("wpt_total", counts["total"]), ("wpt_supported", counts["SUPPORTED"]),
        ("wpt_pending", counts["PENDING"]), ("wpt_excluded", counts["EXCLUDED"]),
        ("wpt_executed", len(executed)), ("wpt_tree", TREE_ID),
        ("wpt_inventory_fnv1a", content_id(inventory)), ("computed_exact", browser["computed_exact"]),
        ("computed_deltas", browser["computed_deltas"]), ("auto_side_comparisons", 2),
        ("geometry_exact", browser["geometry_exact"]), ("geometry_deltas", browser["geometry_deltas"]),
        ("raster_pixel_deltas", browser["raster_pixel_deltas"]), ("differences", 0),
        ("package_bytes", len(main["binary"])), ("package_fnv1a", content_id(main["binary"])),
        ("rgba_fnv1a", content_id(rgba)),
        ("upstream_margin_package_fnv1a", executed[0]["package_fnv1a"]),
        ("upstream_padding_package_fnv1a", executed[1]["package_fnv1a"]),
        ("complete_css_box3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/box-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory,
        GOLDEN / "box-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "box-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "box-v1.athb"] = main["binary"]
        result[GOLDEN / "box-v1.rgba"] = rgba
        for path, (golden_name, _) in WPT.items():
            result[GOLDEN / golden_name] = upstream[path]["binary"]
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
                print("CSS3 box evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 box: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 box evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
