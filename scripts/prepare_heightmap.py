#!/usr/bin/env python3
"""Prepare a 257x257 grayscale heightmap from a Mapzen Skadi HGT tile."""

import math
import struct
import sys
import zlib
from pathlib import Path


TILE_SIZE = 3601
OUTPUT_SIZE = 257

# Area around Covilha and the southern Serra da Estrela.
LAT_MIN = 40.15
LAT_MAX = 40.40
LON_MIN = -7.66
LON_MAX = -7.34


def png_chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload +
            struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff))


def write_grayscale_png(path, pixels):
    raw = b"".join(b"\x00" + bytes(row) for row in pixels)
    header = struct.pack(">IIBBBBB", OUTPUT_SIZE, OUTPUT_SIZE, 8, 0, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", header) +
           png_chunk(b"IDAT", zlib.compress(raw, 9)) + png_chunk(b"IEND", b""))
    path.write_bytes(png)


def read_hgt(path):
    data = path.read_bytes()
    expected = TILE_SIZE * TILE_SIZE * 2
    if len(data) != expected:
        raise ValueError(f"HGT inesperado: {len(data)} bytes; esperado {expected}")
    return struct.unpack(">%dh" % (TILE_SIZE * TILE_SIZE), data)


def hgt_index(lat, lon):
    # Mapzen Skadi HGT tiles are stored from north to south and west to east.
    row = round((41.0 - lat) * 3600.0)
    col = round((lon + 8.0) * 3600.0)
    row = max(0, min(TILE_SIZE - 1, row))
    col = max(0, min(TILE_SIZE - 1, col))
    return row, col


def main():
    if len(sys.argv) != 3:
        raise SystemExit("uso: prepare_heightmap.py input.hgt output.png")

    source = Path(sys.argv[1])
    target = Path(sys.argv[2])
    values = read_hgt(source)

    samples = []
    for out_y in range(OUTPUT_SIZE):
        lat = LAT_MAX - (LAT_MAX - LAT_MIN) * out_y / (OUTPUT_SIZE - 1)
        row = []
        for out_x in range(OUTPUT_SIZE):
            lon = LON_MIN + (LON_MAX - LON_MIN) * out_x / (OUTPUT_SIZE - 1)
            hgt_row, hgt_col = hgt_index(lat, lon)
            row.append(values[hgt_row * TILE_SIZE + hgt_col])
        samples.append(row)

    valid = [value for row in samples for value in row if value != -32768]
    if not valid:
        raise ValueError("a área seleccionada não contém altitudes válidas")

    minimum = min(valid)
    maximum = max(valid)
    span = maximum - minimum
    if span == 0:
        pixels = [[0 for _ in row] for row in samples]
    else:
        pixels = [[round((value - minimum) * 255 / span) for value in row]
                  for row in samples]

    target.parent.mkdir(parents=True, exist_ok=True)
    write_grayscale_png(target, pixels)
    print(f"source={source}")
    print(f"output={target}")
    print(f"size={OUTPUT_SIZE}x{OUTPUT_SIZE}")
    print(f"region=lat {LAT_MIN}..{LAT_MAX}, lon {LON_MIN}..{LON_MAX}")
    print(f"minimum_m={minimum}")
    print(f"maximum_m={maximum}")
    print(f"valid_samples={len(valid)}")


if __name__ == "__main__":
    main()
