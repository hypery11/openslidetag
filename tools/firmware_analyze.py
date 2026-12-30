#!/usr/bin/env python3
"""Static triage for SlideTag OTA firmware.bin (OnMicro OM6626, Cortex-M).

Usage: python tools/firmware_analyze.py captures/apk/firmware_R30.bin
Prints image layout, vector table, version strings and BLE UUID locations.
"""
import struct
import sys

KNOWN_UUIDS = {
    "XT service 2760-1001": "00002760-08C2-11E1-9073-0E8AC72E1001",
    "XT write 2760-0001": "00002760-08C2-11E1-9073-0E8AC72E0001",
    "XT notify 2760-0002": "00002760-08C2-11E1-9073-0E8AC72E0002",
}


def main(path: str) -> int:
    data = open(path, "rb").read()
    print(f"size={len(data)} sha256-agnostic triage")
    # App vector table at file offset 0x1000 (vaddr 0x404000 when base=0x403000).
    vec = struct.unpack_from("<16I", data, 0x1000)
    print(f"vector@0x1000 SP={vec[0]:#010x} Reset={vec[1]:#010x} NMI={vec[2]:#010x} HardFault={vec[3]:#010x}")
    print(f"vector[13]={vec[13]:#010x}  (contains 0x6626 -> OnMicro OM6626)")
    for needle in (b"EH_QD_XT_", b"QD_LIB_", b"EhLibVersion", b"Findmy SDK Version"):
        i = data.find(needle)
        if i >= 0:
            end = data.find(b"\x00", i)
            print(f"str @{i:#x}: {data[i:end].decode(errors='replace')}")
    for name, canon in KNOWN_UUIDS.items():
        raw = bytes.fromhex(canon.replace("-", ""))
        print(f"{name}: BE@{data.find(raw):#x} LE-reversed@{data.find(raw[::-1]):#x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1] if len(sys.argv) > 1 else "captures/apk/firmware_R30.bin"))
