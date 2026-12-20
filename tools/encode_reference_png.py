#!/usr/bin/env python3
"""Encode an Athena caller-owned RGBA8 buffer as a deterministic PNG."""

import argparse
import binascii
from pathlib import Path
import struct
import sys
import zlib


def chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload +
            struct.pack(">I", binascii.crc32(kind + payload) & 0xFFFFFFFF))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--width", type=int, default=640)
    parser.add_argument("--height", type=int, default=480)
    args = parser.parse_args()
    try:
        if args.width <= 0 or args.height <= 0:
            raise ValueError("dimensions must be positive")
        rgba = args.input.read_bytes()
        expected = args.width * args.height * 4
        if len(rgba) != expected:
            raise ValueError("expected {} RGBA bytes, got {}".format(expected, len(rgba)))
        stride = args.width * 4
        scanlines = b"".join(b"\0" + rgba[y * stride:(y + 1) * stride]
                             for y in range(args.height))
        header = struct.pack(">IIBBBBB", args.width, args.height, 8, 6, 0, 0, 0)
        encoded = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                   chunk(b"IDAT", zlib.compress(scanlines, 9)) + chunk(b"IEND", b""))
        args.output.write_bytes(encoded)
        print("encoded {}x{} RGBA8 PNG: {} bytes".format(
            args.width, args.height, len(encoded)))
    except (OSError, ValueError) as error:
        print("PNG encoding failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
