#include "golden_archive_source.h"
#include "p4pc/golden_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char lower(unsigned char c)
{ return c >= 'A' && c <= 'Z' ? (unsigned char)(c + ('a' - 'A')) : c; }
static int equal_name(const uint8_t *a, const char *b)
{
    size_t n = 0;
    while (a[n] && b[n]) {
        if (lower(a[n]) != lower((unsigned char)b[n])) return 0;
        ++n;
    }
    return a[n] == 0 && b[n] == 0;
}
/* Validate the whole named pack, including padding and duplicate matches. */
static int bin_member(const uint8_t *bin, size_t size, const char *name,
    const uint8_t **payload, size_t *payload_size)
{
    size_t offset = 0, found_size = 0;
    const uint8_t *found = NULL;
    while (offset < size && bin[offset]) {
        if (size - offset < 256) return -1;
        size_t n = 0;
        while (n < 252 && bin[offset + n]) {
            if (bin[offset + n] < 0x20 || bin[offset + n] > 0x7e) return -1;
            ++n;
        }
        if (!n || n == 252) return -1;
        for (size_t j = n; j < 252; ++j) if (bin[offset + j]) return -1;
        const uint8_t *length = bin + offset + 252;
        uint32_t count = length[0] | (uint32_t)length[1] << 8 |
            (uint32_t)length[2] << 16 | (uint32_t)length[3] << 24;
        if (count > size - offset - 256) return -1;
        if (equal_name(bin + offset, name)) {
            if (found) return -1;
            found = bin + offset + 256; found_size = count;
        }
        offset += (size_t)256 + count;
        size_t padding = (64u - (offset & 63u)) & 63u;
        if (padding > size - offset) return -1;
        offset += padding;
    }
    for (; offset < size; ++offset) if (bin[offset]) return -1;
    if (!found) return 1;
    *payload = found; *payload_size = found_size;
    return 0;
}
static int bin_parent(const char *name)
{
    size_t n = strlen(name);
    return n >= 4 && name[n - 4] == '.' && lower((unsigned char)name[n - 3]) == 'b' &&
        lower((unsigned char)name[n - 2]) == 'i' && lower((unsigned char)name[n - 1]) == 'n';
}
int p4_golden_unpack_members(const char *parent, const char *const *members, size_t count,
    uint8_t **storage, const uint8_t **bytes, size_t *size, char *reason, size_t capacity)
{
    if (!storage || !bytes || !size) return -1;
    int result = -1;
    if (!parent || (count && !members) || count > 8 || (!*bytes && *size)) goto failed;
    for (size_t i = 0; i < count; ++i) {
        const char *member = members[i];
        if (!member || !*member) { result = -1; goto failed; }
        const uint8_t *child;
        size_t child_size;
        result = bin_parent(parent) ? bin_member(*bytes, *size, member, &child, &child_size) :
            p4_golden_pak2_find(*bytes, *size, member, &child, &child_size);
        if (result) goto failed;
        *bytes = child; *size = child_size;
        if (child_size >= 8 && !memcmp(child, "CRILAYLA", 8)) {
            size_t plain_size = p4_golden_crilayla_size(child, child_size);
            uint8_t *plain = plain_size ? malloc(plain_size) : NULL;
            if (!plain || p4_golden_crilayla(child, child_size, plain, plain_size)) {
                free(plain); result = -1; goto failed;
            }
            free(*storage); *storage = plain; *bytes = plain; *size = plain_size;
        }
        parent = member;
    }
    return 0;
failed:
    if (reason && capacity) snprintf(reason, capacity, "%s", result == 1 ?
        "Golden archive member absent" : "malformed Golden archive member chain");
    free(*storage); *storage = NULL; *bytes = NULL; *size = 0;
    return result;
}
