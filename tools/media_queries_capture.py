#!/usr/bin/env python3
"""Capture matchMedia and computed colors for the Media Queries fixture."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import struct
import subprocess

from capture_brave import DevTools, free_port, wait_targets

ROOT = Path(__file__).resolve().parents[1]
VIEWPORTS = ((320,568),(360,800),(375,812),(390,844),(414,896),(768,1024),
             (1024,768),(1280,720),(1366,768),(1440,900),(1920,1080),(2560,1440))
GROUPS = (
    ("wide", "screen and (min-width: 600px) and (max-width: 1000px)"),
    ("narrow", "screen and (max-width: 500px)"),
    ("portrait", "(orientation: portrait)"),
    ("landscape", "(orientation: landscape)"),
    ("ratio", "(aspect-ratio: 4/3)"),
    ("ratio-other", "(aspect-ratio: 16/9)"),
    ("retina", "(min-resolution: 2dppx)"),
    ("standard", "(max-resolution: 1dppx)"),
    ("not", "not screen and (max-width: 500px)"),
    ("or", "screen and (max-width: 500px), print and (orientation: landscape)"),
    ("only", "only screen and (min-width: 601px)"),
    ("unknown", "unknown and (orientation: landscape)"),
    ("outer", "screen and (min-width: 500px)"),
    ("nested", "screen and (min-width: 500px) and (max-height: 400px)"),
    ("height", "(min-height: 400px) and (max-height: 500px)"),
    ("not-ratio", "not (aspect-ratio: 16/9)"),
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "tests/cases/001305_media_queries/golden")
    parser.add_argument("--work", type=Path, default=ROOT / "build/media-queries-capture")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    args.work.mkdir(parents=True, exist_ok=True)
    version = subprocess.check_output([str(args.browser), "--version"], text=True, timeout=30.0).strip()
    port = free_port()
    command = [str(args.browser), "--headless", "--no-sandbox", "--no-first-run",
        "--no-default-browser-check", "--disable-extensions", "--disable-background-networking",
        "--disable-component-update", "--disable-gpu", "--hide-scrollbars",
        "--force-device-scale-factor=1", "--window-size=640,480",
        "--remote-debugging-address=127.0.0.1", "--remote-debugging-port={}".format(port),
        "--user-data-dir={}".format(args.work / "profile"), "about:blank"]
    process = None
    tools = None
    with (args.work / "browser.log").open("wb") as log:
        try:
            process = subprocess.Popen(command, cwd=str(args.work), stdout=log,
                stderr=subprocess.STDOUT)
            tools = DevTools(wait_targets(port, process))
            tools.call("Page.enable")
            source = ROOT / "tests/cases/001305_media_queries/input/media.html"
            tools.call("Page.navigate", {"url": source.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            environments = [(w,h,"screen",1.0) for w,h in VIEWPORTS] + [
                (640,480,"screen",1.0),(640,480,"print",1.0)]
            frames = []
            for width,height,media,dpr in environments:
                tools.call("Emulation.setDeviceMetricsOverride", {
                    "width": width, "height": height, "deviceScaleFactor": dpr, "mobile": False})
                if media == "print":
                    tools.call("Emulation.setEmulatedMedia", {"media": "print"})
                else:
                    tools.call("Emulation.setEmulatedMedia", {"media": ""})
                expression = "JSON.stringify([" + ",".join(
                    "matchMedia({}).matches".format(json.dumps(query)) for _,query in GROUPS) + "])"
                result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
                matches = json.loads(result["result"]["value"])
                if len(matches) != len(GROUPS):
                    raise RuntimeError("matchMedia returned an invalid group count")
                screenshot = tools.call("Page.captureScreenshot", {
                    "format": "png", "fromSurface": True, "captureBeyondViewport": False})
                png = base64.b64decode(screenshot["data"])
                if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", png[16:24]) != (width,height):
                    raise RuntimeError("invalid media screenshot: {}x{}".format(width,height))
                image_name = "browser-media{}-{}x{}.png".format(
                    "-print" if media == "print" else "", width, height)
                (args.output / image_name).write_bytes(png)
                colors = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify(Array.from(document.querySelectorAll('.box')).map(e=>getComputedStyle(e).backgroundColor))",
                    "returnByValue": True})
                computed_colors = json.loads(colors["result"]["value"])
                frames.append({"width": width, "height": height, "media_type": media,
                    "resolution_q8": 800 if media == "print" else round(dpr * 256), "matches": matches,
                    "computed_colors": computed_colors, "png": image_name,
                    "png_sha256": hashlib.sha256(png).hexdigest()})
                if width == 640 and height == 480 and media == "screen":
                    (args.output / "browser-media.png").write_bytes(png)
                    computed = computed_colors
            metadata = {"schema": 1, "browser_version": version, "groups": [name for name,_ in GROUPS],
                "frames": frames, "computed_colors_640": computed,
                "png_sha256": hashlib.sha256((args.output / "browser-media.png").read_bytes()).hexdigest(),
                "viewport": "640x480", "device_scale_factor": 1.0, "from_surface": True,
                "source": source.relative_to(ROOT).as_posix()}
            (args.output / "browser-media.json").write_text(
                json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
            print(json.dumps({"browser": version, "environments": len(frames), "groups": len(GROUPS)}))
            try:
                tools.call("Browser.close")
            except (EOFError, OSError):
                pass
            process.wait(timeout=10.0)
        finally:
            if tools is not None:
                tools.close()
            if process is not None and process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5.0)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait(timeout=5.0)


if __name__ == "__main__":
    main()
