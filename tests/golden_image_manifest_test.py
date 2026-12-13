#!/usr/bin/env python3
"""Supplier closure is availability, not an M2 heuristic label."""
import json
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import image_manifest as manifest
import source_literals


def row(address=0x52da00, size=4, supplier='decomp-literal', **extra):
    return dict(address=address, size=size, supplier=supplier, code_referenced=True,
                range='data1', **extra)


class ManifestTest(unittest.TestCase):
    def test_native_field_path_does_not_supply_old_directory_bytes(self):
        typed = [row()]
        objects = manifest.build_manifest(typed, {}, require_coverage=False)
        routes = [dict(address=0x52da00, size=4,
                       required_seams=['golden-resource-route:model-field'])]
        manifest.classify(objects, typed, routes)
        self.assertEqual(objects[0]['status'], 'native-route:model-field')
        self.assertEqual(objects[0]['payload'], b'')
        self.assertEqual(len(manifest.closure(objects)), 1)
        self.assertIn('P4_COMPOSED_MISSING', manifest.emit(objects))
        # Other directory unions have not become ready from an AMD path seam.
        for family in ('facility', 'battle-boss', 'field-grmd', 'model-npc'):
            routes[0]['required_seams'] = ['golden-resource-route:' + family]
            manifest.classify(objects, typed, routes)
            self.assertEqual(objects[0]['status'], 'pending:M8c3-ingame-amd')

    def test_supplier_label_is_not_payload(self):
        for supplier in ['decomp-c', 'decomp-literal', 'golden-exe', 'golden-archive', 'golden-convert', 'symbols']:
            objects = manifest.build_manifest([row(supplier=supplier)], {}, require_coverage=False)
            self.assertEqual(len(manifest.closure(objects)), 1)
            self.assertEqual(objects[0]['payload'], b'')

    def test_zero_and_complete_symbols(self):
        objects = manifest.build_manifest([row(supplier='zero'), row(0x52da04, 8, 'symbols')],
                    {0x52da04: 0x100080, 0x52da08: 0x100100}, require_coverage=False)
        self.assertEqual(manifest.closure(objects), [])
        self.assertEqual(objects[1]['payload'], struct.pack('<II', 0x100080, 0x100100))
        incomplete = manifest.build_manifest([row(0x52da04, 8, 'symbols')], {0x52da04: 0x100080}, require_coverage=False)
        self.assertEqual(len(manifest.closure(incomplete)), 1)

    def test_symbol_zero_slots_need_complete_measured_evidence(self):
        typed = [row(size=12, supplier='symbols', m1_class='code-pointers',
                     words={'function': 1, 'label': 1, 'zero': 1})]
        words = {0x52da00: 0x100080, 0x52da08: 0x100100}
        objects = manifest.build_manifest(typed, words, require_coverage=False)
        self.assertEqual(objects[0]['payload'], struct.pack('<III', 0x100080, 0, 0x100100))
        self.assertEqual(manifest.closure(objects), [])
        self.assertTrue(manifest.closure(manifest.build_manifest(typed, {0x52da00: 0x100080},
                                                               require_coverage=False)))
        for changed in [dict(typed[0], m1_class='mixed-unknown'),
                        dict(typed[0], words={'function': 2, 'zero': 2}),
                        dict(typed[0], golden_check=True)]:
            self.assertTrue(manifest.closure(manifest.build_manifest([changed], words, require_coverage=False)))

    def test_pending_names_are_exact(self):
        objects = manifest.build_manifest([row(names=['balance:synthetic'], golden_check=True)], {}, require_coverage=False)
        self.assertEqual(manifest.closure(objects), [dict(address=0x52da00, size=4,
            name='balance:synthetic', status='pending:M6b', owner='M6b')])
        self.assertIn('P4_COMPOSED_MISSING', manifest.emit(objects))

    def test_reviewed_source_requires_extent_and_provenance(self):
        source = dict(address=0x52da00, size=4, supplier='decomp-c', payload=b'abcd', provenance='synthetic C definition')
        self.assertEqual(manifest.closure(manifest.build_manifest([row()], {}, [source], require_coverage=False)), [])
        with self.assertRaisesRegex(ValueError, 'Golden balance'):
            manifest.build_manifest([row(golden_check=True)], {}, [source], require_coverage=False)
        with self.assertRaises(ValueError):
            manifest.build_manifest([row()], {}, [dict(source, payload=b'abc')], require_coverage=False)
        with self.assertRaises(ValueError):
            manifest.build_manifest([row()], {}, [dict(source, provenance='')], require_coverage=False)

    def test_c_integer_literals_are_file_scope_and_unconditional(self):
        text = '''
static u64 counter = 1ULL;
const u16 small = 0x100;
u16 unsigned_negative = -1;
s16 signed_negative = -2;
unsigned int octal = 010;
extern u32 external;
u32 expression = 1 + 2;
u32 macro = SOME_VALUE;
char *string = "u32 string_only = 1;";
/* u32 comment_only = 1; */
void f(void) {
    u32 local_only = 1;
}
#if UNKNOWN
u32 conditional_only = 1;
#else
u32 also_conditional = 1;
#endif
'''
        text += '#define HIDDEN ' + '\\' + '\n' + 'u32 macro_only = 1;\n'
        text += '// continued comment ' + '\\' + '\n' + 'u32 hidden_comment = 1;\n'
        defs = source_literals.declarations(text, 'synthetic.c')
        self.assertEqual(set(defs), {'counter', 'small', 'unsigned_negative', 'signed_negative', 'octal'})
        self.assertEqual(defs['counter'][0][0], b'\x01' + b'\0' * 7)
        self.assertEqual(defs['small'][0][0], b'\0\x01')
        self.assertEqual(defs['unsigned_negative'][0][0], b'\xff\xff')
        self.assertEqual(defs['signed_negative'][0][0], b'\xfe\xff')
        self.assertEqual(defs['octal'][0][0], b'\x08\0\0\0')

    def test_c_integer_sources_require_exact_extent_and_no_golden_override(self):
        defs = source_literals.declarations('u64 counter = 1;\n', 'synthetic.c')
        typed = [row(size=8, names=['counter'])]
        sources = source_literals.qualify(typed, defs)
        objects = manifest.build_manifest(typed, {}, sources, require_coverage=False)
        self.assertEqual(manifest.closure(objects), [])
        self.assertEqual(manifest.classify(objects, typed, [])['decomp-C:committed']['bytes'], 8)
        for unsupported in [row(size=4, names=['counter']), row(size=8, names=['counter'], golden_check=True),
                            row(size=8, names=['absent'])]:
            self.assertEqual(source_literals.qualify([unsupported], defs), [])
        for supplier in ('golden-exe', 'golden-archive', 'golden-convert'):
            protected = row(size=8, names=['counter'], supplier=supplier)
            self.assertEqual(source_literals.qualify([protected], defs), [])
            with self.assertRaisesRegex(ValueError, 'Golden balance'):
                manifest.build_manifest([protected], {}, sources, require_coverage=False)
        defs['counter'] += source_literals.declarations('u64 counter = 2;\n', 'other.c')['counter']
        self.assertEqual(source_literals.qualify(typed, defs), [])

    def test_unbalanced_c_source_is_not_qualified(self):
        for text in ['u32 candidate = 1;\n#if X\n', 'u32 candidate = 1;\n{\n']:
            self.assertEqual(source_literals.declarations(text, 'synthetic.c'), {})

    def test_coverage_and_overlap_refuse(self):
        for rows in [[row()], [row(), row()], [row(size=0)], [row(address=0xffffffff)]]:
            with self.assertRaises(ValueError):
                manifest.build_manifest(rows, {})

    def test_explicit_assembly_data(self):
        self.assertEqual(manifest.asm_words('.word target\n.byte 1,2\n.short -1', {'target': 0x52da00}),
                         b'\x00\xdaR\x00\x01\x02\xff\xff')
        with self.assertRaises(ValueError):
            manifest.asm_words('addiu $sp,$sp,-16', {})

    def test_sdk_requires_complete_committed_words(self):
        n = (manifest.SDK[1] - manifest.SDK[0]) // 4
        source = '#if defined(P4_UNIT_0070C850)\nasm void func_0070c850(void) {\n' + '.word 0x00000000\n' * n + '}\n#endif\n'
        self.assertEqual(len(manifest.sdk_payload(source)), 6384)
        with self.assertRaisesRegex(ValueError, 'ends'):
            manifest.sdk_payload(source.replace('.word 0x00000000\n', '', 1))
        with self.assertRaisesRegex(ValueError, 'gap/overlap'):
            manifest.sdk_payload(source.replace('P4_UNIT_0070C850', 'P4_UNIT_0070C854'))
        with self.assertRaisesRegex(ValueError, 'explicit data directives'):
            manifest.sdk_payload(source.replace('.word 0x00000000\n', 'addiu $sp,$sp,-16\n.word 0x00000000\n', 1))

    def test_real_metadata_accounts_every_object_without_claiming_closure(self):
        ledger = json.loads((ROOT / 'config/golden_image_manifest.json').read_text(encoding='utf-8'))
        self.assertEqual(sum(c['objects'] for c in ledger['categories'].values()), ledger['object_count'])
        self.assertEqual(len(ledger['objects']), ledger['object_count'])
        self.assertEqual(sum(c['bytes'] for c in ledger['categories'].values()), 0x764280 - 0x52da00)
        self.assertEqual(ledger['unsupplied'], manifest.closure(ledger['objects'], ledger.get('debug_control_basis')))
        previous = 0
        for obj in ledger['objects']:
            self.assertGreaterEqual(obj['address'], previous)
            previous = obj['address'] + obj['size']
            self.assertNotIn('payload', obj)
            if obj['status'] != 'supplied':
                self.assertTrue(obj['name'])
                self.assertTrue(obj['source_category'])


if __name__ == '__main__':
    unittest.main()
