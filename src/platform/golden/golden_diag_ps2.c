/* DEBUG-ONLY diagnostic PS2 executable reader: see golden_diag_ps2.h. */
#include "golden_diag_ps2.h"
#include "p4pc/os.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", message);
    return -1;
}
static uint32_t u16(const unsigned char *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t u32(const unsigned char *p) { return u16(p) | u16(p + 2) << 16; }

int p4_golden_diag_ps2_parse(P4GoldenDiagPs2 *out, const unsigned char *elf, size_t elf_size, char *reason, size_t capacity)
{
    if (!out) return fail(reason, capacity, "no output");
    memset(out, 0, sizeof *out);
    if (!elf || elf_size < 52) return fail(reason, capacity, "not an ELF file (too short)");
    if (memcmp(elf, "\x7f" "ELF", 4) || elf[4] != 1 || elf[5] != 1) return fail(reason, capacity, "not a little-endian ELF32 file");
    if (u16(elf + 16) != 2 || u16(elf + 18) != 8) return fail(reason, capacity, "not a MIPS executable");
    uint32_t phoff = u32(elf + 28), phentsize = u16(elf + 42), phnum = u16(elf + 44);
    if (phentsize < 32 || !phnum || phoff > elf_size || (uint64_t)phnum * phentsize > elf_size - phoff)
        return fail(reason, capacity, "program header table outside the file");
    uint64_t lo = UINT64_MAX, hi = 0;
    P4GoldenDiagPs2Segment segments[P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS];
    uint32_t file_offset[P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS], file_size[P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS];
    unsigned count = 0;
    for (uint32_t i = 0; i < phnum; ++i) {
        const unsigned char *ph = elf + phoff + (size_t)i * phentsize;
        if (u32(ph) != 1) continue; /* PT_LOAD */
        uint32_t offset = u32(ph + 4), vaddr = u32(ph + 8), filesz = u32(ph + 16), memsz = u32(ph + 20);
        if (!memsz) continue;
        if (memsz < filesz || offset > elf_size || filesz > elf_size - offset)
            return fail(reason, capacity, "loadable segment outside the file or smaller than its file part");
        if (count == P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS) return fail(reason, capacity, "too many loadable segments");
        if ((uint64_t)vaddr + memsz > 0xffffffffu) return fail(reason, capacity, "loadable segment wraps the address space");
        segments[count].address = vaddr; segments[count].size = memsz;
        file_offset[count] = offset; file_size[count] = filesz;
        ++count;
        if (vaddr < lo) lo = vaddr;
        if ((uint64_t)vaddr + memsz > hi) hi = (uint64_t)vaddr + memsz;
    }
    if (!count) return fail(reason, capacity, "no loadable segment");
    if (hi - lo > P4_GOLDEN_DIAG_PS2_MAX_SPAN) return fail(reason, capacity, "loadable span is implausibly large");
    unsigned char *flat = calloc(1, (size_t)(hi - lo));
    if (!flat) return fail(reason, capacity, "out of memory");
    for (unsigned i = 0; i < count; ++i)
        memcpy(flat + (segments[i].address - (uint32_t)lo), elf + file_offset[i], file_size[i]);
    out->flat = flat; out->base = (uint32_t)lo; out->span = (uint32_t)(hi - lo);
    memcpy(out->segments, segments, count * sizeof segments[0]);
    out->segment_count = count;
    if (reason && capacity) reason[0] = 0;
    return 0;
}

int p4_golden_diag_ps2_load(P4GoldenDiagPs2 *out, const char *path, char *reason, size_t capacity)
{
    if (!out || !path || !*path) return fail(reason, capacity, "no path");
    memset(out, 0, sizeof *out);
    FILE *file = p4_os_fopen_utf8(path, "rb");
    if (!file) return fail(reason, capacity, "cannot open the file");
    unsigned char *buffer = NULL;
    size_t size = 0, cap = 1u << 20;
    for (;;) {
        unsigned char *grown = realloc(buffer, cap);
        if (!grown) { free(buffer); fclose(file); return fail(reason, capacity, "out of memory"); }
        buffer = grown;
        size_t got = fread(buffer + size, 1, cap - size, file);
        size += got;
        if (size < cap) break;
        if (cap > P4_GOLDEN_DIAG_PS2_MAX_SPAN) { free(buffer); fclose(file); return fail(reason, capacity, "file is implausibly large"); }
        cap *= 2;
    }
    fclose(file);
    int result = p4_golden_diag_ps2_parse(out, buffer, size, reason, capacity);
    free(buffer);
    return result;
}

const unsigned char *p4_golden_diag_ps2_bytes(const P4GoldenDiagPs2 *image, uint32_t address, uint32_t size)
{
    if (!image || !image->flat || !size) return NULL;
    for (unsigned i = 0; i < image->segment_count; ++i) {
        const P4GoldenDiagPs2Segment *s = &image->segments[i];
        if (address >= s->address && (uint64_t)address + size <= (uint64_t)s->address + s->size)
            return image->flat + (address - image->base);
    }
    return NULL;
}

void p4_golden_diag_ps2_free(P4GoldenDiagPs2 *image)
{
    if (!image) return;
    free(image->flat);
    memset(image, 0, sizeof *image);
}
