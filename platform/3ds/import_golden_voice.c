#include "golden_cpk_vfs.h"
#include <stdio.h>
#include <string.h>

static int write_bank(void *user, const char *path, const void *bytes, size_t size)
{
    const char *stage = user;
    char filename[4096];
    int n = snprintf(filename, sizeof filename, "%s/%s", stage, path);
    if (n < 0 || (size_t)n >= sizeof filename) return -1;
    FILE *file = fopen(filename, "wbx");
    if (!file) {
        perror(filename);
        return -1;
    }
    const size_t written = fwrite(bytes, 1, size, file);
    if (fclose(file) != 0 || written != size) {
        fprintf(stderr, "Could not write %s\n", filename);
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    return p4_golden_cpk_export_voice(argv[1], !strcmp(argv[2], "ja"), write_bank, argv[3]) != 0;
}
