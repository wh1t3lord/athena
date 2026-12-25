#!/usr/bin/env python3
"""Bake, render, capture and compare the numbered document-zoom fixtures."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

from png_rgba import fnv1a

ROOT = Path(__file__).resolve().parents[1]
LADDER = (25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 133, 140,
          150, 175, 200, 250, 300, 400, 500)
CASES = ((48, 25), (49, 50), (50, 75), (51, 100), (52, 125), (53, 150),
         (54, 200), (55, 250), (56, 300), (57, 400), (58, 500))
SOURCE = ROOT / "tests/cases/000048_zoom_025"
PACKAGE = SOURCE / "golden/zoom-variants-v1.athb"


def run(*args):
    subprocess.run([str(arg) for arg in args], cwd=str(ROOT), check=True)


def compare(args, case, percent, shared=False):
    suffix = "-{:03d}".format(percent) if shared else ""
    golden = case / "golden"
    golden.mkdir(parents=True, exist_ok=True)
    runner = args.runner
    work = args.work / "{:03d}".format(percent)
    work.mkdir(parents=True, exist_ok=True)
    raw = work / "athena.rgba"
    run(runner, PACKAGE, percent, raw)
    run(sys.executable, ROOT / "tools/encode_reference_png.py", raw,
        golden / ("athena" + suffix + ".png"))
    brave_path = golden / ("brave" + suffix + ".png")
    browser_path = golden / ("browser" + suffix + ".json")
    if not args.resume or not brave_path.is_file() or not browser_path.is_file():
        run(sys.executable, ROOT / "tools/capture_brave.py", "--browser", args.browser,
            "--html", SOURCE / "input/index.html", "--output", brave_path,
            "--metadata", browser_path,
            "--work", args.work / ("browser-{:03d}".format(percent)),
            "--width", 640, "--height", 480, "--dpr", 1,
            "--zoom", percent, "--headful", "--command-zoom", "--from-surface")
    else:
        browser = json.loads(browser_path.read_text(encoding="utf-8"))
        expected = {33: 1 / 3, 67: 2 / 3, 133: 4 / 3, 140: 1.4}.get(
            percent, percent / 100)
        if browser.get("zoom_driver") not in ("native-win32-command", "native-win32-ctrl") or \
                not browser.get("from_surface") or \
                abs(browser.get("actual_zoom_factor", 0) - expected) > 0.0001 or \
                browser.get("png_sha256") != hashlib.sha256(brave_path.read_bytes()).hexdigest():
            raise ValueError("committed browser reference failed resume validation")
    run(sys.executable, ROOT / "tools/compare_png.py", "--athena",
        golden / ("athena" + suffix + ".png"), "--brave", golden / ("brave" + suffix + ".png"),
        "--diff", golden / ("diff" + suffix + ".png"), "--metadata",
        golden / ("comparison" + suffix + ".json"), "--tolerance", 0, "--require-equal")
    comparison = json.loads((golden / ("comparison" + suffix + ".json")).read_text(
        encoding="utf-8"))
    browser = json.loads((golden / ("browser" + suffix + ".json")).read_text(
        encoding="utf-8"))
    if comparison["different_pixels"] or comparison["max_channel_delta"] or \
            comparison["total_channel_delta"]:
        raise ValueError("nonzero zoom comparison at {}%".format(percent))
    return comparison, browser


def write_manifest(directory, percent, comparison, browser):
    layout = browser["page_metrics"]["cssLayoutViewport"]
    fields = {
        "format_major": 1, "format_minor": 1, "format_patch": 0,
        "serialization_abi": 1, "directory_version": 1,
        "size": PACKAGE.stat().st_size, "fnv1a": "0x{:08X}".format(fnv1a(PACKAGE.read_bytes())),
        "source": "tests/cases/000048_zoom_025/input/zoom.athbake",
        "package": "tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb",
        "zoom_percent": percent,
        "width": 640, "height": 480, "channels": 4, "stride": 2560,
        "rgba_size": 640 * 480 * 4,
        "rgba_fnv1a": comparison["athena_rgba_fnv1a"],
        "css_viewport_width": layout["clientWidth"],
        "css_viewport_height": layout["clientHeight"],
        "athena_png_sha256": comparison["athena_png_sha256"],
        "brave_png_sha256": comparison["brave_png_sha256"],
        "diff_png_sha256": comparison["diff_png_sha256"],
        "different_pixels": 0, "max_channel_delta": 0,
        "total_channel_delta": 0, "pixel_tolerance": 0,
        "browser_version": browser["browser_version"],
        "capture": browser["capture"], "zoom_driver": browser["zoom_driver"],
    }
    (directory / "manifest.txt").write_text(
        "".join("{}={}\n".format(key, fields[key]) for key in sorted(fields)),
        encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--baker", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--resume", action="store_true")
    args = parser.parse_args()
    args.work = args.work.resolve()
    if not args.browser.is_file() or not args.baker.is_file() or not args.runner.is_file():
        raise ValueError("browser, baker and runner must exist")
    (SOURCE / "golden").mkdir(parents=True, exist_ok=True)
    args.work.mkdir(parents=True, exist_ok=True)
    run(args.baker, "--manifest", SOURCE / "input/zoom.athbake", "--output", PACKAGE,
        "--paint", "--viewport", "640x480", "--font-size", 16, "--zoom",
        ",".join(str(value) for value in LADDER))
    interactive = []
    for percent in LADDER:
        selected = next((entry for entry in CASES if entry[1] == percent), None)
        case_id = selected[0] if selected else 48
        directory = ROOT / "tests/cases/{:06d}_zoom_{:03d}".format(
            case_id, percent if selected else 25)
        directory.mkdir(parents=True, exist_ok=True)
        comparison, browser = compare(args, directory, percent, shared=selected is None)
        if percent == 100 and comparison["athena_rgba_fnv1a"] != "0x1840DDC5":
            raise ValueError("100 percent changed the identity RGBA hash")
        if selected:
            write_manifest(directory / "golden", percent, comparison, browser)
        else:
            interactive.append({"percent": percent, "comparison": comparison,
                                "browser": browser})
    (SOURCE / "golden/interactive.json").write_text(json.dumps(
        interactive, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print("zoom verification: 19/19 levels, 11 numbered cases, zero differences")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print("zoom verification failed: {}".format(error), file=sys.stderr)
        sys.exit(1)
