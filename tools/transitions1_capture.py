#!/usr/bin/env python3
"""Capture a deterministic start/cancel/restart CSS transition in Brave."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import struct
import subprocess

from capture_brave import DevTools, free_port, wait_targets

ROOT = Path(__file__).resolve().parents[1]
FRAMES = ((0, True, 0), (250, True, 250), (500, False, None), (750, True, 0),
          (1000, True, 250), (1250, True, 500), (1750, True, 1000))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "tests/cases/001303_css3_transitions/golden")
    parser.add_argument("--work", type=Path, default=ROOT / "build/transitions1-capture")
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
            tools.call("DOM.enable")
            tools.call("CSS.enable")
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": 640, "height": 480, "deviceScaleFactor": 1.0, "mobile": False})
            source = ROOT / "tests/cases/001303_css3_transitions/input/transitions.html"
            tools.call("Page.navigate", {"url": source.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            document = tools.call("DOM.getDocument", {"depth": -1})
            node = tools.call("DOM.querySelector", {
                "nodeId": document["root"]["nodeId"], "selector": "#box"})["nodeId"]
            frames = []
            for global_time, hovered, local_time in FRAMES:
                if global_time == 500:
                    tools.call("Runtime.evaluate", {
                        "expression": "document.getElementById('box').style.transitionProperty='none'"})
                elif global_time == 750:
                    tools.call("Runtime.evaluate", {
                        "expression": "document.getElementById('box').style.transitionProperty=''"})
                tools.call("CSS.forcePseudoState", {
                    "nodeId": node, "forcedPseudoClasses": ["hover"] if hovered else []})
                expression = """(async()=>{
                    await new Promise(requestAnimationFrame);
                    const localTime = %s;
                    if (localTime !== null) {
                        for (const animation of document.getAnimations()) {
                            if (animation instanceof CSSTransition && animation.effect.target.id === 'box') {
                                animation.pause();
                                animation.currentTime = localTime;
                            }
                        }
                    }
                    await new Promise(requestAnimationFrame);
                    await new Promise(requestAnimationFrame);
                    const style = getComputedStyle(document.getElementById('box'));
                    return {background: style.backgroundColor, duration: style.transitionDuration,
                        delay: style.transitionDelay, timing: style.transitionTimingFunction,
                        property: style.transitionProperty};
                })()""" % ("null" if local_time is None else str(local_time))
                result = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True, "awaitPromise": True})
                if "exceptionDetails" in result:
                    raise RuntimeError("transition evaluation failed: " + json.dumps(result))
                style = result["result"]["value"]
                screenshot = tools.call("Page.captureScreenshot", {
                    "format": "png", "fromSurface": True, "captureBeyondViewport": False})
                png = base64.b64decode(screenshot["data"])
                if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", png[16:24]) != (640, 480):
                    raise RuntimeError("invalid transition screenshot at {} ms".format(global_time))
                name = "browser-transitions-{:04d}.png".format(global_time)
                (args.output / name).write_bytes(png)
                frames.append({"time_ms": global_time, "hover": hovered,
                    "transition_current_time_ms": local_time, "style": style, "png": name,
                    "png_bytes": len(png), "png_sha256": hashlib.sha256(png).hexdigest()})
            metadata = {"schema": 1, "browser_version": version, "viewport": "640x480",
                "device_scale_factor": 1.0, "from_surface": True,
                "capture": "CSS.forcePseudoState + CSSTransition.currentTime + Page.captureScreenshot",
                "source": source.relative_to(ROOT).as_posix(), "frames": frames}
            (args.output / "browser-transitions.json").write_text(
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
