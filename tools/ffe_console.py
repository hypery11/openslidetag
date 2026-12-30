#!/usr/bin/env python3
"""FFE0 UART console for OpenSlideTag dev/factory builds.

Talks to the HM-10-style transparent service (FFE0/FFE1 notify/FFE2 write)
so a board can be driven from any machine without the vendor app.
The original KODAK SlideTag does NOT expose FFE0 (verified in firmware and
over the air); this tool targets OpenSlideTag firmware with the FFE service on.

Usage:
  python tools/ffe_console.py --address <BLE> --cmd PING --cmd BATT
  python tools/ffe_console.py --scan   # list nearby FFE0 advertisers
"""
import argparse
import asyncio

from bleak import BleakScanner, BleakClient

FFE_SERVICE = "0000ffe0-0000-1000-8000-00805f9b34fb"
FFE_TX = "0000ffe1-0000-1000-8000-00805f9b34fb"  # notify, device -> phone
FFE_RX = "0000ffe2-0000-1000-8000-00805f9b34fb"  # write, phone -> device


async def scan() -> int:
    found = await BleakScanner.discover(timeout=10.0, return_adv=True)
    hits = 0
    for addr, (dev, adv) in found.items():
        if FFE_SERVICE in [u.lower() for u in (adv.service_uuids or [])]:
            print(f"{addr} name={dev.name!r} rssi={adv.rssi}")
            hits += 1
    print(f"FFE0 advertisers: {hits}")
    return 0


async def run(address: str, cmds: list[str]) -> int:
    async with BleakClient(address, timeout=15.0) as client:
        def cb(_s, data):
            print(f"< {bytes(data)!r}")

        await client.start_notify(FFE_TX, cb)
        for cmd in cmds:
            print(f"> {cmd}")
            await client.write_gatt_char(FFE_RX, (cmd + "\n").encode(), response=False)
            await asyncio.sleep(1.5)
        await asyncio.sleep(1.0)
        await client.stop_notify(FFE_TX)
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="FFE0 UART console (OpenSlideTag dev builds)")
    ap.add_argument("--scan", action="store_true")
    ap.add_argument("--address")
    ap.add_argument("--cmd", action="append", default=[])
    args = ap.parse_args()
    if args.scan:
        return asyncio.run(scan())
    if not args.address:
        ap.error("--address is required (or use --scan)")
    return asyncio.run(run(args.address, args.cmd or ["PING"]))


if __name__ == "__main__":
    raise SystemExit(main())
