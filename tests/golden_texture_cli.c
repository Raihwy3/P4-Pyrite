/* Local-only decoder driver. Inputs and RGBA output remain outside the repo. */
#include "p4pc/golden_atlas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int word(FILE *f,uint32_t v)
{ uint8_t b[4]; for(unsigned i=0;i<4;++i) b[i]=(uint8_t)(v>>(i*8)); return fwrite(b,1,4,f)==4?0:-1; }
static int image(FILE *f,int index,uint32_t w,uint32_t h,const uint8_t *rgba)
{
    size_t n=(size_t)w*h*4;
    return word(f,(uint32_t)index)||word(f,w)||word(f,h)||fwrite(rgba,1,n,f)!=n;
}
static uint32_t u32(const uint8_t p[4])
{ return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24; }
/* Count-prefixed flag words, not a second item-table parser. Stream through
 * the production selector without allocating/copying an item catalogue. */
static int item_flags(const char *source,const char *target)
{
    FILE *in=fopen(source,"rb"); if(!in) return 3;
    if(fseek(in,0,SEEK_END)) { fclose(in); return 3; }
    long size=ftell(in); rewind(in);
    uint8_t bytes[4];
    if(size<4 || (unsigned long)size>P4_GOLDEN_TEXTURE_BUDGET || fread(bytes,1,4,in)!=4) { fclose(in); return 3; }
    uint32_t count=u32(bytes);
    if((uint64_t)count*4u!=(uint64_t)size-4u) { fclose(in); return 3; }
    FILE *out=fopen(target,"wb"); if(!out) { fclose(in); return 3; }
    int result=word(out,count);
    for(uint32_t i=0;!result && i<count;++i)
        if(fread(bytes,1,4,in)!=4 || word(out,(uint32_t)p4_golden_item_sprite(u32(bytes)))) result=1;
    if(fclose(in)) result=1;
    if(fclose(out)) result=1;
    return result;
}
int main(int argc,char **argv)
{
    if(argc==4 && !strcmp(argv[3],"item-flags")) return item_flags(argv[1],argv[2]);
    if(argc<3) return 2;
    FILE *in=fopen(argv[1],"rb"); if(!in) return 3;
    if(fseek(in,0,SEEK_END)) { fclose(in); return 3; }
    long size=ftell(in); rewind(in);
    if(size<0 || (unsigned long)size>P4_GOLDEN_TEXTURE_BUDGET) { fclose(in); return 3; }
    uint8_t *bytes=malloc((size_t)size);
    if(!bytes || fread(bytes,1,(size_t)size,in)!=(size_t)size) { free(bytes); fclose(in); return 3; }
    fclose(in);
    FILE *out=fopen(argv[2],"wb"); if(!out) { free(bytes); return 3; }
    int result=1;
    if(argc>3) {
        P4GoldenAtlas a={0};
        if(p4_golden_atlas_open(bytes,(size_t)size,&a)) { fprintf(stderr,"SPR decode refused\n"); goto done; }
        if(word(out,(uint32_t)argc-3)) { p4_golden_atlas_free(&a); goto done; }
        result=0;
        for(int i=3;i<argc;++i) {
            char *end; long index=strtol(argv[i],&end,0); P4GoldenSprite s;
            if(*end || index<0 || index>32767 || p4_golden_atlas_sprite(&a,(int)index,&s)) { result=1; break; }
            uint32_t w=(uint32_t)(s.x1-s.x0),h=(uint32_t)(s.y1-s.y0); size_t n=(size_t)w*h*4;
            uint8_t *rgba=malloc(n);
            if(!rgba || p4_golden_atlas_crop(&a,(int)index,rgba,n) || image(out,(int)index,w,h,rgba)) result=1;
            free(rgba); if(result) break;
        }
        printf("SPR textures=%zu sprites=%zu selected=%d\n",a.texture_count,a.sprite_count,argc-3);
        p4_golden_atlas_free(&a);
    } else {
        P4GoldenTexture t={0};
        if(p4_golden_texture_decode(bytes,(size_t)size,&t)) { fprintf(stderr,"texture decode refused\n"); goto done; }
        result=word(out,t.level_count);
        for(unsigned i=0;!result && i<t.level_count;++i) result=image(out,(int)i,t.levels[i].width,t.levels[i].height,t.levels[i].rgba);
        printf("texture width=%u height=%u mips=%u srgb=%u\n",t.levels[0].width,t.levels[0].height,t.level_count,t.srgb);
        p4_golden_texture_free(&t);
    }
done:
    if(fclose(out)) result=1;
    free(bytes); return result;
}
