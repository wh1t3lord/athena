#!/usr/bin/env python3
"""Capture multi-column rule properties and pixels for definite/balanced fixtures."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import struct
import subprocess

from capture_brave import DevTools, free_port, wait_targets

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--output", type=Path,
        default=ROOT / "tests/cases/001311_css3_multicol_rules/golden")
    parser.add_argument("--work", type=Path, default=ROOT / "build/multicol-rules-capture")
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
            source = ROOT / "tests/cases/001311_css3_multicol_rules/input/rules.html"
            tools.call("Page.navigate", {"url": source.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": 640, "height": 480, "deviceScaleFactor": 1.0, "mobile": False})
            result = tools.call("Runtime.evaluate", {"expression": """JSON.stringify({
                containers:Array.from(document.querySelectorAll('.container')).map(e=>{const s=getComputedStyle(e),r=e.getBoundingClientRect();return {id:e.id,count:s.columnCount,gap:s.columnGap,fill:s.columnFill,ruleWidth:s.columnRuleWidth,ruleStyle:s.columnRuleStyle,ruleColor:s.columnRuleColor,rect:{x:r.x,y:r.y,width:r.width,height:r.height}}}),
                cells:Array.from(document.querySelectorAll('.cell')).map(e=>{const r=e.getBoundingClientRect();return {id:e.id,x:r.x,y:r.y,width:r.width,height:r.height}})})""",
                "returnByValue": True})
            records = json.loads(result["result"]["value"])
            if len(records["containers"]) != 2 or len(records["cells"]) != 7:
                raise RuntimeError("invalid multicol rule records")
            screenshot = tools.call("Page.captureScreenshot", {
                "format": "png", "fromSurface": True, "captureBeyondViewport": False})
            png = base64.b64decode(screenshot["data"])
            if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", png[16:24]) != (640,480):
                raise RuntimeError("invalid multicol rules screenshot")
            (args.output / "browser-rules.png").write_bytes(png)
            metadata = {"schema": 1, "browser_version": version, **records,
                "png": "browser-rules.png", "png_sha256": hashlib.sha256(png).hexdigest(),
                "viewport": "640x480", "device_scale_factor": 1.0, "from_surface": True,
                "source": source.relative_to(ROOT).as_posix()}
            (args.output / "browser-rules.json").write_text(
                json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
            print(json.dumps({"browser": version, "containers": 2, "cells": 7}))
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
