#!/usr/bin/env python3
"""Synthetic metadata witnesses for the implementer-side L0 admission gate."""
from copy import deepcopy
import hashlib
import json
from pathlib import Path
import sys
import subprocess
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'golden_mode'))
from l0_spans import apply_rows, build_spans, emit_spans, load_committed, LEDGER, INTEGRITY


class L0Admission(unittest.TestCase):
    def fixture(self):
        domain = hashlib.sha256(b'synthetic-domain').hexdigest()
        digest = hashlib.sha256(b'abcd').hexdigest()
        objects = [{'address': 0x52da00, 'size': 4, 'source_category': 'needs-source:data1-binary',
                    'code_referenced': True, 'status': 'pending:L0', 'owner': 'L0', 'payload': b''},
                   {'address': 0x52da04, 'size': 4, 'source_category': 'needs-source:data1-binary',
                    'code_referenced': False, 'status': 'pending:L0', 'owner': 'L0', 'payload': b''}]
        raw = {'kind': 'loose-file', 'path': 'P4G.exe', 'chain': [], 'container_size': 16,
               'container_sha256': domain, 'offset': 4, 'length': 4, 'sha256': digest}
        rows = [{'address': hex(o['address']), 'size': 4, 'source_category': o['source_category'],
                 'code_referenced': o['code_referenced'], 'sha256': digest,
                 'search_domain_sha256': domain, 'class': 'PROVEN', 'source': deepcopy(raw)} for o in objects]
        rows[1].update({'class': 'OPEN-retain', 'source': None,
                        'candidate': deepcopy(raw)})
        return objects, rows, {'objects': 2, 'bytes': 8, 'search_domain_sha256': domain}

    def admit(self, mutate=None):
        objects, rows, seal = self.fixture()
        if mutate:
            mutate(objects, rows, seal)
        return objects, apply_rows(objects, rows, seal, 'synthetic-committed-ledger')

    def test_complete_raw_source_and_open_candidate(self):
        objects, result = self.admit()
        self.assertEqual((result['proven'], result['proven_bytes'], result['pending']), (1, 4, 1))
        self.assertEqual(objects[0]['status'], 'supplied')
        self.assertEqual(objects[1]['status'], 'pending:L0')
        self.assertNotIn('steam_source', objects[1])
        self.assertEqual(objects[0]['payload'], b'')

    def test_extent_mismatch(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[0]['source'].update(length=3))

    def test_full_domain_bounds(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[0]['source'].update(offset=14))

    def test_span_digest_must_equal_target(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[0]['source'].update(sha256='f' * 64))

    def test_no_partial_census(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r.pop())

    def test_no_duplicate_or_foreign_objects(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r.append(deepcopy(r[0])))
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[0].update(address='0x52da08'))

    def test_open_is_not_a_source(self):
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[1].update(source=deepcopy(r[0]['source'])))

    def test_census_class_and_domain_are_exact(self):
        for update in ({'source_category': 'needs-source:data2-binary'},
                       {'search_domain_sha256': 'f' * 64}, {'code_referenced': False}):
            with self.subTest(update=update), self.assertRaises(ValueError):
                self.admit(lambda o, r, s: r[0].update(update))

    def test_pointer_layout_is_not_memcpy(self):
        objects, result = self.admit(lambda o, r, s: r[0].update({'class': 'PROVEN-layout'}))
        self.assertEqual(result['proven'], 0)
        self.assertEqual(objects[0]['status'], 'pending:L0')
        self.assertNotIn('steam_source', objects[0])
        with self.assertRaises(ValueError):
            self.admit(lambda o, r, s: r[0].update(pointer_fixups=[{'target': 'not-a-host-address'}]))

    def test_structural_code_and_removal_seams_remain_unbound(self):
        for classification in ('PROVEN', 'PROVEN-code', 'D10c'):
            def semantic(o, r, s):
                r[0].update({'class': classification, 'runtime_status': 'pending-seam',
                             'source': {'kind': 'semantic-source'} if classification != 'D10c' else None,
                             'required_seams': ['golden-native-driver:synthetic-owner']})
            with self.subTest(classification=classification):
                objects, result = self.admit(semantic)
                self.assertEqual(result['proven'], 0)
                self.assertEqual(objects[0]['status'], 'pending:L0')
                self.assertNotIn('steam_source', objects[0])
                self.assertEqual(objects[0]['required_seams'], ['golden-native-driver:synthetic-owner'])

    def test_metadata_plan_deduplicates_exact_intervals(self):
        def duplicate(o, r, s):
            r[1].update({'class': 'PROVEN', 'source': deepcopy(r[0]['source'])})
        objects, result = self.admit(duplicate)
        self.assertEqual(result['proven'], 2)
        plan = emit_spans(build_spans(objects, guest_targets=True),
                          prefix='image', identity_prefix='m10-image')
        # Generated C is the output under test, not source text of an in-progress function.
        self.assertEqual(plan.count('UINT64_C(4)'), 1)
        self.assertIn('image_span_payloads,1,4', plan)
        self.assertIn('image_span_targets,2', plan)
        self.assertNotIn('abcd', plan)

    def debug_fixture(self, *, row_mutate=None, proof_mutate=None):
        objects, rows, seal = self.fixture()
        evidence = {'source': 'synthetic/closure', 'sha256': 'a' * 64,
                    'detail': 'Authored synthetic closure evidence \u03bb'}
        coverage = {kind: {'complete': True, 'evidence': deepcopy(evidence)} for kind in
                    ('direct_calls', 'raw_function_pointers', 'formed_function_pointers',
                     'indirect_dispatch', 'branch_entries')}
        exclusion = {'class': 'DEBUG-UNREACHABLE', 'source': None,
                     'runtime_status': 'excluded-never-executed',
                     'required_seams': [{'kind': 'exclude-from-golden', 'execution': 'never'}]}
        proof = {'schema': 1, 'kind': 'debug-unreachable', 'sources': [evidence],
                 'launcher_entry': '0x00100000',
                 'caller_closure': {'complete': True, 'retail_edges': [], 'unresolved_edges': [],
                    'retail_edge_evidence': evidence, 'nodes': [
                        {'address': '0x00100000', 'entry_kind': 'ps2-debug-launcher',
                         'coverage': deepcopy(coverage), 'incoming': []},
                        {'address': '0x00100010', 'entry_kind': 'internal',
                         'coverage': deepcopy(coverage), 'incoming': [
                             {'caller': '0x00100000', 'site': '0x00100008',
                              'kind': 'direct-call', 'evidence': evidence}]}]},
                 'admissions': [{'address': rows[0]['address'], 'size': rows[0]['size'],
                                 **deepcopy(exclusion), 'readers': ['0x00100010'],
                                 'reader_census': evidence}]}
        if proof_mutate:
            proof_mutate(proof)
        # Hash exact committed bytes, including CRLF and non-ASCII source evidence.
        raw = json.dumps(proof, ensure_ascii=False, indent=2).replace('\n', '\r\n').encode('utf-8')
        path = 'docs/golden_mode/specs/re/synthetic-debug.json'
        rows[0].update({**exclusion, 'positive_proof': {
            'kind': 'debug-unreachable', 'path': path, 'sha256': hashlib.sha256(raw).hexdigest()}})
        if row_mutate:
            row_mutate(rows[0])
        return objects, rows, seal, {path: raw}

    def admit_debug(self, **changes):
        objects, rows, seal, blobs = self.debug_fixture(**changes)
        result = apply_rows(objects, rows, seal, 'synthetic-committed-ledger', load=blobs.__getitem__)
        return objects, result

    def test_debug_exclusion_is_metadata_not_a_supplier(self):
        objects, result = self.admit_debug()
        self.assertEqual(result['classes']['DEBUG-UNREACHABLE'], 1)
        self.assertEqual((result['proven'], result['pending'], result['excluded']), (0, 1, 1))
        self.assertTrue(objects[0]['code_referenced'])
        self.assertEqual(objects[0]['status'], 'excluded-never-executed')
        self.assertEqual(objects[0]['payload'], b'')
        self.assertEqual(objects[0]['l0_runtime_status'], 'excluded-never-executed')
        self.assertEqual(objects[0]['required_seams'],
                         [{'kind': 'exclude-from-golden', 'execution': 'never'}])
        self.assertNotIn('steam_source', objects[0])
        self.assertNotIn('runtime_source', objects[0])
        self.assertNotIn('image_span_payloads', emit_spans(
            build_spans(objects, guest_targets=True), prefix='image', identity_prefix='m10-image'))

    def test_debug_requires_committed_proof_loader(self):
        objects, rows, seal, _ = self.debug_fixture()
        with self.assertRaisesRegex(ValueError, 'committed proof loader'):
            apply_rows(objects, rows, seal, 'no-loader')

    def test_debug_rejects_any_runtime_supplier(self):
        for key in ('source', 'golden', 'binding'):
            for value in ({}, 'not-a-supplier'):
                with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                    self.admit_debug(row_mutate=lambda r: r.update({key: value}))

    def test_debug_rejects_execution_or_missing_exclusion_seam(self):
        for change in ({'runtime_status': 'pending-seam'}, {'runtime_status': 'supplied'},
                       {'required_seams': []}, {'required_seams': ['exclude-from-golden']},
                       {'required_seams': [{'kind': 'exclude-from-golden', 'execution': 'sometimes'}]}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.admit_debug(row_mutate=lambda r: r.update(change))

    def test_debug_rejects_missing_wrong_hash_or_noncommitted_proof(self):
        mutations = [
            lambda r: r.pop('positive_proof'),
            lambda r: r['positive_proof'].update(kind='structural-reader'),
            lambda r: r['positive_proof'].update(sha256='f' * 64),
            lambda r: r['positive_proof'].update(path='C:/private/proof.json'),
            lambda r: r['positive_proof'].update(path='docs/golden_mode/specs/re/../proof.json')]
        for mutate in mutations:
            with self.subTest(mutate=mutate), self.assertRaises(ValueError):
                self.admit_debug(row_mutate=mutate)

    def test_debug_rejects_incomplete_retail_or_unresolved_graph(self):
        mutations = [
            lambda p: p['caller_closure'].update(complete=False),
            lambda p: p['caller_closure'].update(retail_edges=['0x001706fc']),
            lambda p: p['caller_closure'].update(unresolved_edges=['0x001706fc']),
            lambda p: p['caller_closure']['nodes'][1]['coverage'].pop('formed_function_pointers'),
            lambda p: p['caller_closure']['nodes'][1]['incoming'][0].update(caller='0x001706fc')]
        for mutate in mutations:
            with self.subTest(mutate=mutate), self.assertRaises(ValueError):
                self.admit_debug(proof_mutate=mutate)

    def test_debug_rejects_wrong_extent_or_uncovered_reader(self):
        mutations = [
            lambda p: p['admissions'][0].update(size=3),
            lambda p: p['admissions'][0].update(address='0x0052da01'),
            lambda p: p['admissions'][0].update(readers=['0x001706fc']),
            lambda p: p['admissions'][0].pop('reader_census'),
            lambda p: p['admissions'][0].update(binding={'fake': True})]
        for mutate in mutations:
            with self.subTest(mutate=mutate), self.assertRaises(ValueError):
                self.admit_debug(proof_mutate=mutate)
    def test_debug_known_readers_and_open_tags_are_checked(self):
        objects, _ = self.admit_debug(row_mutate=lambda r: r.update(
            consumers=['func_00100010', 'FUN_00100010', '0x00100010', 0x00100010],
            source_readers=[{'function': '0x00100010'}]))
        self.assertEqual(objects[0]['status'], 'excluded-never-executed')
        for change in ({'consumers': ['func_001706fc']},
                       {'source_readers': [{'function': '0x001706fc'}]},
                       {'open_tag': 'debug-launcher'}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.admit_debug(row_mutate=lambda r: r.update(change))


    def test_debug_shared_closure_is_hash_checked(self):
        objects, rows, seal, blobs = self.debug_fixture()
        parent_path = next(iter(blobs))
        parent = json.loads(blobs[parent_path])
        child = {key: value for key, value in parent.items()
                 if key not in ('caller_closure', 'launcher_entry')}
        child['caller_closure_ref'] = deepcopy(rows[0]['positive_proof'])
        child_path = 'docs/golden_mode/specs/re/synthetic-shared-debug.json'
        raw = json.dumps(child).encode()
        blobs[child_path] = raw
        rows[0]['positive_proof'].update(path=child_path, sha256=hashlib.sha256(raw).hexdigest())
        result = apply_rows(objects, rows, seal, 'shared-proof', load=blobs.__getitem__)
        self.assertEqual(result['proven'], 0)
        blobs[parent_path] += b'\n'
        with self.assertRaisesRegex(ValueError, 'hash mismatch'):
            apply_rows(objects, rows, seal, 'changed-parent', load=blobs.__getitem__)

    def test_debug_loads_exact_proof_bytes_from_pinned_git_commit(self):
        objects, rows, seal, blobs = self.debug_fixture()
        with tempfile.TemporaryDirectory(prefix='golden-debug-commit-') as temporary:
            root = Path(temporary)
            for name, raw in {**blobs,
                              LEDGER: ('\n'.join(json.dumps(r) for r in rows) + '\n').encode(),
                              INTEGRITY: json.dumps(seal).encode()}.items():
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(raw)
            def git(*args):
                return subprocess.check_output(['git', '-c', 'core.autocrlf=false',
                    '-c', 'user.name=Synthetic', '-c', 'user.email=synthetic@example.invalid',
                    '-c', 'commit.gpgsign=false', '-C', str(root), *args], stderr=subprocess.STDOUT)
            git('init', '--quiet')
            git('add', '.')
            git('commit', '--quiet', '-m', 'synthetic debug proof')
            commit = git('rev-parse', 'HEAD').decode().strip()
            result = load_committed(objects, str(root), commit)
            self.assertEqual(result['commit'], commit)
            self.assertEqual(result['classes']['DEBUG-UNREACHABLE'], 1)
            self.assertEqual(objects[0]['status'], 'excluded-never-executed')


    def test_bare_debug_and_malformed_exclusions_have_named_refusal(self):
        for change in ({'class': 'DEBUG'}, {'size': 3}, {'positive_proof': None},
                       {'consumers': ['func_001706fc']}, {'source': {}}):
            with self.subTest(change=change), self.assertRaisesRegex(
                    ValueError, '^golden-debug-exclusion-contract-invalid'):
                self.admit_debug(row_mutate=lambda row: row.update(change))
    def test_native_only_plan_has_checked_payloads_without_guest_targets(self):
        objects, _ = self.admit()
        del objects[0]['address']
        del objects[0]['size']
        layout = build_spans(objects, guest_targets=False)
        self.assertEqual(len(layout['payloads']), 1)
        self.assertEqual(layout['targets'], [])
        plan = emit_spans(layout, prefix='literal', identity_prefix='m6-literal')
        self.assertIn('literal_span_payloads,1,4', plan)
        self.assertIn('NULL,0,&literal_span_identity', plan)
        self.assertNotIn('literal_span_targets[]', plan)


if __name__ == '__main__':
    unittest.main()
