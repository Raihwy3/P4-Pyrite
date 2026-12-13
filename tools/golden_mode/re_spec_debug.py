"""Shared L0/L1 debug proofs; no game execution or direct filesystem I/O.

A checked document is still an RE argument requiring source review. Completeness
claims must carry pinned evidence, not just a debug label or a failed search.
"""
import hashlib
import json
import re

DEBUG_CLASS = 'DEBUG-UNREACHABLE'
DEBUG_RUNTIME_STATUS = 'excluded-never-executed'
COVERAGE_KINDS = ('direct_calls', 'raw_function_pointers',
                  'formed_function_pointers', 'indirect_dispatch', 'branch_entries')
EDGE_KINDS = ('direct-call', 'function-pointer', 'dispatch', 'registration')
SEQUENCE_REQUEST_API = 0x1029a0
SEQUENCE_REQUEST_CALLS = 34
LAUNCHER_ROOTED_DEBUG_IDS = frozenset((2, 4, 14))
# Main's narrow extension is tied to these complete sealed owner graphs.
STATIC_DESCRIPTOR_EXTENSION_PROOFS = {
    17: ('docs/golden_mode/specs/re/l0-c02-yaji-debug-unreachable-proof.json',
         '3fb236e1d3c65f31d1f7a0915fbc81698574e90a741cd5676dde92c10b7d0cc3'),
    18: ('docs/golden_mode/specs/re/l0-c02-nowatari-debug-unreachable-proof.json',
         'e50c62aff3ebe2c85513a0bb38c30a05c7e12ec49caa9b45a431e2325b006815'),
    21: ('docs/golden_mode/specs/re/l0-c02-sample-debug-unreachable-proof.json',
         '4888beb23978764a93988b4df66dc6b5e1ff396bfe9fa128956dfa5394966cae'),
}
STATIC_DESCRIPTOR_EXTENSION_CENSUS = {
    'path': 'docs/golden_mode/specs/re/l0-c02-sequence-dispatch-census.json',
    'sha256': '5a6d2c0d47ab5e670125ec1121b8e6caf84726180082e15d698aca680f84d136',
}
UNREQUESTED_DEBUG_IDS = LAUNCHER_ROOTED_DEBUG_IDS | frozenset(STATIC_DESCRIPTOR_EXTENSION_PROOFS)


def _address(value):
    if not isinstance(value, str) or not re.fullmatch(r'0x[0-9a-fA-F]{1,8}', value):
        raise ValueError('debug proof requires a PS2 hexadecimal address')
    return int(value, 16)


def _evidence(value):
    if (not isinstance(value, dict)
            or not isinstance(value.get('source'), str) or not value['source'].strip()
            or not isinstance(value.get('detail'), str) or not value['detail'].strip()
            or not isinstance(value.get('sha256'), str)
            or not re.fullmatch(r'[0-9a-f]{64}', value['sha256'])):
        raise ValueError('debug proof requires source/hash/detail evidence')


def _coverage(value):
    if not isinstance(value, dict):
        raise ValueError('debug caller coverage is missing')
    for kind in COVERAGE_KINDS:
        item = value.get(kind)
        if not isinstance(item, dict) or item.get('complete') is not True:
            raise ValueError('incomplete debug caller coverage: '+kind)
        _evidence(item.get('evidence'))


def validate_debug_exclusion(record):
    """Require explicit exclusion, never-execution, and no admitted supplier."""
    if not isinstance(record, dict):
        raise ValueError('debug exclusion record must be an object')
    if any(record.get(key) is not None for key in ('source', 'golden', 'binding')):
        raise ValueError('DEBUG-UNREACHABLE cannot expose a runtime supplier')
    if record.get('runtime_status') != DEBUG_RUNTIME_STATUS:
        raise ValueError('DEBUG-UNREACHABLE must be excluded-never-executed')
    seams = record.get('required_seams')
    if not isinstance(seams, list) or not any(
            isinstance(seam, dict) and seam.get('kind') == 'exclude-from-golden'
            and seam.get('execution') == 'never' for seam in seams):
        raise ValueError('debug exclusion requires the explicit never-execution seam')


def _request_census(census, excluded_ids):
    if (not isinstance(census, dict) or census.get('complete') is not True
            or _address(census.get('api')) != SEQUENCE_REQUEST_API
            or census.get('call_site_count') != SEQUENCE_REQUEST_CALLS):
        raise ValueError('dispatch guard requires the complete 34-call request census')
    _coverage(census.get('coverage'))
    _evidence(census.get('evidence'))
    calls = census.get('calls')
    if not isinstance(calls, list) or len(calls) != SEQUENCE_REQUEST_CALLS:
        raise ValueError('dispatch request call-site count mismatch')
    sites = set()
    for call in calls:
        if not isinstance(call, dict):
            raise ValueError('invalid dispatch request call site')
        site = _address(call.get('site'))
        if site in sites:
            raise ValueError('duplicate dispatch request call site')
        sites.add(site)
        _evidence(call.get('evidence'))
        if call.get('dominance_checked') is not True:
            raise ValueError('request ID reaching definitions are not dominance-checked')
        _evidence(call.get('dominance_evidence'))
        values = call.get('values')
        if (not isinstance(values, list) or not values
                or any(type(value) is not int or not 0 <= value <= 0xffffffff
                       for value in values) or len(set(values)) != len(values)):
            raise ValueError('request ID requires a complete nonempty integer value set')
        if call.get('id_source') == 'immediate':
            if len(values) != 1:
                raise ValueError('immediate request ID must have one value')
        elif call.get('id_source') == 'value-set':
            if call.get('value_set_complete') is not True:
                raise ValueError('computed request ID is unresolved')
            _evidence(call.get('value_set_evidence'))
        else:
            raise ValueError('request ID is not immediate or a proved value set')
        if excluded_ids.intersection(values):
            raise ValueError('retail request reaches a guarded debug descriptor')


def _static_descriptor(guard):
    array = guard.get('descriptor_array')
    if (not isinstance(array, dict) or array.get('static') is not True
            or array.get('shared') is not True or array.get('complete') is not True
            or type(array.get('descriptor_count')) is not int or array['descriptor_count'] <= 0
            or array['descriptor_count'] <= guard['descriptor_id']
            or _address(array.get('table_base')) != _address(guard['table_base'])
            or array.get('size') != array['descriptor_count'] * guard['descriptor_stride']
            or array.get('direct_slot_references') != []
            or array.get('direct_callback_references') != []
            or array.get('other_selectors') != []):
        raise ValueError('unselected static descriptor has unresolved readers or direct references')
    _evidence(array.get('evidence'))
    _evidence(array.get('absence_evidence'))
    _coverage(array.get('coverage'))
    readers = array.get('readers')
    if not isinstance(readers, list) or not readers:
        raise ValueError('static descriptor needs every array reader and index provenance')
    sites = set()
    for reader in readers:
        if not isinstance(reader, dict):
            raise ValueError('invalid descriptor-array reader')
        _address(reader.get('function'))
        site = _address(reader.get('site'))
        if site in sites:
            raise ValueError('duplicate descriptor-array reader')
        sites.add(site)
        values = reader.get('index_values')
        if (reader.get('index_complete') is not True or not isinstance(values, list)
                or not values or any(type(value) is not int
                                     or not 0 <= value < array['descriptor_count'] for value in values)
                or len(set(values)) != len(values)):
            raise ValueError('descriptor reader has an unresolved index provenance')
        _evidence(reader.get('evidence'))
        _evidence(reader.get('index_evidence'))
        if UNREQUESTED_DEBUG_IDS.intersection(values):
            raise ValueError('descriptor-array reader can select a debug ID')


def _dispatch_guard(node, nodes, incoming, launcher):
    guard = node.get('dispatch_guard')
    if (not isinstance(guard, dict) or guard.get('kind') != 'dispatch-id-guard'
            or type(guard.get('descriptor_id')) is not int):
        raise ValueError('invalid approved dispatch-id-guard')
    variant = guard.get('variant', 'launcher-rooted')
    approved = (UNREQUESTED_DEBUG_IDS if variant == 'unselected-static-descriptor'
                else LAUNCHER_ROOTED_DEBUG_IDS)
    if guard['descriptor_id'] not in approved:
        raise ValueError('invalid approved dispatch-id-guard')
    descriptor = _address(node['address'])
    stride = guard.get('descriptor_stride')
    if (type(stride) is not int or stride <= 0 or stride % 4
            or descriptor != _address(guard.get('table_base')) + stride * guard['descriptor_id']):
        raise ValueError('dispatch descriptor address/index/stride mismatch')
    _request_census(guard.get('request_census'), approved)
    if variant == 'unselected-static-descriptor':
        _static_descriptor(guard)
    elif variant == 'launcher-rooted':
        registration = guard.get('registration')
        if (launcher is None or not isinstance(registration, dict)
                or registration.get('launcher_only') is not True):
            raise ValueError('debug descriptor registration is not launcher-rooted')
        _evidence(registration.get('evidence'))
        registered_nodes = _graph(registration.get('caller_closure'), launcher, allow_dispatch=False)
        if _address(registration.get('entry')) not in registered_nodes:
            raise ValueError('registration entry is outside the complete launcher closure')
    else:
        raise ValueError('unknown debug dispatch proof variant')
    state = guard.get('state_ownership')
    if (not isinstance(state, dict) or state.get('complete') is not True
            or state.get('location') != 'gp+b1a8' or state.get('other_owners') != []):
        raise ValueError('dispatch state ownership is incomplete')
    _evidence(state.get('evidence'))
    owners = state.get('owners')
    if not isinstance(owners, dict) or set(owners) != {'create', 'request', 'update', 'destroy'}:
        raise ValueError('dispatch state needs create/request/update/destroy ownership')
    for records in owners.values():
        if not isinstance(records, list) or not records:
            raise ValueError('empty dispatch state owner domain')
        for record in records:
            if not isinstance(record, dict):
                raise ValueError('invalid dispatch state owner')
            _address(record.get('function'))
            _evidence(record.get('evidence'))
    if guard.get('slots_complete') is not True:
        raise ValueError('debug callback-slot census is incomplete')
    _evidence(guard.get('callback_census'))
    slots = guard.get('callback_slots')
    if not isinstance(slots, list) or not slots:
        raise ValueError('debug dispatch needs actual table slots')
    seen_slots, callbacks = set(), set()
    for slot in slots:
        if not isinstance(slot, dict):
            raise ValueError('invalid debug callback slot')
        site, target = _address(slot.get('slot')), _address(slot.get('callback'))
        if (site in seen_slots or site % 4 or not descriptor <= site < descriptor + stride
                or target not in nodes or nodes[target].get('entry_kind') == 'dispatch-id-guard'):
            raise ValueError('invalid or duplicate debug callback slot')
        seen_slots.add(site)
        callbacks.add(target)
        _evidence(slot.get('evidence'))
        expected = (descriptor, site, 'dispatch')
        if expected not in incoming[target]:
            raise ValueError('missing actual descriptor-to-callback dispatch edge')
    allowed = {(descriptor, _address(slot['slot']), 'dispatch') for slot in slots}
    for target in callbacks:
        if any(edge not in allowed for edge in incoming[target]):
            raise ValueError('debug callback has a non-descriptor caller or entry')


def _graph(closure, launcher, allow_dispatch=True):
    if (not isinstance(closure, dict) or closure.get('complete') is not True
            or closure.get('retail_edges') != [] or closure.get('unresolved_edges') != []):
        raise ValueError('debug caller closure has retail/unresolved edges or is incomplete')
    _evidence(closure.get('retail_edge_evidence'))
    records = closure.get('nodes')
    if not isinstance(records, list) or not records:
        raise ValueError('debug caller closure has no nodes')
    nodes = {}
    for node in records:
        if not isinstance(node, dict):
            raise ValueError('invalid debug caller node')
        address = _address(node.get('address'))
        if address in nodes:
            raise ValueError('duplicate debug caller node')
        nodes[address] = node
    root = _address(closure['root']) if 'root' in closure else launcher
    if root not in nodes:
        raise ValueError('debug caller closure has no launcher/context root')
    incoming, outgoing = {}, {address: set() for address in nodes}
    for address, node in nodes.items():
        kind = node.get('entry_kind')
        is_guard = kind == 'dispatch-id-guard'
        if is_guard and not allow_dispatch:
            raise ValueError('descriptor registration must have a function-only caller closure')
        if address == root:
            if not is_guard and (address != launcher or kind != 'ps2-debug-launcher'):
                raise ValueError('debug closure root is not the PS2 debug launcher')
        elif kind not in ('internal', 'dispatch-id-guard'):
            raise ValueError('debug closure has a non-launcher root or retail node')
        _coverage(node.get('coverage'))
        edges = node.get('incoming')
        if not isinstance(edges, list) or (address == root and edges) or (address != root and not edges):
            raise ValueError('launcher must be the sole resolved caller root')
        incoming[address] = set()
        for edge in edges:
            if not isinstance(edge, dict) or edge.get('kind') not in EDGE_KINDS:
                raise ValueError('invalid debug incoming edge')
            caller, site = _address(edge.get('caller')), _address(edge.get('site'))
            if caller not in nodes:
                raise ValueError('debug closure has an unresolved external caller')
            if edge['kind'] == 'dispatch' and nodes[caller].get('entry_kind') != 'dispatch-id-guard':
                raise ValueError('table dispatch requires a proven dispatch-id-guard context')
            if edge['kind'] == 'registration' and not is_guard:
                raise ValueError('registration edges must target a descriptor context')
            _evidence(edge.get('evidence'))
            identity = (caller, site, edge['kind'])
            if identity in incoming[address]:
                raise ValueError('duplicate debug incoming edge')
            incoming[address].add(identity)
            outgoing[caller].add(address)
    reached, pending = set(), [root]
    while pending:
        address = pending.pop()
        if address not in reached:
            reached.add(address)
            pending.extend(outgoing[address] - reached)
    if reached != nodes.keys():
        raise ValueError('debug closure contains a disconnected caller cycle or root')
    for node in nodes.values():
        if node['entry_kind'] == 'dispatch-id-guard':
            _dispatch_guard(node, nodes, incoming, launcher)
    return nodes


def validate_debug_unreachable(proof, address, size):
    """Validate complete launcher/approved guarded exclusion; return one admission."""
    if (not isinstance(proof, dict) or type(proof.get('schema')) is not int
            or proof['schema'] != 1 or proof.get('kind') != 'debug-unreachable'):
        raise ValueError('DEBUG-UNREACHABLE requires a schema-1 debug-unreachable proof')
    sources = proof.get('sources')
    if not isinstance(sources, list) or not sources:
        raise ValueError('debug proof has no pinned sources')
    for source in sources:
        _evidence(source)
    launcher = _address(proof['launcher_entry']) if 'launcher_entry' in proof else None
    nodes = _graph(proof.get('caller_closure'), launcher)
    admissions = proof.get('admissions')
    if not isinstance(admissions, list) or not admissions:
        raise ValueError('debug proof has no admissions')
    if type(size) is not int or size <= 0:
        raise ValueError('debug row requires its complete positive extent')
    wanted, matches, seen = (_address(address), size), [], set()
    for admission in admissions:
        if not isinstance(admission, dict) or admission.get('class') != DEBUG_CLASS:
            raise ValueError('debug proof admission class mismatch')
        extent = admission.get('size')
        if type(extent) is not int or extent <= 0:
            raise ValueError('debug admission requires its complete positive extent')
        identity = (_address(admission.get('address')), extent)
        if identity[0] in seen:
            raise ValueError('duplicate debug admission address')
        seen.add(identity[0])
        validate_debug_exclusion(admission)
        _evidence(admission.get('reader_census'))
        readers = admission.get('readers')
        if not isinstance(readers, list) or not readers:
            raise ValueError('debug admission lacks a complete object-reader census')
        reader_ids = [_address(reader) for reader in readers]
        if len(set(reader_ids)) != len(reader_ids) or not set(reader_ids) <= nodes.keys():
            raise ValueError('debug object has an unresolved or duplicated reader')
        if any(nodes[reader]['entry_kind'] == 'dispatch-id-guard' for reader in reader_ids):
            raise ValueError('a descriptor context is not an object-reader function')
        if identity == wanted:
            matches.append(admission)
    if len(matches) != 1:
        raise ValueError('debug proof lacks one complete matching address/extent admission')
    return matches[0]


def _load_json(reference, load, cache, expected_kind='debug-unreachable'):
    if (not isinstance(reference, dict)
            or expected_kind is not None and reference.get('kind') != expected_kind):
        raise ValueError('debug proof requires kind/path/sha256 reference')
    prefix = 'docs/golden_mode/specs/re/'
    path = reference.get('path', '')
    if (not isinstance(path, str) or not path.startswith(prefix)
            or not path.endswith('.json') or '/' in path[len(prefix):] or '\\' in path
            or path[len(prefix):] in ('.json', '..json')):
        raise ValueError('debug proof must be a committed RE JSON specification')
    key = ('debug-json', path)
    if key not in cache:
        blob = load(path)
        cache[key] = (hashlib.sha256(blob).hexdigest(), json.loads(blob))
    digest, document = cache[key]
    if digest != reference.get('sha256'):
        raise ValueError('debug proof hash mismatch: '+path)
    return document


def _check_extension_reference(document, reference, load, cache):
    closure = document.get('caller_closure')
    if not isinstance(closure, dict) or not isinstance(closure.get('nodes'), list):
        return  # The complete structural validator rejects malformed graphs.
    for node in closure['nodes']:
        guard = node.get('dispatch_guard') if isinstance(node, dict) else None
        if not isinstance(guard, dict) or type(guard.get('descriptor_id')) is not int:
            continue
        approved = STATIC_DESCRIPTOR_EXTENSION_PROOFS.get(guard['descriptor_id'])
        if approved is None:
            continue
        if (guard.get('variant') != 'unselected-static-descriptor'
                or (reference['path'], reference['sha256']) != approved):
            raise ValueError('extended static descriptor requires its exact sealed owner graph')
        sources = document.get('sources')
        if not isinstance(sources, list) or not any(
                isinstance(source, dict)
                and source.get('source') == STATIC_DESCRIPTOR_EXTENSION_CENSUS['path']
                and source.get('sha256') == STATIC_DESCRIPTOR_EXTENSION_CENSUS['sha256']
                for source in sources):
            raise ValueError('extended static descriptor lacks its sealed complete census')
        _load_json(STATIC_DESCRIPTOR_EXTENSION_CENSUS, load, cache, expected_kind=None)


def load_debug_proof(reference, load, cache=None):
    """Use the caller's committed-blob loader; reuse one pinned complete graph.

    A row-local proof may carry caller_closure_ref instead of copying a graph.
    The reference is exactly one level, hash checked, and cannot be overridden.
    Its own admissions/reader census remain local to that row owner's proof.
    """
    if cache is None:
        cache = {}
    document = _load_json(reference, load, cache)
    if not isinstance(document, dict):
        raise ValueError('debug proof document must be an object')
    if 'caller_closure_ref' not in document:
        _check_extension_reference(document, reference, load, cache)
        return document
    if 'caller_closure' in document or 'launcher_entry' in document:
        raise ValueError('shared debug closure cannot be overridden')
    parent = _load_json(document['caller_closure_ref'], load, cache)
    if (not isinstance(parent, dict) or parent.get('schema') != 1
            or parent.get('kind') != 'debug-unreachable' or 'caller_closure_ref' in parent
            or 'caller_closure' not in parent):
        raise ValueError('shared debug graph must be one complete nonrecursive proof')
    if not isinstance(document.get('sources'), list) or not isinstance(parent.get('sources'), list):
        raise ValueError('shared debug proof and admission both need pinned sources')
    resolved = dict(document)
    resolved['caller_closure'] = parent['caller_closure']
    if 'launcher_entry' in parent:
        resolved['launcher_entry'] = parent['launcher_entry']
    resolved['sources'] = parent['sources'] + document['sources']
    _check_extension_reference(resolved, document['caller_closure_ref'], load, cache)
    return resolved
