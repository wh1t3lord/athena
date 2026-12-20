"""Small dependency-free RGBA8 PNG codec used by Athena's offline checks."""

import binascii
from pathlib import Path
import struct
import zlib


def fnv1a(data):
    result = 2166136261
    for value in data:
        result = ((result ^ value) * 16777619) & 0xFFFFFFFF
    return result


def png_chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload +
            struct.pack(">I", binascii.crc32(kind + payload) & 0xFFFFFFFF))


def encode_png(width, height, rgba):
    if width <= 0 or height <= 0:
        raise ValueError("PNG dimensions must be positive")
    stride = width * 4
    if len(rgba) != stride * height:
        raise ValueError("RGBA byte count does not match dimensions")
    scanlines = b"".join(b"\0" + rgba[y * stride:(y + 1) * stride]
                         for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", header) +
            png_chunk(b"IDAT", zlib.compress(scanlines, 9)) + png_chunk(b"IEND", b""))


def decode_png(path):
    binary = Path(path).read_bytes()
    if binary[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("invalid PNG magic: " + str(path))
    cursor = 8
    compressed = bytearray()
    header = None
    ended = False
    while cursor < len(binary):
        if cursor + 12 > len(binary):
            raise ValueError("truncated PNG chunk: " + str(path))
        size = int.from_bytes(binary[cursor:cursor + 4], "big")
        kind = binary[cursor + 4:cursor + 8]
        start = cursor + 8
        end = start + size
        if end + 4 > len(binary):
            raise ValueError("truncated PNG payload: " + str(path))
        chunk = binary[start:end]
        expected_crc = int.from_bytes(binary[end:end + 4], "big")
        if (zlib.crc32(chunk, zlib.crc32(kind)) & 0xFFFFFFFF) != expected_crc:
            raise ValueError("PNG chunk CRC mismatch: " + str(path))
        if kind == b"IHDR":
            if header is not None:
                raise ValueError("duplicate PNG IHDR: " + str(path))
            header = chunk
        elif kind == b"IDAT":
            compressed.extend(chunk)
        elif kind == b"IEND":
            ended = True
            if size != 0 or end + 4 != len(binary):
                raise ValueError("invalid PNG IEND: " + str(path))
        cursor = end + 4
    if not ended or header is None or len(header) != 13:
        raise ValueError("PNG requires one IHDR and IEND: " + str(path))
    width, height, depth, color_type, compression, filtering, interlace = \
        struct.unpack(">IIBBBBB", header)
    if width == 0 or height == 0 or depth != 8 or color_type not in (2, 6):
        raise ValueError("PNG must use nonempty RGB8 or RGBA8 pixels: " + str(path))
    if compression != 0 or filtering != 0 or interlace != 0:
        raise ValueError("unsupported PNG compression/filter/interlace: " + str(path))
    packed = zlib.decompress(bytes(compressed))
    channels = 4 if color_type == 6 else 3
    packed_stride = width * channels
    if len(packed) != height * (packed_stride + 1):
        raise ValueError("unexpected PNG scanline byte count: " + str(path))
    decoded = bytearray()
    previous = bytearray(packed_stride)
    cursor = 0
    for _ in range(height):
        method = packed[cursor]
        cursor += 1
        row = bytearray(packed[cursor:cursor + packed_stride])
        cursor += packed_stride
        for x in range(packed_stride):
            left = row[x - channels] if x >= channels else 0
            above = previous[x]
            upper_left = previous[x - channels] if x >= channels else 0
            if method == 1:
                row[x] = (row[x] + left) & 0xFF
            elif method == 2:
                row[x] = (row[x] + above) & 0xFF
            elif method == 3:
                row[x] = (row[x] + ((left + above) // 2)) & 0xFF
            elif method == 4:
                estimate = left + above - upper_left
                left_distance = abs(estimate - left)
                above_distance = abs(estimate - above)
                corner_distance = abs(estimate - upper_left)
                predictor = left if left_distance <= above_distance and left_distance <= corner_distance else \
                    (above if above_distance <= corner_distance else upper_left)
                row[x] = (row[x] + predictor) & 0xFF
            elif method != 0:
                raise ValueError("unsupported PNG scanline filter: " + str(path))
        if channels == 4:
            decoded.extend(row)
        else:
            for x in range(width):
                decoded.extend(row[x * 3:x * 3 + 3])
                decoded.append(255)
        previous = row
    return width, height, width * 4, bytes(decoded)
