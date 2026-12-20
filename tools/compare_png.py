#!/usr/bin/env python3
"""Compare two RGBA8 PNGs and emit a black/magenta diff plus JSON metrics."""

import argparse
import hashlib
import json
from pathlib import Path
import sys
import zlib

from png_rgba import decode_png, encode_png, fnv1a


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--athena", type=Path, required=True)
    parser.add_argument("--brave", type=Path, required=True)
    parser.add_argument("--diff", type=Path, required=True)
    parser.add_argument("--metadata", type=Path, required=True)
    parser.add_argument("--tolerance", type=int, default=0)
    parser.add_argument("--require-equal", action="store_true")
    args = parser.parse_args()
    try:
        if args.tolerance < 0 or args.tolerance > 255:
            raise ValueError("tolerance must be in range 0..255")
        width, height, stride, athena = decode_png(args.athena)
        brave_width, brave_height, brave_stride, brave = decode_png(args.brave)
        if (width, height, stride) != (brave_width, brave_height, brave_stride):
            raise ValueError("PNG dimensions or strides differ")
        different = 0
        maximum = 0
        total = 0
        diff = bytearray(len(athena))
        for index in range(0, len(athena), 4):
            mismatch = False
            for channel in range(4):
                delta = abs(athena[index + channel] - brave[index + channel])
                maximum = max(maximum, delta)
                total += delta
                if delta > args.tolerance:
                    mismatch = True
            if mismatch:
                different += 1
                diff[index:index + 4] = b"\xFF\x00\xFF\xFF"
            else:
                diff[index:index + 4] = b"\x00\x00\x00\xFF"
        args.diff.parent.mkdir(parents=True, exist_ok=True)
        diff_bytes = encode_png(width, height, bytes(diff))
        args.diff.write_bytes(diff_bytes)
        athena_png = args.athena.read_bytes()
        brave_png = args.brave.read_bytes()
        metrics = {
            "athena_png_sha256": hashlib.sha256(athena_png).hexdigest(),
            "athena_rgba_fnv1a": "0x{:08X}".format(fnv1a(athena)),
            "brave_png_sha256": hashlib.sha256(brave_png).hexdigest(),
            "brave_rgba_fnv1a": "0x{:08X}".format(fnv1a(brave)),
            "diff_png_sha256": hashlib.sha256(diff_bytes).hexdigest(),
            "different_pixels": different,
            "height": height,
            "max_channel_delta": maximum,
            "pixel_tolerance": args.tolerance,
            "total_channel_delta": total,
            "width": width,
        }
        args.metadata.parent.mkdir(parents=True, exist_ok=True)
        args.metadata.write_text(json.dumps(metrics, indent=2, sort_keys=True) + "\n",
                                 encoding="utf-8")
        print(json.dumps(metrics, sort_keys=True))
        if args.require_equal and different != 0:
            return 2
    except (OSError, ValueError, zlib.error) as error:
        print("PNG comparison failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
