#!/usr/bin/env python3
"""Boundary tests for the widescreen effect-edge oracle, without retail data."""
import random
import tempfile
from pathlib import Path
import unittest

import effect_edges
from png_diff import write_png

WIDTH, HEIGHT = 320, 180          # 16:9; margin = (320 - 240) // 2 = 40


class EffectEdges(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)

    def png(self, name, fill, width=WIDTH, height=HEIGHT):
        pixels = bytearray()
        for y in range(height):
            for x in range(width):
                pixels += bytes(fill(x, y))
        path = self.dir / name
        write_png(path, width, height, bytes(pixels))
        return path

    def test_forecast_needs_noise_and_ring_in_both_margins(self):
        rng = random.Random(7)
        margin = effect_edges.margin(WIDTH, HEIGHT)

        def frame(noise, ring):
            def fill(x, y):
                inside = margin <= x < WIDTH - margin
                if ring and x < margin and y < HEIGHT // 3:
                    return (255, 160, 20)
                if inside or noise:
                    value = 40 + rng.randrange(0, 24)
                    return (value, value, value)
                return (30, 30, 30)
            return fill

        self.assertTrue(effect_edges.forecast(self.png("a.png", frame(True, True)))[0])
        self.assertFalse(effect_edges.forecast(self.png("b.png", frame(False, True)))[0])   # flat margins
        self.assertFalse(effect_edges.forecast(self.png("c.png", frame(True, False)))[0])   # ring clipped at the 4:3 edge

    def test_card_screen_needs_decoration_in_the_margins(self):
        def decorated(x, y):
            return (255, 240, 120) if (x // 8 + y // 8) % 3 == 0 else (255, 231, 45)

        def clipped(x, y):
            inside = effect_edges.margin(WIDTH, HEIGHT) <= x < WIDTH - effect_edges.margin(WIDTH, HEIGHT)
            return decorated(x, y) if inside else (255, 231, 45)

        self.assertTrue(effect_edges.card_screen([self.png("a.png", decorated)])[0])
        self.assertFalse(effect_edges.card_screen([self.png("b.png", clipped)])[0])
        self.assertFalse(effect_edges.card_screen([self.png("c.png", decorated), self.png("d.png", clipped)])[0])

    def test_tunnel_counts_flat_margins_that_differ_from_the_picture(self):
        def fill(side):
            margin = effect_edges.margin(WIDTH, HEIGHT)

            def pixel(x, y):
                if x < margin or x >= WIDTH - margin:
                    return side
                return (150, 150, 150) if (x + y) % 5 else (60, 60, 60)
            return pixel

        good = [self.png("g%d.png" % i, fill((140, 140, 140))) for i in range(4)]
        bad = [self.png("b%d.png" % i, fill((255, 255, 255))) for i in range(40)]
        self.assertTrue(effect_edges.tunnel(good)[0])
        self.assertFalse(effect_edges.tunnel(bad)[0])

    def test_battle_frame_stands_where_the_layout_puts_it(self):
        # 16:9 (320x180): the frame (border 8 canvas units wide) centred, moved left by the portraits' room; 21:9 (420x180): centred.
        def frame(width, height, border_left, border_right):
            def fill(x, y):
                dark = any(a <= x <= b for a, b in (border_left, border_right)) and 30 < y < 150
                return (0, 0, 0) if dark else (150, 150, 150)
            return fill

        for width in (320, 420):
            left, right, portrait, unit = effect_edges.battle_frame_span(width, HEIGHT)
            border = 8 * unit
            ok = self.png("ok%d.png" % width, frame(width, HEIGHT, (int(left), int(left + border)), (int(right - border), int(right))), width)
            self.assertTrue(effect_edges.battle_frame([ok])[0], effect_edges.battle_frame([ok]))
            # the 4:3-only frame (left alone at the canvas) and the stretched frame (to the target's edges) both fail
            cl = effect_edges.margin(width, HEIGHT)
            stretched = self.png("st%d.png" % width, frame(width, HEIGHT, (int(width * .06), int(width * .06 + border)),
                                                            (int(width * .94 - border), int(width * .94))), width)
            self.assertFalse(effect_edges.battle_frame([stretched])[0])
            hung = self.png("hg%d.png" % width, frame(width, HEIGHT, (cl + int(40 * unit), cl + int(48 * unit)),
                                                      (width - 2 * int(unit) - int(border), width - 2 * int(unit))), width)
            self.assertFalse(effect_edges.battle_frame([hung])[0])
        # 16:9 puts the frame where Persona 4 Golden does (10.5 % to 84.2 % of the width), left of the portraits, with room
        left, right, portrait, unit = effect_edges.battle_frame_span(320, HEIGHT)
        self.assertGreaterEqual(portrait - right, 6 * unit)
        outer_left = left - (effect_edges.tv_warp_x(40) - effect_edges.tv_warp_x(32)) * unit
        outer_right = right + (effect_edges.tv_warp_x(607) - effect_edges.tv_warp_x(599)) * unit
        self.assertAlmostEqual(outer_left / 320, 0.105, delta=0.004)
        self.assertAlmostEqual(outer_right / 320, 0.842, delta=0.004)
        # the spin circle's right end is 4 canvas units from the right edge, Golden's size (the retail portrait 1.3 times as large)
        self.assertAlmostEqual(effect_edges.party_x(589), 636)
        self.assertAlmostEqual(effect_edges.party_x(497.5) - effect_edges.party_x(582), -84.5 * 1.3)
        # a wide picture keeps it centred
        left, right, portrait, unit = effect_edges.battle_frame_span(420, HEIGHT)
        self.assertAlmostEqual((left + right) / 2, 210 + (effect_edges.tv_warp_x(40) + effect_edges.tv_warp_x(599) - 640) / 2 * unit, places=3)
        # Golden's width: 629 canvas units between the outer edges (2830 of 3840 pixels at 16:9), the corner pieces unscaled
        self.assertAlmostEqual(effect_edges.tv_warp_x(607) - effect_edges.tv_warp_x(32), 629)
        self.assertAlmostEqual(effect_edges.tv_warp_x(60) - effect_edges.tv_warp_x(32), 28)
        self.assertAlmostEqual(629 * 0.75 / 640, 2830 / 3840, places=3)

    def test_a_four_by_three_capture_is_refused(self):
        path = self.png("sq.png", lambda x, y: (1, 2, 3), width=240, height=180)
        self.assertFalse(effect_edges.forecast(path)[0])
        self.assertFalse(effect_edges.card_screen([path])[0])
        self.assertFalse(effect_edges.tunnel([path])[0])


if __name__ == "__main__":
    unittest.main()
