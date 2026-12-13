/* Owner-local framed input; outputs metadata only, never payload or pixels. */
#include "p4pc/golden_effect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
static uint32_t word(const uint8_t *p) { return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24; }
static void text(const char *s) {
    putchar('"'); for (;*s;++s) { unsigned char c=(unsigned char)*s; if (c=='"'||c=='\\') putchar('\\'); if (c>=32) putchar(c); } putchar('"');
}
static void core_graph(const P4GoldenEffect *e) {
    unsigned epls=0,parts=0,descriptors=0,clones=0,shared=0;
    for (uint32_t i=0;i<e->count;++i) {
        const P4GoldenEffectNode *n=&e->nodes[i];
        uint32_t ancestor=i;
        while (ancestor!=P4_GOLDEN_EFFECT_NONE && e->nodes[ancestor].kind!=P4_GE_AMD)
            ancestor=e->nodes[ancestor].parent;
        if (ancestor!=P4_GOLDEN_EFFECT_NONE) continue;
        if (n->kind==P4_GE_EPL) ++epls;
        else if (n->kind==P4_GE_DESCRIPTOR) ++descriptors;
        else if (n->kind==P4_GE_PART) { ++parts; if (n->flags&1) ++clones; else if (n->flags&2) ++shared; }
    }
    printf(",\"core_graph\":{\"epls\":%u,\"parts\":%u,\"descriptors\":%u,\"clones\":%u,\"shared_adjuncts\":%u}",
        epls,parts,descriptors,clones,shared);
}
int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
#endif
    if (argc==2 && !strcmp(argv[1],"--witnesses")) {
        for (unsigned w=1;w<=18;++w) {
            printf("{\"witness\":\"W%02u\",\"rendered\":false,\"refusals\":[",w);
            int comma=0;
            for (unsigned o=3;o<=6;++o) {
                const char *reason=p4_golden_effect_witness_refusal(w,o);
                if (reason) { if (comma++) putchar(','); text(reason); }
            }
            puts("]}");
        }
        return 0;
    }
    for (;;) {
        uint8_t header[8]; size_t n=fread(header,1,8,stdin);
        if (!n) break;
        if (n!=8) return 2;
        uint32_t size=word(header), format=word(header+4);
        if (size>P4_GOLDEN_EFFECT_BUDGET || format>P4_GE_PB) return 2;
        uint8_t *bytes=malloc(size?size:1);
        if (!bytes || fread(bytes,1,size,stdin)!=size) { free(bytes); return 2; }
        P4GoldenEffect e={0}; char error[256];
        if (p4_golden_effect_parse(bytes,size,(enum P4GoldenEffectFormat)format,"owner-input",&e,error,sizeof error)) {
            printf("{\"error\":"); text(error); puts("}");
        } else {
            P4GoldenEffectCounts c; p4_golden_effect_counts(&e,&c);
            printf("{\"nodes\":%u,\"beds\":%u,\"epls\":%u,\"parts\":%u,\"descriptors\":%u,\"clones\":%u,\"shared_adjuncts\":%u,\"p2as\":%u,\"tlps\":%u,\"tracks\":%u,\"amd_members\":[%u,%u,%u,%u,%u,%u],\"primitive_kinds\":[",
                   e.count,c.beds,c.epls,c.parts,c.descriptors,c.clones,c.shared_adjuncts,c.p2as,c.tlps,c.tracks,
                   c.amd_members[0],c.amd_members[1],c.amd_members[2],c.amd_members[3],c.amd_members[4],c.amd_members[5]);
            unsigned counts[34]={0};
            for (uint32_t i=0;i<e.count;++i) if (e.nodes[i].kind==P4_GE_DESCRIPTOR) ++counts[e.nodes[i].type];
            for (unsigned i=0;i<34;++i) printf("%s%u",i?",":"",counts[i]);
            printf("],\"render_ready\":false");
            core_graph(&e);
            puts("}");
        }
        p4_golden_effect_free(&e); free(bytes); fflush(stdout);
    }
    return ferror(stdin)?2:0;
}
