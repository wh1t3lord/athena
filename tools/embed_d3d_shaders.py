#!/usr/bin/env python3
"""Embed and validate Athena's D3D11 shader byte arrays without dependencies."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "athena.h"
SOURCE = ROOT / "tools/shaders/athena_render.hlsl"
BEGIN = "/* ATHENA GENERATED D3D11 SHADERS BEGIN */"
END = "/* ATHENA GENERATED D3D11 SHADERS END */"
FLAGS = ("/nologo", "/O3", "/WX")
PROFILES = (("vs", "vs_4_0", "athena_vs"), ("ps", "ps_4_0", "athena_ps"))
COMPILER_ID = "fxc 10.0.26100.0 x64"


def fail(message):
    raise ValueError(message)


def default_fxc():
    configured = os.environ.get("ATHENA_FXC")
    if configured:
        return Path(configured)
    root = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)"))
    root = root / "Windows Kits/10/bin"
    if not root.is_dir():
        return None
    pinned = root / "10.0.26100.0/x64/fxc.exe"
    if pinned.is_file():
        return pinned
    candidates = sorted(root.glob("*/x64/fxc.exe"), reverse=True)
    return candidates[0] if candidates else None


def compile_shaders(fxc):
    if not fxc or not fxc.is_file():
        fail("fxc.exe is required; pass --fxc or set ATHENA_FXC")
    if fxc.parent.parent.name != "10.0.26100.0":
        fail("pin the shader compiler to Windows SDK 10.0.26100.0: " + str(fxc))
    result = {}
    with tempfile.TemporaryDirectory(prefix="athena-shaders-") as temporary:
        for name, profile, entry in PROFILES:
            output = Path(temporary) / (name + ".cso")
            command = [str(fxc), *FLAGS, "/T", profile, "/E", entry,
                       "/Fo", str(output), str(SOURCE)]
            completed = subprocess.run(command, stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT, text=True,
                                       check=False)
            if completed.returncode != 0:
                fail(completed.stdout.strip())
            result[name] = output.read_bytes()
    return result


def format_array(name, binary):
    lines = []
    for offset in range(0, len(binary), 12):
        values = ", ".join("0x{:02X}".format(value)
                           for value in binary[offset:offset + 12])
        lines.append("    " + values + ("," if offset + 12 < len(binary) else ""))
    return "static const uint8_t athena_detail_d3d_{}[{}] = {{\n{}\n}};".format(
        name, len(binary), "\n".join(lines))


def make_block(source, binaries):
    if "*/" in source:
        fail("HLSL source cannot contain a comment terminator")
    digest = hashlib.sha256(source.encode("utf-8")).hexdigest()
    lines = [BEGIN, "/* Original HLSL (shared vertex/pixel program):", source.rstrip("\n"),
             "", "Compiler: {}, {}.".format(COMPILER_ID, " ".join(FLAGS)),
             "VS: /T vs_4_0 /E athena_vs. PS: /T ps_4_0 /E athena_ps.",
             "Source: tools/shaders/athena_render.hlsl",
             "Source SHA-256: " + digest]
    for name, _, _ in PROFILES:
        lines.append("{} SHA-256: {}.".format(name.upper(),
            hashlib.sha256(binaries[name]).hexdigest()))
    lines.append("Generator: tools/embed_d3d_shaders.py. */")
    for name, _, _ in PROFILES:
        lines.append(format_array(name, binaries[name]))
    lines.append(END)
    return "\n".join(lines)


def embedded_block(header):
    if header.count(BEGIN) != 1 or header.count(END) != 1:
        fail("expected one generated D3D11 shader block")
    start = header.index(BEGIN)
    end = header.index(END, start) + len(END)
    return start, end, header[start:end]


def embedded_binaries(block):
    binaries = {}
    for name, _, _ in PROFILES:
        match = re.search(r"static const uint8_t athena_detail_d3d_" + name +
                          r"\[(\d+)\] = \{(.*?)\};", block, re.DOTALL)
        if not match:
            fail("missing embedded shader array: " + name)
        binary = bytes(int(value, 16) for value in re.findall(r"0x([0-9A-Fa-f]{2})",
                                                               match.group(2)))
        if len(binary) != int(match.group(1)) or not binary.startswith(b"DXBC"):
            fail("invalid embedded shader byte count or DXBC magic: " + name)
        if format_array(name, binary) != match.group(0):
            fail("shader array formatting differs from the generator: " + name)
        binaries[name] = binary
    return binaries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fxc", type=Path, default=default_fxc())
    parser.add_argument("--require-fxc", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    try:
        source = SOURCE.read_text(encoding="utf-8")
        header = HEADER.read_text(encoding="utf-8")
        start, end, block = embedded_block(header)
        current = embedded_binaries(block)
        expected_source = "Source SHA-256: " + hashlib.sha256(
            source.encode("utf-8")).hexdigest()
        if expected_source not in block and not args.write:
            fail("embedded HLSL differs from tools/shaders/athena_render.hlsl")
        binaries = None
        if args.write or args.require_fxc:
            binaries = compile_shaders(args.fxc)
            for name, _, _ in PROFILES:
                if current[name] != binaries[name]:
                    if not args.write:
                        fail("embedded {} differs from reproducible fxc output".format(name))
        else:
            binaries = current
        generated = make_block(source, binaries)
        if args.write:
            HEADER.write_text(header[:start] + generated + header[end:], encoding="utf-8")
            print("embedded D3D11 shaders: VS {} bytes, PS {} bytes".format(
                len(binaries["vs"]), len(binaries["ps"])))
        else:
            if block != generated:
                fail("shader metadata/source/bytes differ; run with --write")
            print("D3D11 shader source and byte arrays: VS {} bytes, PS {} bytes: PASS{}".format(
                len(binaries["vs"]), len(binaries["ps"]),
                " (fxc verified)" if args.require_fxc else " (embedded validation)"))
    except (OSError, ValueError) as error:
        print("D3D11 shader validation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
