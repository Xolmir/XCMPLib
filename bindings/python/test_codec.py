# SPDX-License-Identifier: MIT
import unittest
from pathlib import Path
from xcmplib import Image, decode, encode


class Codec(unittest.TestCase):
    def test_round_trip(self):
        for engine in ("r16", "a16"):
            for channels in (1, 3, 4):
                pixels = bytes(range(256)) * (1024 * channels)
                image = Image(pixels, 512, 512, channels, b"a\0b", b"icc")
                packet = encode(image, engine)
                self.assertEqual(decode(packet), image)
                with self.assertRaises(ValueError):
                    decode(packet, max_bytes=len(pixels) - 1)
                with self.assertRaises(ValueError):
                    decode(packet[:-1] + bytes([packet[-1] ^ 1]))

    def test_pixel_edits_and_packet_corruption(self):
        original = Image(bytes([9, 0, 7, 0]) * 4096, 64, 64, 4)
        pixels = bytearray(original.pixels)
        pixels[0] ^= 1  # Hidden red under fully transparent alpha.
        pixels[8195] = 255
        edited = original._replace(pixels=bytes(pixels))
        for engine in ("r16", "a16"):
            for depth in (8, 16):
                image = edited if depth == 8 else edited._replace(pixels=edited.pixels * 2)
                packet = encode(image, engine, depth=depth)
                self.assertEqual(decode(packet), image)
                for offset in (0, len(packet) // 2, len(packet) - 1):
                    damaged = bytearray(packet)
                    damaged[offset] ^= 1
                    with self.assertRaises(ValueError):
                        decode(bytes(damaged))

    def test_fixed_packets(self):
        image = Image(bytes([9, 0, 7, 0]) * 4096, 64, 64, 4, b"x\0y", b"icc")
        for path in ("r16.bin", "a16.bin"):
            packet = (Path(__file__).resolve().parents[1] / "fixtures" / path).read_bytes()
            self.assertEqual(decode(packet), image)

    def test_wide(self):
        for engine in ("a16", "r16"):
            for channels in (1, 3, 4):
                image = Image(bytes(range(256)) * channels, 16, 8, channels, b"exif", b"icc")
                packet = encode(image, engine, depth=16)
                self.assertEqual(decode(packet), image)
                self.assertEqual(decode(packet).depth, 16)
                with self.assertRaises(ValueError):
                    decode(packet, max_bytes=len(image.pixels)-1)

    def test_invalid(self):
        for packet in (b"", b"CPI2"):
            with self.assertRaises(ValueError):
                decode(packet)
        with self.assertRaises(ValueError):
            encode(Image(b"x", 1, 1, 3))


if __name__ == "__main__":
    unittest.main()
