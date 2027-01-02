#!/usr/bin/env python3
"""Capture deterministic CSS animation frames from an isolated Brave process."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import struct
import subprocess

from capture_brave import DevTools, free_port, wait_targets

ROOT = Path(__file__).resolve().parents[1]
TIMES = (0, 250, 500, 750, 1000, 1250)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "tests/cases/001302_css3_animations/golden")
    parser.add_argument("--work", type=Path, default=ROOT / "build/animations1-capture")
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
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": 640, "height": 480, "deviceScaleFactor": 1.0, "mobile": False})
            source = ROOT / "tests/cases/001302_css3_animations/input/animations.html"
            tools.call("Page.navigate", {"url": source.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            frames = []
            for milliseconds in TIMES:
                expression = """(async()=>{
                    for (const animation of document.getAnimations()) {
                        const paused = getComputedStyle(animation.effect.target).animationPlayState === 'paused';
                        animation.pause();
                        animation.currentTime = paused ? 0 : %d;
                    }
                    await new Promise(requestAnimationFrame);
                    await new Promise(requestAnimationFrame);
                    return true;
                })()""" % milliseconds
                result = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True, "awaitPromise": True})
                if "exceptionDetails" in result:
                    raise RuntimeError("animation time evaluation failed: " + json.dumps(result))
                styles = tools.call("Runtime.evaluate", {
                    "expression": """JSON.stringify(Array.from(document.querySelectorAll('.box')).map(e=>{
                        const s=getComputedStyle(e),r=e.getBoundingClientRect();
                        return {id:e.id,background:s.backgroundColor,rect:{x:r.x,y:r.y,width:r.width,height:r.height},
                            name:s.animationName,duration:s.animationDuration,timing:s.animationTimingFunction,
                            delay:s.animationDelay,iterations:s.animationIterationCount,
                            direction:s.animationDirection,fill:s.animationFillMode,playState:s.animationPlayState};
                    }))""", "returnByValue": True})
                screenshot = tools.call("Page.captureScreenshot", {
                    "format": "png", "fromSurface": True, "captureBeyondViewport": False})
                png = base64.b64decode(screenshot["data"])
                if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", png[16:24]) != (640, 480):
                    raise RuntimeError("invalid animation screenshot at {} ms".format(milliseconds))
                name = "browser-animations-{:04d}.png".format(milliseconds)
                (args.output / name).write_bytes(png)
                frames.append({"time_ms": milliseconds, "png": name, "png_bytes": len(png),
                    "png_sha256": hashlib.sha256(png).hexdigest(),
                    "styles": json.loads(styles["result"]["value"])})
            metadata = {"schema": 1, "browser_version": version, "viewport": "640x480",
                "device_scale_factor": 1.0, "from_surface": True,
                "capture": "Web Animations currentTime + Page.captureScreenshot",
                "source": source.relative_to(ROOT).as_posix(), "frames": frames}
            (args.output / "browser-animations.json").write_text(
                json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
            print(json.dumps({"browser": version, "frames": len(frames), "output": str(args.output)}))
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
