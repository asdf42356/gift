#!/usr/bin/env python3
"""Build and run the 1:1 weather-page preview.

The preview compiles firmware/src/weather_view.cpp together with the U8g2
sources from the PlatformIO dependency directory, renders a 400x300 PPM, and
converts it to PNG using only the Python standard library.
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FIRMWARE = ROOT / "firmware"
PREVIEW = ROOT / "scripts" / "weather-preview"
BUILD = PREVIEW / ".build"
OUT = PREVIEW / "out"
CLIB_CANDIDATES = sorted((FIRMWARE / ".pio" / "libdeps").glob("*/U8g2/src/clib"))


def find_clib() -> Path:
    for candidate in CLIB_CANDIDATES:
        if (candidate / "u8g2.h").exists():
            return candidate
    raise SystemExit(
        "找不到 U8g2 源码。请先在 firmware/ 下运行一次 pio run，"
        "或检查 .pio/libdeps/*/U8g2/src/clib。"
    )


def run(cmd: list[str]) -> None:
    print("+", " ".join(str(part) for part in cmd), flush=True)
    subprocess.run(cmd, check=True)


def newer(source: Path, target: Path) -> bool:
    return not target.exists() or source.stat().st_mtime > target.stat().st_mtime


def build(clib: Path, rebuild: bool) -> Path:
    gcc = shutil.which("gcc")
    gxx = shutil.which("g++")
    if not gcc or not gxx:
        raise SystemExit("找不到 gcc/g++，请确认 MinGW 已在 PATH 中。")

    BUILD.mkdir(parents=True, exist_ok=True)
    objects: list[Path] = []

    include = ["-I", str(clib)]
    for source in sorted(clib.glob("*.c")):
        target = BUILD / (source.stem + ".o")
        objects.append(target)
        if rebuild or newer(source, target):
            run([
                gcc,
                "-O1",
                "-DU8G2_USE_LARGE_FONTS",
                *include,
                "-c",
                str(source),
                "-o",
                str(target),
            ])

    preview_exe = BUILD / ("preview.exe" if sys.platform == "win32" else "preview")
    sources = [PREVIEW / "main.cpp", FIRMWARE / "src" / "weather_view.cpp"]
    needs_link = rebuild or not preview_exe.exists()
    if not needs_link:
        needs_link = any(newer(src, preview_exe) for src in sources) or any(
            newer(obj, preview_exe) for obj in objects
        )
    if needs_link:
        run([
            gxx,
            "-O2",
            "-std=c++17",
            "-I",
            str(clib),
            "-I",
            str(FIRMWARE / "src"),
            *[str(src) for src in sources],
            *[str(obj) for obj in objects],
            "-o",
            str(preview_exe),
        ])
    return preview_exe


def write_png(path: Path, width: int, height: int, rgb: bytes, scale: int) -> None:
    if scale > 1:
        rows = []
        row_bytes = width * 3
        # Replicate each source row, then each pixel horizontally.
        for y in range(height):
            row = rgb[y * row_bytes : (y + 1) * row_bytes]
            expanded = bytearray()
            for x in range(width):
                pixel = row[x * 3 : x * 3 + 3]
                expanded.extend(pixel * scale)
            for _ in range(scale):
                rows.append(b"\x00" + bytes(expanded))
        out_width, out_height = width * scale, height * scale
        raw = b"".join(rows)
    else:
        raw = b"".join(
            b"\x00" + rgb[y * width * 3 : (y + 1) * width * 3] for y in range(height)
        )
        out_width, out_height = width, height

    def chunk(tag: bytes, payload: bytes) -> bytes:
        return (
            struct.pack(">I", len(payload))
            + tag
            + payload
            + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
        )

    header = b"\x89PNG\r\n\x1a\n"
    ihdr = struct.pack(">IIBBBBB", out_width, out_height, 8, 2, 0, 0, 0)
    path.write_bytes(
        header
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(raw, 9))
        + chunk(b"IEND", b"")
    )


def convert(ppm: Path, basename: str) -> list[Path]:
    data = ppm.read_bytes()
    if not data.startswith(b"P6"):
        raise SystemExit(f"{ppm} 不是 P6 PPM")
    header, rest = data.split(b"\n", 1)
    dims, rest = rest.split(b"\n", 1)
    maxval, rgb = rest.split(b"\n", 1)
    width, height = (int(part) for part in dims.split())
    if maxval.strip() != b"255":
        raise SystemExit("只支持 8-bit PPM")

    outputs = []
    png = OUT / f"{basename}.png"
    write_png(png, width, height, rgb, 1)
    outputs.append(png)
    png3 = OUT / f"{basename}@3x.png"
    write_png(png3, width, height, rgb, 3)
    outputs.append(png3)
    return outputs


def main() -> None:
    parser = argparse.ArgumentParser(description="Render the e-ink weather page preview")
    parser.add_argument("--scenario", default="", help="只渲染一个场景")
    parser.add_argument("--rebuild", action="store_true", help="强制重新编译")
    parser.add_argument("--out", default=str(OUT), help="输出目录")
    args = parser.parse_args()

    clib = find_clib()
    OUT.mkdir(parents=True, exist_ok=True)
    started = time.time()
    exe = build(clib, args.rebuild)
    print(f"build ok in {time.time() - started:.1f}s")

    cmd = [str(exe), "--out", args.out]
    if args.scenario:
        cmd.extend(["--scenario", args.scenario])
    run(cmd)

    for ppm in sorted(Path(args.out).glob("*.ppm")):
        outputs = convert(ppm, ppm.stem)
        for path in outputs:
            print(path)


if __name__ == "__main__":
    main()
