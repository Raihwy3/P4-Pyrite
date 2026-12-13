#!/usr/bin/env python3
"""rain_columns.py on synthetic RAM images (no retail data)."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rain_columns as rc


def image(layers):
    """A RAM image with one rain task per (distance, spacing, columns, originX, spare)."""
    ram = bytearray(0x00400000)
    node_base = 0x00200000
    work_base = 0x00300000
    for i, (distance, spacing, columns, origin_x, spare) in enumerate(layers):
        node = node_base + i * 0x100
        work = work_base + i * 0x100
        ram[node - rc.BASE:node - rc.BASE + 5] = b"rain\x00"
        struct.pack_into("<I", ram, node + 0x38 - rc.BASE, work)
        struct.pack_into("<ii", ram, work - rc.BASE, 1, 0)
        struct.pack_into("<f", ram, work + 24 - rc.BASE, distance)
        struct.pack_into("<f", ram, work + 32 - rc.BASE, spacing)
        struct.pack_into("<i", ram, work + 52 - rc.BASE, columns)
        struct.pack_into("<i", ram, work + 64 - rc.BASE, columns * 8)
        struct.pack_into("<f", ram, work + 72 - rc.BASE, origin_x)
        struct.pack_into("<i", ram, work + 96 - rc.BASE, spare)
    return bytes(ram)


class RainColumns(unittest.TestCase):
    def test_formula_matches_the_task(self):
        # 2 * 58.2548 / 59 = 1.97 -> 2, not exact -> 3, + 1 = 4 (the layer of the 04/16 street at the retail window)
        self.assertEqual(rc.columns_for(73.9532, 59.0, 1.0), 4)
        self.assertEqual(rc.columns_for(73.9532, 249.0, 1.0), 2)
        self.assertEqual(rc.columns_for(73.9532, 79.0, 1.0), 3)

    def test_retail_aspect(self):
        ok, text = rc.check(image([(200, 59, 4, 73.9532, 0), (200, 249, 2, 73.9532, 0), (200, 79, 3, 73.9532, 0)]), 1.0)
        self.assertTrue(ok, text)
        ok, text = rc.check(image([(200, 59, 5, 73.9532, 4)]), 1.0)
        self.assertFalse(ok, text)

    def test_wide_view_adds_columns(self):
        scale = (16 / 9) / (4 / 3)
        wide = rc.columns_for(73.9532, 59.0, scale)
        self.assertGreater(wide, 4)
        ok, text = rc.check(image([(200, 59, wide, 73.9532, 4), (200, 249, 2, 73.9532, 0)]), scale)
        self.assertTrue(ok, text)
        ok, text = rc.check(image([(200, 59, 4, 73.9532, 0)]), scale)   # the retail columns at 16:9: the bug
        self.assertFalse(ok, text)
        ok, text = rc.check(image([(200, 59, wide, 73.9532, 0)]), scale)  # columns added but the retail count not kept
        self.assertFalse(ok, text)

    def test_no_rain(self):
        self.assertFalse(rc.check(bytes(0x00400000), 1.0)[0])


if __name__ == "__main__":
    unittest.main()
