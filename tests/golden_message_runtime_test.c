#include "p4pc/golden_message_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void w16(uint8_t *p,unsigned value) { p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8); }
static void w32(uint8_t *p,uint32_t value) { w16(p,value); w16(p+2,value>>16); }
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24; }
static void header(uint8_t bytes[256])
{
    memset(bytes,0,256); bytes[0]=7; memcpy(bytes+8,"MSG1",4);
    w32(bytes+4,256); w32(bytes+24,1); w16(bytes+30,2);
    w32(bytes+36,32); memcpy(bytes+64,"synthetic",9); w16(bytes+88,1); w16(bytes+90,65535);
    w32(bytes+92,68);
}
static void variant(uint16_t code)
{
    uint8_t bytes[256]; header(bytes);
    unsigned words=(code>>8)&15, length=words*2;
    assert(words && length<=30);
    bytes[100]=(uint8_t)(code>>8); bytes[101]=(uint8_t)code;
    for(unsigned i=2;i<length;++i) bytes[100+i]=(uint8_t)(i&1?0xf6:0);
    bytes[100+length]='A'; w32(bytes+96,length+2);
    P4GoldenMessage message;
    assert(!p4_golden_message_open(bytes,256,&message));
    P4GoldenMessageRefusal refusal;
    const char *error=p4_golden_message_runtime_preflight(&message,0,&refusal);
    const int null_slot=code==0xf110 || code==0xf208 || code==0xf31a ||
        code==0xf330 || code==0xf420 || code==0xf63c;
    const int noop=code==0xf202 || code==0xf205 || code==0xf22e;
    char expected[48]; snprintf(expected,sizeof expected,"pending:BMD-%u-%04X",(code&255)>>5,code);
    if(noop || null_slot) {
        assert(!error);
        assert(refusal.null_slot_diagnostics==(unsigned)null_slot);
    }
    else {
        assert(error && !strcmp(error,expected));
        assert(refusal.message_id==0 && refusal.page==0 && refusal.byte_offset==0);
        assert(refusal.token.code==code && refusal.token.argument_count==words-1);
        assert(!memcmp(refusal.token.arguments,bytes+102,length-2));
    }
    if(null_slot) {
        w32(bytes+96,length-1);
        assert(p4_golden_message_open(bytes,256,&message));
        w32(bytes+96,length+2);
    }
    /* Guest pointer relocation is interpreted, not cast into a host pointer. */
    const uint32_t guest=0x01234000;
    w32(bytes+36,u32(bytes+36)+guest+32);
    w32(bytes+92,u32(bytes+92)+guest+32); bytes[28]=1;
    assert(p4_golden_message_open(bytes,256,&message));
    assert(!p4_golden_message_open_guest(bytes,256,guest,&message));
    error=p4_golden_message_runtime_preflight(&message,0,&refusal);
    if(noop || null_slot) {
        assert(!error);
        assert(refusal.null_slot_diagnostics==(unsigned)null_slot);
    }
    else {
        assert(error && !strcmp(error,expected));
        assert(refusal.token.code==code && refusal.token.argument_count==words-1);
    }
    assert(!p4_golden_message_open_guest(bytes,256,guest,&message));
    w32(bytes+36,guest+31);
    assert(p4_golden_message_open_guest(bytes,256,guest,&message));
}
int main(int argc,char **argv)
{
    if(argc==2 && !strcmp(argv[1],"rules")) {
        putchar('[');
        for(size_t i=0;i<p4_golden_control_rule_count();++i) {
            const P4GoldenControlRule *entry=p4_golden_control_rule_at(i);
            printf("%s{\"id\":\"%04x\",\"open\":\"%s\"}",i?",":"",entry->code,entry->open);
        }
        puts("]"); return 0;
    }
    uint8_t pair[2]; uint16_t value;
    P4GoldenToken token={0}; token.kind=P4_GOLDEN_CONTROL; token.argument_count=1; token.arguments=pair;
    for(unsigned low=0;low<256;++low) for(unsigned high=0;high<256;++high) {
        pair[0]=(uint8_t)low; pair[1]=(uint8_t)high;
        assert(!p4_golden_control_operand(&token,0,&value));
        unsigned expected=((low+255)&255)|((high==255?0:(high+255)&255)<<8);
        assert(value==expected);
    }
    assert(p4_golden_control_operand(&token,1,&value));
    assert(p4_golden_control_operand(NULL,0,&value));
    for(size_t i=0;i<p4_golden_control_rule_count();++i) variant(p4_golden_control_rule_at(i)->code);
    assert(!p4_golden_control_rule_at(p4_golden_control_rule_count()));
    variant(0xf110); /* Null-slot disposition counts and continues. */
    variant(0xffff); /* Unknown group/selector/arity remains lossless and refused. */
    uint8_t bytes[256]; header(bytes); bytes[100]='A'; w32(bytes+96,2);
    P4GoldenMessage message; P4GoldenMessageRefusal refusal;
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(!p4_golden_message_runtime_preflight(&message,0,&refusal));
    assert(p4_golden_message_runtime_preflight(&message,1,&refusal));
    /* A selected speaker is part of the decoded message, not a raw C string. */
    w32(bytes+40,96); w32(bytes+44,1); w32(bytes+128,132); w16(bytes+90,0);
    bytes[164]=0xf1; bytes[165]=0x04;
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(p4_golden_message_runtime_preflight(&message,0,&refusal));
    assert(refusal.page==UINT16_MAX && refusal.token.code==0xf104 && refusal.message_id==0);
    w16(bytes+90,0x8003);
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(!strcmp(p4_golden_message_runtime_preflight(&message,0,&refusal),
                   "pending:BMD-T0-native-font-binding"));
    assert(refusal.message_id==0 && refusal.page==UINT16_MAX && !strcmp(refusal.open,"B0,T0-name"));
    /* Refuse a later page before admitting any part of a selected message. */
    header(bytes); w16(bytes+88,2); w32(bytes+92,72); w32(bytes+96,74); w32(bytes+100,5);
    bytes[104]='A'; bytes[106]=0xf1; bytes[107]=0x04;
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(p4_golden_message_runtime_preflight(&message,0,&refusal));
    assert(refusal.page==1 && refusal.token.code==0xf104 && refusal.message_id==0);
    /* Null slots advance over their declared operands; later refusals survive. */
    header(bytes); bytes[100]=0xf2; bytes[101]=0x08; bytes[102]=0xf1;
    bytes[103]=0x04; bytes[104]=0xf1; bytes[105]=0x04; w32(bytes+96,7);
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(p4_golden_message_runtime_preflight(&message,0,&refusal));
    assert(refusal.null_slot_diagnostics==1 && refusal.byte_offset==4 &&
           refusal.token.code==0xf104);
    /* Truncated null-slot operands remain a framing error, never a skip. */
    w32(bytes+96,3);
    assert(p4_golden_message_open(bytes,256,&message));
    /* F22E ignores its declared pair, but must not swallow a following token. */
    header(bytes); bytes[100]=0xf2; bytes[101]=0x2e; bytes[102]=0xf1;
    bytes[103]=0x04; bytes[104]=0xf1; bytes[105]=0x04; w32(bytes+96,7);
    assert(!p4_golden_message_open(bytes,256,&message));
    assert(p4_golden_message_runtime_preflight(&message,0,&refusal));
    assert(refusal.null_slot_diagnostics==0 && refusal.byte_offset==4 &&
           refusal.token.code==0xf104);
    puts("golden_message_runtime: passed"); return 0;
}
