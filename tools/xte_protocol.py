#!/usr/bin/env python3
"""XTE / XTEK framing re-implemented from the Memory Link Android app (own-device interop research).

Wire formats observed in com.xt.xtandroidbleditherprotocol (jadx of APK 1.0.2.102):

Command frame (XTProtocolCommandBuilder.commandHexWithCommand):
  [0:3]=b"XTE"  [3]=0x01  [4]=total_len (1 byte, header+payload)
  [5]=checksum  (sum of bytes[6:] & 0xFF)  [6]=opcode  [7:]=params (max 248)

Page frame (XTBleProtocol.getPagePackets, for bulk data / images / OTA / tokens):
  [0:3]=b"XTE"  [3]=0x02  [4:6]=total_len BE16  [6]=checksum (sum bytes[7:] & 0xFF)
  [7]=total_pages  [8]=page_index  [9:]=payload (max 1211 bytes/page, max 255 pages)

XTEK file (buildXtek / buildXtekSingle):
  "XTEK" + u32be(checksum of bytes[12:]) @4 + u32be(total_len) @8
  + [12]=file_type(1=image,2=pair,3=token) + u32be(header_offset) @13 ... see build_xtek_image()
  Image header per image: 8 zero bytes + u32be(width) + u32be(height) + compress_flag(1B) + u32be(body_len)
  Six-color body: pack_six_color() (4bpp, row padded to multiple of 4 px), optional RLE-half compression.

Opcodes (from XTBleProtocol / BLEControlJni Reto enums):
  0x01 delete-flash   0x02 fix-data-order  0x04 brush/update   0x05 hw-update-start
  0x07 time-sync      0x0E namecard-clear 0x13 pic-refresh    0x18 config-key
  0x19 verify-sign    0x1A find-ring       0x1B image-confirm 0x1C image-switch-mode
  0x20 restart
"""
import struct

PAGE_PAYLOAD = 1211
PAGE_HEADER = 9

OPCODES = {
    0x01: "delete-flash", 0x02: "fix-data-order", 0x04: "brush/update",
    0x05: "hw-update-start", 0x07: "time-sync", 0x0E: "namecard-clear",
    0x13: "pic-refresh", 0x18: "config-key", 0x19: "verify-sign",
    0x1A: "find-ring", 0x1B: "image-confirm", 0x1C: "image-switch-mode",
    0x20: "restart",
}


def command_frame(opcode: int, params: bytes = b"") -> bytes:
    if len(params) > 248:
        raise ValueError("too many params")
    size = 7 + len(params)
    frame = bytearray(size)
    frame[0:3] = b"XTE"
    frame[3] = 1
    frame[4] = size
    frame[6] = opcode & 0xFF
    frame[7:] = params
    frame[5] = sum(frame[6:]) & 0xFF
    return bytes(frame)


def u32be(n: int) -> bytes:
    return struct.pack(">I", n & 0xFFFFFFFF)


def page_frames(data: bytes) -> list[bytes]:
    if not data:
        return []
    total = (len(data) + PAGE_PAYLOAD - 1) // PAGE_PAYLOAD
    if total > 255:
        raise ValueError(f"too many pages: {total}")
    out = []
    for idx in range(total):
        chunk = data[idx * PAGE_PAYLOAD:(idx + 1) * PAGE_PAYLOAD]
        frame = bytearray(PAGE_HEADER + len(chunk))
        frame[0:3] = b"XTE"
        frame[3] = 2
        frame[4:6] = struct.pack(">H", len(frame))
        frame[7] = total
        frame[8] = idx
        frame[9:] = chunk
        frame[6] = sum(frame[7:]) & 0xFF
        out.append(bytes(frame))
    return out


def pack_six_color(indices: list[int], width: int, height: int) -> bytes:
    """4bpp packing, row width padded up to multiple of 4 (matches packSixColor)."""
    if len(indices) < width * height:
        raise ValueError("not enough pixels")
    padded_w = ((width + 3) // 4) * 4
    body = bytearray(((padded_w * height) + 1) // 2)
    pos = 0
    for y in range(height):
        for x in range(0, padded_w, 2):
            hi = (indices[y * width + x] & 0xF) if x < width else 0
            lo = (indices[y * width + x + 1] & 0xF) if x + 1 < width else 0
            body[pos] = (hi << 4) | lo
            pos += 1
    return bytes(body)


def _rle_half(data: bytes, half: int) -> bytes:
    start = 0 if half == 0 else len(data) // 2
    end = len(data) // 2 if half == 0 else len(data)
    out = bytearray()
    i = start
    while i < end:
        val = data[i]
        j = i + 1
        while j < end and data[j] == val:
            j += 1
        run = j - i
        while run > 255:
            out += bytes((255, val))
            run -= 255
        if run > 0:
            out += bytes((255 if run == 255 else run, val))
        i = j
    return bytes(out)


def build_xtek_image(body: bytes, width: int, height: int, compress: bool = True) -> bytes:
    """Single-image XTEK file (file_type=1). Mirrors buildXtekSingle+buildXtek."""
    compress_flag = 0
    payload = body
    if compress:
        rle = _rle_half(body, 0) + _rle_half(body, 1)
        if len(rle) <= len(body):
            payload, compress_flag = rle, 1
    # Header layout: "XTEK"(4) cksum(4) total(4) type(1) hdr_off(4) pad-to-hdr image-header...
    # buildXtek: after type byte writes 4 zero bytes, header_offset = size at that point (17),
    # then writeImageHeader writes 8 zeros + w + h + flag + body_len (21 bytes), then body.
    out = bytearray()
    out += b"XTEK" + b"\x00" * 4 + b"\x00" * 4
    out.append(1)
    out += b"\x00" * 4
    header_offset = len(out)  # 17
    out += b"\x00" * 8
    out += u32be(width) + u32be(height)
    out.append(compress_flag)
    out += u32be(len(payload))
    out += payload
    struct.pack_into(">I", out, 8, len(out))
    struct.pack_into(">I", out, 13, header_offset)
    struct.pack_into(">I", out, 4, sum(out[12:]) & 0xFFFFFFFF)
    return bytes(out)


def image_pages(indices: list[int], width: int, height: int, mtu_chunk: int = 0) -> list[bytes]:
    """Full pipeline: indices -> six-color body -> XTEK -> XTE pages (-> optional MTU split)."""
    xtek = build_xtek_image(pack_six_color(indices, width, height), width, height)
    pages = page_frames(xtek)
    if mtu_chunk and mtu_chunk > 0:
        split = []
        for p in pages:
            split.extend(p[i:i + mtu_chunk] for i in range(0, len(p), mtu_chunk))
        return split
    return pages


if __name__ == "__main__":
    # Self-check vectors taken from the app itself.
    assert command_frame(0x05).hex().upper() == "58544501070505", command_frame(0x05).hex()
    assert command_frame(0x13).hex().upper() == "58544501071313"
    assert command_frame(0x01, u32be(0)).hex().upper() == "585445010B0101" + "00000000"
    pages = page_frames(b"AB")
    assert pages[0][:3] == b"XTE" and pages[0][3] == 2 and pages[0][7] == 1 and pages[0][8] == 0
    xtek = build_xtek_image(pack_six_color([1] * (240 * 240), 240, 240), 240, 240)
    assert xtek[:4] == b"XTEK" and struct.unpack_from(">I", xtek, 8)[0] == len(xtek)
    print("xte_protocol self-check OK")
    print("cmd 0x1B example:", command_frame(0x1B, bytes([3, 1, 0, 0]) + u32be(0) + u32be(0)).hex().upper())
    print(f"240x240 white image: XTEK={len(xtek)} bytes, pages={len(page_frames(xtek))}")
