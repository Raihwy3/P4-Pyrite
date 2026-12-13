#!/usr/bin/env python3
"""Run the native Golden VFS on generated CPK/PAK/CRILAYLA fixtures."""
import subprocess
import sys
import tempfile
from pathlib import Path
import golden_mode_fixtures as fx
import golden_audio_fixtures as ax
import struct


def main():
    end = sys.argv.index('--driver-end')
    command = sys.argv[1:end]
    with tempfile.TemporaryDirectory(prefix='golden-cpk-vfs-') as directory:
        root = Path(directory)
        inner = fx.pak_counted([('deep.bin', b'deep')], 32)
        packed = fx.pak_v1([('inner.bin', b'inner'), ('inner.pack', inner)])
        effpack = fx.pak_counted([('GENERAL_%02d.tmx' % i, bytes([0x40 + i]) * (64 + 10 * i)) for i in range(3)], 32)
        def kind1(members):
            out = bytearray()
            for n, p in members:
                out += n.encode().ljust(0xFC, b'\0') + struct.pack('<I', len(p)) + p + bytes(-len(p) % 64)
            return bytes(out) + bytes(0x100)
        def tmx4(w, h, flag=0):
            total = 0x80 + w * h // 2
            return struct.pack('<HHI4s4x', 2, flag, total, b'TMX0') + struct.pack('<HHHH', 1, w, h, 0x14) + bytes(0x40 - 0x18) + bytes(0x40) + bytes(w * h // 2)
        def doubled_spr(w, h, sprites):
            at = 0x20 + 8 * (1 + sprites); pos = (at + 0x80 * sprites + 63) // 64 * 64; tsize = 0x440 + w * h
            out = bytearray(pos + tsize)
            out[8:12] = b'SPR0'
            struct.pack_into('<I', out, 0, 1); struct.pack_into('<I', out, 0x0C, 0x20); struct.pack_into('<I', out, 0x10, len(out) - 4)
            struct.pack_into('<hhII', out, 0x14, 1, sprites, 0x20, 0x28); struct.pack_into('<II', out, 0x20, 0, pos)
            struct.pack_into('<HHI4s4x', out, pos, 2, 1, tsize, b'TMX0'); struct.pack_into('<HHHH', out, pos + 0x10, 1, w, h, 0x13)
            for i in range(sprites): struct.pack_into('<II', out, 0x28 + 8 * i, 0, at + 0x80 * i)
            return bytes(out)
        magic = b'CHNK\x01\0\0\0MODEL_DATA'
        base_amd = magic + b'base-model'
        smap_names = ['smap01', 'smap02', 'smap02_01', 'smap02_02', 'smap03', 'smap04', 'smap05', 'smap06', 'smap07', 'smap08', 'smap09', 'smap09_01', 'smap09_02', 'smap10', 'smap10_01',
                      'smap10_02', 'smap11', 'smap11_01', 'smap11_02', 'smap12', 'smap12_01', 'smap12_02', 'smap13', 'smap13_01', 'smap13_02', 'smap13_03', 'smap14', 'smap14_01',
                      'smap14_02', 'smap14_03']
        fld_smap = fx.pak_counted([(n + '.tmx', tmx4(32, 32)) for n in smap_names], 32)
        spr_map = bytearray(28896); spr_map[8:12] = b'SPR0'; spr_map[0x14] = 4; spr_map[0x16] = 20
        title_gold = kind1([('fc00%d_title01.AMD' % i, magic + bytes([i]) * 8) for i in range(1, 9)] +
                           [(n, b'x' * 20) for n in ('PERSONA4theGOLDENmoji.tmx', 'PRESS_ANY_BUTTONmoji.tmx', 'P4Glogo.tmx', 'Index_Corporationlogo.tmx', 'title.plg', 'p4g_menu01spr.spr')])
        fld_effect = kind1([('ENCONT_N.EPL', b'e' * 100), ('F_HAKEN.EPL', b'f' * 70), ('P_HAKEN.EPL', b'p' * 50)])
        lmap_arc = fx.pak_counted([(n, doubled_spr(16, 16, 2)) for n in ('l_map_s_dou.spr', 'l_map_s_inaba.spr', 'l_map_s_jyu.spr', 'l_map_s_same.spr', 'l_map_s_yaso.spr', 'l_map_s_okina.spr')], 32)
        init_free = fx.pak_v1([('system/effect/effpack.bin', effpack), ('battle/effect/z0.tmx', b'z0-texture'), ('battle/effect/SHADOW_S.BED', b'BED400-shadow'),
                                  ('field/FILTER.FLD', bytes([5]) * 74752), ('field/fldmp_m0.tmx', b'fldmp0-tmx'), ('smap/symbol/smap_p.tmx', b'smap-p-tmx'),
                                  ('field/base.AMD', base_amd), ('field/fld_smap.bin', fld_smap), ('smap/fld_map_01.spr', bytes(spr_map)),
                                  ('field/table/comutbl.bin', bytes(12 + 132 * 2)), ('field/table/enemy.bin', bytes([9]) * 800), ('field/table/dungeon.bin', bytes([8]) * 160)])
        def bank(name, count, extra, tag):
            waves = [(i, bytes([tag + i % 7]) * (20 + (i * 37) % 4000)) for i in range(count + extra)]
            return ax.awb(waves)
        sound = [('sound/adx2/en/btlmem.awb', bank('m', 1372, 3, 0x10)), ('sound/adx2/btlmem.awb', bank('m', 1372, 3, 0x50)),
                 ('sound/adx2/en/btlhlp_r.awb', bank('r', 644, 2, 0x20)), ('sound/adx2/btlhlp_r.awb', bank('r', 644, 2, 0x60)),
                 ('sound/adx2/en/btlhlp_k.awb', bank('k', 445, 1, 0x30)), ('sound/adx2/en/v490001.awb', bank('v', 374, 5, 0x70)),
                 ('sound/adx2/en/v101001.awb', bank('e', 7, 0, 0x80)), ('sound/adx2/en/v104001.awb', bank('f', 17, 6, 0x90))]
        cmm_names = ['cmmFormat.dat', 'cmmName.dat', 'cmmPlace.dat', 'cmmEventNo.dat', 'cmmCall.dat', 'cmmFickleCounter.dat',
                     'cmmNotReservation.dat', 'cmmHelp.dat', 'cmmHelpMember.dat', 'cmmHelp.bmd', 'cmmPC_PARAM_Help.dat', 'cmmPC_PARAM_EXP.dat',
                     'cmmArcanaSPHelp.dat', 'cmmNotInvite.dat', 'cmmCommunityStatus.dat', 'cmmArbeit.dat', 'cmmEventBGM.dat', 'cmmClubName.dat',
                     'cmmEventWEATHER.dat', 'cmmPC_PARAM_GRADE_POINT.dat', 'cmmMailOrder.dat', 'cmmMailOrder_Text.dat', 'cmmMailOrder_Name.dat',
                     'cmmMemberName.dat', 'cmmBookTable.dat', 'cmmCommunityMaxWork.dat', 'cmmFishTrade.dat', 'cmmFishingTable.dat']
        def dat(row, rows, pad=0):
            body = b''.join(bytes([(i * 3 + r) & 255 for i in range(row)]) for r in range(rows))
            return struct.pack('<II', len(body), rows) + body + bytes(pad)
        cmm_rows = {10: (70, 5), 24: (84, 4), 26: (96, 12), 27: (72, 12)}
        cmm_members = []
        for i, n in enumerate(cmm_names):
            if n.endswith('.bmd'):
                cmm_members.append((n, b'MSG1' + bytes(60)))
            else:
                row, rows = cmm_rows.get(i, (8, 3))
                data = bytearray(dat(row, rows, 24))
                if i == 10:
                    for r in range(rows):
                        for l in range(5): data[8 + r * row + l * 14 + 12] = 0
                if i == 24:
                    for r in range(rows): data[8 + r * row + 8] = 0xFF; data[8 + r * row + 10] = 1
                cmm_members.append((n, bytes(data)))
        cmm_members += [('cmmFishingGauge.dat', dat(12, 2, 8)), ('cmmRankUpSkillTable.dat', dat(48, 10, 0))]
        cmm_pak = fx.pak_counted(cmm_members, 32)
        msg1 = bytes([7, 0, 0, 0, 64, 0, 0, 0]) + b'MSG1' + bytes(52)
        help_names = ['datWeaponHelp.bmd', 'datArmorHelp.bmd', 'datAccessoryHelp.bmd', 'datAddEffectHelp.bmd', 'datItemHelp.bmd',
                      'datEventItemHelp.bmd', 'datSkillHelp.bmd', 'datMaterialHelp.bmd', 'datQuestHelp.bmd']
        datmsg = fx.pak_counted([(n, msg1) for n in help_names] + [('datSkillCardHelp.bmd', msg1)], 32)
        init_bin = fx.pak_v1([('event/cmm.bin', cmm_pak), ('event/npc_def.dat', b'npc-def-rows'), ('init/datMsg.pak', datmsg),
                              ('field/F_ICON01.EPL', b'f-icon-1')])
        def env_file(version, tag):
            return (struct.pack('<II', 0x23456789, version) + bytes((tag + i) & 255 for i in range(1504 - 8)))
        def pm_file(magic, size, records):
            head = bytearray(0x20); struct.pack_into('<I', head, 4, size); head[8:12] = magic
            struct.pack_into('<II', head, 0x10, len(records), {b'PMD1': 3}.get(magic, 12))
            table = b''.join(struct.pack('<4I', *r) for r in records)
            return bytes(head) + table + bytes(size - 0x20 - len(table))
        cmr_file = struct.pack('<II', 0x34567890, 0x10002) + bytes(608 - 8)
        field_arc = fx.pak_counted([('f008.bf', b'script'), ('f008_003.CMR', cmr_file), ('f008_003.ENV', env_file(0x10014, 3)), ('f008_803.ENV', env_file(0x10014, 8)),
                                    ('f008_003_000.FBN', b'floor-block')], 32)
        field_model_arc = fx.pak_counted([('f008_003.AMD', b'AMD-field-model-bytes'), ('h008_003.AMD', b'AMD-hit')], 32)
        floor_model_arc = fx.pak_counted([('f041_004.AMD', b'AMD-floor-piece-4'), ('h041_004.AMD', b'AMD-hit')], 32)
        floor_arc = fx.pak_counted([('f041.bf', b'floor-script'), ('f041_001_000.FBN', b'floor-1'), ('f041_002_000.FBN', b'floor-2')], 32)
        pm_ok = pm_file(b'PMD1', 0x80, [(1, 32, 1, 0x30)])
        pm_e550 = pm_file(b'PMD1', 6368, [(7, 16, 1, 6368)])
        pm_bad = pm_file(b'PMD2', 0x80, [(99, 16, 1, 0x30)])
        plain = b'x' * 300
        compressed = fx.crilayla(plain)
        archives = {
            'data_e.cpk': [('foo.bin', b'locale', 6), ('stuff.pack', packed, len(packed)),
                           ('compressed.bin', compressed, len(plain)), ('init.bin', init_bin, len(init_bin)),
                           ('title/title.bin', title_gold, len(title_gold)), ('field/TRAEST.EPL', b'golden-traest', 13), ('field/lmap_spr/l_map_01.arc', lmap_arc, len(lmap_arc))],
            'data.cpk': [('foo.bin', b'common', 6), ('field/pack/fd008_003.arc', field_arc, len(field_arc)), ('field/pack/f008_003.arc', field_model_arc, len(field_model_arc)), ('field/pack/f041_001.arc', floor_model_arc, len(floor_model_arc)), ('field/pack/fd041_000.arc', floor_arc, len(floor_arc)), ('field/pack/fd067_002.arc', floor_arc, len(floor_arc)), ('event/e100/E101_001.PM1', pm_ok, len(pm_ok)),
                         ('event/e550/e550_080.pm1', pm_e550, len(pm_e550)), ('event/e100/E101_001.PM2', pm_bad, len(pm_bad)), ('init_free.bin', init_free, len(init_free)), ('field/fld_effect.bin', fld_effect, len(fld_effect)),
                         ('sound/adx2/bgm/snd00_bgm.awb', b'AFS2fixture-bank', 16)] + [(n, d, len(d)) for n, d in sound],
            'data_movie.cpk': [('movie.bin', b'movie', 5), ('data/movie/P4CTOP3_E.usm', b'top3-e-movie', 12), ('data/movie/P4CT042.usm', b'staff-movie', 11)],
            'sysdat.cpk': [('system.bin', b'system', 6)],
        }
        for name, entries in archives.items():
            (root / name).write_bytes(fx.cpk(entries))
        (root / 'FOO.BIN').write_bytes(b'retail')
        subprocess.run(command + [str(root)], check=True)
        subprocess.run(command + [str(root), 'dormant'], check=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
