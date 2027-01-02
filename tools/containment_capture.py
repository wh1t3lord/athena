#!/usr/bin/env python3
"""Capture computed contain values and geometry for the containment fixture."""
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
        default=ROOT / "tests/cases/001307_css3_containment/golden")
    parser.add_argument("--work", type=Path, default=ROOT / "build/containment-capture")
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
            source = ROOT / "tests/cases/001307_css3_containment/input/containment.html"
            tools.call("Page.navigate", {"url": source.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": 640, "height": 480, "deviceScaleFactor": 1.0, "mobile": False})
            expression = """JSON.stringify(Array.from(document.querySelectorAll('.container')).map(e=>{
                const r=e.getBoundingClientRect(),c=e.firstElementChild.getBoundingClientRect(),s=getComputedStyle(e);
                return {id:e.id,contain:s.contain,background:s.backgroundColor,rect:{x:r.x,y:r.y,width:r.width,height:r.height},child:{x:c.x,y:c.y,width:c.width,height:c.height}}}))"""
            result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
            records = json.loads(result["result"]["value"])
            if len(records) != 9 or any(record["id"] == "" for record in records):
                raise RuntimeError("invalid containment records")
            screenshot = tools.call("Page.captureScreenshot", {
                "format": "png", "fromSurface": True, "captureBeyondViewport": False})
            png = base64.b64decode(screenshot["data"])
            if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", png[16:24]) != (640,480):
                raise RuntimeError("invalid containment screenshot")
            (args.output / "browser-containment.png").write_bytes(png)
            metadata = {"schema": 1, "browser_version": version, "records": records,
                "png": "browser-containment.png", "png_sha256": hashlib.sha256(png).hexdigest(),
                "viewport": "640x480", "device_scale_factor": 1.0, "from_surface": True,
                "source": source.relative_to(ROOT).as_posix()}
            (args.output / "browser-containment.json").write_text(
                json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
            print(json.dumps({"browser": version, "computed_records": len(records)}))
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
