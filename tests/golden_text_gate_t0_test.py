#!/usr/bin/env python3
"""docs/golden_mode/specs/re/text-gate-t0-raw-streams.md and golden-text-gate-t0-map.json: the first stop of an unmodified Golden boot
(`pending:BMD-T0-native-font-binding`, consumer frFontBuildText, no BMD record) and the admission rule that lifts it for PS2-authored raw
text once the PS2-shaped adapter font is the one in slot 0. Reads only committed documents."""
import json
from pathlib import Path
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-text-gate-t0-map.json'
DOC = RE_DIR / 'text-gate-t0-raw-streams.md'

PS2_GLYPHS = 504          # the PS2 FONT0.FNT and the adapter output
PS2_GLYPH_BYTES = 0x200   # the PS2 glyph buffer: 32 x 32 x 4 bit
GOLDEN_GLYPH_BYTES = 2048  # Golden 64 x 64 x 4 bit
GUARD_SITES = ['frFontCreateTextList', 'frFontBuildText', 'frFontRunScript', 'frFontRunCommand', 'frFontCreateGlyphNode', 'frFontAcquireGlyph',
               'itfMesWindowSetLabel', 'itfMesBuildGlyphRun']
REFUSAL = 'pending:BMD-T0-native-font-binding'


def raw_stream_admission(adapter_bound, stream_is_golden_asset, max_glyph_index=0):
    """-> None when the legacy PS2 builder may run, else the refusal id."""
    if not adapter_bound:
        return REFUSAL                      # Golden's own 64 x 64 file would overrun the 0x200-byte glyph buffer
    if stream_is_golden_asset:
        return REFUSAL                      # Golden-authored text belongs to the native presentation (Q0/T0)
    if max_glyph_index >= PS2_GLYPHS:
        return REFUSAL                      # the 504-glyph font has no such glyph
    return None


class Model(unittest.TestCase):
    def test_cell_sizes(self):
        self.assertEqual(32 * 32 // 2, PS2_GLYPH_BYTES)
        self.assertEqual(64 * 64 // 2, GOLDEN_GLYPH_BYTES)
        self.assertEqual(GOLDEN_GLYPH_BYTES // PS2_GLYPH_BYTES, 4)

    def test_admission(self):
        self.assertEqual(raw_stream_admission(False, False), REFUSAL)
        self.assertEqual(raw_stream_admission(False, True), REFUSAL)
        self.assertEqual(raw_stream_admission(True, True, 10), REFUSAL)
        self.assertIsNone(raw_stream_admission(True, False, 0))
        self.assertIsNone(raw_stream_admission(True, False, PS2_GLYPHS - 1))
        self.assertEqual(raw_stream_admission(True, False, PS2_GLYPHS), REFUSAL)
        self.assertEqual(len(GUARD_SITES), 8)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        self.assertEqual(m['guard_sites'], GUARD_SITES)
        self.assertEqual((m['ps2_glyphs'], m['ps2_glyph_bytes'], m['golden_glyph_bytes']), (PS2_GLYPHS, PS2_GLYPH_BYTES, GOLDEN_GLYPH_BYTES))
        self.assertEqual(m['adapter_font_bytes'], 266294)
        self.assertEqual(m['first_stop']['consumer'], 'frFontBuildText')
        self.assertEqual(m['first_stop']['message'], 4294967295)
        self.assertEqual(m['first_stop']['logs'], ['n3.log', 'o1.log', 'q1.log'])
        self.assertEqual(m['golden_glyphs_above_503_english'], 3205)

    def test_document(self):
        for needle in ('frFontBuildText', 'message=4294967295', 'p4_golden_font_native_require', 'p4_guest_asset_buffer_contains', 'golden_to_ps2_fnt', '504',
                       '0x200', '266,294', 'raw_stream_admission', 'Q0', 'T0') + tuple(GUARD_SITES):
            self.assertTrue(needle in self.doc, needle)


if __name__ == '__main__':
    unittest.main()
