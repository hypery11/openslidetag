#!/usr/bin/env python3
"""Send a photo to a SlideTag over the XT BLE protocol, without the vendor app.

Verified end-to-end on a real device 2026-12-28 (quadrant test image displayed).
Flow (mirrors the vendor app): find XT advertiser (company 0x5258) -> connect ->
notify subscribe -> delete-flash(0x01) -> XTEK pages -> image-confirm(0x1B).

Usage:
  python tools/send_photo.py --input photo.jpg
  python tools/send_photo.py --input qr.png --index 1 --no-dither
Wake the tag first (press its button); after a full reset it advertises immediately.
Only use with your own device.
"""
import argparse
import asyncio
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from xte_protocol import command_frame, u32be, page_frames, build_xtek_image, pack_six_color  # noqa: E402
from eink_convert import convert  # noqa: E402
from bleak import BleakScanner, BleakClient  # noqa: E402
from PIL import Image  # noqa: E402

WRITE = "00002760-08C2-11E1-9073-0E8AC72E0001"
NOTIFY = "00002760-08C2-11E1-9073-0E8AC72E0002"


async def find_tag(attempts: int):
    for _ in range(attempts):
        found = await BleakScanner.discover(timeout=15.0, return_adv=True)
        for _addr, (dev, adv) in found.items():
            if 21080 in adv.manufacturer_data:  # 0x5258 "XR" XT advertisement
                return dev
    return None


async def main_async(args) -> int:
    raw_preview, preview = convert(Image.open(args.input), dither=not args.no_dither)
    preview.save("/tmp/send_photo_preview.png")
    # eink_convert emits XT nibble indices in a packed frame; unpack to index list.
    indices = []
    for b in raw_preview:
        indices += [b >> 4, b & 0xF]
    xtek = build_xtek_image(pack_six_color(indices, 240, 240), 240, 240)
    pages = page_frames(xtek)
    print(f"XTEK {len(xtek)} bytes, {len(pages)} page(s); preview /tmp/send_photo_preview.png")
    dev = await find_tag(args.attempts)
    if dev is None:
        print("Tag not found. Wake it (button press) and keep the phone's Bluetooth off.")
        return 2
    print(f"Target {dev.address}")
    notes = []

    def cb(_sender, data):
        notes.append(bytes(data))
        print(f"NOTIFY {bytes(data).hex(' ').upper()}")

    async with BleakClient(dev, timeout=15.0) as client:
        print(f"Connected MTU={client.mtu_size}")
        await client.start_notify(NOTIFY, cb)
        cmd = command_frame(0x01, u32be(len(xtek)) + u32be(0) + u32be(0) + bytes([args.index]))
        print(f">> prepare slot {args.index}: {cmd.hex().upper()}")
        await client.write_gatt_char(WRITE, cmd, response=False)
        await asyncio.sleep(2)
        for fr in pages:
            for i in range(0, len(fr), 244):
                await client.write_gatt_char(WRITE, fr[i:i + 244], response=False)
                await asyncio.sleep(0.03)
        print(">> pages sent")
        await asyncio.sleep(2)
        cmd = command_frame(0x1B, bytes([args.mode, 1, args.index, 0]) + u32be(int(time.time())) + u32be(0))
        print(f">> confirm (mode={args.mode}, save+display, index={args.index}): {cmd.hex().upper()}")
        await client.write_gatt_char(WRITE, cmd, response=False)
        await asyncio.sleep(5)
        await client.stop_notify(NOTIFY)
    ok = any(len(n) >= 8 and n[6] == 0x1B and n[7] == 0xFF for n in notes)
    print("Confirm SUCCESS (0x1B/FF)" if ok else f"Confirm unclear, notifications={len(notes)}")
    print("E-ink refresh takes ~30s after confirm; check the screen.")
    return 0 if ok else 1


def main() -> int:
    ap = argparse.ArgumentParser(description="Send photo to SlideTag (own device, no vendor app)")
    ap.add_argument("--input", required=True)
    ap.add_argument("--index", type=int, default=0, help="Image slot 0-11")
    ap.add_argument("--mode", type=int, default=2, help="2=albums (default), 1=app-display, 3=slideshow")
    ap.add_argument("--no-dither", action="store_true")
    ap.add_argument("--attempts", type=int, default=8, help="Scan attempts (15s each)")
    args = ap.parse_args()
    return asyncio.run(main_async(args))


if __name__ == "__main__":
    raise SystemExit(main())
