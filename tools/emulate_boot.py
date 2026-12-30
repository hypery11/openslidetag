#!/usr/bin/env python3
"""Boot the SlideTag firmware under Unicorn (Cortex-M) and see how far it gets.

The OM6626 has no QEMU/Renode model, so this maps flash/RAM/peripheral space,
starts at the app vector table, and runs with an instruction budget while
sampling hot PCs. Peripheral polling loops are expected to stall; the hot-PC
report tells us exactly which driver init blocks full emulation.

Usage: python tools/emulate_boot.py [firmware.bin] [budget_million]
"""
import struct
import sys
from collections import Counter

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_INVALID, UcError
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_PC, UC_ARM_REG_LR

BASE = 0x403000          # file offset 0 maps here (see docs/13)
FLASH_SIZE = 0x100000
SRAM = 0x20000000
SRAM_SIZE = 0x20000


def main(path: str, budget: int) -> int:
    data = open(path, "rb").read()
    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    uc.mem_map(BASE, FLASH_SIZE)
    uc.mem_write(BASE, data + b"\x00" * (FLASH_SIZE - len(data)))
    uc.mem_map(SRAM, SRAM_SIZE)
    # Peripheral windows: accept and ignore all accesses (reads return last write / 0).
    for start, size in ((0x40000000, 0x20000000), (0xE0000000, 0x10000000),
                        (0x00000000, 0x400000), (0x10000000, 0x1000000),
                        (0x60000000, 0x1000000), (0x80000000, 0x1000000)):
        try:
            uc.mem_map(start, size)
        except UcError:
            pass
    sp, reset = struct.unpack_from("<II", data, 0x1000)
    print(f"vector SP={sp:#x} Reset={reset:#x}")
    uc.reg_write(UC_ARM_REG_SP, sp)
    hot = Counter()
    state = {"n": 0}
    from collections import deque

    trace: deque = deque(maxlen=60)

    def hook(uc_, address, size, user):
        hot[address] += 1
        state["n"] += 1
        trace.append(address)

    uc.hook_add(UC_HOOK_CODE, hook, begin=BASE, end=BASE + FLASH_SIZE)

    def mem_read(uc_, access, address, size, value, user):
        # Only the polled status block reads as ready; everything else stays 0.
        if 0xE0042000 <= address < 0xE0043000:
            try:
                uc_.mem_write(address, b"\xff" * size)
            except UcError:
                pass

    uc.hook_add(UC_HOOK_MEM_READ, mem_read)

    def mem_invalid(uc_, access, address, size, value, user):
        print(f"invalid access={access} addr={address:#x} size={size} PC={uc_.reg_read(UC_ARM_REG_PC):#x}")
        return False

    uc.hook_add(UC_HOOK_MEM_INVALID, mem_invalid)
    try:
        uc.emu_start(reset | 1, BASE + FLASH_SIZE, count=budget)
        print("emu_start returned normally (reached stop address?)")
    except UcError as exc:
        print(f"stopped: {exc} after ~{state['n']} sampled hooks, PC={uc.reg_read(UC_ARM_REG_PC):#x}")
        print("last PCs:", " -> ".join(f"{a:#x}" for a in list(trace)[-25:]))
    print("hot PCs (top 15):")
    for addr, cnt in hot.most_common(15):
        print(f"  {addr:#010x} x{cnt}")
    return 0


if __name__ == "__main__":
    p = sys.argv[1] if len(sys.argv) > 1 else "captures/apk/firmware_R30.bin"
    b = int(sys.argv[2]) * 1_000_000 if len(sys.argv) > 2 else 5_000_000
    raise SystemExit(main(p, b))
