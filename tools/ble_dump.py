#!/usr/bin/env python3
"""Dump GATT services/characteristics of a BLE device (your own tag only).

macOS note: CoreBluetooth hides MACs; use the UUID printed by ble_scan.py.
Linux note: use the MAC address. Only connect to devices you own.

Usage:
  python tools/ble_dump.py --address <UUID-or-MAC>
  python tools/ble_dump.py --address <...> --output captures/ble/gatt_A.json
"""
import argparse
import asyncio
import json
from datetime import datetime, timezone

from bleak import BleakClient


async def main_async(address: str, output: str | None) -> int:
    print(f"Connecting to {address} ...")
    async with BleakClient(address, timeout=20.0) as client:
        print(f"Connected: {client.is_connected}, MTU={getattr(client, 'mtu_size', 'unknown')}")
        services_out = []
        for svc in client.services:
            svc_row = {"uuid": str(svc.uuid), "description": svc.description, "characteristics": []}
            print(f"[Service] {svc.uuid} ({svc.description})")
            for ch in svc.characteristics:
                crow = {
                    "uuid": str(ch.uuid),
                    "description": ch.description,
                    "properties": list(ch.properties),
                    "descriptors": [str(d.uuid) for d in ch.descriptors],
                    "value_hex": None,
                }
                if "read" in ch.properties:
                    try:
                        val = await client.read_gatt_char(ch.uuid)
                        crow["value_hex"] = bytes(val).hex()
                    except Exception as exc:  # keep dumping others
                        crow["value_hex"] = f"<read error: {exc}>"
                svc_row["characteristics"].append(crow)
                print(f"  [Char] {ch.uuid} props={ch.properties} val={crow['value_hex']}")
            services_out.append(svc_row)
    if output:
        payload = {"dumped_at": datetime.now(timezone.utc).isoformat(), "address": address, "services": services_out}
        with open(output, "w", encoding="utf-8") as f:
            json.dump(payload, f, ensure_ascii=False, indent=2)
        print(f"Wrote {output}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="GATT dumper (own device only)")
    ap.add_argument("--address", required=True, help="BLE address (MAC on Linux, UUID on macOS)")
    ap.add_argument("--output", default=None)
    args = ap.parse_args()
    return asyncio.run(main_async(args.address, args.output))


if __name__ == "__main__":
    raise SystemExit(main())
