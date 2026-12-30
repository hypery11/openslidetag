#!/usr/bin/env python3
"""Convert any image to E Ink Spectra 6 frame: 240x240, 6 colors, 4bpp -> 28800 bytes.

Palette index mapping (firmware must match):
  0=black, 1=white, 2=red, 3=yellow, 4=blue, 5=green  (values 6-15 reserved)

Usage:
  python tools/eink_convert.py --input photo.jpg --output frame.bin --preview preview.png
  python tools/eink_convert.py --input qr.png --output qr.bin --preview qr.png --no-dither
"""
import argparse
from pathlib import Path

from PIL import Image

W = H = 240
# XT / Spectra 6 device color indices (from APK getSlideTagImageFile + color dict "60"):
#   0 black, 1 white, 2 yellow, 3 red, 5 blue, 6 green  (4 reserved, never emitted)
XT_INDEX = [0, 1, 2, 3, 5, 6]
PALETTE = [
    (0, 0, 0),        # XT 0 black
    (255, 255, 255),  # XT 1 white
    (240, 200, 40),   # XT 2 yellow
    (200, 30, 30),    # XT 3 red
    (30, 60, 180),    # XT 5 blue
    (40, 160, 80),    # XT 6 green
]


def center_crop_square(img: Image.Image) -> Image.Image:
    w, h = img.size
    s = min(w, h)
    left, top = (w - s) // 2, (h - s) // 2
    return img.crop((left, top, left + s, top + s))


def nearest_index(r: int, g: int, b: int) -> int:
    best, best_d = 0, 1 << 62
    for i, (pr, pg, pb) in enumerate(PALETTE):
        d = (r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2
        if d < best_d:
            best, best_d = i, d
    return best


def convert(img: Image.Image, dither: bool) -> tuple[bytes, Image.Image]:
    img = center_crop_square(img.convert("RGB")).resize((W, H), Image.LANCZOS)
    # Work on float buffer for Floyd-Steinberg.
    px = [[[float(c) for c in img.getpixel((x, y))] for x in range(W)] for y in range(H)]
    idx = [[0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            r, g, b = (max(0, min(255, round(px[y][x][c]))) for c in range(3))
            i = nearest_index(r, g, b)
            idx[y][x] = i
            if dither:
                pr, pg, pb = PALETTE[i]
                er, eg, eb = r - pr, g - pg, b - pb
                for dx, dy, wgt in ((1, 0, 7 / 16), (-1, 1, 3 / 16), (0, 1, 5 / 16), (1, 1, 1 / 16)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < W and 0 <= ny < H:
                        px[ny][nx][0] += er * wgt
                        px[ny][nx][1] += eg * wgt
                        px[ny][nx][2] += eb * wgt
    raw = bytearray(W * H // 2)
    for n in range(W * H):
        y, x = divmod(n, W)
        if n % 2 == 0:
            raw[n // 2] = XT_INDEX[idx[y][x]] << 4
        else:
            raw[n // 2] |= XT_INDEX[idx[y][x]]
    preview = Image.new("RGB", (W, H))
    preview.putdata([PALETTE[idx[y][x]] for y in range(H) for x in range(W)])
    return bytes(raw), preview


def main() -> int:
    ap = argparse.ArgumentParser(description="Spectra 6 240x240 converter (28800-byte frame)")
    ap.add_argument("--input", required=True)
    ap.add_argument("--output", required=True, help="Raw .bin output (28800 bytes)")
    ap.add_argument("--preview", default=None, help="Preview PNG output")
    ap.add_argument("--no-dither", action="store_true", help="Disable dithering (use for QR/text)")
    args = ap.parse_args()
    raw, preview = convert(Image.open(args.input), dither=not args.no_dither)
    assert len(raw) == 28800, len(raw)
    Path(args.output).write_bytes(raw)
    print(f"Wrote {args.output}: {len(raw)} bytes")
    if args.preview:
        preview.save(args.preview)
        print(f"Wrote {args.preview}: 240x240 preview")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
