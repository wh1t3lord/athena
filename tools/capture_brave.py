#!/usr/bin/env python3
"""Capture a local HTML fixture through Brave's DevTools Protocol using stdlib only."""

import argparse
import base64
import hashlib
import functools
import http.server
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import threading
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
        self.socket.settimeout(30.0)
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
        self.network_requests = []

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
            if response.get("method") == "Network.requestWillBeSent":
                if len(self.network_requests) == 16:
                    raise RuntimeError("too many pending network requests")
                self.network_requests.append(response["params"])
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


ZOOM_LADDER = (25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 133, 140,
               150, 175, 200, 250, 300, 400, 500)


def zoom_factor(percent):
    if percent == 33:
        return 1.0 / 3.0
    if percent == 67:
        return 2.0 / 3.0
    if percent == 133:
        return 4.0 / 3.0
    if percent == 140:
        return 7.0 / 5.0
    return percent / 100.0


def dispatch_key(tools, key, code, virtual_key, modifiers=0):
    tools.call("Input.dispatchKeyEvent", {
        "type": "keyDown", "key": key, "code": code,
        "windowsVirtualKeyCode": virtual_key, "modifiers": modifiers,
    })
    tools.call("Input.dispatchKeyEvent", {
        "type": "keyUp", "key": key, "code": code,
        "windowsVirtualKeyCode": virtual_key, "modifiers": modifiers,
    })


def drive_browser_zoom(tools, percent, native, trace=False, process_id=None,
                       command=False):
    if percent not in ZOOM_LADDER:
        raise ValueError("zoom must match the Chromium ladder: " + str(ZOOM_LADDER))
    if native:
        title = tools.call("Runtime.evaluate", {
            "expression": "document.title", "returnByValue": True,
        })["result"].get("value", "")
        drive_native_zoom(percent, tools, trace, process_id, title, command)
    else:
        tools.call("Emulation.setPageScaleFactor", {
            "pageScaleFactor": percent / 100.0,
        })


def drive_native_zoom(percent, tools=None, trace=False, process_id=None,
                      expected_title="", command=False):
    import ctypes
    from ctypes import wintypes

    class MOUSEINPUT(ctypes.Structure):
        _fields_ = (("dx", wintypes.LONG), ("dy", wintypes.LONG),
                    ("mouseData", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
                    ("time", wintypes.DWORD), ("dwExtraInfo", ctypes.c_size_t))

    class KEYBDINPUT(ctypes.Structure):
        _fields_ = (("wVk", wintypes.WORD), ("wScan", wintypes.WORD),
                    ("dwFlags", wintypes.DWORD), ("time", wintypes.DWORD),
                    ("dwExtraInfo", ctypes.c_size_t))

    class HARDWAREINPUT(ctypes.Structure):
        _fields_ = (("uMsg", wintypes.DWORD), ("wParamL", wintypes.WORD),
                    ("wParamH", wintypes.WORD))

    class INPUT_UNION(ctypes.Union):
        _fields_ = (("mi", MOUSEINPUT), ("ki", KEYBDINPUT), ("hi", HARDWAREINPUT))

    class INPUT(ctypes.Structure):
        _fields_ = (("type", wintypes.DWORD), ("union", INPUT_UNION))

    user32 = ctypes.WinDLL("user32", use_last_error=True)
    user32.SendInput.argtypes = (wintypes.UINT, ctypes.POINTER(INPUT), ctypes.c_int)
    user32.SendInput.restype = wintypes.UINT
    windows = []
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def enum_window(window, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(window, ctypes.byref(owner))
        if owner.value == process_id and user32.IsWindowVisible(window):
            class_name = ctypes.create_unicode_buffer(256)
            user32.GetClassNameW(window, class_name, 256)
            if class_name.value.startswith("Chrome_WidgetWin_"):
                title = ctypes.create_unicode_buffer(1024)
                user32.GetWindowTextW(window, title, 1024)
                if not expected_title or expected_title in title.value:
                    windows.append(window)
        return True

    callback = callback_type(enum_window)
    user32.EnumWindows(callback, 0)
    if trace:
        print("native zoom process/windows:", process_id, windows)
    if len(windows) != 1:
        raise RuntimeError("could not identify the isolated Brave window: {}".format(
            len(windows)))
    window = windows[0]
    if not command:
        current_thread = ctypes.windll.kernel32.GetCurrentThreadId()
        browser_thread = user32.GetWindowThreadProcessId(window, 0)
        attached = browser_thread != current_thread and user32.AttachThreadInput(
            current_thread, browser_thread, True)
        try:
            user32.ShowWindow(window, 9)
            user32.BringWindowToTop(window)
            user32.SetForegroundWindow(window)
            user32.SetActiveWindow(window)
            user32.SetFocus(window)
        finally:
            if attached:
                user32.AttachThreadInput(current_thread, browser_thread, False)
        if user32.GetForegroundWindow() != window:
            raise RuntimeError("could not activate the isolated Brave window")
        time.sleep(0.2)

    def send_key(virtual_key, down):
        value = INPUT(type=1, union=INPUT_UNION(ki=KEYBDINPUT(
            wVk=virtual_key, wScan=0, dwFlags=0 if down else 2,
            time=0, dwExtraInfo=0)))
        if user32.SendInput(1, ctypes.byref(value), ctypes.sizeof(INPUT)) != 1:
            raise RuntimeError("SendInput failed: {}".format(ctypes.get_last_error()))

    if not command:
        send_key(0x11, True)
    try:
        if command:
            user32.SendMessageW(window, 0x111, 38002, 0)
        else:
            send_key(0x30, True)
            send_key(0x30, False)
        time.sleep(0.2)
        if trace:
            print("zoom reset: reported {}".format(
                tools.call("Page.getLayoutMetrics")["cssVisualViewport"]["zoom"]))
        current = ZOOM_LADDER.index(100)
        target = ZOOM_LADDER.index(percent)
        while current != target:
            key = 0xBB if current < target else 0xBD
            if command:
                user32.SendMessageW(window, 0x111,
                    38001 if current < target else 38003, 0)
            else:
                send_key(key, True)
                send_key(key, False)
            time.sleep(0.15)
            current += 1 if current < target else -1
            if trace:
                print("zoom key {}: intended {}%, reported {}".format(
                    current, ZOOM_LADDER[current],
                    tools.call("Page.getLayoutMetrics")["cssVisualViewport"]["zoom"]))
    finally:
        if not command:
            send_key(0x11, False)
    time.sleep(0.3)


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


def capture_form_submissions(tools, port):
    tools.call("Network.enable")
    count = json.loads(tools.call("Runtime.evaluate", {
        "expression": "JSON.stringify(document.forms.length)", "returnByValue": True,
    })["result"]["value"])
    submissions = []
    for index in range(count):
        prefix = "http://127.0.0.1:{}/form-{}".format(port, index)
        expression = """(()=>{{
            const form = document.forms[{}];
            window.__athenaFormRestore = {{
                action: form.getAttribute('action'),
                method: form.getAttribute('method'),
                noValidate: form.getAttribute('novalidate')
            }};
            form.method = 'get';
            form.action = {};
            form.noValidate = true;
            HTMLFormElement.prototype.submit.call(form);
            return true;
        }})()""".format(index, json.dumps(prefix))
        result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("form submission evaluation failed")
        params = tools.network_requests.pop(0) if tools.network_requests else None
        while params is None:
            message = tools.receive()
            if message.get("method") == "Network.requestWillBeSent":
                params = message["params"]
        url = params["request"]["url"]
        if not url.startswith(prefix + "?"):
            raise RuntimeError("unexpected form submission URL: " + url)
        submissions.append({"form": index, "url": url})
        tools.call("Page.stopLoading")
        expression = """(()=>{{
            const form = document.forms[{}];
            const state = window.__athenaFormRestore;
            for (const name of ['action', 'method']) {{
                if (state[name] === null) form.removeAttribute(name);
                else form.setAttribute(name, state[name]);
            }}
            if (state.noValidate === null) form.removeAttribute('novalidate');
            else form.setAttribute('novalidate', state.noValidate);
            delete window.__athenaFormRestore;
            return true;
        }})()""".format(index)
        result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("form restoration evaluation failed")
    tools.call("Network.disable")
    return submissions


def capture_activated_submissions(tools, port):
    tools.call("Network.enable")
    descriptors = [
        {"form": "activated", "submitter": "first", "method": "GET"},
        {"form": "activated", "submitter": "second", "method": "POST"},
        {"form": "activated", "submitter": "button", "method": "GET"},
        {"form": "activated", "submitter": "image", "method": "GET", "click": [7, 9]},
        {"form": "activated", "submitter": "image_plain", "method": "GET", "click": [2, 3]},
        {"form": "activated", "submitter": "external", "method": "GET"},
        {"form": "cp1252", "method": "GET"},
        {"form": "cp1252", "submitter": "cp_button", "method": "GET"},
        {"form": "latin_alias", "method": "GET"},
    ]
    submissions = []
    for index, descriptor in enumerate(descriptors):
        prefix = "http://127.0.0.1:{}/activated-{}".format(port, index)
        form_id = descriptor["form"]
        submitter_id = descriptor.get("submitter")
        setup = """(()=>{
            const form = document.getElementById(%s);
            const submitter = %s;
            window.__athenaActivatedRestore = {
                action: form.getAttribute('action'), method: form.getAttribute('method'),
                noValidate: form.getAttribute('novalidate'),
                submitterAction: submitter ? submitter.getAttribute('formaction') : null
            };
            form.action = %s;
            form.noValidate = true;
            if (submitter && window.__athenaActivatedRestore.submitterAction !== null)
                submitter.setAttribute('formaction', %s);
            return true;
        })()""" % (json.dumps(form_id),
                   "document.getElementById({})".format(json.dumps(submitter_id))
                   if submitter_id else "null", json.dumps(prefix), json.dumps(prefix))
        result = tools.call("Runtime.evaluate", {"expression": setup, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("activated form setup failed: " + form_id)
        driver = "submit"
        if submitter_id and "click" in descriptor:
            driver = "mouse"
            geometry = tools.call("Runtime.evaluate", {
                "expression": "JSON.stringify((()=>{const e=document.getElementById(" +
                    json.dumps(submitter_id) + ");const r=e.getBoundingClientRect();" +
                    "return {left:r.left,top:r.top,width:r.width,height:r.height};})())",
                "returnByValue": True,
            })
            rect = json.loads(geometry["result"]["value"])
            if rect["width"] != 24 or rect["height"] != 24:
                raise RuntimeError("unexpected image submitter geometry: " + submitter_id)
            x = rect["left"] + descriptor["click"][0]
            y = rect["top"] + descriptor["click"][1]
            for event_type in ("mousePressed", "mouseReleased"):
                tools.call("Input.dispatchMouseEvent", {
                    "type": event_type, "x": x, "y": y, "button": "left", "clickCount": 1,
                })
        elif submitter_id:
            driver = "requestSubmit"
            expression = "document.getElementById({}).requestSubmit(document.getElementById({}))".format(
                json.dumps(form_id), json.dumps(submitter_id))
            result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
            if "exceptionDetails" in result:
                raise RuntimeError("requestSubmit failed: " + submitter_id)
        else:
            expression = "HTMLFormElement.prototype.submit.call(document.getElementById({}))".format(
                json.dumps(form_id))
            result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
            if "exceptionDetails" in result:
                raise RuntimeError("activated form submission failed: " + form_id)
        while True:
            params = tools.network_requests.pop(0) if tools.network_requests else None
            if params is None:
                message = tools.receive()
                if message.get("method") != "Network.requestWillBeSent":
                    continue
                params = message["params"]
            if params["request"]["url"].startswith(prefix):
                break
        request = params["request"]
        if request.get("method") != descriptor["method"]:
            raise RuntimeError("unexpected activated form method: " + json.dumps(request))
        if descriptor["method"] == "GET" and not request["url"].startswith(prefix + "?"):
            raise RuntimeError("unexpected activated GET URL: " + request["url"])
        submissions.append({
            "form": form_id, "submitter": submitter_id, "driver": driver,
            "method": request["method"], "url": request["url"],
            "postData": request.get("postData", ""),
        })
        tools.call("Page.stopLoading")
        restore = """(()=>{
            const form = document.getElementById(%s);
            const submitter = %s;
            const state = window.__athenaActivatedRestore;
            for (const name of ['action', 'method']) {
                if (state[name] === null) form.removeAttribute(name);
                else form.setAttribute(name, state[name]);
            }
            if (state.noValidate === null) form.removeAttribute('novalidate');
            else form.setAttribute('novalidate', state.noValidate);
            if (submitter) {
                if (state.submitterAction === null) submitter.removeAttribute('formaction');
                else submitter.setAttribute('formaction', state.submitterAction);
            }
            delete window.__athenaActivatedRestore;
            return true;
        })()""" % (json.dumps(form_id),
                   "document.getElementById({})".format(json.dumps(submitter_id))
                   if submitter_id else "null")
        result = tools.call("Runtime.evaluate", {"expression": restore, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("activated form restoration failed: " + form_id)
    tools.call("Network.disable")
    return submissions


def capture_snapshot_submissions(tools, port):
    tools.call("Network.enable")
    save = """(()=>{
        const form = document.getElementById('snapshot');
        const state = {action: form.getAttribute('action'), noValidate: form.getAttribute('novalidate'),
            values: {}, checked: {}, selected: {}};
        for (const id of ['text', 'area', 'radio_b', 'single_b', 'multiple_b', 'submit'])
            state.values[id] = document.getElementById(id).value;
        for (const id of ['check', 'uncheck', 'radio_a', 'radio_b'])
            state.checked[id] = document.getElementById(id).checked;
        for (const id of ['single_a', 'single_b', 'multiple_a', 'multiple_b', 'multiple_c'])
            state.selected[id] = document.getElementById(id).selected;
        window.__athenaSnapshotInitial = state;
        return true;
    })()"""
    result = tools.call("Runtime.evaluate", {"expression": save, "returnByValue": True})
    if "exceptionDetails" in result:
        raise RuntimeError("snapshot initial-state capture failed")
    scenarios = [
        ("initial", "submit", ""),
        ("changed", "requestSubmit", """
            text.value='changed'; check.checked=false; uncheck.checked=true;
            radio_a.checked=false; radio_b.checked=true; radio_b.value='B';
            single_a.selected=false; single_b.selected=true; single_b.value='B2';
            multiple_a.selected=false; multiple_b.selected=true; multiple_b.value='B2';
            multiple_c.selected=false; area.value='line1\\nline2'; submit.value='activated';
        """),
        ("empty", "submit", """
            text.value=''; check.checked=false; radio_a.checked=false; radio_b.checked=false;
            single_a.selected=false; single_b.selected=false;
            multiple_a.selected=false; multiple_b.selected=false; multiple_c.selected=false;
            area.value='';
        """),
    ]
    submissions = []
    for index, (label, driver, mutations) in enumerate(scenarios):
        prefix = "http://127.0.0.1:{}/snapshot-{}".format(port, index)
        setup = """(()=>{
            const state = window.__athenaSnapshotInitial;
            for (const id of Object.keys(state.values)) document.getElementById(id).value = state.values[id];
            for (const id of Object.keys(state.checked)) document.getElementById(id).checked = state.checked[id];
            for (const id of Object.keys(state.selected)) document.getElementById(id).selected = state.selected[id];
            const form = document.getElementById('snapshot');
            form.action = %s;
            form.noValidate = true;
            %s
            return true;
        })()""" % (json.dumps(prefix), mutations)
        result = tools.call("Runtime.evaluate", {"expression": setup, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("snapshot scenario setup failed: " + label)
        expression = ("document.getElementById('snapshot').requestSubmit(document.getElementById('submit'))"
                      if driver == "requestSubmit" else
                      "HTMLFormElement.prototype.submit.call(document.getElementById('snapshot'))")
        result = tools.call("Runtime.evaluate", {"expression": expression, "returnByValue": True})
        if "exceptionDetails" in result:
            raise RuntimeError("snapshot submission failed: " + label)
        while True:
            params = tools.network_requests.pop(0) if tools.network_requests else None
            if params is None:
                message = tools.receive()
                if message.get("method") != "Network.requestWillBeSent":
                    continue
                params = message["params"]
            if params["request"]["url"].startswith(prefix + "?"):
                break
        request = params["request"]
        if request.get("method") != "GET":
            raise RuntimeError("unexpected snapshot method: " + label)
        submissions.append({"label": label, "driver": driver,
                            "method": "GET", "url": request["url"]})
        tools.call("Page.stopLoading")
    restore = """(()=>{
        const state = window.__athenaSnapshotInitial;
        for (const id of Object.keys(state.values)) document.getElementById(id).value = state.values[id];
        for (const id of Object.keys(state.checked)) document.getElementById(id).checked = state.checked[id];
        for (const id of Object.keys(state.selected)) document.getElementById(id).selected = state.selected[id];
        const form = document.getElementById('snapshot');
        if (state.action === null) form.removeAttribute('action');
        else form.setAttribute('action', state.action);
        if (state.noValidate === null) form.removeAttribute('novalidate');
        else form.setAttribute('novalidate', state.noValidate);
        delete window.__athenaSnapshotInitial;
        return true;
    })()"""
    result = tools.call("Runtime.evaluate", {"expression": restore, "returnByValue": True})
    if "exceptionDetails" in result:
        raise RuntimeError("snapshot state restoration failed")
    tools.call("Network.disable")
    return submissions


def capture_dom_mutations(tools):
    records = []

    def evaluate(expression):
        result = tools.call("Runtime.evaluate", {
            "expression": expression, "returnByValue": True,
        })
        if "exceptionDetails" in result:
            raise RuntimeError("DOM mutation evaluation failed: " + json.dumps(
                result["exceptionDetails"], sort_keys=True))
        return result

    def record(label, check=False):
        setup = """(()=>{
            const form = document.getElementById('form');
            window.__athenaInvalidEvents = window.__athenaInvalidEvents || 0;
            window.__athenaResetEvents = window.__athenaResetEvents || 0;
            if (!window.__athenaMutationListeners) {
                for (const control of form.elements)
                    control.addEventListener('invalid', () => ++window.__athenaInvalidEvents);
                form.addEventListener('reset', () => ++window.__athenaResetEvents);
                window.__athenaMutationListeners = true;
            }
            window.__athenaFormValid = %s;
        })()""" % ("form.checkValidity()" if check else "null")
        evaluate(setup)
        expression = """JSON.stringify((()=>{
            const form = document.getElementById('form');
            const text = document.getElementById('text');
            const grid = document.getElementById('grid');
            const names = ['valueMissing', 'typeMismatch', 'patternMismatch', 'tooLong',
                'tooShort', 'customError', 'valid'];
            const validity = Object.fromEntries(names.map(name => [name, text.validity[name]]));
            const row1 = window.__athenaRow1;
            return {
                label: %s,
                body: new URLSearchParams(new FormData(form)).toString(),
                text: text.value,
                textValidity: validity,
                check: document.getElementById('check').checked,
                radioA: document.getElementById('radio_a').checked,
                radioB: document.getElementById('radio_b').checked,
                optionA: document.getElementById('option_a').selected,
                optionB: document.getElementById('option_b').selected,
                formValid: window.__athenaFormValid,
                invalidEvents: window.__athenaInvalidEvents,
                resetEvents: window.__athenaResetEvents,
                rows: Array.from(grid.rows).map(row => Array.from(row.cells).map(cell => cell.textContent)),
                row1Connected: row1 ? row1.isConnected : null,
                row1Reference: row1 ? row1.localName : null,
                tbodyCount: grid.tBodies.length
            };
        })())""" % json.dumps(label)
        result = evaluate(expression)
        records.append(json.loads(result["result"]["value"]))

    evaluate("""(()=>{
        const text = document.getElementById('text');
        text.removeAttribute('maxlength');
        text.focus();
        text.select();
    })()""")
    tools.call("Input.insertText", {"text": "ab"})
    record("user_short", True)
    evaluate("document.getElementById('text').select()")
    tools.call("Input.insertText", {"text": "abcdefghijk"})
    evaluate("document.getElementById('text').maxLength = 8")
    record("user_long", True)
    evaluate("document.getElementById('text').value = 'a'")
    record("programmatic_length", True)
    evaluate("document.getElementById('text').setCustomValidity('bad')")
    record("custom_error")
    evaluate("""(()=>{
        const text = document.getElementById('text');
        text.setCustomValidity('');
        text.value = 'changed';
        document.getElementById('check').checked = false;
        document.getElementById('radio_b').checked = true;
        document.getElementById('option_b').selected = true;
        document.getElementById('area').value = 'line1\\nline2';
    })()""")
    record("changed", True)
    prefix = "http://127.0.0.1:{}/mutations".format(free_port())
    evaluate("document.getElementById('form').action = " + json.dumps(prefix))
    tools.call("Network.enable")
    evaluate("HTMLFormElement.prototype.submit.call(document.getElementById('form'))")
    while True:
        params = tools.network_requests.pop(0) if tools.network_requests else None
        if params is None:
            message = tools.receive()
            if message.get("method") != "Network.requestWillBeSent":
                continue
            params = message["params"]
        if params["request"]["url"].startswith(prefix + "?"):
            break
    request = params["request"]
    records.append({"label": "changed_get", "method": request["method"],
                    "url": request["url"]})
    tools.call("Page.stopLoading")
    tools.call("Network.disable")
    evaluate("document.getElementById('form').action = 'mutations'")
    evaluate("""(()=>{
        document.getElementById('text').setCustomValidity('custom');
        document.getElementById('form').reset();
    })()""")
    record("reset")
    evaluate("""(()=>{
        const text = document.getElementById('text');
        text.setCustomValidity('');
        text.setAttribute('value', 'default');
        text.setAttribute('minlength', '1');
        text.setAttribute('maxlength', '3');
        document.getElementById('form').reset();
    })()""")
    record("default_value")
    evaluate("""(()=>{
        const grid = document.getElementById('grid');
        const row1 = grid.insertRow();
        row1.id = 'row1';
        const cell11 = row1.insertCell();
        cell11.id = 'cell11';
        cell11.textContent = 'R1C1';
        const cell12 = row1.insertCell();
        cell12.id = 'cell12';
        cell12.textContent = 'R1C2';
        const row0 = grid.insertRow(0);
        const cell01 = row0.insertCell();
        cell01.textContent = 'R0C1';
        window.__athenaRow1 = row1;
    })()""")
    record("table_insert")
    evaluate("window.__athenaRow1.remove()")
    record("table_detach")
    evaluate("""(()=>{
        const grid = document.getElementById('grid');
        grid.rows[0].parentNode.insertBefore(window.__athenaRow1, grid.rows[0]);
    })()""")
    record("table_reattach")
    return records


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
    parser.add_argument("--zoom", type=float, default=100.0)
    parser.add_argument("--headful", action="store_true")
    parser.add_argument("--native-zoom", action="store_true",
                        help="Send real Ctrl shortcuts to the isolated headful Brave window")
    parser.add_argument("--trace-zoom", action="store_true")
    parser.add_argument("--command-zoom", action="store_true",
                        help="Send IDC_ZOOM commands directly to the isolated Brave HWND")
    parser.add_argument("--geometry-selector")
    parser.add_argument("--url-fragment", help="Append a URL fragment for :target selector captures")
    parser.add_argument("--from-surface", action="store_true")
    parser.add_argument("--text-metrics", action="store_true",
                        help="Include per-character Range rectangles for direct text nodes")
    parser.add_argument("--dom", action="store_true",
                        help="Include a canonical DOM tree from Runtime.evaluate")
    parser.add_argument("--fragment-context")
    parser.add_argument("--fragment-source", type=Path)
    parser.add_argument("--scripting-off", action="store_true",
                        help="Disable page scripting for noscript parser behavior")
    parser.add_argument("--forms", action="store_true",
                        help="Include initial form controls and FormData from Runtime.evaluate")
    parser.add_argument("--forms-submit", action="store_true",
                        help="Capture real GET submission URLs without external network access")
    parser.add_argument("--activated-forms", action="store_true",
                        help="Capture requestSubmit and image-click GET/POST submissions")
    parser.add_argument("--snapshot-forms", action="store_true",
                        help="Capture initial, changed and all-off form snapshots")
    parser.add_argument("--mutation-forms", action="store_true",
                        help="Capture user edits, constraint state and DOM table mutations")
    parser.add_argument("--controls", action="store_true",
                        help="Capture control rectangles and initial state")
    parser.add_argument("--dialogs", action="store_true",
                        help="Capture dialog open state, display and rectangles")
    parser.add_argument("--media", action="store_true",
                        help="Capture media source selection and network/error state")
    parser.add_argument("--computed-styles", action="store_true",
                        help="Include computed font properties and line height")
    parser.add_argument("--visit-target", action="store_true",
                        help="Navigate to target.html before the document to mark links visited")
    parser.add_argument("--active-anchor", action="store_true",
                        help="Hold the left mouse button on the anchor element during capture")
    parser.add_argument("--selector-states", action="store_true",
                        help="Hover hover-target and focus focus-target during selector capture")
    args = parser.parse_args()
    args.native_zoom = args.native_zoom or args.command_zoom
    process = None
    tools = None
    try:
        if args.width <= 0 or args.height <= 0 or args.dpr <= 0.0 or \
                args.zoom < 25.0 or args.zoom > 500.0:
            raise ValueError("viewport dimensions/DPR must be positive and zoom must be 25..500")
        if (args.zoom != 100.0) and (not args.headful or not args.native_zoom):
            raise ValueError("non-identity zoom requires --headful --native-zoom")
        if bool(args.fragment_context) != bool(args.fragment_source):
            raise ValueError("fragment capture requires both context and raw source")
        if args.fragment_context:
            supported = {"html", "body", "div", "table", "select", "frameset", "caption",
                         "colgroup", "tbody", "tr", "td", "textarea", "style", "plaintext",
                         "head", "title", "script"}
            if args.fragment_context not in supported or not args.dom:
                raise ValueError("fragment capture requires a supported context and --dom")
            if not args.fragment_source.is_file():
                raise ValueError("fragment source must exist")
        browser = args.browser.resolve()
        html = args.html.resolve()
        work = args.work.resolve()
        output = args.output.resolve()
        if not browser.is_file() or not html.is_file():
            raise ValueError("browser and HTML input must exist")
        work.mkdir(parents=True, exist_ok=True)
        output.parent.mkdir(parents=True, exist_ok=True)
        version = subprocess.check_output([str(browser), "--version"], text=True,
                                          timeout=30.0).strip()
        port = free_port()
        html_url = html.as_uri()
        if args.url_fragment:
            if len(args.url_fragment) > 64 or any(ord(value) < 0x20 for value in args.url_fragment):
                raise ValueError("url fragment must be at most 64 printable characters")
            html_url += "#" + args.url_fragment
        httpd = None
        http_thread = None
        if args.visit_target:
            handler = functools.partial(http.server.SimpleHTTPRequestHandler,
                directory=str(html.parent))
            httpd = http.server.ThreadingHTTPServer(("127.0.0.1", free_port()), handler)
            http_thread = threading.Thread(target=httpd.serve_forever, daemon=True)
            http_thread.start()
            html_url = "http://127.0.0.1:{}/{}".format(httpd.server_port, html.name)
        command = [str(browser)]
        if not args.headful:
            command.append("--headless")
        command += [
            "--no-sandbox", "--no-first-run",
            "--no-default-browser-check", "--disable-extensions",
            "--disable-background-networking", "--disable-component-update",
            "--disable-gpu", "--hide-scrollbars",
            "--force-device-scale-factor={}".format(args.dpr),
            "--window-size={},{}".format(args.width, args.height),
            "--remote-debugging-address=127.0.0.1",
            "--remote-debugging-port={}".format(port),
            "--user-data-dir={}".format(work / "profile"), "about:blank",
        ]
        if args.scripting_off:
            command.append("--disable-javascript")
        with (work / "browser.log").open("wb") as log:
            process = subprocess.Popen(command, cwd=str(work), stdout=log,
                                       stderr=subprocess.STDOUT)
            socket_url = wait_targets(port, process)
            tools = DevTools(socket_url)
            tools.call("Page.enable")
            if args.scripting_off:
                tools.call("Emulation.setScriptExecutionDisabled", {"value": True})
            tools.call("Emulation.setDeviceMetricsOverride", {
                "width": args.width, "height": args.height,
                "deviceScaleFactor": args.dpr, "mobile": False,
            })
            if args.visit_target:
                tools.call("Page.navigate", {"url": html_url})
                tools.wait_event("Page.loadEventFired", 30.0)
                state = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify((r=>({x:r.x,y:r.y,width:r.width,height:r.height}))(document.getElementById('anchor').getBoundingClientRect()))",
                    "returnByValue": True,
                })
                rect = json.loads(state["result"]["value"])
                x = rect["x"] + rect["width"] / 2
                y = rect["y"] + rect["height"] / 2
                tools.call("Input.dispatchMouseEvent", {
                    "type": "mousePressed", "x": x, "y": y,
                    "button": "left", "clickCount": 1,
                })
                tools.call("Input.dispatchMouseEvent", {
                    "type": "mouseReleased", "x": x, "y": y,
                    "button": "left", "clickCount": 1,
                })
                tools.wait_event("Page.loadEventFired", 30.0)
            if args.visit_target:
                tools.call("Runtime.evaluate", {"expression": "history.back()"})
                time.sleep(0.2)
            else:
                tools.call("Page.navigate", {"url": html_url})
                tools.wait_event("Page.loadEventFired", 30.0)
            tools.call("Page.bringToFront")
            if args.active_anchor:
                state = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify((r=>({x:r.x,y:r.y,width:r.width,height:r.height}))(document.getElementById('anchor').getBoundingClientRect()))",
                    "returnByValue": True,
                })
                rect = json.loads(state["result"]["value"])
                tools.call("Input.dispatchMouseEvent", {
                    "type": "mousePressed", "x": rect["x"] + rect["width"] / 2,
                    "y": rect["y"] + rect["height"] / 2,
                    "button": "left", "clickCount": 1,
                })
            if args.selector_states:
                tools.call("Runtime.evaluate", {
                    "expression": "document.getElementById('focus-target').focus()",
                })
                state = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify((r=>({x:r.x,y:r.y,width:r.width,height:r.height}))(document.getElementById('hover-target').getBoundingClientRect()))",
                    "returnByValue": True,
                })
                rect = json.loads(state["result"]["value"])
                tools.call("Input.dispatchMouseEvent", {
                    "type": "mouseMoved", "x": rect["x"] + rect["width"] / 2,
                    "y": rect["y"] + rect["height"] / 2,
                })
            drive_browser_zoom(tools, args.zoom, args.native_zoom, args.trace_zoom,
                               process.pid, args.command_zoom)
            actual_zoom = tools.call("Page.getLayoutMetrics")["cssVisualViewport"]["zoom"]
            if abs(actual_zoom - zoom_factor(args.zoom)) > 0.0001:
                raise RuntimeError("requested zoom {} but Brave reports {}".format(
                    args.zoom, actual_zoom))
            layout_metrics = tools.call("Runtime.evaluate", {
                "expression": "JSON.stringify({innerWidth: window.innerWidth, innerHeight: window.innerHeight, clientWidth: document.documentElement.clientWidth, clientHeight: document.documentElement.clientHeight, scale: visualViewport.scale})",
                "returnByValue": True,
            })
            text_rects = None
            if args.geometry_selector:
                geometry = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify((()=>{const e=document.querySelector(" +
                        json.dumps(args.geometry_selector) + ");if(!e)return null;" +
                        "const r=document.createRange();r.selectNodeContents(e);" +
                        "return Array.from(r.getClientRects()).map(v=>({x:v.x,y:v.y," +
                        "width:v.width,height:v.height}));})())",
                    "returnByValue": True,
                })
                text_rects = json.loads(geometry["result"]["value"])
            png = b""
            capture_attempts = 0
            for capture_attempts in range(1, 4):
                screenshot = tools.call("Page.captureScreenshot", {
                    "format": "png", "fromSurface": args.from_surface, "captureBeyondViewport": False,
                })
                png = base64.b64decode(screenshot["data"])
                if png[:8] != b"\x89PNG\r\n\x1a\n" or len(png) < 33:
                    raise RuntimeError("DevTools returned an invalid PNG")
                dimensions = struct.unpack(">II", png[16:24])
                if dimensions == (args.width, args.height):
                    break
                if capture_attempts == 3:
                    raise RuntimeError("browser screenshot dimensions {} do not match {}".format(
                        dimensions, (args.width, args.height)))
                time.sleep(0.25)
            output.write_bytes(png)
            metadata = {
                "browser_version": version,
                "capture": "Page.captureScreenshot",
                "device_scale_factor": args.dpr,
                "height": args.height,
                "html": html.relative_to(Path.cwd()).as_posix() if html.is_relative_to(Path.cwd()) else str(html),
                "layout_metrics": json.loads(layout_metrics["result"]["value"]),
                "page_metrics": tools.call("Page.getLayoutMetrics"),
                "png_bytes": len(png),
                "png_sha256": hashlib.sha256(png).hexdigest(),
                "viewport": "{}x{}".format(args.width, args.height),
                "width": args.width,
                "zoom_percent": args.zoom,
                "actual_zoom_factor": actual_zoom,
                "zoom_driver": ("native-win32-command" if args.command_zoom else
                                "native-win32-ctrl") if args.native_zoom else "identity",
                "from_surface": args.from_surface,
                "capture_attempts": capture_attempts,
                "text_rects": text_rects,
            }
            if args.scripting_off:
                metadata["scripting"] = "off"
            if args.selector_states:
                metadata["selector_states"] = "hover+focus"
            if args.forms:
                expression = """JSON.stringify((()=>{
                    const validityNames = ['valueMissing', 'typeMismatch', 'patternMismatch',
                        'tooLong', 'tooShort', 'rangeUnderflow', 'rangeOverflow',
                        'stepMismatch', 'badInput', 'customError', 'valid'];
                    const controls = Array.from(document.querySelectorAll(
                        'input,select,textarea,button,keygen,output,object')).map((e, index) => ({
                        index: index,
                        id: e.id,
                        name: e.localName,
                        type: e.type || '',
                        value: e.value || '',
                        checked: e.checked === true,
                        multiple: e.multiple === true,
                        disabled: e.disabled === true,
                        required: e.required === true,
                        readOnly: e.readOnly === true,
                        willValidate: e.willValidate === true,
                        validity: e.validity ? Object.fromEntries(validityNames.map(n => [n, e.validity[n]])) : null,
                        form: e.form ? e.form.id : null
                    }));
                    const forms = Array.from(document.forms).map(form => {
                        const data = new FormData(form);
                        return {
                            id: form.id,
                            entries: Array.from(data.entries()).map(([name, value]) => [name,
                                typeof value === 'string' ? value :
                                {name: value.name, size: value.size, type: value.type}]),
                            urlencoded: new URLSearchParams(new FormData(form)).toString()
                        };
                    });
                    return {controls: controls, forms: forms};
                })())"""
                state = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("form state evaluation failed")
                metadata["forms"] = json.loads(state["result"]["value"])
            if args.forms_submit:
                metadata["form_submissions"] = capture_form_submissions(tools, free_port())
            if args.activated_forms:
                metadata["activated_submissions"] = capture_activated_submissions(tools, free_port())
            if args.snapshot_forms:
                metadata["snapshot_submissions"] = capture_snapshot_submissions(tools, free_port())
            if args.mutation_forms:
                metadata["mutation_forms"] = capture_dom_mutations(tools)
            if args.controls:
                expression = """JSON.stringify(Array.from(document.querySelectorAll(
                    'input,select,textarea,button')).map(e => {
                    const r = e.getBoundingClientRect();
                    return {
                        id: e.id, name: e.localName, type: e.type || '', value: e.value || '',
                        checked: e.checked === true,
                        selected: e.localName === 'select' ?
                            Array.from(e.selectedOptions).map(o => o.value) : null,
                        display: getComputedStyle(e).display,
                        rect: [r.x, r.y, r.width, r.height]
                    };
                }))"""
                state = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("control state evaluation failed")
                metadata["controls"] = json.loads(state["result"]["value"])
            if args.dialogs:
                expression = """JSON.stringify(Array.from(document.querySelectorAll('dialog')).map(e => {
                    const r = e.getBoundingClientRect();
                    return {
                        id: e.id, open: e.open === true,
                        display: getComputedStyle(e).display,
                        rect: [r.x, r.y, r.width, r.height]
                    };
                }))"""
                state = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("dialog state evaluation failed")
                metadata["dialogs"] = json.loads(state["result"]["value"])
            if args.media:
                expression = """JSON.stringify(Array.from(document.querySelectorAll(
                    'video,audio')).map(e => ({
                        id: e.id,
                        name: e.localName,
                        srcAttribute: e.getAttribute('src'),
                        currentSrc: e.currentSrc,
                        networkState: e.networkState,
                        readyState: e.readyState,
                        error: e.error ? e.error.code : null,
                        sources: Array.from(e.querySelectorAll('source')).map(s => ({
                            src: s.getAttribute('src'), type: s.getAttribute('type')}))
                    })))"""
                state = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("media state evaluation failed")
                metadata["media"] = json.loads(state["result"]["value"])
            if args.computed_styles:
                state = tools.call("Runtime.evaluate", {
                    "expression": "JSON.stringify(Array.from(document.querySelectorAll('[id]')).map(e => ({id:e.id,display:getComputedStyle(e).display,rubyPosition:getComputedStyle(e).getPropertyValue('ruby-position'),rubyMerge:getComputedStyle(e).getPropertyValue('ruby-merge'),rubyAlign:getComputedStyle(e).getPropertyValue('ruby-align'),order:getComputedStyle(e).order,flexDirection:getComputedStyle(e).flexDirection,flexWrap:getComputedStyle(e).flexWrap,justifyContent:getComputedStyle(e).justifyContent,alignItems:getComputedStyle(e).alignItems,alignSelf:getComputedStyle(e).alignSelf,alignContent:getComputedStyle(e).alignContent,gridTemplateColumns:getComputedStyle(e).gridTemplateColumns,gridTemplateRows:getComputedStyle(e).gridTemplateRows,gridAutoColumns:getComputedStyle(e).gridAutoColumns,gridAutoRows:getComputedStyle(e).gridAutoRows,justifyItems:getComputedStyle(e).justifyItems,justifySelf:getComputedStyle(e).justifySelf,flexGrow:getComputedStyle(e).flexGrow,flexShrink:getComputedStyle(e).flexShrink,flexBasis:getComputedStyle(e).flexBasis,float:getComputedStyle(e).getPropertyValue('float'),clear:getComputedStyle(e).getPropertyValue('clear'),listStyleType:getComputedStyle(e).listStyleType,listStyleImage:getComputedStyle(e).listStyleImage,listStylePosition:getComputedStyle(e).listStylePosition,width:getComputedStyle(e).width,height:getComputedStyle(e).height,minWidth:getComputedStyle(e).minWidth,maxWidth:getComputedStyle(e).maxWidth,minHeight:getComputedStyle(e).minHeight,maxHeight:getComputedStyle(e).maxHeight,borderCollapse:getComputedStyle(e).borderCollapse,borderSpacing:getComputedStyle(e).borderSpacing,captionSide:getComputedStyle(e).captionSide,emptyCells:getComputedStyle(e).emptyCells,tableLayout:getComputedStyle(e).tableLayout,beforeContent:getComputedStyle(e,'::before').content,afterContent:getComputedStyle(e,'::after').content,counterReset:getComputedStyle(e).counterReset,counterIncrement:getComputedStyle(e).counterIncrement,quotes:getComputedStyle(e).quotes,markerOffset:getComputedStyle(e).markerOffset,azimuth:getComputedStyle(e).getPropertyValue('azimuth'),cue:getComputedStyle(e).getPropertyValue('cue'),cueAfter:getComputedStyle(e).getPropertyValue('cue-after'),cueBefore:getComputedStyle(e).getPropertyValue('cue-before'),elevation:getComputedStyle(e).getPropertyValue('elevation'),pause:getComputedStyle(e).getPropertyValue('pause'),pauseAfter:getComputedStyle(e).getPropertyValue('pause-after'),pauseBefore:getComputedStyle(e).getPropertyValue('pause-before'),pitch:getComputedStyle(e).getPropertyValue('pitch'),pitchRange:getComputedStyle(e).getPropertyValue('pitch-range'),playDuring:getComputedStyle(e).getPropertyValue('play-during'),richness:getComputedStyle(e).getPropertyValue('richness'),speak:getComputedStyle(e).getPropertyValue('speak'),speakHeader:getComputedStyle(e).getPropertyValue('speak-header'),speakNumeral:getComputedStyle(e).getPropertyValue('speak-numeral'),speakPunctuation:getComputedStyle(e).getPropertyValue('speak-punctuation'),speechRate:getComputedStyle(e).getPropertyValue('speech-rate'),stress:getComputedStyle(e).getPropertyValue('stress'),voiceFamily:getComputedStyle(e).getPropertyValue('voice-family'),volume:getComputedStyle(e).getPropertyValue('volume'),page:getComputedStyle(e).page,pageBreakBefore:getComputedStyle(e).pageBreakBefore,pageBreakAfter:getComputedStyle(e).pageBreakAfter,pageBreakInside:getComputedStyle(e).pageBreakInside,orphans:getComputedStyle(e).orphans,widows:getComputedStyle(e).widows,boxDecorationBreak:getComputedStyle(e).boxDecorationBreak,breakBefore:getComputedStyle(e).breakBefore,breakAfter:getComputedStyle(e).breakAfter,breakInside:getComputedStyle(e).breakInside,outlineWidth:getComputedStyle(e).outlineWidth,outlineStyle:getComputedStyle(e).outlineStyle,outlineColor:getComputedStyle(e).outlineColor,cursor:getComputedStyle(e).cursor,whiteSpace:getComputedStyle(e).whiteSpace,fontFamily:getComputedStyle(e).fontFamily,fontWeight:getComputedStyle(e).fontWeight,fontStyle:getComputedStyle(e).fontStyle,fontVariant:getComputedStyle(e).fontVariant,fontSize:getComputedStyle(e).fontSize,fontSizeAdjust:getComputedStyle(e).fontSizeAdjust,fontStretch:getComputedStyle(e).fontStretch,fontKerning:getComputedStyle(e).fontKerning,fontSynthesis:getComputedStyle(e).fontSynthesis,fontFeatureSettings:getComputedStyle(e).fontFeatureSettings,overflowWrap:getComputedStyle(e).overflowWrap,wordBreak:getComputedStyle(e).wordBreak,lineBreak:getComputedStyle(e).lineBreak,tabSize:getComputedStyle(e).tabSize,lineHeight:getComputedStyle(e).lineHeight,textShadow:getComputedStyle(e).textShadow,direction:getComputedStyle(e).direction,unicodeBidi:getComputedStyle(e).unicodeBidi,position:getComputedStyle(e).position,top:getComputedStyle(e).top,right:getComputedStyle(e).right,bottom:getComputedStyle(e).bottom,left:getComputedStyle(e).left,zIndex:getComputedStyle(e).zIndex,inset:getComputedStyle(e).getPropertyValue('inset'),insetBlock:getComputedStyle(e).getPropertyValue('inset-block'),insetInline:getComputedStyle(e).getPropertyValue('inset-inline'),clip:getComputedStyle(e).clip,overflow:getComputedStyle(e).overflow,overflowX:getComputedStyle(e).overflowX,overflowY:getComputedStyle(e).overflowY,overflowBlock:getComputedStyle(e).getPropertyValue('overflow-block'),overflowInline:getComputedStyle(e).getPropertyValue('overflow-inline'),overflowClipMargin:getComputedStyle(e).getPropertyValue('overflow-clip-margin'),textOverflow:getComputedStyle(e).textOverflow,scrollBehavior:getComputedStyle(e).scrollBehavior,scrollbarGutter:getComputedStyle(e).scrollbarGutter,visibility:getComputedStyle(e).visibility,color:getComputedStyle(e).color,backgroundColor:getComputedStyle(e).backgroundColor,boxSizing:getComputedStyle(e).boxSizing,textBox:getComputedStyle(e).getPropertyValue('text-box'),textBoxTrim:getComputedStyle(e).getPropertyValue('text-box-trim'),textBoxEdge:getComputedStyle(e).getPropertyValue('text-box-edge'),inlineSizing:getComputedStyle(e).getPropertyValue('inline-sizing'),lineFitEdge:getComputedStyle(e).getPropertyValue('line-fit-edge'),baselineSource:getComputedStyle(e).getPropertyValue('baseline-source'),initialLetter:getComputedStyle(e).getPropertyValue('initial-letter'),initialLetterAlign:getComputedStyle(e).getPropertyValue('initial-letter-align'),backgroundImage:getComputedStyle(e).backgroundImage,backgroundRepeat:getComputedStyle(e).backgroundRepeat,backgroundPosition:getComputedStyle(e).backgroundPosition,backgroundAttachment:getComputedStyle(e).backgroundAttachment,backgroundOrigin:getComputedStyle(e).backgroundOrigin,backgroundClip:getComputedStyle(e).backgroundClip,backgroundSize:getComputedStyle(e).backgroundSize,borderRadius:getComputedStyle(e).borderRadius,borderTopLeftRadius:getComputedStyle(e).borderTopLeftRadius,borderTopRightRadius:getComputedStyle(e).borderTopRightRadius,borderBottomRightRadius:getComputedStyle(e).borderBottomRightRadius,borderBottomLeftRadius:getComputedStyle(e).borderBottomLeftRadius,boxShadow:getComputedStyle(e).boxShadow,wordSpacing:getComputedStyle(e).wordSpacing,letterSpacing:getComputedStyle(e).letterSpacing,textDecoration:getComputedStyle(e).textDecoration,textDecorationLine:getComputedStyle(e).textDecorationLine,textDecorationColor:getComputedStyle(e).textDecorationColor,textDecorationStyle:getComputedStyle(e).textDecorationStyle,textDecorationThickness:getComputedStyle(e).textDecorationThickness,textDecorationLine:getComputedStyle(e).textDecorationLine,textDecorationStyle:getComputedStyle(e).textDecorationStyle,textDecorationColor:getComputedStyle(e).textDecorationColor,textUnderlinePosition:getComputedStyle(e).textUnderlinePosition,textEmphasisStyle:getComputedStyle(e).textEmphasisStyle,textEmphasisColor:getComputedStyle(e).textEmphasisColor,textEmphasisPosition:getComputedStyle(e).textEmphasisPosition,textTransform:getComputedStyle(e).textTransform,transform:getComputedStyle(e).transform,transformOrigin:getComputedStyle(e).transformOrigin,writingMode:getComputedStyle(e).writingMode,textOrientation:getComputedStyle(e).textOrientation,textAlign:getComputedStyle(e).textAlign,textIndent:getComputedStyle(e).textIndent,verticalAlign:getComputedStyle(e).verticalAlign,marginTop:getComputedStyle(e).marginTop,marginRight:getComputedStyle(e).marginRight,marginBottom:getComputedStyle(e).marginBottom,marginLeft:getComputedStyle(e).marginLeft,paddingTop:getComputedStyle(e).paddingTop,paddingRight:getComputedStyle(e).paddingRight,paddingBottom:getComputedStyle(e).paddingBottom,paddingLeft:getComputedStyle(e).paddingLeft,borderTopWidth:getComputedStyle(e).borderTopWidth,borderRightWidth:getComputedStyle(e).borderRightWidth,borderBottomWidth:getComputedStyle(e).borderBottomWidth,borderLeftWidth:getComputedStyle(e).borderLeftWidth,borderTopStyle:getComputedStyle(e).borderTopStyle,borderRightStyle:getComputedStyle(e).borderRightStyle,borderBottomStyle:getComputedStyle(e).borderBottomStyle,borderLeftStyle:getComputedStyle(e).borderLeftStyle,borderTopColor:getComputedStyle(e).borderTopColor,borderRightColor:getComputedStyle(e).borderRightColor,borderBottomColor:getComputedStyle(e).borderBottomColor,borderLeftColor:getComputedStyle(e).borderLeftColor,rect:(r=>({x:r.x,y:r.y,width:r.width,height:r.height}))(e.getBoundingClientRect())})))",
                    "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("computed style evaluation failed")
                metadata["computed_styles"] = json.loads(state["result"]["value"])
            if args.text_metrics:
                expression = """JSON.stringify(Array.from(document.querySelectorAll('[id]')).map(e => ({
                    id:e.id,
                    renderedText:e.innerText,
                    chars:Array.from(e.childNodes).filter(n => n.nodeType === 3).flatMap(n =>
                        Array.from(n.data).map((c,i) => {
                            const r = document.createRange();
                            r.setStart(n,i); r.setEnd(n,i+1);
                            const b = r.getBoundingClientRect();
                            return {text:c,x:b.x,y:b.y,width:b.width,height:b.height};
                        }))
                })))"""
                state = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                if "exceptionDetails" in state:
                    raise RuntimeError("text metrics evaluation failed")
                metadata["text_metrics"] = json.loads(state["result"]["value"])
            if args.dom:
                expression = """JSON.stringify((()=>{
                    function walk(node) {
                        const result = {type: node.nodeType};
                        if (node.nodeType === 1) {
                            result.name = node.localName;
                            result.attributes = Array.from(node.attributes).map(a => ({
                                name: a.name, value: a.value}));
                        } else if (node.nodeType === 3 || node.nodeType === 8) {
                            result.text = node.data;
                        } else if (node.nodeType === 10) {
                            result.name = node.name;
                            result.publicId = node.publicId;
                            result.systemId = node.systemId;
                        } else if (node.nodeType === 7) {
                            result.target = node.target;
                            result.text = node.data;
                        }
                        if (node.localName === 'template') {
                            result.children = Array.from(node.content.childNodes).map(walk);
                        } else {
                            result.children = Array.from(node.childNodes).map(walk);
                        }
                        return result;
                    }
                    return walk(document);
                })())"""
                if args.fragment_context:
                    context = json.dumps(args.fragment_context)
                    source = json.dumps(args.fragment_source.read_bytes().decode("utf-8"))
                    target = "(()=>{const context=document.createElement(" + context + ");" + \
                        "context.innerHTML=" + source + ";" + \
                        "return {type:9,children:[{type:1,name:'html',attributes:[]," + \
                        "children:Array.from(context.childNodes).map(walk)}]};})()"
                    expression = expression.replace("return walk(document);",
                        "return " + target + ";")
                tree = tools.call("Runtime.evaluate", {
                    "expression": expression, "returnByValue": True,
                })
                metadata["dom"] = json.loads(tree["result"]["value"])
                if args.fragment_context:
                    source_path = args.fragment_source.resolve()
                    metadata["fragment_context"] = args.fragment_context
                    metadata["fragment_source"] = source_path.relative_to(Path.cwd()).as_posix() \
                        if source_path.is_relative_to(Path.cwd()) else str(source_path)
                    metadata["fragment_capture"] = "Element.innerHTML childNodes"
                    source_bytes = args.fragment_source.read_bytes()
                    metadata["fragment_source_size"] = len(source_bytes)
                    metadata["fragment_source_sha256"] = hashlib.sha256(source_bytes).hexdigest()
            if args.metadata:
                metadata_path = args.metadata.resolve()
                metadata_path.parent.mkdir(parents=True, exist_ok=True)
                metadata_path.write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n",
                                         encoding="utf-8", newline="\n")
            print(json.dumps(metadata, sort_keys=True))
            try:
                tools.call("Browser.close")
            except (EOFError, OSError):
                pass
            try:
                process.wait(timeout=10.0)
            except subprocess.TimeoutExpired:
                process.terminate()
                try:
                    process.wait(timeout=5.0)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait(timeout=5.0)
    except Exception as error:
        print("Brave capture failed: {}".format(error), file=sys.stderr)
        return_code = 1
    else:
        return_code = 0
    finally:
        if httpd is not None:
            httpd.shutdown()
            httpd.server_close()
            http_thread.join(timeout=2.0)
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
