#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bgm-content-fingerprint-golden-vs-ps2.md and golden-bgm-content-map.json: the audio-content fingerprint of the PS2 BGM tracks, the PS2 reachability proof and the route table.

Always: the committed map's invariants (counts, reachability, route table, census, search evidence) and a synthetic check of the reference fingerprint
(two different 'renders' of one melody against an unrelated one, also at a shifted tempo).
Optionally (owner data only, never hard-coded):
  P4PC_PS2_ELF = the retail executable SLUS_217.82: re-reads the 49-row BGM cue table and the cue < 49 bound check of sdkSndPlayCue;
  P4PC_BGM_PS2_DIR = a directory of PS2 tracks named NN.adx, P4PC_BGM_GOLDEN_DIR = a directory of Golden waves named wNNN.hca (extracted from snd00_bgm.awb),
  P4PC_FFMPEG (default 'ffmpeg'): re-measures three confirmed pairs and the two tempo-shifted tracks (06, 41) and compares with the map."""
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest

try:
    import numpy as np
except ImportError:  # pragma: no cover
    np = None

ROOT = Path(__file__).resolve().parents[1]
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bgm-content-map.json'
DOC = RE_DIR / 'bgm-content-fingerprint-golden-vs-ps2.md'

SR, NFFT, HOP, GRP = 16000, 1024, 512, 4
HS = HOP * GRP / SR          # 0.128 s per feature frame


def features(pcm):
    """mono 16 kHz float -> (frames, 40) z-scored log band energies (the spec's method)."""
    freqs = np.fft.rfftfreq(NFFT, 1 / SR)
    edges = np.geomspace(120, 7000, 41)
    bmap = np.zeros((40, len(freqs)))
    for b in range(40):
        bmap[b, (freqs >= edges[b]) & (freqs < edges[b + 1])] = 1
    n = (len(pcm) - NFFT) // HOP + 1
    idx = np.arange(NFFT)[None, :] + HOP * np.arange(n)[:, None]
    spec = (np.abs(np.fft.rfft(pcm[idx] * np.hanning(NFFT), axis=1)) ** 2) @ bmap.T
    m = n // GRP * GRP
    e = spec[:m].reshape(-1, GRP, 40).mean(1)
    live = e.sum(1) > np.median(e.sum(1)) * 1e-3
    log = np.log10(e + 1e-7)
    log = np.maximum(log, log.max() - 6)
    z = (log - log[live].mean(0)) / np.maximum(log[live].std(0), 1e-6)
    z[~live] = 0
    return z


def block_cos(a, b, lag, block_s=8.0):
    """mean cosine of 8 s blocks (hop 4 s) of a against b shifted by lag frames, and the share of blocks above 0.35."""
    blk = int(block_s / HS)
    cs = []
    for s in range(0, len(a) - blk + 1, blk // 2):
        j = s + lag
        if j < 0 or j + blk > len(b):
            continue
        x, y = a[s:s + blk], b[j:j + blk]
        cs.append(float((x * y).sum() / (np.sqrt((x ** 2).sum() * (y ** 2).sum()) + 1e-9)))
    return (float(np.mean(cs)), float(np.mean([c > 0.35 for c in cs]))) if cs else (0.0, 0.0)


def render(notes, timbre, seconds_per_note=0.5, gain=1.0, delay=0.0):
    """a melody of harmonic tones; timbre = harmonic weights; delay in seconds of leading silence."""
    t = np.arange(int(seconds_per_note * SR)) / SR
    out = [np.zeros(int(delay * SR))]
    for f in notes:
        tone = sum(w * np.sin(2 * np.pi * f * (k + 1) * t) for k, w in enumerate(timbre))
        out.append(gain * tone * np.hanning(len(t)) ** 0.5)
    return np.concatenate(out)


def unit_rows(z):
    n = np.linalg.norm(z, axis=1, keepdims=True)
    return z / np.maximum(n, 1e-6)


def resample_time(x, rate):
    """feature timeline scaled by rate (rate > 1 shortens it), linear interpolation, unit rows."""
    n = int(len(x) / rate)
    src = np.arange(n) * rate
    i0 = np.minimum(src.astype(int), len(x) - 1)
    i1 = np.minimum(i0 + 1, len(x) - 1)
    w = (src - i0)[:, None]
    return unit_rows(x[i0] * (1 - w) + x[i1] * w)


def lag_mean_cos(a, b, min_overlap):
    """mean frame cosine over the whole overlap for every lag of b against a (one FFT per pair); returns (best mean, lag, overlap)."""
    na, nb = len(a), len(b)
    n = 1
    while n < na + nb:
        n *= 2
    corr = np.fft.irfft((np.conj(np.fft.rfft(a, n, axis=0)) * np.fft.rfft(b, n, axis=0)).sum(1), n)
    lags = np.arange(-(na - 1), nb)
    mean = corr[np.where(lags >= 0, lags, n + lags)]
    overlap = np.minimum(np.minimum(na, nb), np.minimum(na + np.minimum(lags, 0), nb - np.maximum(lags, 0)))
    mean = np.where(overlap >= min_overlap, mean / np.maximum(overlap, 1), -9)
    k = int(np.argmax(mean))
    return float(mean[k]), int(lags[k]), int(overlap[k])


def tempo_scan(a, b, rates, overlap_share=0.7):
    """best (mean cosine, rate, lag) of the whole-track statistic over query time-scales."""
    best = (-9.0, 1.0, 0)
    ub = unit_rows(b)
    for rate in rates:
        q = resample_time(unit_rows(a), rate)
        m, lag, _ = lag_mean_cos(q, ub, int(overlap_share * min(len(q), len(ub))))
        if m > best[0]:
            best = (m, float(rate), lag)
    return best


@unittest.skipIf(np is None, 'numpy not available')
class FingerprintSynthetic(unittest.TestCase):
    def test_same_arrangement_different_render_beats_unrelated(self):
        rng = np.random.RandomState(7)
        scale = [220.0 * 2 ** (k / 12) for k in (0, 2, 3, 5, 7, 8, 10, 12, 14, 15)]
        melody = [scale[i] for i in rng.randint(0, len(scale), 96)]
        other = [scale[i] for i in rng.randint(0, len(scale), 96)]
        a = render(melody, [1.0, 0.5, 0.25])
        b = render(melody, [0.6, 0.9, 0.1, 0.05], gain=2.0, delay=0.256)   # other timbre, louder, +0.256 s
        c = render(other, [0.6, 0.9, 0.1, 0.05], gain=2.0, delay=0.256)
        fa, fb, fc = features(a), features(b), features(c)
        same, cov = block_cos(fa, fb, 2)
        diff, _ = block_cos(fa, fc, 2)
        self.assertGreater(same, 0.45)
        self.assertGreater(cov, 0.75)
        self.assertLess(diff, 0.35)

    def test_tempo_shifted_render_is_found_with_its_ratio(self):
        rng = np.random.RandomState(11)
        scale = [220.0 * 2 ** (k / 12) for k in (0, 2, 3, 5, 7, 8, 10, 12, 14, 15)]
        melody = [scale[i] for i in rng.randint(0, len(scale), 120)]
        other = [scale[i] for i in rng.randint(0, len(scale), 120)]
        a = features(render(melody, [1.0, 0.5, 0.25], seconds_per_note=0.5))
        b = features(render(melody, [0.6, 0.9, 0.1, 0.05], seconds_per_note=0.5 * 1.062, gain=2.0))   # 6.2 % slower, other timbre
        c = features(render(other, [0.6, 0.9, 0.1, 0.05], seconds_per_note=0.5 * 1.062, gain=2.0))
        rates = [1.0 + 0.003 * i for i in range(-5, 40)]
        # b is slower than a: scale the slow one's timeline down (rate > 1 shortens), so the long track is the query
        same = tempo_scan(b, a, rates)
        diff = tempo_scan(c, a, rates)
        self.assertGreater(same[0], 0.45)
        self.assertAlmostEqual(same[1], 1.062, delta=0.012)
        self.assertGreater(same[0], diff[0] + 0.2)
        flat = tempo_scan(b, a, [1.0])                     # without the tempo scan the long track does not match
        self.assertLess(flat[0], same[0] - 0.15)

    def test_offset_resolution_is_a_frame(self):
        self.assertAlmostEqual(HS, 0.128)


class CommittedMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')
        cls.rows = {r['track']: r for r in cls.map['tracks']}

    def test_counts(self):
        counts = self.map['counts']
        self.assertEqual(sum(counts.values()), 107)
        self.assertEqual(len(self.rows), 107)
        self.assertEqual((counts['confirmed'], counts['confirmed-tempo'], counts['none']), (50, 2, 55))
        self.assertEqual(sum(1 for r in self.rows.values() if r['golden_source']), self.map['routed_tracks'])
        self.assertEqual(self.map['routed_tracks'], 52)

    def test_calibration_separates(self):
        cal = self.map['calibration']
        self.assertGreater(cal['same_block_cos_min'], cal['wrong_pair_block_cos_p99'])
        self.assertGreater(cal['same_block_cos_median'], 0.6)
        v2 = self.map['calibration_v2']
        self.assertEqual(v2['own_pairs'], 47)
        self.assertLessEqual(v2['own_tempo_all_within'], 0.003)
        self.assertEqual(v2['tempo_offsets_found'], {'06': 1.062, '41': 1.032})
        self.assertGreater(v2['own_whole_track_mean_cos_median'], v2['wrong_pairs_p99'])

    def test_routes_are_consistent(self):
        for r in self.rows.values():
            rt = r['route']
            if r['status'] == 'none':
                self.assertIsNone(rt)
                self.assertIsNone(r['golden_source'])
                continue
            self.assertEqual(rt['cue_name'], 'BGM_%03d' % rt['cue'])
            self.assertEqual(r['golden_source']['cue'], rt['cue'])
            self.assertEqual(r['golden_source']['awb_wave'], rt['wave'])
            self.assertIn(r['status'], ('confirmed', 'confirmed-tempo'))

    def test_known_relations(self):
        r = self.rows
        self.assertEqual(r['19']['route']['cue'], 19)                 # the title music
        self.assertEqual(r['54']['route']['cue'], 20)                 # first half of cue 20
        self.assertEqual(r['55']['route']['cue'], 16)                 # duplicate of PS2 16
        self.assertEqual(r['86']['route']['cue'], 14)
        self.assertEqual(r['93']['route']['cue'], 20)
        self.assertAlmostEqual(r['93']['golden_source']['excerpt_offset_s'], 95.6, delta=1.0)
        for t in ('50', '51', '52', '53', '56', '70', '100', 'theme', 'dummy'):
            self.assertIsNone(r[t]['route'], t)
        for t in ('63', 'dummy'):
            self.assertTrue(r[t]['silent'])
        fam = {tuple(f) for f in self.map['ps2_families']}
        self.assertIn(('16', '55'), fam)
        self.assertIn(('20', '54', '93'), fam)
        self.assertEqual(self.map['golden_bgm_cues_unclaimed'], [49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 61])

    def test_tempo_shifted_tracks(self):
        self.assertEqual(self.rows['06']['status'], 'confirmed-tempo')
        self.assertAlmostEqual(self.rows['06']['golden_source']['tempo_ratio'], 469.784 / 441.27, delta=0.002)
        self.assertEqual(self.rows['41']['status'], 'confirmed-tempo')
        for t in ('38', '43', '44'):
            self.assertEqual(self.rows[t]['status'], 'confirmed', t)

    def test_loops(self):
        s = self.map['loop_summary']
        self.assertEqual(s['confirmed_with_hca_loop_chunk'], 47)
        self.assertGreaterEqual(s['start_agrees_within_0_6s'], 36)
        for t in range(1, 49):
            gs = self.rows['%02d' % t]['golden_source']
            self.assertIsNotNone(gs['hca_loop_blocks'], t)
            self.assertGreater(gs['samples'], 0)

    def test_reachability_and_route_table(self):
        reach = self.map['ps2_reachability']
        self.assertEqual(reach['reachable_files'], ['%02d' % t for t in range(1, 49)])
        self.assertEqual(len(reach['unreachable_files']), 59)
        table = reach['bgm_cue_table']
        self.assertEqual((table['va'], table['row_bytes'], table['rows'], table['names_va'], table['names_stride']), ('0x7118B4', 12, 49, '0x763E80', 8))
        for t, r in self.rows.items():
            self.assertEqual(r['reach']['reachable'], t in reach['reachable_files'], t)
        # every reachable track has a confirmed Golden cue of the same number
        by_cue = self.map['route_table']['by_cue']
        self.assertEqual(sorted(int(c) for c in by_cue), list(range(0, 49)))
        for c, e in by_cue.items():
            n = max(int(c), 1)
            self.assertEqual(e['golden_cue'], n)
            self.assertEqual(e['golden_cue_name'], 'BGM_%03d' % n)
            self.assertIn(e['status'], ('confirmed', 'confirmed-tempo'))
        self.assertIn('cue 0 -> BGM_001', by_cue['0']['note'])
        by_file = self.map['route_table']['by_ps2_file']
        self.assertEqual(len(by_file), 107)
        self.assertEqual({t: by_file[t]['golden_cue'] for t in ('54', '55', '86', '93')}, {'54': 20, '55': 16, '86': 14, '93': 20})
        self.assertEqual(sum(1 for e in by_file.values() if e['kind'] == 'none'), 53)
        self.assertEqual(sum(1 for e in by_file.values() if e['kind'] == 'silent'), 2)
        self.assertEqual(sorted(self.map['route_table']['golden_only_cues']), sorted(str(c) for c in self.map['golden_bgm_cues_unclaimed']))

    def test_census_and_search(self):
        census = self.map['golden_audio_census']
        inv = census['inventory']
        self.assertEqual((inv['objects'], inv['errors'], inv['archives']), (161154, 0, 16))
        self.assertEqual(census['audio_signatures'], {'cri-hca': 1064, 'cri-afs2': 1100, 'adx_0x8000': 49986, 'cri-usm': 38, 'cri-utf_acb': 630, 'acf': 2})
        paths = ' '.join(c['path'] for c in census['containers'])
        for token in ('bgm/snd00_bgm', 'bgm_en/snd00_bgm', 'sound/adx2/en/*.awb', 'comse', '630 ACB', 'data_movie.cpk', 'SK_FLASH.vag', 'common.acf'):
            self.assertIn(token, paths)
        ex = self.map['excerpt_search']
        self.assertEqual(ex['no_counterpart_tracks_with_run_ge_24s'], [])
        self.assertGreater(ex['controls_own_cue_run_seconds']['median'], 30)
        self.assertLess(ex['no_counterpart_tracks_longest_run_seconds']['seconds'], ex['controls_own_cue_run_seconds']['p25'])
        # every no-counterpart track carries its best candidates (the proof of the search), except the two silent ones
        for t, r in self.rows.items():
            if r['status'] == 'none' and not r.get('silent'):
                self.assertIn('whole_track_fine_tempo', r['search_best'], t)
                self.assertLess(r['search_best']['whole_track_fine_tempo']['mean_cos'], 0.75, t)
        music = [r['search_best']['whole_track_fine_tempo']['mean_cos'] for r in self.rows.values()
                 if r['status'] == 'none' and not r.get('silent')
                 and r['search_best']['whole_track_fine_tempo']['target'].get('container', '').endswith('snd00_bgm.awb')]
        self.assertGreater(len(music), 20)
        self.assertLess(sorted(music)[len(music) // 2], 0.35)

    def test_side_findings(self):
        side = self.map['side_findings']
        self.assertEqual(side['boss_end_and_skill_streams']['ps2_files'], 19)
        self.assertEqual(side['boss_end_and_skill_streams']['golden_cue_with_identical_duration'], 17)
        self.assertEqual(sorted(side['boss_end_and_skill_streams']['without_golden_cue']), ['BOKO.ADX', 'EM109_END.ADX'])
        self.assertEqual((side['env']['ps2_files'], side['env']['golden_cue_same_number']), (66, 66))
        self.assertEqual(sorted(side['eve']['without_golden_cue']), ['EVE_125', 'EVE_525'])

    def test_doc(self):
        for token in ('cipher type 0', '0.256', 'confirmed', 'ps2_families', 'no Golden counterpart', 'hca', '0x7118B4', 'sltiu', '0x45A3E0',
                      'Every audio container', 'tempo-shifted', 'Route table', 'bgm_en', 'data_movie.cpk'):
            self.assertIn(token, self.doc)


PS2_ELF = os.environ.get('P4PC_PS2_ELF')


@unittest.skipUnless(PS2_ELF and Path(PS2_ELF).is_file(), 'owner PS2 executable not configured')
class Ps2Elf(unittest.TestCase):
    """the reachability proof against the retail executable (file offset = va - 0x100000 + 0x80)."""

    @classmethod
    def setUpClass(cls):
        import hashlib
        import struct
        cls.data = Path(PS2_ELF).read_bytes()
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.struct = struct
        cls.sha = hashlib.sha256(cls.data).hexdigest()

    def off(self, va):
        return va - 0x100000 + 0x80

    def u32(self, va):
        return self.struct.unpack_from('<I', self.data, self.off(va))[0]

    def cstr(self, va):
        o = self.off(va)
        return self.data[o:self.data.index(b'\0', o)].decode('latin1')

    def test_identity(self):
        self.assertEqual(self.sha, self.map['ps2_reachability']['ps2_elf_sha256'])

    def test_cue_table_is_49_identity_rows(self):
        names = [self.cstr(self.u32(0x7118B4 + 12 * i)) for i in range(49)]
        self.assertEqual(names[0], '01.ADX')
        self.assertEqual(names[1:], ['%02d.ADX' % i for i in range(1, 49)])
        # the row after the table is not a pointer: the ENV name text follows
        self.assertEqual(self.data[self.off(0x7118B4 + 49 * 12):][:4], b'ENV_')

    def test_play_cue_bound(self):
        self.assertEqual(self.u32(0x45A3FC), 0x2E020031)       # sltiu v0,s0,49
        self.assertEqual(self.u32(0x45A400), 0x14400006)       # bnez v0,+6: a cue below 49 skips the assert
        self.assertEqual(self.u32(0x45A410) & 0xFFFF, 661)     # li a1,661 (the assert line)

    def test_formats(self):
        self.assertEqual(self.cstr(0x764000), 'BGM:%s')
        self.assertEqual(self.cstr(0x764010), 'ENV:%s')


def _decode(ffmpeg, path):
    out = subprocess.run([ffmpeg, '-v', 'error', '-i', str(path), '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout
    return np.frombuffer(out, dtype='<f4')


PS2_DIR, GOLD_DIR = os.environ.get('P4PC_BGM_PS2_DIR'), os.environ.get('P4PC_BGM_GOLDEN_DIR')


@unittest.skipUnless(np is not None and PS2_DIR and GOLD_DIR, 'owner BGM data not configured')
class OwnerData(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ffmpeg = os.environ.get('P4PC_FFMPEG', 'ffmpeg')
        cls.rows = {r['track']: r for r in json.loads(MAP.read_text(encoding='utf-8'))['tracks']}

    def pair(self, track):
        wave = self.rows[track]['golden_source']['awb_wave']
        a = features(_decode(self.ffmpeg, Path(PS2_DIR) / ('%s.adx' % track)))
        b = features(_decode(self.ffmpeg, Path(GOLD_DIR) / ('w%03d.hca' % wave)))
        return a, b

    def test_three_confirmed_pairs_remeasure(self):
        for track in ('19', '31', '10'):
            r = self.rows[track]
            a, b = self.pair(track)
            cos, cov = block_cos(a, b, int(round(r['lag_s'] / HS)))
            self.assertAlmostEqual(cos, r['block_cos'], delta=0.08)
            self.assertGreater(cos, 0.45)

    def test_tempo_shifted_tracks_remeasure(self):
        for track, ratio, floor in (('06', 1.062, 0.45), ('41', 1.032, 0.3)):
            a, b = self.pair(track)
            # the PS2 track is the slower one: scale its timeline down by the ratio and compare over most of the Golden wave
            best = tempo_scan(a, b, [ratio + 0.003 * k for k in range(-4, 5)], overlap_share=0.7 if track == '06' else 0.6)
            self.assertAlmostEqual(best[1], ratio, delta=0.008, msg=track)
            self.assertGreater(best[0], floor, track)
            flat = tempo_scan(a, b, [1.0], overlap_share=0.7 if track == '06' else 0.6)
            self.assertLess(flat[0], best[0], track)


if __name__ == '__main__':
    unittest.main()
