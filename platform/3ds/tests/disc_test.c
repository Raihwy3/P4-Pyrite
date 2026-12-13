#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "disc_3ds.h"
#define PART (1024LL*1024*1024)
int main(int argc, char **argv)
{
    assert(argc==2);char path[1200],part[1250];
    snprintf(path,sizeof path,"%s/game.iso",argv[1]);
    for(int i=0;i<5;i++) {
        snprintf(part,sizeof part,"%s.%d",path,i);
        FILE *f=fopen(part,"wb");assert(f);
        assert(!ftruncate(fileno(f),i==4?16:PART));
        if(i==3) {assert(!fseeko(f,PART-2,SEEK_SET));assert(fwrite("AB",1,2,f)==2);}
        if(i==4)assert(fwrite("CD",1,2,f)==2);
        fclose(f);
    }
    FILE *f=p4_3ds_disc_open(path);assert(f);uint64_t size;
    assert(!p4_3ds_disc_size(f,&size)&&size==4*PART+16);
    char data[4];assert(!p4_3ds_disc_read(f,data,4,4*PART-2));assert(!memcmp(data,"ABCD",4));
    assert(p4_3ds_disc_read(f,data,4,4*PART+15)==-1);
    assert(p4_3ds_disc_read(f,data,1,-1)==-1);
    /* The startup diagnostic probes then closes the ISO before loading the ELF
     * and mounting the disc. Reusing the FILE address must not alias identities. */
    fclose(f);
    snprintf(part,sizeof part,"%s/SLUS_217.82",argv[1]);
    FILE *elf=fopen(part,"wb+");assert(elf);assert(fwrite("ELF",1,3,elf)==3);fflush(elf);
    assert(p4_3ds_disc_size(elf,&size)==-1);
    assert(p4_3ds_disc_read(elf,data,1,0)==-2);
    f=p4_3ds_disc_open(path);assert(f);
    assert(!p4_3ds_disc_size(f,&size)&&size==4*PART+16);
    assert(!p4_3ds_disc_read(f,data,4,4*PART-2));assert(!memcmp(data,"ABCD",4));
    FILE *second=p4_3ds_disc_open(path);assert(second && second!=f);
    fclose(f);
    assert(!p4_3ds_disc_read(second,data,4,4*PART-2));assert(!memcmp(data,"ABCD",4));
    fclose(second);fclose(elf);
    p4_3ds_disc_close();
    /* A short non-final part must never silently shift later data. */
    snprintf(part,sizeof part,"%s.0",path);assert(!truncate(part,16));
    assert(!p4_3ds_disc_open(path));
    assert(p4_3ds_disc_read(NULL,data,1,0)==-2);
    return 0;
}
