/* Golden install reader (include/p4pc/golden_source.h) on synthetic fixtures
 * only: no Golden or retail bytes. */
#include "p4pc/golden_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "golden_source:%d: %s\n", __LINE__, #x); return 1; \
} } while (0)

#include "golden_cpk_fixture.h"

static int test_utf(void)
{
    static uint8_t packet[8192];
    static const UtfCol cols[] = {{"Name", 0x0A}, {"Size", 4}};
    const char *strs[] = {"alpha", NULL, "beta", NULL};
    const uint64_t nums[] = {0, 11, 0, 22};
    P4GoldenUtf utf;
    uint64_t value;
    const char *text;
    size_t size = utf_build(packet, cols, 2, 2, strs, nums, 0x1234);
    uint32_t m = 0x655F;

    CHECK(!p4_golden_utf_open(&utf, packet, size));
    CHECK(utf.row_count == 2);
    CHECK(!p4_golden_utf_str(&utf, 1, "Name", &text) && !strcmp(text, "beta"));
    CHECK(!p4_golden_utf_u64(&utf, 0, "Size", &value) && value == 11);
    CHECK(!p4_golden_utf_u64(&utf, 1, "Const", &value) && value == 0x1234);
    CHECK(p4_golden_utf_u64(&utf, 2, "Size", &value) == -1);
    CHECK(p4_golden_utf_u64(&utf, 0, "Missing", &value) == -1);
    CHECK(p4_golden_utf_u64(&utf, 0, "Name", &value) == -1);
    /* An obfuscated packet is unmasked in place. */
    utf_build(packet, cols, 2, 2, strs, nums, 0x1234);
    for (size_t i = 0; i < size; ++i) { packet[i] ^= (uint8_t)m; m *= 0x4115; }
    CHECK(!p4_golden_utf_open(&utf, packet, size));
    CHECK(!p4_golden_utf_str(&utf, 0, "Name", &text) && !strcmp(text, "alpha"));
    /* A size word beyond the buffer is refused. */
    be32(packet + 4, 1u << 30);
    CHECK(p4_golden_utf_open(&utf, packet, size) == -1);
    return 0;
}

/* ---- CRILAYLA encoder: literals plus optional back references -------------- */

typedef struct Bits { uint8_t bytes[4096]; size_t count; unsigned used; } Bits;

static void put_bits(Bits *b, unsigned value, unsigned width)
{
    for (unsigned i = width; i-- > 0;) {
        if (!b->used) b->bytes[b->count++] = 0;
        if (value >> i & 1) b->bytes[b->count - 1] |= (uint8_t)(0x80 >> b->used);
        b->used = (b->used + 1) & 7;
    }
}

/* Encodes plain (decoded from its end) as literals, except that "copy" bytes
 * starting at plain[copy_at] (counting down) form one back reference of
 * distance 3 when copy_len > 0. Returns the stream size. */
static size_t layla_encode(uint8_t *out, const uint8_t *plain, size_t n, const uint8_t prefix[256], size_t copy_from, size_t copy_len)
{
    Bits bits;
    size_t i = n;
    memset(&bits, 0, sizeof bits);
    while (i > 0) {
        if (copy_len && i == copy_from) {
            size_t extra = copy_len - 3;
            put_bits(&bits, 1, 1);
            put_bits(&bits, 0, 13);
            /* VLE: 2, 3, 5, 8 bits; this fixture keeps extra below 3. */
            put_bits(&bits, (unsigned)extra, 2);
            i -= copy_len;
            continue;
        }
        put_bits(&bits, 0, 1);
        put_bits(&bits, plain[--i], 8);
    }
    memcpy(out, "CRILAYLA", 8);
    le32(out + 8, (uint32_t)n);
    le32(out + 12, (uint32_t)bits.count);
    for (size_t k = 0; k < bits.count; ++k) out[0x10 + bits.count - 1 - k] = bits.bytes[k];
    memcpy(out + 0x10 + bits.count, prefix, 256);
    return 0x10 + bits.count + 256;
}

static int test_crilayla(void)
{
    static uint8_t stream[8192], out[8192], prefix[256];
    static const uint8_t plain[] = "XYZABCABC";
    size_t n = sizeof plain - 1, size;

    for (int i = 0; i < 256; ++i) prefix[i] = (uint8_t)(255 - i);
    size = layla_encode(stream, plain, n, prefix, 0, 0);
    CHECK(p4_golden_crilayla_size(stream, size) == 256 + n);
    CHECK(!p4_golden_crilayla(stream, size, out, sizeof out));
    CHECK(!memcmp(out, prefix, 256) && !memcmp(out + 256, plain, n));
    /* Bytes 2..4 (counting down from i = 5) copy the three bytes after them. */
    size = layla_encode(stream, plain, n, prefix, 6, 3);
    CHECK(!p4_golden_crilayla(stream, size, out, sizeof out));
    CHECK(!memcmp(out + 256, plain, n));
    /* A too-small output, a truncated stream and a bad magic are refused. */
    CHECK(p4_golden_crilayla(stream, size, out, 256 + n - 1) == -1);
    le32(stream + 8, (uint32_t)(n + 50));
    CHECK(p4_golden_crilayla(stream, size, out, sizeof out) == -1);
    stream[0] = 'X';
    CHECK(p4_golden_crilayla_size(stream, size) == 0);
    return 0;
}

/* ---- .bin container and TBL spans ------------------------------------------ */

static size_t bin_add(uint8_t *bin, size_t at, const char *name, const void *payload, uint32_t size)
{
    memset(bin + at, 0, 256);
    strcpy((char *)bin + at, name);
    le32(bin + at + 252, size);
    memcpy(bin + at + 256, payload, size);
    return (at + 256 + size + 63) & ~(size_t)63;
}

static int test_containers(void)
{
    static uint8_t bin[4096], tbl[256];
    const uint8_t *payload;
    size_t size, at = 0;
    P4GoldenSpan spans[4];

    memset(bin, 0, sizeof bin);
    at = bin_add(bin, at, "battle/A.TBL", "aaaa", 4);
    at = bin_add(bin, at, "init/b.bin", "bbbbbb", 6);
    CHECK(!p4_golden_bin_find(bin, at, "INIT/B.BIN", &payload, &size) && size == 6 && !memcmp(payload, "bbbbbb", 6));
    CHECK(p4_golden_bin_find(bin, at, "missing", &payload, &size) == 1);
    le32(bin + 252, 1u << 20);
    CHECK(p4_golden_bin_find(bin, at, "init/b.bin", &payload, &size) == -1);

    /* PAK v2 vector from containers.md: two contiguous named records. */
    memset(bin, 0, sizeof bin);
    le32(bin, 2);
    memcpy(bin + 4, "a.ftd", 5); le32(bin + 36, 3); memcpy(bin + 40, "abc", 3);
    memcpy(bin + 43, "b.dat", 5); le32(bin + 75, 1); bin[79] = 4;
    CHECK(!p4_golden_pak2_find(bin, 80, "B.DAT", &payload, &size) && size == 1 && *payload == 4);
    CHECK(p4_golden_pak2_find(bin, 80, "absent", &payload, &size) == 1);
    CHECK(p4_golden_pak2_find(bin, 79, "a.ftd", &payload, &size) == -1);
    bin[10] = 'x';
    CHECK(p4_golden_pak2_find(bin, 80, "a.ftd", &payload, &size) == -1);

    memset(tbl, 0, sizeof tbl);
    le32(tbl, 3); memcpy(tbl + 4, "xyz", 3);
    le32(tbl + 16, 20); memset(tbl + 20, 7, 20);
    CHECK(p4_golden_tbl_spans(tbl, 48, spans, 4) == 2);
    CHECK(spans[0].size == 3 && spans[1].size == 20 && spans[1].bytes == tbl + 20);
    CHECK(p4_golden_tbl_spans(tbl, 30, spans, 4) == -1);
    return 0;
}

/* ---- CPK on disk -------------------------------------------------------------- */

static int test_cpk(void)
{
    static uint8_t file[65536], packet[8192], plain_entry[300], prefix[256];
    static const UtfCol header_cols[] = {{"TocOffset", 6}, {"ContentOffset", 6}};
    static const UtfCol toc_cols[] = {{"DirName", 0x0A}, {"FileName", 0x0A}, {"FileSize", 4}, {"ExtractSize", 4}, {"FileOffset", 6}};
    const char *toc_strs[] = {"init", "plain.bin", NULL, NULL, NULL, "", "packed.bin", NULL, NULL, NULL};
    uint64_t header_nums[2] = {0x800, 0x2000};
    uint64_t toc_nums[10];
    const char *path = "golden_source_test.cpk";
    uint8_t stream[2048];
    size_t packet_size, stream_size;
    P4GoldenCpk cpk;
    P4GoldenCpkEntry entry;
    uint8_t *bytes;
    size_t size;
    char reason[128];
    FILE *out;

    for (int i = 0; i < 300; ++i) plain_entry[i] = (uint8_t)(i * 7);
    memset(prefix, 0x5A, sizeof prefix);
    stream_size = layla_encode(stream, (const uint8_t *)"golden!", 7, prefix, 0, 0);
    memset(file, 0, sizeof file);
    packet_size = utf_build(packet, header_cols, 2, 1, NULL, header_nums, 0);
    memcpy(file, "CPK ", 4); le32(file + 8, (uint32_t)packet_size); memcpy(file + 0x10, packet, packet_size);
    /* Entries live at base(0x800) + FileOffset. */
    memset(toc_nums, 0, sizeof toc_nums);
    toc_nums[2] = 300; toc_nums[3] = 300; toc_nums[4] = 0x1800;
    toc_nums[7] = stream_size; toc_nums[8] = 256 + 7; toc_nums[9] = 0x1A00;
    packet_size = utf_build(packet, toc_cols, 5, 2, toc_strs, toc_nums, 0);
    memcpy(file + 0x800, "TOC ", 4); le32(file + 0x808, (uint32_t)packet_size); memcpy(file + 0x810, packet, packet_size);
    memcpy(file + 0x2000, plain_entry, 300);
    memcpy(file + 0x2200, stream, stream_size);
    CHECK((out = fopen(path, "wb")) != NULL);
    CHECK(fwrite(file, 1, 0x2200 + stream_size, out) == 0x2200 + stream_size);
    fclose(out);

    CHECK(!p4_golden_cpk_open(&cpk, path, reason, sizeof reason));
    CHECK(!p4_golden_cpk_find(&cpk, "INIT/plain.bin", &entry) && entry.offset == 0x2000 && entry.size == 300);
    CHECK(!p4_golden_cpk_read(&cpk, &entry, &bytes, &size, reason, sizeof reason) && size == 300 && !memcmp(bytes, plain_entry, 300));
    free(bytes);
    /* A mismatched extracted size must never expose unrecognized bytes as plain data. */
    entry.extract++;
    CHECK(p4_golden_cpk_read(&cpk, &entry, &bytes, &size, reason, sizeof reason) == -1);
    CHECK(bytes == NULL && size == 0);
    CHECK(!p4_golden_cpk_find(&cpk, "packed.bin", &entry));
    CHECK(!p4_golden_cpk_read(&cpk, &entry, &bytes, &size, reason, sizeof reason) && size == 263);
    CHECK(!memcmp(bytes, prefix, 256) && !memcmp(bytes + 256, "golden!", 7));
    free(bytes);
    CHECK(p4_golden_cpk_find(&cpk, "init/absent.bin", &entry) == 1);
    p4_golden_cpk_close(&cpk);
    remove(path);
    CHECK(p4_golden_cpk_open(&cpk, path, reason, sizeof reason) == -1);
    return 0;
}

/* ITOC low/high tables are sorted by numeric ID before aligned offsets are
 * assigned; ETOC is a separate UTF packet. All fixture bytes are synthetic. */
static int test_cpk_itoc(void)
{
    static uint8_t file[16384], packet[8192], low[8192], high[8192];
    static const UtfCol hc[] = {{"ItocOffset", 6}, {"EtocOffset", 6},
                                 {"ContentOffset", 6}, {"Align", 4}};
    static const UtfCol ic[] = {{"FilesL", 4}, {"FilesH", 4}, {"DataL", 6}, {"DataH", 6}};
    static const UtfCol dc[] = {{"ID", 4}, {"FileSize", 4}, {"ExtractSize", 4}};
    static const UtfCol ec[] = {{"LocalDir", 0x0A}};
    const uint64_t hn[] = {0x400, 0xc00, 0x1000, 16};
    const uint64_t ln[] = {3, 3, 3}, xn[] = {1, 5, 5};
    const char *es[] = {"unused"};
    uint64_t in[4];
    size_t a, b, n;
    const char *path = "golden_itoc_test.cpk";
    P4GoldenCpk cpk;
    P4GoldenCpkEntry entry;
    uint8_t *bytes;
    size_t size;
    char reason[128];
    FILE *out;
    memset(file, 0, sizeof file);
    n = utf_build(packet, hc, 4, 1, NULL, hn, 0);
    memcpy(file, "CPK ", 4); le32(file + 8, (uint32_t)n); memcpy(file + 16, packet, n);
    a = utf_build(low, dc, 3, 1, NULL, ln, 0);
    b = utf_build(high, dc, 3, 1, NULL, xn, 0);
    in[0] = 1; in[1] = 1; in[2] = a; in[3] = ((uint64_t)a << 32) | b;
    n = utf_build(packet, ic, 4, 1, NULL, in, 0);
    packet[8 + 24 + 2 * 5] = 0x5b;
    packet[8 + 24 + 3 * 5] = 0x5b;
    memcpy(packet + n, low, a); memcpy(packet + n + a, high, b);
    n += a + b; be32(packet + 4, (uint32_t)n - 8);
    memcpy(file + 0x400, "ITOC", 4); le32(file + 0x408, (uint32_t)n);
    memcpy(file + 0x410, packet, n);
    n = utf_build(packet, ec, 1, 1, es, NULL, 0);
    memcpy(file + 0xc00, "ETOC", 4); le32(file + 0xc08, (uint32_t)n);
    memcpy(file + 0xc10, packet, n);
    memcpy(file + 0x1000, "first", 5); memcpy(file + 0x1010, "xyz", 3);
    CHECK((out = fopen(path, "wb")) != NULL);
    CHECK(fwrite(file, 1, 0x1013, out) == 0x1013); fclose(out);
    CHECK(!p4_golden_cpk_open(&cpk, path, reason, sizeof reason));
    CHECK(cpk.etoc_utf.row_count == 1 && cpk.id_count == 2);
    CHECK(!p4_golden_cpk_find(&cpk, "#1", &entry) && entry.offset == 0x1000);
    CHECK(!p4_golden_cpk_find(&cpk, "#3", &entry) && entry.offset == 0x1010);
    CHECK(!p4_golden_cpk_read(&cpk, &entry, &bytes, &size, reason, sizeof reason));
    CHECK(size == 3 && !memcmp(bytes, "xyz", 3)); free(bytes);
    CHECK(p4_golden_cpk_find(&cpk, "#2", &entry) == 1);
    p4_golden_cpk_close(&cpk);
    CHECK((out = fopen(path, "r+b")) != NULL && !fseek(out, 0xc00, SEEK_SET));
    CHECK(fwrite("BAD!", 1, 4, out) == 4); fclose(out);
    CHECK(p4_golden_cpk_open(&cpk, path, reason, sizeof reason) == -1);
    remove(path);
    return 0;
}

static int test_record_tables(void)
{
    /* Synthetic vectors from containers.md; the nonzero tail is padding. */
    uint8_t ftd[64] = {18, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                       1, 0, 16, 0, 65, 66, 2, 0, 32, 0, 67, 0, 3, 0, 48, 0, 0, 0,
                       18, 0, 0, 0, 3};
    uint8_t dat[32] = {16, 0, 0, 0, 2, 0, 0, 0, 1, 0, 2, 0, 35, 1, 0, 0,
                       3, 0, 4, 0, 86, 4, 0, 0};
    P4GoldenSpan span;
    uint32_t rows;
    CHECK(!p4_golden_record_table(ftd, sizeof ftd, 0, &span, &rows));
    CHECK(rows == 3 && span.size == 18 && span.bytes == ftd + 16);
    CHECK(p4_golden_record_table(ftd, 34, 0, &span, &rows) == -1);
    ftd[8] = 1;
    CHECK(p4_golden_record_table(ftd, sizeof ftd, 0, &span, &rows) == -1);
    ftd[8] = 0;
    ftd[4] = 4;
    CHECK(p4_golden_record_table(ftd, sizeof ftd, 0, &span, &rows) == -1);
    CHECK(!p4_golden_record_table(dat, sizeof dat, 1, &span, &rows));
    CHECK(rows == 2 && span.size == 16 && span.bytes == dat + 8);
    CHECK(p4_golden_record_table(dat, 24, 1, &span, &rows) == -1);
    return 0;
}

int main(void)
{
    if (test_utf() || test_crilayla() || test_containers() || test_record_tables() || test_cpk() || test_cpk_itoc()) return 1;
    puts("golden_source: ok");
    return 0;
}
