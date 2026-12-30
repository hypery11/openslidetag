"""Compare the host C codec with the in-tree Python protocol implementation."""

import ctypes as c
from pathlib import Path
import random
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from xte_protocol import build_xtek_image, pack_six_color


class Header(c.Structure):
    _fields_ = [
        ("checksum", c.c_uint32),
        ("total_len", c.c_uint32),
        ("header_offset", c.c_uint32),
        ("width", c.c_uint32),
        ("height", c.c_uint32),
        ("body_len", c.c_uint32),
        ("file_type", c.c_uint8),
        ("compressed", c.c_uint8),
    ]


def load_codec(path):
    lib = c.CDLL(str(Path(path).resolve()))
    source = [c.c_char_p, c.c_size_t]
    dims = [c.c_uint32, c.c_uint32]
    dest = [c.POINTER(c.c_char), c.c_size_t]
    lib.ost_pack_six_color.argtypes = source + dims + dest
    lib.ost_xtek_build_image.argtypes = source + dims + [c.c_bool] + dest
    lib.ost_xtek_parse_image.argtypes = source + [c.POINTER(Header)] + dest
    lib.ost_pack_six_color.restype = c.c_size_t
    lib.ost_xtek_build_image.restype = c.c_size_t
    lib.ost_xtek_parse_image.restype = c.c_size_t
    return lib


def images():
    yield 240, 240, bytes([1]) * (240 * 240)
    yield 240, 240, bytes([0, 1, 2, 3, 5, 6]) * 9600
    yield 8, 2, bytes(i // 4 for i in range(16))  # RLE tie
    for run in (254, 255, 256):
        half = bytes([3]) * (2 * run) + bytes([5]) * (720 - 2 * run)
        yield 240, 6, half * 2
    rng = random.Random(42)
    yield 240, 240, bytes(rng.choice((0, 1, 2, 3, 5, 6)) for _ in range(240 * 240))
    # Exercise both nibbles, including the reference's treatment of high bits.
    for width in (1, 2, 3, 4, 5, 7, 9, 237, 238, 239, 240):
        for height in (1, 3, 240):
            yield width, height, bytes(rng.randrange(256) for _ in range(width * height))


class ComparePython(unittest.TestCase):
    def test_byte_for_byte(self):
        count = 0
        for width, height, pixels in images():
            packed = pack_six_color(list(pixels), width, height)
            out = c.create_string_buffer(len(packed))
            with self.subTest(width=width, height=height, stage="pack"):
                n = codec.ost_pack_six_color(pixels, len(pixels), width, height, out, len(out))
                self.assertEqual(n, len(packed))
                self.assertEqual(out.raw, packed)
            for compress in (False, True):
                with self.subTest(width=width, height=height, compress=compress):
                    ref = build_xtek_image(packed, width, height, compress)
                    file = c.create_string_buffer(len(ref))
                    n = codec.ost_xtek_build_image(
                        packed, len(packed), width, height, compress, file, len(file)
                    )
                    self.assertEqual(n, len(ref))
                    self.assertEqual(file.raw, ref)

                    header = Header()
                    frame = c.create_string_buffer(len(packed))
                    n = codec.ost_xtek_parse_image(ref, len(ref), c.byref(header), frame, len(frame))
                    self.assertEqual(n, len(packed))
                    self.assertEqual(frame.raw, packed)
                    self.assertEqual(header.checksum, sum(ref[12:]) & 0xFFFFFFFF)
                    self.assertEqual(header.total_len, len(ref))
                    self.assertEqual((header.file_type, header.header_offset), (1, 17))
                    self.assertEqual((header.width, header.height), (width, height))
                    self.assertEqual((header.compressed, header.body_len), (ref[33], len(ref) - 38))
                    count += 1
        print(f"Compared {count} XTEK files against tools/xte_protocol.py")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit("Run make -C firmware test-python to build and load the codec.")
    codec = load_codec(sys.argv.pop(1))
    unittest.main()
