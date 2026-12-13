#include "p4pc/golden_composed.h"
#include "p4pc/golden_debug.h"
#include "p4pc/image.h"
#include "p4pc/vfs_source.h"
#include "p4pc/tables.h"
#include "../src/platform/files/vfs.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned opens;
FILE *golden_test_retail_open(const char *path)
{
    ++opens;fprintf(stderr,"RETAIL_OPEN %s\n",path);errno=ENOENT;return NULL;
}
const p4pc_native_t p4pc_native_table[]={{0,NULL,NULL,NULL}};
const size_t p4pc_native_count=0;
const p4pc_patch_t p4pc_patch_table[]={{0,NULL,NULL}};
const size_t p4pc_patch_count=0;
const p4pc_alias_t p4pc_alias_table[]={{0,NULL}};
const size_t p4pc_alias_count=0;
const p4pc_hostfn_t p4pc_hostfn_table[]={{NULL,NULL}};
const size_t p4pc_hostfn_count=0;
/* No guest bodies are linked in this loader-only fixture. The production
 * policy therefore refuses its absent compiled guard cohort before I/O. */
const uint32_t p4_golden_debug_guarded_entries[] = {0};
const size_t p4_golden_debug_guarded_entry_count = 0;
/* This fixture never publishes a table builder. Staging cannot fake readiness. */
int p4_game_tables_boot_golden_ready(void) { return 0; }
static int synthetic(void *ram,uint32_t base,size_t size,char *reason,size_t capacity)
{
    static const unsigned char data[]={9,8,7,6};
    const P4GoldenComposedObject object={"synthetic",0x0052da00u,4,P4_COMPOSED_BYTES,data,1,"source:C"};
    return p4_golden_composed_build(&object,1,ram,base,size,NULL,NULL,reason,capacity);
}
static int forbidden_trap_success(const char *name, uint32_t pc, const uint32_t args[4])
{
    (void)name; (void)pc; (void)args;
    puts("SIDE_EFFECT forbidden trap hook");
    return 0;
}
int main(int argc,char **argv)
{
#ifdef _WIN32
    _putenv_s("P4PC_ISO","missing-retail.iso");
    _putenv_s("P4PC_GOLDEN_HYBRID","1");
    _putenv_s("P4PC_MODE","golden");
    _putenv_s("P4PC_TRAP_CONTINUE","1");
#else
    setenv("P4PC_ISO","missing-retail.iso",1);
    setenv("P4PC_GOLDEN_HYBRID","1",1);
    setenv("P4PC_MODE","golden",1);
    setenv("P4PC_TRAP_CONTINUE","1",1);
#endif
    assert(!vfs_source_forbid_disc());
    assert(vfs_source_selected_iso()==NULL);
    assert(!vfs_source_prepare_selected());
    assert(vfs_mount("explicit-retail.iso",NULL)==-1);
    assert(!vfs_source_mount_selected());
    if (argc==2&&!strcmp(argv[1],"--forbidden-elf")) {
        assert(!p4pc_load_composed_image(synthetic));
        p4pc_load_image("SLUS_217.82");
        return 3;
    }
    if (argc==2&&!strcmp(argv[1],"--excluded-trap")) {
        p4pc_trap_hook = forbidden_trap_success;
        p4pc_trap_configure();
        return p4pc_trap_args("excluded YAJI",0x001030c0u,NULL,NULL);
    }
    /* Production startup maps one image/EE page per process. Exercise refusal
     * and success in separate startups, not an unsupported in-process reload. */
    int refused=argc==2&&!strcmp(argv[1],"--unsupplied-image");
    if(refused) {
        assert(p4pc_load_composed_image(p4_golden_composed_image)==-1);
        assert(!p4pc_image_loaded());
    } else {
        assert(!p4pc_load_composed_image(synthetic)&&p4pc_image_loaded());
    }
    char reason[256];
    assert(p4_golden_composed_finish(reason,sizeof reason)==-1);
    assert(strstr(reason,"sealed Golden table/image cohort"));
    size_t count=99;
    assert(!p4pc_image_guest_ranges(&count)&&count==0);
    assert(opens==0);
    printf("request-log: ELF/ISO opens=0 (%s composed image, inherited ISO and hybrid, explicit disc mount)\n",
           refused?"refused":"successful");
    return 0;
}
