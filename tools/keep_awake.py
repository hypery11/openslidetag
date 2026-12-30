#!/usr/bin/env python3
"""Keep a SlideTag awake: hold the XT BLE connection and time-sync periodically.

Once connected, the tag stays in brush mode; this script sends a benign
time-sync (opcode 0x07, the same the vendor app sends) every --interval seconds
and auto-reconnects if the link drops. Run it, then wake the tag once
(press/shake); it latches on automatically. Own device only.

Usage: python tools/keep_awake.py [--interval 45]
"""
import argparse
import asyncio
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from xte_protocol import command_frame, u32be  # noqa: E402
from bleak import BleakScanner, BleakClient  # noqa: E402

WRITE = "00002760-08C2-11E1-9073-0E8AC72E0001"
NOTIFY = "00002760-08C2-11E1-9073-0E8AC72E0002"


async def find_tag() -> object | None:
    found = await BleakScanner.discover(timeout=10.0, return_adv=True)
    for _a, (dev, adv) in found.items():
        if 21080 in adv.manufacturer_data:
            return dev
    return None


async def main_async(interval: int) -> int:
    print("keep_awake: waiting for XT advertiser (wake the tag once)...", flush=True)
    while True:
        dev = await find_tag()
        if dev is None:
            continue
        print(f"keep_awake: found {dev.address}, connecting...", flush=True)
        try:
            async with BleakClient(dev, timeout=15.0) as client:
                def cb(_s, data):
                    print(f"keep_awake NOTIFY {bytes(data).hex(' ').upper()}", flush=True)

                await client.start_notify(NOTIFY, cb)
                print(f"keep_awake CONNECTED mtu={client.mtu_size}; holding link", flush=True)
                n = 0
                while client.is_connected:
                    cmd = command_frame(0x07, u32be(int(time.time())))
                    await client.write_gatt_char(WRITE, cmd, response=False)
                    n += 1
                    print(f"keep_awake heartbeat {n} (time-sync sent)", flush=True)
                    await asyncio.sleep(interval)
                print("keep_awake: link dropped, rescanning...", flush=True)
        except Exception as exc:
            print(f"keep_awake: connect/session error {type(exc).__name__}: {exc}; rescanning...", flush=True)
            await asyncio.sleep(2)


def main() -> int:
    ap = argparse.ArgumentParser(description="Hold SlideTag XT link awake")
    ap.add_argument("--interval", type=int, default=45, help="Seconds between time-sync heartbeats")
    args = ap.parse_args()
    return asyncio.run(main_async(args.interval))


if __name__ == "__main__":
    raise SystemExit(main())
