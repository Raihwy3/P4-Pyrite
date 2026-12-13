#ifndef P4_3DS_DISC_H
#define P4_3DS_DISC_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
/* Standard stdio token for VFS indexing; reads span numbered 1 GiB parts. */
FILE *p4_3ds_disc_open(const char *path);
/* Registers the VFS-owned read-only stream before the worker starts. */
void p4_3ds_disc_bind(FILE *stream);
int p4_3ds_disc_read(FILE *stream, void *dst, size_t count, long long offset);
int p4_3ds_disc_size(FILE *stream, uint64_t *size);
void p4_3ds_disc_close(void);
#endif
