"""Emit test-only C vectors from the actual OpenSlideTag Python sender."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import xte_protocol as xte


def emit(name: str, data: bytes) -> None:
    print(f"static const uint8_t {name}[] = {{")
    for i in range(0, len(data), 16):
        print("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + ",")
    print("};")


def prepare(size: int, slot: int) -> bytes:
    return xte.command_frame(0x01, xte.u32be(size) + bytes(8) + bytes([slot]))


def confirm(slot: int, action: int = 1) -> bytes:
    params = bytes([2, action, slot, 0]) + xte.u32be(1700000000) + xte.u32be(0)
    return xte.command_frame(0x1B, params)


emit("time_sync", xte.command_frame(0x07, xte.u32be(0x58544501)))
emit("refresh", xte.command_frame(0x13))
emit("ring_request", xte.command_frame(0x1A))
emit("ring_with_arg", xte.command_frame(0x1A, bytes([1])))
emit("refresh_with_arg", xte.command_frame(0x13, bytes([1])))
emit("long_command", xte.command_frame(0x18, bytes(range(248))))
emit("brush", xte.command_frame(0x04, bytes([3, 4])))

white = xte.pack_six_color([1] * (240 * 240), 240, 240)
colors = xte.pack_six_color([0, 1, 2, 3, 5, 6] * 9600, 240, 240)
compressed = xte.build_xtek_image(white, 240, 240)
raw = xte.build_xtek_image(colors, 240, 240)
assert len(compressed) == 266 and len(raw) == 28838
emit("white_prepare", prepare(len(compressed), 4))
emit("white_page", b"".join(xte.page_frames(compressed)))
emit("colors_prepare", prepare(len(raw), 4))
emit("colors_pages", b"".join(xte.page_frames(raw)))
emit("colors_frame", colors)
emit("confirm4", confirm(4))
emit("confirm11", confirm(11))
emit("save11", confirm(11, 2))
emit("short_prepare", xte.command_frame(0x01, xte.u32be(len(compressed))))
emit("no_slot_prepare", xte.command_frame(0x01, xte.u32be(len(compressed)) + bytes(8)))
emit("one_write", prepare(len(compressed), 0) + xte.page_frames(compressed)[0] + confirm(0))

# The first page ends between an RLE count and its value. The last page
# contains only five bytes, so neither page nor MTU boundaries align.
stripe = b"\x11" * 16 + b"\x22" * 16 + b"\x33" * 16
striped = xte.build_xtek_image(stripe * 600, 240, 240)
assert len(xte.page_frames(striped)) == 4
emit("stripe_pattern", stripe)
emit("striped_prepare", prepare(len(striped), 4))
emit("striped_pages", b"".join(xte.page_frames(striped)))

# Save-and-show the stripes, then replace the same slot without showing it.
emit(
    "show_then_replace",
    prepare(len(striped), 4) + b"".join(xte.page_frames(striped)) + confirm(4)
    + prepare(len(compressed), 4) + xte.page_frames(compressed)[0] + confirm(4, 2),
)

emit("wrong_length", prepare(len(compressed) + 1, 4))
emit("too_large", prepare(0xFFFFFFFF, 4))
emit("bad_slot", prepare(len(compressed), 12))
emit("bad_confirm", xte.command_frame(0x1B, bytes([2, 1, 4])))
emit("unsupported_action", confirm(4, 4))

# Rebuild valid outer page checksums around an invalid inner file and a
# different panel width that would still decompress to exactly 28,800 bytes.
damaged = bytearray(compressed)
damaged[-1] ^= 1
emit("bad_xtek_page", xte.page_frames(bytes(damaged))[0])
emit("narrow_page", xte.page_frames(xte.build_xtek_image(white, 239, 240))[0])
