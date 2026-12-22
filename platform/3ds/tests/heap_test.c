#define __3DS__ 1
#include "../../../src/platform/kernel_heap.c"
#include <assert.h>
uint8_t *p4_guest_base;
void (*p4pc_heap_write_check)(void *, uint32_t, void *);
void *p4_g2h_slow(uint32_t a) { if(!a)return NULL; abort(); }
uint32_t p4_h2g_slow(const void *p) { if(!p)return 0; abort(); }
int main(int argc, char **argv) {
 (void)argv;
 p4_guest_base=calloc(1,P4_GUEST_SIZE);assert(p4_guest_base);
 heap_base=0x1000000;heap_end=0x2000000;
 if(argc>1) {
  dbg_mode=1;unsigned char *block=dbg_malloc(48,(void *)0x123,NULL,NULL);assert(block);
  dbg_write_check(block+47,1,(void *)0x456);
  dbg_write_check(block+47,2,(void *)0x456); /* must abort before writing the tail */
  assert(0);
 }
 assert(!heap_raw_malloc(SIZE_MAX));assert(!heap_raw_malloc(UINT32_MAX));
 unsigned char *original=heap_raw_malloc(16);assert(original);
 original[0]=27;assert(!heap_raw_realloc_3ds(original,SIZE_MAX));
 assert(original[0]==27);heap_raw_free(original);
 struct { unsigned char *p; size_t n; unsigned char value; } slots[256]={{0}};
 uint32_t rng=13;
 for(unsigned step=0;step<30000;step++) {
  rng=rng*1664525u+1013904223u;unsigned k=(rng>>16)&255u;
  if(slots[k].p) {
   for(size_t j=0;j<slots[k].n;j++)assert(slots[k].p[j]==slots[k].value);
   heap_raw_free(slots[k].p);slots[k].p=NULL;
  } else {
   rng=rng*1664525u+1013904223u;size_t n=1+(rng%50000);
   slots[k].p=heap_raw_malloc(n);assert(slots[k].p);
   assert(!((uintptr_t)slots[k].p&15u));
   slots[k].n=n;slots[k].value=(unsigned char)k;memset(slots[k].p,slots[k].value,n);
  }
 }
 for(unsigned k=0;k<256;k++)if(slots[k].p) {
  for(size_t j=0;j<slots[k].n;j++)assert(slots[k].p[j]==slots[k].value);
  heap_raw_free(slots[k].p);
 }
 assert(s_3ds_live_segs==2 && s_3ds_free_bitmap);
 /* Verify allocations beyond the primary 16 MiB heap spill into the extra 12 MiB region. */
 void *big1 = heap_raw_malloc(15u * 1024u * 1024u);
 void *big2 = heap_raw_malloc(10u * 1024u * 1024u);
 assert(big1 && big2);
 heap_raw_free(big1);
 heap_raw_free(big2);
 assert(s_3ds_live_segs==2 && s_3ds_free_bitmap);
 free(p4_guest_base);return 0;
}
