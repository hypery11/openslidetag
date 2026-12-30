#!/usr/bin/env python3
"""Scan BLE advertisements. Use to find SlideTag in unpaired/paired states.

Usage:
  python tools/ble_scan.py --timeout 15
  python tools/ble_scan.py --timeout 20 --output captures/ble/scan_A.json
"""
import argparse
import asyncio
import json
from datetime import datetime, timezone

from bleak import BleakScanner


async def main_async(timeout: float, output: str | None) -> int:
    print(f"Scanning {timeout:.0f}s ... wake the tag (button) and keep phone app open if pairing.")
    found = await BleakScanner.discover(timeout=timeout, return_adv=True)
    rows = []
    for addr, (dev, adv) in sorted(found.items(), key=lambda kv: (kv[1][0].name or "", kv[0])):
        row = {
            "address": addr,
            "name": dev.name,
            "rssi": adv.rssi,
            "service_uuids": list(adv.service_uuids or []),
            "manufacturer_data": {str(k): v.hex() for k, v in (adv.manufacturer_data or {}).items()},
            "service_data": {str(k): v.hex() for k, v in (adv.service_data or {}).items()},
            "tx_power": adv.tx_power,
            "local_name": adv.local_name,
        }
        rows.append(row)
        print(f"{addr}  name={dev.name!r}  rssi={adv.rssi}  uuids={row['service_uuids']}  "
              f"mfg={row['manufacturer_data']}  svc={row['service_data']}")
    print(f"Total: {len(rows)} advertisers")
    # Heuristic hint, not an identification claim.
    for r in rows:
        blob = ((r["name"] or "") + json.dumps(r)).lower()
        if any(k in blob for k in ("slidetag", "stk01", "kodak", "reto", "memory")):
            print(f"HINT possible SlideTag: {r}")
    # XT advertisement decode (APK getDeviceBleInfoFromCBAdvDataManufacturerData).
    for r in rows:
        for _cid, hexval in (r["manufacturer_data"] or {}).items():
            try:
                b = bytes.fromhex(hexval)
            except ValueError:
                continue
            for off in range(max(0, len(b) - 3)):
                if b[off] == 0x58 and b[off + 1] in (0x52, 0x54) and b[off + 2] in (0xFC, 0xFD, 0xFE, 0x04):
                    seg = b[off:]
                    if len(seg) >= 9:
                        dev_no = (seg[6] << 8) | seg[7] if len(seg) > 7 else -1
                        print(f"XT-ADV {r['address']} off={off} hw={seg[3]:X} "
                              f"sw={seg[4] >> 4}.{seg[4] & 15}.{seg[5]} deviceNumber={dev_no} "
                              f"battery={seg[8]} raw={seg.hex()}")
                    break
    if output:
        payload = {"scanned_at": datetime.now(timezone.utc).isoformat(), "timeout_s": timeout, "devices": rows}
        with open(output, "w", encoding="utf-8") as f:
            json.dump(payload, f, ensure_ascii=False, indent=2)
        print(f"Wrote {output}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="BLE advertisement scanner (SlideTag reverse helper)")
    ap.add_argument("--timeout", type=float, default=15.0)
    ap.add_argument("--output", default=None, help="Optional JSON output path")
    args = ap.parse_args()
    return asyncio.run(main_async(args.timeout, args.output))


if __name__ == "__main__":
    raise SystemExit(main())
