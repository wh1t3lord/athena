#!/usr/bin/env python3
"""Encode an Athena caller-owned RGBA8 buffer as a deterministic PNG."""

import argparse
from pathlib import Path
import sys

from png_rgba import encode_png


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
        encoded = encode_png(args.width, args.height, rgba)
        args.output.write_bytes(encoded)
        print("encoded {}x{} RGBA8 PNG: {} bytes".format(
            args.width, args.height, len(encoded)))
    except (OSError, ValueError) as error:
        print("PNG encoding failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
