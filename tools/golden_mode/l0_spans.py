"""Admit committed whole-span L0 metadata; never read a game installation."""
import hashlib
import json
import re
import subprocess
from re_spec_debug import DEBUG_CLASS
from debug_policy import INVALID, validate_exclusion, exclusion_plan

LEDGER = 'docs/golden_mode/specs/re/l0-image-data.jsonl'
INTEGRITY = 'docs/golden_mode/specs/re/l0-image-data-integrity.json'


def _digest(value):
    return isinstance(value, str) and re.fullmatch(r'[0-9a-f]{64}', value) is not None


def _known_readers(row):
    if any(not isinstance(row.get(field, []), list) for field in ('consumers', 'source_readers')):
        raise ValueError('malformed object reader census')
    values = list(row.get('consumers', []))
    values.extend(reader.get('function') for reader in row.get('source_readers', [])
                  if isinstance(reader, dict))
    result = set()
    for value in values:
        if type(value) is int:
            if not 0 <= value <= 0xffffffff:
                raise ValueError('object reader address outside guest words')
            result.add(value)
        elif isinstance(value, str):
            match = re.fullmatch(r'(?:0x([0-9a-fA-F]{1,8})|(?:func_|FUN_)?([0-9a-fA-F]{8}))', value)
            if match:
                result.add(int(match[1] or match[2], 16))
            elif value.startswith(('0x', 'func_', 'FUN_')):
                raise ValueError('malformed numeric object reader')
    return result


def apply_rows(objects, rows, integrity, provenance, *, load=None):
    """Exact census join. OPEN candidates are deliberately not inspected."""
    expected = {o['address']: o for o in objects
                if o['source_category'].startswith('needs-source:')}
    seen = set()
    proven = total = 0
    debug_cache = {}
    domain = integrity.get('search_domain_sha256')
    if not _digest(domain):
        raise ValueError('L0 source domain seal absent')
    for line, row in enumerate(rows, 1):
        if row.get('class') not in ('OPEN-retain', 'PROVEN', 'PROVEN-layout', 'PROVEN-code', 'D10c', DEBUG_CLASS, 'DEBUG'):
            raise ValueError(f'{INVALID}: unsupported L0 decision class')
        debug = row.get('class') in (DEBUG_CLASS, 'DEBUG')
        try:
            controls = validate_exclusion(row, _known_readers(row), load, debug_cache) if debug else None
        except (ValueError, TypeError, KeyError) as error:
            raise ValueError(f'{INVALID}: {error}') from error
        address = int(row['address'], 0)
        obj = expected.get(address)
        if address in seen or obj is None:
            raise ValueError((INVALID + ': ' if debug else '') + 'duplicate or foreign L0 object')
        seen.add(address)
        if (row['size'] != obj['size'] or row['source_category'] != obj['source_category'] or
                bool(row['code_referenced']) != obj['code_referenced'] or
                row.get('search_domain_sha256') != domain or not _digest(row.get('sha256'))):
            raise ValueError((INVALID + ': ' if debug else '') + 'L0 extent/census/source-domain mismatch')
        total += obj['size']
        source = row.get('source')
        classification = row['class']
        obj['l0_class'] = classification
        if row['class'] == 'OPEN-retain':
            if source is not None:
                raise ValueError('OPEN L0 object cannot have a supplier')
            obj.update(status='pending:L0', owner='L0')
            continue
        if classification == DEBUG_CLASS:
            obj.update(status='excluded-never-executed', owner='L0', l0_source=None,
                       l0_runtime_status=row['runtime_status'],
                       required_seams=row['required_seams'],
                       l0_positive_proof=row['positive_proof'], debug_exclusion=controls)
            continue
        if classification not in ('PROVEN', 'PROVEN-layout', 'PROVEN-code', 'D10c'):
            raise ValueError('unknown L0 source classification')
        if classification != 'D10c' and not isinstance(source, dict):
            raise ValueError('admitted L0 object has no source descriptor')
        if classification != 'PROVEN' or row.get('runtime_status') == 'pending-seam':
            # Structural/code/removal proofs are not raw cache suppliers.
            # Preserve the actual obligations without pretending a converter exists.
            obj.update(status='pending:L0', owner='L0', l0_source=source,
                       required_seams=row.get('required_seams', []),
                       l0_positive_proof=row.get('positive_proof'))
            continue
        kind, path, chain = source.get('kind'), source.get('path'), source.get('chain')
        if not isinstance(chain, list) or len(chain) > 9 or any(
                not isinstance(x, str) or not x or '\x00' in x or '::' in x for x in chain):
            raise ValueError('invalid L0 parent-qualified chain')
        if kind == 'loose-file':
            if path != 'P4G.exe' or chain:
                raise ValueError('invalid L0 loose source')
        elif kind == 'archive-member':
            if path not in ('data.cpk', 'data_e.cpk') or not chain:
                raise ValueError('invalid L0 archive source')
        else:
            raise ValueError('unknown L0 source kind')
        offset, length, size = source.get('offset'), source.get('length'), source.get('container_size')
        if (any(type(x) is not int for x in (offset, length, size)) or offset < 0 or
                size <= 0 or size > 0xffffffffffffffff or length != obj['size'] or
                offset > size or length > size - offset or source.get('sha256') != row['sha256'] or
                not _digest(source.get('container_sha256')) or row.get('pointer_fixups')):
            raise ValueError('L0 whole-span extent/hash/conversion mismatch')
        obj.update(status='supplied', owner='M10', runtime_source='Steam-span:L0',
                   steam_source=source, provenance=f'{provenance}:{line}')
        proven += 1
    if seen != set(expected) or integrity.get('objects') != len(seen) or integrity.get('bytes') != total:
        raise ValueError('L0 census is incomplete or stale')
    excluded = [o for o in objects if o.get('l0_class') == DEBUG_CLASS]
    exclusion_plan(objects)
    return {'objects': len(seen), 'bytes': total, 'proven': proven,
            'classes': {name: sum(r['class'] == name for r in rows) for name in sorted({r['class'] for r in rows})},
            'proven_bytes': sum(o['size'] for o in objects if 'steam_source' in o),
            'excluded': len(excluded), 'excluded_bytes': sum(o['size'] for o in excluded),
            'pending': len(seen) - proven - len(excluded), 'search_domain_sha256': domain}


def load_committed(objects, repository, commit):
    if not re.fullmatch(r'[0-9a-f]{40}', commit):
        raise ValueError('L0 requires an exact committed specification SHA')
    def blob(path):
        return subprocess.check_output(['git', '-C', repository, 'show', commit + ':' + path])
    rows = [json.loads(line) for line in blob(LEDGER).splitlines() if line.strip()]
    integrity = json.loads(blob(INTEGRITY))
    result = apply_rows(objects, rows, integrity, commit + ':' + LEDGER, load=blob)
    result['commit'] = commit
    return result


def build_spans(objects, *, guest_targets):
    """Pack qualified source intervals; native banks need no synthetic targets."""
    exclusion_plan(objects)
    selected = [o for o in objects if 'steam_source' in o]
    domains = {}
    for obj in selected:
        s = obj['steam_source']
        key = s['path'] + ''.join('::' + x for x in s['chain'])
        domain = (s['kind'], s['path'], tuple(s['chain']), s['container_size'], s['container_sha256'])
        if key in domains and domains[key] != domain:
            raise ValueError('conflicting Steam offset-domain identities')
        domains[key] = domain
    names = sorted(domains)
    indices = {name: i for i, name in enumerate(names)}
    payloads = set()
    target_keys = []
    for obj in selected:
        s = obj['steam_source']
        name = s['path'] + ''.join('::' + x for x in s['chain'])
        key = (indices[name], s['offset'], s['length'], s['sha256'])
        payloads.add(key)
        if guest_targets:
            target_keys.append((obj['address'], obj['size'], key))
    payloads = sorted(payloads)
    payload_indices = {key: i for i, key in enumerate(payloads)}
    targets = [(a, n, payload_indices[key]) for a, n, key in target_keys]
    plan_hash = hashlib.sha256(json.dumps([[(n, domains[n]) for n in names], payloads, targets],
                                        separators=(',', ':')).encode()).hexdigest()
    return dict(names=names, domains=domains, indices=indices, payloads=payloads,
                payload_indices=payload_indices, targets=targets, sha256=plan_hash)


def emit_spans(plan, *, prefix, identity_prefix):
    """Emit the shared opaque-file reader plan, without embedding source bytes."""
    names, domains, payloads, targets = (plan[key] for key in ('names', 'domains', 'payloads', 'targets'))
    stem = prefix + '_span'
    lines = []
    q = json.dumps
    for i, name in enumerate(names):
        chain = domains[name][2]
        if chain:
            lines.append(f'static const char *const {stem}_chain_{i}[] = {{' +
                         ','.join(q(x) for x in chain) + '};')
    if names:
        lines.append(f'static const P4GoldenImageSpanSource {stem}_sources[] = {{')
        for i, name in enumerate(names):
            kind, path, chain, size, digest = domains[name]
            enum = 'P4_GOLDEN_IMAGE_LOOSE_FILE' if kind == 'loose-file' else 'P4_GOLDEN_IMAGE_ARCHIVE_MEMBER'
            chain_name = f'{stem}_chain_{i}' if chain else 'NULL'
            lines.append(f' {{{enum},{q(path)},{chain_name},{len(chain)},UINT64_C({size}),{q(digest)}}},')
        lines.append('};')
        lines.append(f'static const P4GoldenCacheIdentityEntry {stem}_identity_sources[] = {{')
        lines.extend(f' {{{q(name)},{q(domains[name][4])}}},' for name in names)
        lines.append('};')
        lines.append(f'static const P4GoldenImageSpanPayload {stem}_payloads[] = {{')
        packed = 0
        for source, offset, size, digest in payloads:
            lines.append(f' {{{source},UINT64_C({offset}),{size},{packed},{q(digest)}}},')
            packed += size
        lines.append('};')
        if targets:
            lines.append(f'static const P4GoldenImageSpanTarget {stem}_targets[] = {{')
            lines.extend(f' {{0x{address:08x}u,{size}u,{index}}},' for address, size, index in targets)
            lines.append('};')
    else:
        packed = 0
    lines.extend([f'static const P4GoldenCacheIdentityEntry {stem}_versions[] = {{',
                  f' {{{q(identity_prefix + "-plan")},{q(plan["sha256"])}}},',
                  f' {{{q(identity_prefix + "-schema")},"1"}}', '};',
                  f'static const P4GoldenCacheIdentity {stem}_identity = {{',
                  f' {stem + "_identity_sources" if names else "NULL"},{len(names)},{stem}_versions,2', '};',
                  f'static const P4GoldenImageSpanPlan golden_{stem}_plan = {{',
                  f' {stem + "_sources" if names else "NULL"},{len(names)},',
                  f' {stem + "_payloads" if names else "NULL"},{len(payloads)},{packed},',
                  f' {stem + "_targets" if targets else "NULL"},{len(targets)},&{stem}_identity', '};'])
    return '\n'.join(lines) + '\n'
