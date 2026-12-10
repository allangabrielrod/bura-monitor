#!/usr/bin/env python3
"""Converts the renderer's PPM files to PNG, using only the standard library.

usage: tools/sim/ppm2png.py <dir with .ppm> <output dir> [name ...]
"""
import pathlib, struct, sys, zlib

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

def convert(source, target):
    _, size, _, pixels = source.read_bytes().split(b"\n", 3)
    width, height = map(int, size.split())
    rows = b"".join(b"\0" + pixels[y * width * 3:(y + 1) * width * 3] for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    target.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                       + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))

src, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
files = [src / f"{n}.ppm" for n in sys.argv[3:]] or sorted(src.glob("*.ppm"))
if not files:
    sys.exit(f"no .ppm files in {src}")
for f in files:
    convert(f, out / (f.stem + ".png"))
print(f"{len(files)} PNG files in {out}")
