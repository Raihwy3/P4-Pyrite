#ifndef P4_3DS_SYS_UTSNAME_H
#define P4_3DS_SYS_UTSNAME_H

#include <string.h>

struct utsname {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
};

static inline int uname(struct utsname *u)
{
    if (!u) return -1;
    strcpy(u->sysname, "Horizon3DS");
    strcpy(u->nodename, "n3ds");
    strcpy(u->release, "11.17");
    strcpy(u->version, "P4PyriteCTR");
    strcpy(u->machine, "armv6k");
    return 0;
}

#endif
