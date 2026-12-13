#include "p4pc/golden_image_spans.h"
#include "p4pc/golden_composed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int supplies(const P4GoldenComposedObject *object, void *context, const unsigned char **bytes)
{
    *bytes = p4_golden_image_spans_bytes(context, object->address, object->size);
    return *bytes ? 0 : -1;
}
int main(int argc, char **argv)
{
    assert(argc == 10);
    const char *mode = argv[1];
    int native = !strncmp(mode, "native", 6);
    const char *scenario = native && mode[6] == '-' ? mode + 7 : mode;
    int read_only = !strncmp(scenario, "read-only", 9);
    if (read_only && scenario[9] == '-') scenario += 10;
    const char *chain[] = {"root.bin", "folder/names.dat"};
    P4GoldenImageSpanSource sources[] = {
        {P4_GOLDEN_IMAGE_LOOSE_FILE, "P4G.exe", NULL, 0, 131089, argv[5]},
        {P4_GOLDEN_IMAGE_ARCHIVE_MEMBER, "data_e.cpk", chain, 2, 25, argv[6]}
    };
    P4GoldenImageSpanPayload payloads[] = {
        {0,3,4,0,argv[7]}, {0,65530,20,4,argv[8]}, {1,7,12,24,argv[9]}
    };
    P4GoldenImageSpanTarget targets[] = {
        {0x0052da00u,4,0}, {0x0052da20u,20,1}, {0x0052da40u,12,2}
    };
    const P4GoldenCacheIdentityEntry input[] = {
        {"P4G.exe",argv[5]}, {"data_e.cpk::root.bin::folder/names.dat",argv[6]}
    };
    const P4GoldenCacheIdentityEntry versions[] = {{"synthetic-image-plan","1"}};
    const P4GoldenCacheIdentity identity = {input,2,versions,1};
    P4GoldenImageSpanPlan plan = {sources,2,payloads,3,36,targets,3,&identity};
    const P4GoldenCachePaths paths = {argv[3],argv[2],argv[4],NULL};
    P4GoldenImageSpanCache cache = {0};
    char reason[256] = {0};
    if (native) { plan.targets = NULL; plan.target_count = 0; }
    assert(p4_golden_image_spans_contains(&plan,0x0052da00u,4) == !native);
    assert(!p4_golden_image_spans_contains(&plan,0x0052da00u,3));
    assert(!p4_golden_image_spans_bytes(&cache,0x0052da00u,4));
    assert(!p4_golden_image_spans_payload(&cache,0,4));
    int expect_failure = !strcmp(scenario,"bad-domain") || !strcmp(scenario,"bad-archive") ||
        !strcmp(scenario,"missing") || !strcmp(scenario,"bad-span") ||
        !strcmp(scenario,"bad-range") || !strcmp(scenario,"bad-partial");
    if (!strcmp(scenario,"bad-span")) payloads[0].sha256 = argv[8];
    if (!strcmp(scenario,"bad-range")) payloads[0].offset = sources[0].size;
    if (!strcmp(scenario,"bad-partial")) targets[0].size = 3;
    int result = read_only ?
        p4_golden_image_spans_read(&cache,&plan,paths.install,reason,sizeof reason) :
        p4_golden_image_spans_open(&cache,&plan,&paths,reason,sizeof reason);
    if (expect_failure) {
        assert(result == -1 && reason[0]);
        assert(!cache.plan && !cache.table.data);
        printf("Golden Steam-span refused %s: %s\n",mode,reason);
        return 0;
    }
    if (result) fprintf(stderr,"Golden Steam-span %s failed: %s\n",mode,reason);
    assert(!result);
    for (size_t i=0;i<2;++i) {
        const unsigned char *bytes = p4_golden_image_spans_payload(&cache,i,payloads[i].size);
        assert(bytes);
        for (size_t j=0;j<targets[i].size;++j)
            assert(bytes[j] == (unsigned char)((payloads[i].offset+j)*17+3));
    }
    assert(!memcmp(p4_golden_image_spans_payload(&cache,2,12),"golden-span",12));
    assert(!p4_golden_image_spans_payload(&cache,3,4));
    assert(!p4_golden_image_spans_payload(&cache,0,3));
    assert(!p4_golden_image_spans_payload(&cache,0,0));
    if (native) {
        assert(!p4_golden_image_spans_bytes(&cache,targets[0].address,targets[0].size));
    } else {
        const P4GoldenComposedObject objects[] = {
            {"synthetic-Steam-scalar",targets[0].address,4,P4_COMPOSED_MISSING,NULL,1,"Steam:L0"},
            {"synthetic-Steam-cross-block",targets[1].address,20,P4_COMPOSED_MISSING,NULL,1,"Steam:L0"},
            {"synthetic-Steam-nested-string",targets[2].address,12,P4_COMPOSED_MISSING,NULL,1,"Steam:L0"}
        };
        unsigned char arena[128];
        memset(arena,0xa5,sizeof arena);
        assert(!p4_golden_composed_build(objects,3,arena,0x0052da00u,sizeof arena,
            supplies,&cache,reason,sizeof reason));
        for (size_t i=0;i<3;++i)
            assert(!memcmp(arena+targets[i].address-0x0052da00u,
                p4_golden_image_spans_bytes(&cache,targets[i].address,targets[i].size),targets[i].size));
        for (size_t i=4;i<32;++i) assert(!arena[i]);
        for (size_t i=52;i<64;++i) assert(!arena[i]);
        for (size_t i=76;i<sizeof arena;++i) assert(!arena[i]);
    }
    if (!strcmp(scenario,"bad-cache") || !strcmp(scenario,"bad-cache-size")) {
        /* Even a sealed generic index cannot change the compiled extent/hash. */
        if (!strcmp(scenario,"bad-cache-size")) --cache.table.size;
        else cache.table.data[0] ^= 1;
        char key[65];
        assert(!p4_golden_cache_store(&paths,&identity,&cache.table,1,key,reason,sizeof reason));
        p4_golden_image_spans_close(&cache);
        assert(p4_golden_image_spans_open(&cache,&plan,&paths,reason,sizeof reason)==-1);
        assert(strstr(reason,!strcmp(scenario,"bad-cache-size") ?
            "cached Golden Steam-span extent mismatch" : "cached Golden Steam-span hash mismatch"));
    }
    p4_golden_image_spans_close(&cache);
    assert(!cache.plan && !cache.table.data);
    assert(!p4_golden_image_spans_bytes(&cache,targets[0].address,4));
    assert(!p4_golden_image_spans_payload(&cache,0,4));
    printf("Golden Steam-span %s: complete domains/spans verified; %s\n",
        mode, native ? "native payloads exact" : "composed bytes exact");
    return 0;
}
