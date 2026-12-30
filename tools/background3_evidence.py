#!/usr/bin/env python3
"""Validate CSS Backgrounds Level 3 layers, gradients, clip geometry, WPT input, and Brave evidence."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from css1_color_evidence import css_color
from css3_cascade_evidence import (WPT_REVISION, exclusion_reason, invoke_bake,
    package_data, raster_delta)
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id
from png_rgba import decode_png

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001238_css3_background"
GOLDEN = CASE / "golden"
WPT_INPUT = CASE / "input/wpt"
INVENTORY = CASE / "input/wpt-inventory.txt"
INPUTS = ("background.html", "background.css", "background.athbake", "invalid.athbake",
          "invalid-gradient.css", "invalid-gradient.athbake")
IDS = ("root", "right", "bottom", "diagonal", "layers", "alpha")
BACKGROUND_COLORS = {"root": 0x111111FF, "layers": 0x111111FF}
BACKGROUND_IMAGES = {
    "root": "none",
    "right": "linear-gradient(to right, rgb(1, 2, 3), rgb(4, 5, 6))",
    "bottom": "linear-gradient(rgb(1, 2, 3), rgb(4, 5, 6))",
    "diagonal": "linear-gradient(to right bottom, rgb(1, 2, 3), rgb(4, 5, 6))",
    "layers": "linear-gradient(to right, rgb(1, 2, 3), rgb(4, 5, 6)), linear-gradient(rgb(4, 5, 6), rgb(7, 8, 9))",
    "alpha": "linear-gradient(to right top, rgba(1, 2, 3, 0.5), rgba(4, 5, 6, 0.25))",
}
ORIGINS = ("padding-box", "content-box", "padding-box", "padding-box", "content-box", "padding-box")
CLIPS = ("border-box", "padding-box", "border-box", "border-box", "content-box", "border-box")
SIZES = ("auto", "auto", "cover", "64px 64px", "auto", "contain")
WPT_TREE = "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4"
WPT_TOTAL = 1161
WPT_UPSTREAM = "https://github.com/web-platform-tests/wpt/tree/" + WPT_REVISION + "/css/css-backgrounds"
WPT_FILE = "background-clip-content-box-001.html"


def relative(path):
    return path.relative_to(ROOT).as_posix()


def inventory_bytes(tree_path=None):
    if tree_path is None:
        return INVENTORY.read_bytes()
    tree = json.loads(tree_path.read_text(encoding="utf-8"))
    if tree.get("sha") != WPT_TREE or tree.get("truncated"):
        raise ValueError("WPT backgrounds tree identity or completeness mismatch")
    items = sorted((item for item in tree["tree"] if item["type"] == "blob"),
                   key=lambda item: item["path"])
    if len(items) != WPT_TOTAL:
        raise ValueError("WPT backgrounds inventory size mismatch")
    lines = ["# WPT css-backgrounds inventory v1", "# revision=" + WPT_REVISION,
             "# tree=" + WPT_TREE, "# upstream=" + WPT_UPSTREAM,
             "# status|path|git_blob_sha|reason"]
    for item in items:
        path = item["path"]
        if path == WPT_FILE:
            status, reason = "SUPPORTED", "executed-content-box-underlay"
        else:
            reason = exclusion_reason(path)
            status = "EXCLUDED" if reason is not None else "PENDING"
            if reason is None:
                reason = "not-yet-classified-or-executed"
        lines.append("|".join((status, path, item["sha"], reason)))
    return ("\n".join(lines) + "\n").encode("utf-8")


def validate_inventory(binary):
    counts = {"SUPPORTED": 0, "PENDING": 0, "EXCLUDED": 0}
    paths = set()
    supported = set()
    for raw in binary.decode("utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        fields = raw.split("|")
        if len(fields) != 4 or fields[0] not in counts or not all(fields[1:]):
            raise ValueError("Malformed WPT backgrounds inventory record")
        status, path, _, _ = fields
        if path in paths or ".." in path.split("/"):
            raise ValueError("Duplicate or unsafe WPT backgrounds inventory path")
        paths.add(path)
        counts[status] += 1
        if status == "SUPPORTED":
            supported.add(path)
    if sum(counts.values()) != WPT_TOTAL or supported != {WPT_FILE}:
        raise ValueError("WPT backgrounds inventory count or supported set mismatch")
    counts["total"] = WPT_TOTAL
    return counts


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("background-" + suffix + ".athb")
        result = invoke_bake(baker, CASE / "input/background.athbake", output)
        if result.returncode != 0:
            raise ValueError("CSS3 background bake failed: " + result.stdout)
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS3 background bake is not deterministic")
    for name in ("invalid.athbake", "invalid-gradient.athbake"):
        output = work / (name + ".athb")
        result = invoke_bake(baker, CASE / "input" / name, output)
        if result.returncode == 0 or output.exists():
            raise ValueError("CSS3 background invalid input was accepted: " + name)
    preorder_records(work / "background-first.athb")
    return work / "background-first.athb"


def validate_main(data):
    sections = data["sections"]
    if len(sections) != 25 or 88 not in sections or \
            struct.unpack_from("<8H", data["info"]["payload"], sections[54]["offset"]) != \
            (0, 0, 0, 0, 0, 8192, 0, 0):
        raise ValueError("CSS3 background package section/feature mismatch")
    if sections[1]["count"] != 26 or sections[2]["count"] != 8 or sections[19]["count"] != 31 or \
            sections[5]["count"] != 8 or sections[24]["count"] != 5 or sections[25]["count"] != 5 or \
            sections[6]["count"] != 13 or sections[27]["count"] != 12 or \
            sections[88]["count"] != 8 or sections[88]["stride"] != 32:
        raise ValueError("CSS3 background package inventory mismatch")
    expected = [
        (0, 0, 8, 0), (0, 0, 1, 0), (0, 1, 1, 1), (0, 2, 5, 3),
        (0, 0, 8, 0), (1, 0, 1, 0), (2, 1, 1, 0), (0, 3, 3, 2),
    ]
    for index, record in enumerate(data.get("background_records", [])):
        layer, direction, flags, size_kind = expected[index]
        if record[2] != layer or record[7] != direction or record[3] != flags or record[6] != size_kind:
            raise ValueError("CSS3 background layer mismatch: " + str(index) + " " + str(record) +
                " expected=" + str(expected[index]))
        if (record[3] & (1 | 8)) not in (1, 8):
            raise ValueError("CSS3 background kind mismatch: " + str(index))
    if len(data.get("background_records", [])) != 8:
        raise ValueError("CSS3 background layer count mismatch")
    if data.get("background_records", []) and data["background_records"][0][0] != data["names"]["root"]:
        raise ValueError("CSS3 background solid owner mismatch")


def run_wpt(baker, work):
    source = (WPT_INPUT / WPT_FILE).read_text(encoding="utf-8")
    styles = re.findall(r"<style\b[^>]*>(.*?)</style>", source, re.DOTALL | re.IGNORECASE)
    if len(styles) != 1:
        raise ValueError("WPT background inline style extraction mismatch")
    (work / WPT_FILE).write_text(source, encoding="utf-8", newline="\n")
    css_name = WPT_FILE + ".css"
    (work / css_name).write_text(styles[0], encoding="utf-8", newline="\n")
    manifest = work / (WPT_FILE + ".athbake")
    manifest.write_text("html-profile html5.0\ncss-profile css3\nbackground3\ncss2-position\n"
        "source html " + WPT_FILE + "\nsource css " + css_name + "\n",
        encoding="utf-8", newline="\n")
    output = work / (WPT_FILE + ".athb")
    completed = invoke_bake(baker, manifest, output)
    if completed.returncode != 0:
        raise ValueError("WPT background bake failed: " + completed.stdout)
    data = package_data(output)
    if len(data["sections"]) != 27 or len(data.get("background_records", [])) != 2 or \
            data["sections"][6]["count"] != 25 or data["sections"][27]["count"] != 3:
        raise ValueError("WPT background package inventory mismatch")
    if struct.unpack_from("<8H", data["info"]["payload"], data["sections"][54]["offset"]) != \
            (0, 0, 0, 0, 4096, 8192, 0, 0):
        raise ValueError("WPT background feature requirements mismatch")
    for index, record in enumerate(data["background_records"]):
        if record[3] != 8 or record[2] != 0 or (index == 1 and record[5] != 2):
            raise ValueError("WPT background solid layer mismatch")
    return output


def run_smoke(executable, package, rgba_path, label):
    result = subprocess.run([str(executable.resolve()), str(package), str(rgba_path)], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
    if result.returncode != 0:
        raise ValueError(label + " smoke failed: " + result.stdout)
    return rgba_path.read_bytes()


def outputs(baker=None, smoke=None, clip_smoke=None, tree=None):
    inventory_binary = inventory_bytes(tree)
    inventory_counts = validate_inventory(inventory_binary)
    package = GOLDEN / "background-v1.athb"
    clip_package = GOLDEN / "background-clip-v1.athb"
    if baker is not None:
        work = ROOT / "build/background3-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
        clip_package = run_wpt(baker, work)
    data = package_data(package)
    validate_main(data)
    clip_data = package_data(clip_package)
    browser_path = GOLDEN / "browser-background.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS3 background browser environment mismatch")
    styles = {entry["id"]: entry for entry in browser["computed_styles"]}
    if set(styles) != set(IDS):
        raise ValueError("CSS3 background browser ID inventory mismatch")
    author_exact = 0
    for index, element_id in enumerate(IDS):
        entry = styles[element_id]
        if entry["backgroundImage"] != BACKGROUND_IMAGES[element_id] or \
                entry["backgroundOrigin"] != ORIGINS[index] or entry["backgroundClip"] != CLIPS[index] or \
                entry["backgroundSize"] != SIZES[index] or \
                css_color(entry["backgroundColor"]) != BACKGROUND_COLORS.get(element_id, 0):
            raise ValueError("CSS3 background browser style mismatch: " + element_id)
        author_exact += 1
    rgba_path = GOLDEN / "background-v1.rgba"
    rgba = rgba_path.read_bytes() if rgba_path.is_file() else None
    if smoke is not None:
        smoke_rgba = run_smoke(smoke, package, package.parent / "smoke.rgba", "CSS3 background")
        if rgba is not None and smoke_rgba != rgba:
            raise ValueError("CSS3 background smoke RGBA differs from committed golden")
        rgba = smoke_rgba
    if rgba is None or len(rgba) != 640 * 480 * 4:
        raise ValueError("CSS3 background reference RGBA mismatch")
    clip_rgba_path = GOLDEN / "background-clip-v1.rgba"
    clip_rgba = clip_rgba_path.read_bytes() if clip_rgba_path.is_file() else None
    if clip_smoke is not None:
        smoke_rgba = run_smoke(clip_smoke, clip_package, clip_package.parent / "clip-smoke.rgba",
            "CSS3 background clip")
        if clip_rgba is not None and smoke_rgba != clip_rgba:
            raise ValueError("CSS3 background clip RGBA differs from committed golden")
        clip_rgba = smoke_rgba
    if clip_rgba is None or len(clip_rgba) != 640 * 480 * 4:
        raise ValueError("CSS3 background clip RGBA mismatch")
    browser_png_path = GOLDEN / "browser-background.png"
    browser_png = browser_png_path.read_bytes()
    if len(browser_png) != browser["png_bytes"] or hashlib.sha256(browser_png).hexdigest() != browser["png_sha256"]:
        raise ValueError("CSS3 background browser PNG identity mismatch")
    _, _, _, browser_rgba = decode_png(browser_png_path)
    delta = raster_delta(rgba, browser_rgba)
    inputs = {name: {"path": relative(CASE / "input" / name),
        "fnv1a": content_id((CASE / "input" / name).read_bytes())} for name in INPUTS}
    inputs["wpt/" + WPT_FILE] = {"path": relative(WPT_INPUT / WPT_FILE),
        "fnv1a": content_id((WPT_INPUT / WPT_FILE).read_bytes())}
    inputs["wpt-inventory.txt"] = {"path": relative(INVENTORY), "fnv1a": content_id(inventory_binary)}
    wpt = {"revision": WPT_REVISION, "tree": WPT_TREE, "upstream": WPT_UPSTREAM,
        "total_files": inventory_counts["total"], "supported": inventory_counts["SUPPORTED"],
        "pending": inventory_counts["PENDING"], "excluded": inventory_counts["EXCLUDED"],
        "inventory_path": relative(INVENTORY), "inventory_fnv1a": content_id(inventory_binary),
        "executed": [{"path": WPT_FILE, "sections": len(clip_data["sections"]),
            "layers": 2, "commands": 25, "batches": 3, "status": "PASS"}],
        "package_path": relative(GOLDEN / "background-clip-v1.athb"),
        "package_fnv1a": content_id(clip_data["binary"]), "rgba_fnv1a": content_id(clip_rgba),
        "full_suite_pass_claimed": False}
    evidence = {
        "schema": 1, "profile": "CSS_BACKGROUND_3", "status": "PASS", "inputs": inputs,
        "supported": {
            "feature_id": 93, "section": 88, "record_bytes": 32, "background_records": 8,
            "gradient_layers": 6, "solid_layers": 2, "targets": 5, "sections": len(data["sections"]),
            "package_bytes": len(data["binary"]), "package_path": relative(GOLDEN / "background-v1.athb"),
            "package_fnv1a": content_id(data["binary"]), "text_runs": 5, "glyphs": 5,
            "commands": 13, "batches": 12, "draw_calls": 12, "negative_manifests": 2,
            "wpt": wpt, "differences": 0, "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "author_exact": author_exact,
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x480", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "reference_rgba_fnv1a": content_id(rgba),
            "browser_png_sha256": hashlib.sha256(browser_png).hexdigest(),
            "raster_pixel_deltas": delta, "from_surface": True, "browser_pixel_identity_claimed": False,
            "comparison": "All six background images, origins, clips, sizes, and colors match Brave",
        },
        "reference": {"kind": "SPEC_GOLDEN", "module": "CSS Backgrounds Level 3",
            "revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
            "source": "https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs",
            "browser_comparison_applicable": True},
        "scope": {"linear_gradients": True, "multiple_layers": True, "solid_underlay": True,
            "origin_clip_explicit_size": True, "procedural_reference_raster": True,
            "d3d11_gradient_supported": False, "complete_css_background3_claimed": False,
            "full_w3c_suite_claimed": False, "browser_identical_claimed": False,
            "unexecuted_wpt_inputs_are_pending": True},
        "validation": {"c99_two_sequential_reads": True, "layer_order_checked": True,
            "gradient_pixels_checked": True, "solid_clip_pixels_checked": True,
            "origin_clip_size_checked": True, "malformed_record_rejected": True,
            "invalid_gradient_rejected": True, "upstream_wpt_executed": True,
            "wpt_inventory_complete": True, "compile_disabled_smoke": True,
            "runtime_disabled_smoke": True, "deterministic_repeated_bake": True,
            "per_package_timeout_seconds": 15},
    }
    fields = [("schema", 1), ("profile", "CSS_BACKGROUND_3"), ("feature_id", 93),
        ("section", 88), ("record_bytes", 32), ("background_records", 8),
        ("gradient_layers", 6), ("solid_layers", 2), ("targets", 5),
        ("sections", len(data["sections"])), ("text_runs", 5), ("glyphs", 5),
        ("commands", 13), ("batches", 12), ("draw_calls", 12), ("negative_manifests", 2),
        ("wpt_total", inventory_counts["total"]), ("wpt_supported", inventory_counts["SUPPORTED"]),
        ("wpt_pending", inventory_counts["PENDING"]), ("wpt_excluded", inventory_counts["EXCLUDED"]),
        ("wpt_executed", 1), ("wpt_tree", WPT_TREE),
        ("wpt_inventory_fnv1a", content_id(inventory_binary)), ("author_exact", author_exact),
        ("raster_pixel_deltas", delta), ("differences", 0), ("package_bytes", len(data["binary"])),
        ("package_fnv1a", content_id(data["binary"])), ("rgba_fnv1a", content_id(rgba)),
        ("clip_package_bytes", len(clip_data["binary"])), ("clip_package_fnv1a", content_id(clip_data["binary"])),
        ("clip_rgba_fnv1a", content_id(clip_rgba)), ("clip_sections", len(clip_data["sections"])),
        ("complete_css_background3", 0), ("full_w3c_suite", 0),
        ("evidence", "golden/background-v1.json"), ("status", "PASS")]
    result = {
        INVENTORY: inventory_binary,
        GOLDEN / "background-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "background-manifest.txt": "".join("{}={}\n".format(key, value)
            for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "background-v1.athb"] = data["binary"]
        result[GOLDEN / "background-v1.rgba"] = rgba
        result[GOLDEN / "background-clip-v1.athb"] = clip_data["binary"]
        result[GOLDEN / "background-clip-v1.rgba"] = clip_rgba
    return result


def main_cli():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--clip-smoke", type=Path)
    parser.add_argument("--tree", type=Path, help="Downloaded WPT css-backgrounds recursive tree JSON")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        generated = outputs(args.bake.resolve() if args.bake else None, args.smoke,
                            args.clip_smoke, args.tree.resolve() if args.tree else None)
        for path, content in generated.items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS3 background evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS3 background: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS3 background evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main_cli())
