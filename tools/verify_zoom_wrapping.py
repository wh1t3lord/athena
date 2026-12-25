#!/usr/bin/env python3
"""Verify transparent-text wrapping at 100% and 125% against native Brave."""

import argparse
import json
from pathlib import Path
import subprocess
import sys

from png_rgba import fnv1a

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/000061_zoom_wrapping"
GOLDEN = CASE / "golden"
PACKAGE = GOLDEN / "wrapping-v1.athb"


def run(*args):
    subprocess.run([str(arg) for arg in args], cwd=str(ROOT), check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--baker", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    args = parser.parse_args()
    GOLDEN.mkdir(parents=True, exist_ok=True)
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    run(args.baker, "--manifest", CASE / "input/wrapping.athbake", "--output", PACKAGE,
        "--paint", "--viewport", "640x480", "--font-size", 16, "--zoom", 125)
    for percent, expected_lines in ((100, 3), (125, 6)):
        raw = work / "athena-{}.rgba".format(percent)
        run(args.runner, PACKAGE, percent, raw)
        run(sys.executable, ROOT / "tools/encode_reference_png.py", raw,
            GOLDEN / "athena-{}.png".format(percent))
        run(sys.executable, ROOT / "tools/capture_brave.py", "--browser", args.browser,
            "--html", CASE / "input/index.html", "--output",
            GOLDEN / "brave-{}.png".format(percent), "--metadata",
            GOLDEN / "browser-{}.json".format(percent), "--work",
            work / "browser-{}".format(percent), "--width", 640, "--height", 480,
            "--dpr", 1, "--zoom", percent, "--headful", "--command-zoom",
            "--geometry-selector", "#wrap", "--from-surface")
        run(sys.executable, ROOT / "tools/compare_png.py", "--athena",
            GOLDEN / "athena-{}.png".format(percent), "--brave",
            GOLDEN / "brave-{}.png".format(percent), "--diff",
            GOLDEN / "diff-{}.png".format(percent), "--metadata",
            GOLDEN / "comparison-{}.json".format(percent),
            "--tolerance", 0, "--require-equal")
        browser = json.loads((GOLDEN / "browser-{}.json".format(percent)).read_text(
            encoding="utf-8"))
        comparison = json.loads((GOLDEN / "comparison-{}.json".format(percent)).read_text(
            encoding="utf-8"))
        if len(browser["text_rects"]) != expected_lines:
            raise ValueError("browser line count differs at {}%".format(percent))
        fields = {
            "format_major": 1, "format_minor": 1, "format_patch": 0,
            "serialization_abi": 1, "directory_version": 1,
            "size": PACKAGE.stat().st_size,
            "fnv1a": "0x{:08X}".format(fnv1a(PACKAGE.read_bytes())),
            "source": "tests/cases/000061_zoom_wrapping/input/wrapping.athbake",
            "package": "tests/cases/000061_zoom_wrapping/golden/wrapping-v1.athb",
            "zoom_percent": percent, "width": 640, "height": 480,
            "channels": 4, "stride": 2560, "rgba_size": 640 * 480 * 4,
            "rgba_fnv1a": comparison["athena_rgba_fnv1a"],
            "css_viewport_width": browser["page_metrics"]["cssLayoutViewport"]["clientWidth"],
            "css_viewport_height": browser["page_metrics"]["cssLayoutViewport"]["clientHeight"],
            "expected_lines": expected_lines,
            "browser_text_rects": len(browser["text_rects"]),
            "athena_png_sha256": comparison["athena_png_sha256"],
            "brave_png_sha256": comparison["brave_png_sha256"],
            "diff_png_sha256": comparison["diff_png_sha256"],
            "different_pixels": 0, "max_channel_delta": 0,
            "total_channel_delta": 0, "pixel_tolerance": 0,
            "browser_version": browser["browser_version"],
            "capture": browser["capture"], "zoom_driver": browser["zoom_driver"],
        }
        (GOLDEN / "manifest-{}.txt".format(percent)).write_text(
            "".join("{}={}\n".format(key, fields[key]) for key in sorted(fields)),
            encoding="utf-8")
    print("zoom wrapping: 100%=3 lines, 125%=6 lines, zero differences")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print("zoom wrapping verification failed: {}".format(error), file=sys.stderr)
        sys.exit(1)
