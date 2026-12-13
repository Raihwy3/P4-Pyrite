"""Install the P4PyriteCTR glyph changes into a font read from the user's disc."""
from collections import Counter
import hashlib
import heapq
from itertools import chain, count
import json
import struct

CELL = 32
GLYPH_BYTES = CELL * CELL // 2
GLYPH_COUNT = 504
RETAIL_SHA256 = "2a3121f555518968ff68a3ade967fca6a47462bfcc242eb892aab9d77813be35"


def read_glyphs(data, compression):
    header, tree_size, size, _, glyph_size, entries, index_size, total = struct.unpack_from(
        "<8I", data, compression
    )
    if (header != 32 or tree_size % 6 or glyph_size != GLYPH_BYTES or
            entries != GLYPH_COUNT + 1 or index_size != entries * 4 or
            total != GLYPH_COUNT * GLYPH_BYTES):
        raise ValueError("Unexpected retail font compression layout")
    tree_start = compression + header
    offsets_start = tree_start + tree_size
    tree = list(struct.iter_unpack("<3H", data[tree_start:offsets_start]))
    offsets = struct.unpack_from(f"<{entries}I", data, offsets_start)
    stream = data[offsets_start + index_size:][:size]
    glyphs = []
    for start, end in zip(offsets, offsets[1:]):
        node, glyph = 0, bytearray()
        for bit in range(start, end):
            branch = (stream[bit // 8] >> (bit % 8)) & 1
            node = tree[node][1 + branch]
            if tree[node][1] == 0:
                glyph.append(tree[node][2])
                node = 0
        if node or len(glyph) != GLYPH_BYTES:
            raise ValueError("Unexpected retail glyph length")
        glyphs.append(glyph)
    return glyphs


def compress(glyphs):
    sequence = count()
    frequency = Counter(chain.from_iterable(glyphs))
    heap = [(weight, next(sequence), symbol) for symbol, weight in sorted(frequency.items())]
    heapq.heapify(heap)
    while len(heap) > 1:
        left, right = heapq.heappop(heap), heapq.heappop(heap)
        heapq.heappush(heap, (left[0] + right[0], next(sequence), (left[2], right[2])))
    records, codes = [], {}

    def add(tree, code=0, depth=0):
        index = len(records)
        records.append(None)
        if isinstance(tree, int):
            records[index] = (0, 0, tree)
            codes[tree] = (code, depth)
        else:
            left = add(tree[0], code, depth + 1)
            right = add(tree[1], code | (1 << depth), depth + 1)
            records[index] = (0, left, right)
        return index

    add(heap[0][2])
    bits = bytearray()
    pending = used = total = 0
    positions = [0]
    for glyph in glyphs:
        for symbol in glyph:
            word, width = codes[symbol]
            pending |= word << used
            used += width
            total += width
            while used >= 8:
                bits.append(pending & 255)
                pending >>= 8
                used -= 8
        positions.append(total)
    if used:
        bits.append(pending)
    tree = b"".join(struct.pack("<3H", *record) for record in records)
    locations = struct.pack(f"<{len(positions)}I", *positions)
    return struct.pack("<8I", 32, len(tree), len(bits), total, GLYPH_BYTES,
                       len(positions), len(locations), GLYPH_COUNT * GLYPH_BYTES) + tree + locations + bits


def apply_font_changes(retail, payload):
    if hashlib.sha256(retail).hexdigest() != RETAIL_SHA256:
        raise ValueError("FONT0.FNT does not match the supported USA retail font")
    metrics_size = struct.unpack_from("<I", retail, 96)[0]
    auxiliary_at = 100 + metrics_size
    auxiliary_size = struct.unpack_from("<I", retail, auxiliary_at)[0]
    compression = auxiliary_at + 4 + auxiliary_size + GLYPH_COUNT * 4
    glyphs = read_glyphs(retail, compression)
    prefix = bytearray(retail[:compression])
    changes = json.loads(payload.read_text(encoding="utf-8"))
    seen = set()
    for index, left, right, rows in changes:
        if index in seen or not 0 <= index <= 94:
            raise ValueError("Invalid replacement glyph index")
        seen.add(index)
        struct.pack_into("<bb", prefix, 100 + 2 * index, left, right)
        if rows is None and index == 0:
            continue
        if index == 0 or len(rows) != CELL or any(len(row) != CELL for row in rows):
            raise ValueError("Invalid replacement glyph dimensions")
        cells = [int(value, 16) for row in rows for value in row]
        glyphs[index] = bytes(cells[i] | cells[i + 1] << 4 for i in range(0, len(cells), 2))
    if seen != set(range(95)):
        raise ValueError("Incomplete font replacement")
    body = compress(glyphs)
    struct.pack_into("<I", prefix, 4, len(prefix) + len(body) - metrics_size - 7)
    return bytes(prefix) + body
