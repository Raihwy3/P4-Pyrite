#!/usr/bin/env python3
"""Deny controls and compiler entry coverage; fixtures contain no game payload."""
from copy import deepcopy
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools/golden_mode'))
import gen_port
import mod_codegen
import debug_guards
from debug_policy import INVALID, exclusion_plan, validate_exclusion
import image_manifest
import debug_basis
import golden_l0_spans_test as l0_tests

GAME = '''#include <stdio.h>
typedef int s32;
// FUN_00100100
int blocked_direct(void) { puts("SIDE_EFFECT direct"); return 1; }
// FUN_00100200
int blocked_callback(void) { puts("SIDE_EFFECT callback"); return 2; }
// FUN_00100300
static inline int blocked_inline(void) { puts("SIDE_EFFECT inline"); return 3; }
int call_inline(void) { return blocked_inline(); }
// FUN_00100400
int eligible_witness(void) { puts("SIDE_EFFECT witness"); return 4; }
// FUN_001029A0
void sequenceRequest(s32 sequenceId, s32 parameters, s32 parameterSize, s32 delay)
{ (void)sequenceId; (void)parameters; (void)parameterSize; (void)delay; puts("SIDE_EFFECT sequence"); }
'''


def fixture_objects():
    control = {'functions': [0x100100, 0x100200, 0x100300], 'sequences': [
        {'api': 0x1029a0, 'table': 0x5dcc20, 'stride': 80, 'count': 31,
         'id': identity, 'address': 0x5dcc20 + identity * 80} for identity in (2, 4, 14, 17, 18, 21)]}
    return [dict(address=0x52da00, size=4, name='synthetic-exclusion', payload=b'',
                 code_referenced=True, owner='synthetic', l0_class='DEBUG-UNREACHABLE',
                 status='excluded-never-executed', debug_exclusion=control),
            dict(address=0x52da04, size=4, name='ordinary', payload=b'abcd',
                 code_referenced=True, owner='synthetic', status='supplied')]


def emit_fixture(directory):
    directory.mkdir(parents=True, exist_ok=True)
    mirror = directory / 'mirror'
    (mirror / 'include').mkdir(parents=True, exist_ok=True)
    (mirror / 'src').mkdir(exist_ok=True)
    game = mirror / 'src/game.c'
    game.write_text(GAME, encoding='utf-8')
    objects = fixture_objects()
    plan = exclusion_plan(objects)
    mod_codegen.instrument(mirror, ['src/game.c'], directory, gen_port, True,
                           debug_guards.registry_source(plan), debug_guards.bridge_entries(plan))
    debug_guards.instrument(mirror, ['src/game.c'], gen_port, plan)
    (directory / 'golden_debug_game.c').write_text(game.read_text(encoding='utf-8'), encoding='utf-8')
    (directory / 'golden_debug_image.inc').write_text(image_manifest.emit(objects), encoding='utf-8')


class DebugCodegen(unittest.TestCase):
    def test_exclusion_emits_no_image_object_literal_or_span_target(self):
        objects = fixture_objects()
        emitted = image_manifest.emit(objects)
        image = emitted.split('static const P4GoldenComposedObject golden_image_manifest[] = {', 1)[1].split('};', 1)[0]
        self.assertNotIn('synthetic-exclusion', image)
        self.assertEqual(emitted.count('static const unsigned char image_payload_'), 1)
        self.assertNotIn('image_span_targets', emitted)
        self.assertEqual(image_manifest.closure(objects), [])
        self.assertEqual(len(exclusion_plan(objects)['sequences']), 6)

    def test_no_label_or_status_can_discard_a_live_obligation(self):
        for change in ({'l0_class': 'DEBUG'}, {'l0_class': None}, {'debug_exclusion': None},
                       {'payload': b'fake'}, {'steam_source': {'fake': True}},
                       {'status': 'supplied'}):
            objects = fixture_objects()
            objects[0].update(change)
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, INVALID):
                image_manifest.emit(objects)

    def test_dispatch_geometry_and_function_domain_are_not_guessed(self):
        for field, value in (('api', 0x1029a4), ('table', 0x500000), ('stride', 84),
                             ('count', 32), ('id', 3), ('address', 0x5dcc20)):
            objects = fixture_objects()
            objects[0]['debug_exclusion']['sequences'][0][field] = value
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, INVALID):
                exclusion_plan(objects)
        objects = fixture_objects()
        objects[0]['debug_exclusion']['functions'].append(0x1029a0)
        with self.assertRaisesRegex(ValueError, INVALID):
            exclusion_plan(objects)

    def test_complete_ordinary_closure_not_only_admission_readers(self):
        fixture = l0_tests.L0Admission()
        objects, rows, seal, blobs = fixture.debug_fixture()
        controls = validate_exclusion(rows[0], set(), blobs.__getitem__, {})
        self.assertEqual(controls['functions'], [0x100000, 0x100010])
        self.assertEqual(controls['sequences'], [])

    def test_nested_registration_and_root_are_denied_but_witnesses_are_not(self):
        def guarded(document):
            evidence = document['sources'][0]
            coverage = document['caller_closure']['nodes'][0]['coverage']
            def node(pc, kind='internal', incoming=()):
                return {'address': hex(pc), 'entry_kind': kind, 'coverage': deepcopy(coverage),
                        'incoming': list(incoming)}
            def edge(caller, site, kind):
                return {'caller': hex(caller), 'site': hex(site), 'kind': kind, 'evidence': evidence}
            registration = deepcopy(document['caller_closure'])
            record = 0x5dcc20 + 14 * 80
            context = node(record, 'dispatch-id-guard')
            context['dispatch_guard'] = {
                'kind': 'dispatch-id-guard', 'descriptor_id': 14,
                'table_base': '0x005dcc20', 'descriptor_stride': 80,
                'registration': {'launcher_only': True, 'entry': '0x00100010',
                    'evidence': evidence, 'caller_closure': registration},
                'request_census': {'api': '0x001029a0', 'complete': True,
                    'call_site_count': 34, 'coverage': deepcopy(coverage), 'evidence': evidence,
                    'calls': [{'site': hex(0x200000 + i * 4), 'id_source': 'immediate',
                               'values': [3], 'evidence': evidence, 'dominance_checked': True,
                               'dominance_evidence': evidence} for i in range(34)]},
                'state_ownership': {'complete': True, 'location': 'gp+b1a8', 'other_owners': [],
                    'evidence': evidence, 'owners': {
                        role: [{'function': '0x00100400', 'evidence': evidence}]
                        for role in ('create', 'request', 'update', 'destroy')}},
                'slots_complete': True, 'callback_census': evidence,
                'callback_slots': [{'slot': hex(record + offset), 'callback': hex(pc),
                                   'evidence': evidence} for offset, pc in ((44, 0x100020), (48, 0x100030))]}
            document['caller_closure'].update(root=hex(record), nodes=[
                context, node(0x100020, incoming=[edge(record, record + 44, 'dispatch')]),
                node(0x100030, incoming=[edge(record, record + 48, 'dispatch')])])
            document['admissions'][0]['readers'] = ['0x00100020', '0x00100030']
        _, rows, _, blobs = l0_tests.L0Admission().debug_fixture(proof_mutate=guarded)
        controls = validate_exclusion(rows[0], set(), blobs.__getitem__, {})
        self.assertEqual(controls['functions'], [0x100000, 0x100010, 0x100020, 0x100030])
        self.assertEqual([s['id'] for s in controls['sequences']], [14])
        self.assertNotIn(0x100400, controls['functions'])
        self.assertNotIn(0x1029a0, controls['functions'])

    def test_guards_precede_mod_dispatch_even_when_hooks_disabled(self):
        plan = exclusion_plan(fixture_objects())
        for enabled in (False, True):
            with self.subTest(enabled=enabled), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                (root / 'src').mkdir()
                (root / 'include').mkdir()
                path = root / 'src/game.c'
                path.write_text(GAME, encoding='utf-8')
                mod_codegen.instrument(root, ['src/game.c'], root, gen_port, enabled,
                                       debug_guards.registry_source(plan), debug_guards.bridge_entries(plan))
                self.assertEqual(debug_guards.instrument(root, ['src/game.c'], gen_port, plan), 4)
                text = path.read_text(encoding='utf-8')
                self.assertIn('#include "p4pc/golden_debug_entry.h"', text)
                self.assertNotIn('#include "p4pc/golden_debug.h"', text)
                self.assertLess(text.index('p4_golden_debug_require_entry(0x00100100u'), text.index('SIDE_EFFECT direct'))
                if enabled:
                    self.assertLess(text.index('p4_golden_debug_require_entry(0x00100100u'), text.index('p4_mod_entry_00100100.enabled'))
                    bridge = (root / 'mod_bridges.c').read_text(encoding='utf-8')
                    first = bridge.index('p4_mod_guard_00100100(void) {')
                    self.assertLess(bridge.index('p4_golden_debug_require_entry(0x00100100u', first),
                                    bridge.index('p4_mod_dispatch', first))
                self.assertNotIn('p4_golden_debug_require_entry(0x00100400u', text)

    def test_missing_duplicate_conditional_or_wrong_selector_body_refuses(self):
        changes = [GAME.replace('// FUN_00100100', '// absent'),
                   GAME + '\n// FUN_00100100\nint duplicate(void) {return 0;}\n',
                   GAME.replace('int blocked_direct(void)', '#if UNKNOWN\nint blocked_direct(void)').replace('// FUN_00100200', '#endif\n// FUN_00100200'),
                   GAME.replace('s32 sequenceId', 'double sequenceId')]
        for text in changes:
            with tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                (root / 'src').mkdir()
                (root / 'include').mkdir()
                (root / 'src/game.c').write_text(text, encoding='utf-8')
                with self.assertRaisesRegex(ValueError, INVALID):
                    debug_guards.instrument(root, ['src/game.c'], gen_port, exclusion_plan(fixture_objects()))


class GlobalBasis(unittest.TestCase):
    @staticmethod
    def report():
        return json.loads((ROOT / 'config/golden_image_manifest.json').read_text(encoding='utf-8'))

    def test_six_contexts_replay_without_git_or_data_scope_expansion(self):
        report = self.report()
        before = deepcopy(report['objects'])
        basis = report['debug_control_basis']
        records = debug_basis.validate(basis, report['l0']['commit'])
        self.assertEqual((len(records), sum(o['size'] for o in records)), (10, 900))
        self.assertEqual(report['l0']['classes']['DEBUG-UNREACHABLE'], 3)
        self.assertEqual(report['l0']['objects'], 7157)
        plan = debug_guards.load_plan(ROOT / 'config/golden_image_manifest.json')
        self.assertEqual([s['id'] for s in plan['sequences']], [2, 4, 14, 17, 18, 21])
        from debug_policy import project_image_objects
        selected = project_image_objects(report['objects'], basis)
        addresses = {o['address'] for o in selected}
        for obj in report['objects']:
            covered = any(r['address'] <= obj['address'] and
                          obj['address'] + obj['size'] <= r['address'] + r['size'] for r in records)
            if covered:
                self.assertNotIn(obj['address'], addresses)
        self.assertEqual(report['objects'], before)

    def test_any_missing_changed_seal_or_derived_control_refuses(self):
        basis = self.report()['debug_control_basis']
        changes = [
            lambda b: b['sealed_documents'].pop(next(iter(b['sealed_documents']))),
            lambda b: b['sealed_documents'].update({next(iter(b['sealed_documents'])):
                b['sealed_documents'][next(iter(b['sealed_documents']))] + '\\n'}),
            lambda b: b['objects'][0]['debug_exclusion']['functions'].pop(),
            lambda b: b.update(sha256='0' * 64),
            lambda b: b.update(proof_source_tree='0' * 40)]
        for change in changes:
            altered = deepcopy(basis)
            change(altered)
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, INVALID):
                debug_basis.validate(altered)
        altered = deepcopy(basis)
        document = json.loads(altered['document'])
        document['mandatory_owner_proofs'].pop()
        altered['document'] = json.dumps(document)
        import hashlib
        altered['sha256'] = hashlib.sha256(altered['document'].encode()).hexdigest()
        with self.assertRaisesRegex(ValueError, INVALID):
            debug_basis.validate(altered)

    def test_global_admissions_omit_smaller_objects_without_promoting_source_rows(self):
        basis = self.report()['debug_control_basis']
        region = basis['objects'][0]
        inside = dict(address=region['address'] + 1, size=2, name='inside-global-admission',
                      status='pending:L0', owner='L0', code_referenced=True,
                      l0_class='OPEN-retain', payload=b'')
        outside = dict(inside, address=0x520000, name='unrelated-pending')
        before = deepcopy(inside)
        self.assertEqual([o['name'] for o in image_manifest.closure([inside, outside], basis)],
                         ['unrelated-pending'])
        self.assertEqual(inside, before)
        larger = dict(inside, address=region['address'] - 4, size=region['size'] + 8,
                      status='supplied', payload=b'x')
        with self.assertRaisesRegex(ValueError, '^golden-debug-exclusion-row-access'):
            image_manifest.emit([larger], basis)

    def test_descriptor_geometry_never_invents_an_allocation(self):
        basis = self.report()['debug_control_basis']
        from debug_policy import project_image_objects
        record = dict(address=0x5dcc20 + 17 * 80, size=80, name='shared-descriptor-metadata',
                      status='supplied', owner='synthetic', code_referenced=False, payload=b'')
        self.assertEqual(project_image_objects([record], basis), [record])

    def test_missing_global_certificate_cannot_pass_closure_or_codegen(self):
        report = self.report()
        del report['debug_control_basis']
        with self.assertRaisesRegex(ValueError, INVALID):
            image_manifest.check_closure(report)
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / 'manifest.json'
            path.write_text(json.dumps(report), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, INVALID):
                debug_guards.load_plan(path)


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == '--emit':
        emit_fixture(Path(sys.argv[2]))
    else:
        unittest.main()
