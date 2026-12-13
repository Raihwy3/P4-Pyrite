#ifndef P4PC_NAME_ENTRY_DEFAULT_H
#define P4PC_NAME_ENTRY_DEFAULT_H

/* US name-entry grid encoding from SLUS_217.82's row table. */
static const unsigned char p4_default_first_name[] = "\x80\xB9\x80\xD5";
static const unsigned char p4_default_last_name[] =
    "\x80\xAE\x80\xC1\x80\xD2\x80\xD5\x80\xCB\x80\xC1\x80\xCD\x80\xC9";

static inline int p4_name_entry_empty(const unsigned char *name, const unsigned char *pad)
{
    unsigned i;
    for (i = 0; i < 16 && name[i]; i += 2) {
        if (name[i] != pad[0] || name[i + 1] != pad[1]) return 0;
    }
    return 1;
}

static inline void p4_name_entry_fill_defaults(unsigned char *first, unsigned char *last,
                                               const unsigned char *pad)
{
    if (p4_name_entry_empty(first, pad)) {
        __builtin_memcpy(first, p4_default_first_name, sizeof p4_default_first_name - 1);
    }
    if (p4_name_entry_empty(last, pad)) {
        __builtin_memcpy(last, p4_default_last_name, sizeof p4_default_last_name - 1);
    }
}

#endif
