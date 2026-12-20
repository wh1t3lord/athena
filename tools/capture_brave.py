#!/usr/bin/env python3
"""Capture a local HTML fixture through Brave's DevTools Protocol using stdlib only."""

import argparse
import base64
import hashlib
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request


def read_exact(stream, count):
    data = bytearray()
    while len(data) < count:
        part = stream.recv(count - len(data))
        if not part:
            raise EOFError("unexpected DevTools socket EOF")
        data.extend(part)
    return bytes(data)


def read_json(url, timeout=1.0):
    with urllib.request.urlopen(url, timeout=timeout) as response:
        return json.loads(response.read().decode("utf-8"))


class DevTools:
    def __init__(self, url):
        parsed = urllib.parse.urlsplit(url)
        self.socket = socket.create_connection((parsed.hostname, parsed.port), timeout=10.0)
        self.socket.settimeout(10.0)
        key = base64.b64encode(bytes(range(16))).decode("ascii")
        request = (
            "GET {} HTTP/1.1\r\nHost: {}\r\nUpgrade: websocket\r\n"
            "Connection: Upgrade\r\nSec-WebSocket-Key: {}\r\n"
            "Sec-WebSocket-Version: 13\r\n\r\n"
        ).format(parsed.path, parsed.netloc, key)
        self.socket.sendall(request.encode("ascii"))
        response = bytearray()
        while b"\r\n\r\n" not in response:
            response.extend(self.socket.recv(4096))
            if len(response) > 16384:
                raise RuntimeError("oversized DevTools handshake")
        if b" 101 " not in bytes(response).split(b"\r\n", 1)[0]:
            raise RuntimeError("DevTools websocket upgrade failed: " +
                               bytes(response).decode("latin-1", errors="replace"))
        expected = base64.b64encode(hashlib.sha1(
            (key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode("ascii")).digest())
        if b"Sec-WebSocket-Accept: " + expected not in response:
            raise RuntimeError("DevTools websocket accept mismatch")
        self.next_id = 1
        self.events = []

    def close(self):
        self.socket.close()

    def send_frame(self, opcode, payload):
        mask = os.urandom(4)
        header = bytearray((0x80 | opcode,))
        size = len(payload)
        if size < 126:
            header.append(0x80 | size)
        elif size <= 0xFFFF:
            header.append(0x80 | 126)
            header.extend(struct.pack(">H", size))
        else:
            header.append(0x80 | 127)
            header.extend(struct.pack(">Q", size))
        header.extend(mask)
        masked = bytes(value ^ mask[index % 4] for index, value in enumerate(payload))
        self.socket.sendall(bytes(header) + masked)

    def receive_frame(self):
        first, second = read_exact(self.socket, 2)
        opcode = first & 0x0F
        masked = (second & 0x80) != 0
        size = second & 0x7F
        if size == 126:
            size = struct.unpack(">H", read_exact(self.socket, 2))[0]
        elif size == 127:
            size = struct.unpack(">Q", read_exact(self.socket, 8))[0]
        mask = read_exact(self.socket, 4) if masked else None
        payload = read_exact(self.socket, size)
        if mask:
            payload = bytes(value ^ mask[index % 4] for index, value in enumerate(payload))
        return (first & 0x80) != 0, opcode, payload

    def receive(self):
        parts = []
        while True:
            final, opcode, payload = self.receive_frame()
            if opcode == 0x9:
                self.send_frame(0xA, payload)
                continue
            if opcode == 0x8:
                raise EOFError("DevTools websocket closed")
            if opcode in (0x0, 0x1, 0x2):
                parts.append(payload)
                if final:
                    data = b"".join(parts)
                    message = json.loads(data.decode("utf-8"))
                    if "method" in message:
                        self.events.append(message["method"])
                    return message

    def call(self, method, params=None):
        identifier = self.next_id
        self.next_id += 1
        message = {"id": identifier, "method": method}
        if params is not None:
            message["params"] = params
        self.send_frame(0x1, json.dumps(message, separators=(",", ":")).encode("utf-8"))
        while True:
            response = self.receive()
            if response.get("id") != identifier:
                continue
            if "error" in response:
                raise RuntimeError("{}: {}".format(method, response["error"]))
            return response.get("result", {})

    def wait_event(self, name, timeout):
        deadline = time.monotonic() + timeout
        while name not in self.events:
            if time.monotonic() >= deadline:
                raise TimeoutError("timed out waiting for " + name)
            self.receive()
        self.events.remove(name)


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        return listener.getsockname()[1]


def wait_targets(port, process, timeout=30.0):
    deadline = time.monotonic() + timeout
    url = "http://127.0.0.1:{}/json/list".format(port)
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError("Brave exited before DevTools became available")
        try:
            targets = read_json(url)
            pages = [target for target in targets if target.get("type") == "page" and
                     target.get("webSocketDebuggerUrl")]
            if pages:
                return pages[0]["webSocketDebuggerUrl"]
        except (OSError, ValueError, urllib.error.URLError):
            pass
        time.sleep(0.1)
    raise TimeoutError("Brave DevTools endpoint did not become ready")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--html", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--metadata", type=Path)
    parser.add_argument("--width", type=int, default=640)
    parser.add_argument("--height", type=int, default=480)
    parser.add_argument("--dpr", type=float, default=1.0)
    args = parser.parse_args()
    process = None
    tools = None
    try:
        if args.width <= 0 or args.height <= 0 or args.dpr <= 0.0:
            raise ValueError("viewport dimensions and DPR must be positive")
        browser = args.browser.resolve()
        html = args.html.resolve()
        work = args.work.resolve()
        output = args.output.resolve()
        if not browser.is_file() or not html.is_file():
            raise ValueError("browser and HTML input must exist")
        work.mkdir(parents=True, exist_ok=True)
        output.parent.mkdir(parents=True, exist_ok=True)
        version = subprocess.check_output([str(browser), "--version"], text=True).strip()
        port = free_port()
        command = [
            str(browser), "--headless", "--no-sandbox", "--no-first-run",
            "--no-default-browser-check", "--disable-extensions",
            "--disable-background-networking", "--disable-component-update",
            "--disable-gpu", "--hide-scrollbars",
            "--force-device-scale-factor={}".format(args.dpr),
            "--window-size={},{}".format(args.width, args.height),
            "--remote-debugging-address=127.0.0.1",
            "--remote-debugging-port={}".format(port),
            "--user-data-dir={}".format(work / "profile"), "about:blank",
        ]
        with (work / "browser.log").open("wb") as log:
            process = subprocess.Popen(command, cwd=str(work), stdout=log,
                                       stderr=subprocess.STDOUT)
            socket_url = wait_targets(port, process)
            tools = DevTools(socket_url)
            tools.call("Page.enable")
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": args.width, "height": args.height,
                "deviceScaleFactor": args.dpr, "mobile": False,
            })
            tools.call("Page.navigate", {"url": html.as_uri()})
            tools.wait_event("Page.loadEventFired", 30.0)
            screenshot = tools.call("Page.captureScreenshot", {
                "format": "png", "fromSurface": True, "captureBeyondViewport": False,
            })
            png = base64.b64decode(screenshot["data"])
            if png[:8] != b"\x89PNG\r\n\x1a\n" or len(png) < 33:
                raise RuntimeError("DevTools returned an invalid PNG")
            if struct.unpack(">II", png[16:24]) != (args.width, args.height):
                raise RuntimeError("browser screenshot dimensions do not match the viewport")
            output.write_bytes(png)
            metadata = {
                "browser_version": version,
                "capture": "Page.captureScreenshot",
                "device_scale_factor": args.dpr,
                "height": args.height,
                "html": html.relative_to(Path.cwd()).as_posix() if html.is_relative_to(Path.cwd()) else str(html),
                "png_bytes": len(png),
                "png_sha256": hashlib.sha256(png).hexdigest(),
                "viewport": "{}x{}".format(args.width, args.height),
                "width": args.width,
            }
            if args.metadata:
                metadata_path = args.metadata.resolve()
                metadata_path.parent.mkdir(parents=True, exist_ok=True)
                metadata_path.write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n",
                                         encoding="utf-8")
            print(json.dumps(metadata, sort_keys=True))
            try:
                tools.call("Browser.close")
            except (EOFError, OSError):
                pass
            process.wait(timeout=10.0)
    except Exception as error:
        print("Brave capture failed: {}".format(error), file=sys.stderr)
        return_code = 1
    else:
        return_code = 0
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
    return return_code


if __name__ == "__main__":
    sys.exit(main())
