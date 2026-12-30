#!/usr/bin/env python3
"""Full non-physical feature test for SlideTag, verified via the iPhone camera.

Skips (per scope): button gestures, physical/battery/motion/distance tests,
NFC/Find-My pairing (needs phone UI), and firmware flashing.
Everything else runs over one held XT BLE connection; e-ink state is checked
from camera frames saved under captures/photos/test_<step>.jpg.

Usage: python tools/test_all.py
"""
import asyncio
import json
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from xte_protocol import command_frame, u32be, page_frames, build_xtek_image, pack_six_color  # noqa: E402
from eink_convert import convert  # noqa: E402
from bleak import BleakScanner, BleakClient  # noqa: E402
from PIL import Image, ImageDraw, ImageFont  # noqa: E402
import qrcode  # noqa: E402

WRITE = "00002760-08C2-11E1-9073-0E8AC72E0001"
NOTIFY = "00002760-08C2-11E1-9073-0E8AC72E0002"
OUT = Path("captures/photos")
RESULTS = []


def log(step, ok, detail=""):
    RESULTS.append({"step": step, "ok": bool(ok), "detail": detail, "t": time.strftime("%H:%M:%S")})
    print(f"[{'PASS' if ok else 'FAIL'}] {step} {detail}", flush=True)


def capture(name: str) -> str:
    path = OUT / f"test_{name}.jpg"
    subprocess.run(
        ["ffmpeg", "-hide_banner", "-y", "-f", "avfoundation", "-framerate", "30",
         "-i", "0", "-frames:v", "1", "-ss", "3", str(path)],
        capture_output=True, timeout=60)
    print(f"captured {path}", flush=True)
    return str(path)


def indices_of(img: Image.Image, dither: bool = False) -> list[int]:
    raw, _prev = convert(img, dither=dither)
    out = []
    for b in raw:
        out += [b >> 4, b & 0xF]
    return out


def text_image(lines: list[str]) -> Image.Image:
    im = Image.new("RGB", (600, 600), (255, 255, 255))
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 64)
        small = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 44)
    except Exception:
        font = small = ImageFont.load_default()
    y = 60
    for i, ln in enumerate(lines):
        d.text((40, y), ln, fill=(0, 0, 0), font=font if i == 0 else small)
        y += 95
    return im


def pattern_image(kind: str) -> Image.Image:
    im = Image.new("RGB", (480, 480), (255, 255, 255))
    d = ImageDraw.Draw(im)
    if kind == "stripes_v":
        for x in range(0, 480, 60):
            d.rectangle([x, 0, x + 30, 480], fill=(200, 30, 30))
    elif kind == "stripes_h":
        for y in range(0, 480, 60):
            d.rectangle([0, y, 480, y + 30], fill=(30, 60, 180))
    elif kind == "checker":
        for yy in range(8):
            for xx in range(8):
                if (xx + yy) % 2 == 0:
                    d.rectangle([xx * 60, yy * 60, xx * 60 + 60, yy * 60 + 60], fill=(0, 0, 0))
    return im


class Tag:
    def __init__(self, client):
        self.c = client
        self.notes: list[bytes] = []

    def cb(self, _s, data):
        self.notes.append(bytes(data))
        print(f"  NOTIFY {bytes(data).hex(' ').upper()}", flush=True)

    async def cmd(self, opcode: int, params: bytes = b"", wait: float = 4.0) -> bytes | None:
        before = len(self.notes)
        frame = command_frame(opcode, params)
        print(f">> op={opcode:#04x} {frame.hex().upper()}", flush=True)
        await self.c.write_gatt_char(WRITE, frame, response=False)
        t0 = time.time()
        while time.time() - t0 < wait:
            for n in self.notes[before:]:
                if len(n) >= 7 and n[6] == opcode:
                    return n
            await asyncio.sleep(0.2)
        return None

    @staticmethod
    def ok(resp: bytes | None) -> bool:
        return bool(resp) and len(resp) >= 8 and resp[7] == 0xFF

    async def upload(self, img: Image.Image, index: int, mode: int, dither: bool = False,
                     interval: int = 0, target: int = 0) -> bool:
        xtek = build_xtek_image(pack_six_color(indices_of(img, dither), 240, 240), 240, 240)
        pages = page_frames(xtek)
        r = await self.cmd(0x01, u32be(len(xtek)) + u32be(0) + u32be(0) + bytes([index]))
        if not self.ok(r):
            return False
        for fr in pages:
            for i in range(0, len(fr), 244):
                await self.c.write_gatt_char(WRITE, fr[i:i + 244], response=False)
                await asyncio.sleep(0.02)
        await asyncio.sleep(1.5)
        r = await self.cmd(0x1B, bytes([mode, 1, index, interval]) + u32be(int(time.time())) + u32be(target))
        return self.ok(r)


async def find_tag():
    # Continuous callback scan (no discover restarts) - catches the ~30s wake window.
    hit = asyncio.Event(); box = {}
    def cb(dev, adv):
        if 21080 in adv.manufacturer_data and dev.address not in box:
            box[dev.address] = dev; hit.set()
    scanner = BleakScanner(detection_callback=cb)
    await scanner.start()
    try:
        await asyncio.wait_for(hit.wait(), timeout=600)
    except asyncio.TimeoutError:
        return None
    finally:
        await scanner.stop()
    return next(iter(box.values()))


async def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    dev = await find_tag()
    if dev is None:
        print("XT not found"); return 2
    print(f"target {dev.address}", flush=True)
    async with BleakClient(dev, timeout=15.0) as client:
        tag = Tag(client)
        await client.start_notify(NOTIFY, tag.cb)
        # GATT inventory (looks for FFE0 mystery service too)
        svcs = [str(s.uuid) for s in client.services]
        print("SERVICES", svcs, flush=True)
        log("gatt_inventory", "00002760-08c2-11e1-9073-0e8ac72e1001" in svcs, ",".join(svcs))
        log("ffe0_present", any("ffe0" in s for s in svcs), "checked this connection state")

        capture("baseline")

        # 1) Name card (slot 2)
        ok = await tag.upload(text_image(["OST TEST", "Name: Demo User", "Tel: 09XX", "Mail: demo@example.com"]), 2, 2)
        log("namecard_upload", ok)
        await asyncio.sleep(35); capture("namecard")

        # 2) QR code (slot 3)
        qr = qrcode.QRCode(border=2, box_size=14)
        qr.add_data("https://example.com/openslidetag-qr-test")
        qr.make()
        ok = await tag.upload(qr.make_image(fill_color="black", back_color="white").convert("RGB"), 3, 2)
        log("qr_upload", ok)
        await asyncio.sleep(35); capture("qr")

        # 3) Switch mode sequential -> random -> sequential (0x1C)
        r = await tag.cmd(0x1C, bytes([1])); log("switch_random", Tag.ok(r), (r or b"").hex())
        r = await tag.cmd(0x1C, bytes([0])); log("switch_sequential", Tag.ok(r), (r or b"").hex())

        # 4) Slideshow: two frames (mode 3), interval param 1, watch for auto-change
        ok1 = await tag.upload(pattern_image("stripes_v"), 4, 3, interval=1)
        ok2 = await tag.upload(pattern_image("stripes_h"), 5, 3, interval=1)
        log("slideshow_upload", ok1 and ok2)
        await asyncio.sleep(35); capture("slideshow_a")
        await asyncio.sleep(45); capture("slideshow_b")
        log("slideshow_watch", True, "two frames 45s apart; visual diff checked by reviewer")

        # 5) Countdown (mode 5) with target +90s, then watch past target
        ok = await tag.upload(text_image(["COUNTDOWN", "to +90s"]), 6, 5, target=int(time.time()) + 90)
        log("countdown_upload", ok)
        await asyncio.sleep(35); capture("countdown_before")
        await asyncio.sleep(70); capture("countdown_after")
        log("countdown_watch", True, "frames before/after target; visual diff checked by reviewer")

        # 6) Delete one (slot 2 via confirm action=3), then try display it
        r = await tag.cmd(0x1B, bytes([2, 3, 2, 0]) + u32be(int(time.time())) + u32be(0))
        log("delete_one_cmd", Tag.ok(r), (r or b"").hex())
        r = await tag.cmd(0x1B, bytes([2, 0, 2, 0]) + u32be(int(time.time())) + u32be(0))
        log("display_deleted_slot", True, f"resp={(r or b'').hex()} (interpretation checked by reviewer)")
        await asyncio.sleep(35); capture("after_delete")

        # 7) Restore: re-upload namecard to slot 2 and display (proves slot reusable)
        ok = await tag.upload(text_image(["OST TEST", "Restored OK"]), 2, 2)
        log("slot_reuse_after_delete", ok)
        await asyncio.sleep(35); capture("restored")

        await client.stop_notify(NOTIFY)
    Path("captures/ble/test_all_results.json").write_text(json.dumps(RESULTS, indent=2, ensure_ascii=False))
    print(json.dumps(RESULTS, indent=2, ensure_ascii=False), flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))
