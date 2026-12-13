"""Replay the committed six-context certificate without game files or Git at build time."""
import hashlib
import json
import re
import subprocess
if __package__:
    from .debug_policy import INVALID, validate_exclusion
    from .re_spec_debug import DEBUG_CLASS, load_debug_proof, validate_debug_unreachable
else:
    from debug_policy import INVALID, validate_exclusion
    from re_spec_debug import DEBUG_CLASS, load_debug_proof, validate_debug_unreachable

PATH = 'docs/golden_mode/specs/re/debug-exclusion-runtime-basis.json'
IDS = (2, 4, 14, 17, 18, 21)


def _reference(reference):
    if (not isinstance(reference, dict) or
            not re.fullmatch(r'docs/golden_mode/specs/re/[A-Za-z0-9][A-Za-z0-9._-]*\.json', reference.get('path', '')) or
            not re.fullmatch(r'[0-9a-f]{64}', reference.get('sha256', ''))):
        raise ValueError('invalid committed control reference')


def _admission_key(admission):
    if admission['class'] != DEBUG_CLASS or type(admission['size']) is not int or admission['size'] <= 0:
        raise ValueError('invalid global admission')
    return (int(admission['address'], 16), admission['size'],
            tuple(sorted(int(pc, 16) for pc in admission['readers'])))


def _compile(document, load):
    if (document.get('schema') != 1 or document.get('kind') != 'debug-exclusion-global-control-basis' or
            document.get('canonical_class') != DEBUG_CLASS or document.get('control_only') is not True or
            document.get('data_import_scope_expansion') is not False or
            document.get('selected_l0_rows') != 'unchanged' or document.get('frozen_l1_cut') != 'unchanged' or
            not re.fullmatch(r'[0-9a-f]{40}', document.get('proof_source_tree', ''))):
        raise ValueError('invalid global control certificate')
    namespace = document['namespace']
    if (int(namespace['old_request_api'], 16), int(namespace['old_descriptor_table'], 16),
            namespace['descriptor_stride'], namespace['descriptor_count']) != (0x1029a0, 0x5dcc20, 80, 31):
        raise ValueError('global certificate changes the original sequence namespace')
    owners = document['mandatory_owner_proofs']
    if [owner['descriptor_id'] for owner in owners] != list(IDS):
        raise ValueError('mandatory six-context basis is incomplete or reordered')
    censuses = document['common_censuses']
    if len(censuses) != 2 or len({r['path'] for r in censuses}) != 2:
        raise ValueError('both common census seals are mandatory')
    for reference in censuses:
        _reference(reference)
        if hashlib.sha256(load(reference['path'])).hexdigest() != reference['sha256']:
            raise ValueError('common census hash mismatch')
    cache, objects = {}, []
    for owner in owners:
        reference = owner['proof_ref']
        _reference(reference)
        proof = load_debug_proof(reference, load, cache)
        actual = sorted(_admission_key(a) for a in proof['admissions'])
        declared = sorted(_admission_key(a) for a in owner['admissions'])
        if not actual or actual != declared or len(actual) != len(set(actual)):
            raise ValueError('global certificate does not name the complete real admissions')
        for admission in proof['admissions']:
            validate_debug_unreachable(proof, admission['address'], admission['size'])
            row = {**admission, 'positive_proof': reference}
            controls = validate_exclusion(row, {int(pc, 16) for pc in admission['readers']}, load, cache)
            if [s['id'] for s in controls['sequences']] != [owner['descriptor_id']]:
                raise ValueError('owner proof does not guard its certified descriptor')
            address = int(admission['address'], 16)
            objects.append({'address': address, 'size': admission['size'],
                'name': f"global-debug:{owner['descriptor_id']}:{address:08x}",
                'l0_class': DEBUG_CLASS, 'status': 'excluded-never-executed',
                'debug_exclusion': controls})
    return objects


def validate(basis, expected_tree=None):
    """Hash and replay embedded source evidence before emitting image/entry plans."""
    try:
        if (basis['path'] != PATH or not re.fullmatch(r'[0-9a-f]{40}', basis['commit']) or
                hashlib.sha256(basis['document'].encode('utf-8')).hexdigest() != basis['sha256']):
            raise ValueError('global certificate seal mismatch')
        document = json.loads(basis['document'])
        if (document['proof_source_tree'] != basis['proof_source_tree'] or
                (expected_tree and basis['proof_source_tree'] != expected_tree)):
            raise ValueError('global proof tree and selected data pin disagree')
        used = set()
        def load(path):
            used.add(path)
            return basis['sealed_documents'][path].encode('utf-8')
        objects = _compile(document, load)
        if used != set(basis['sealed_documents']) or objects != basis['objects']:
            raise ValueError('derived global controls disagree with sealed proofs')
        return objects
    except (ValueError, TypeError, KeyError, AttributeError) as error:
        raise ValueError(f'{INVALID}: {error}') from error


def load_committed(repository, commit, proof_tree):
    try:
        if not re.fullmatch(r'[0-9a-f]{40}', commit):
            raise ValueError('global basis requires an exact committed SHA')
        def blob(tree, path):
            return subprocess.check_output(['git', '-C', str(repository), 'show', tree + ':' + path])
        raw = blob(commit, PATH)
        document = json.loads(raw)
        if document['proof_source_tree'] != proof_tree:
            raise ValueError('selected L0 pin differs from the certified proof source tree')
        saved = {}
        def load(path):
            if path not in saved:
                saved[path] = blob(proof_tree, path).decode('utf-8')
            return saved[path].encode('utf-8')
        objects = _compile(document, load)
        result = {'commit': commit, 'path': PATH, 'sha256': hashlib.sha256(raw).hexdigest(),
                  'document': raw.decode('utf-8'), 'proof_source_tree': proof_tree,
                  'sealed_documents': saved, 'objects': objects}
        validate(result, proof_tree)
        return result
    except (ValueError, TypeError, KeyError, AttributeError, OSError, subprocess.SubprocessError) as error:
        raise ValueError(f'{INVALID}: {error}') from error
