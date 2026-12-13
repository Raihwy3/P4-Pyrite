#include "p4pc/golden_message_native.h"
#include "p4pc/golden_message_runtime.h"
#include "p4pc/golden_domains.h"
#include "p4pc/game_mode.h"
#include "p4pc/guest.h"
#include "p4pc/package_boot.h"
#include <stdio.h>
#include <string.h>

static _Noreturn void refuse(const char *id,const char *consumer,uint32_t message_id,
    const P4GoldenMessageRefusal *detail)
{
    char reason[256];
    snprintf(reason,sizeof reason,"%s consumer=%s message=%u page=%u code=%04X open=%s",
        id,consumer?consumer:"unbound",message_id,detail?(unsigned)detail->page:0,
        detail?(unsigned)detail->token.code:0,detail && detail->open?detail->open:"binding");
    p4_package_boot_runtime_failed(reason);
}
/* A relocated record whose pointers were fixed up for another address (the guest relocated it in place inside the script buffer it came in, then the record was
 * copied out: observed with the field bank of f008_002, a 91,305-byte record whose pointers are overflow-arena addresses while it lives in the retail heap). The
 * old base is recovered from the first directory entry (the first dialog's data follows the directory and the 16-byte speaker header: base + count * 8 + 16) and
 * every word of the relocation stream is moved to the record's own address. Stage-A deviation (docs/golden_mode/golden-stage-a-deviations.md). Returns 1 when moved. */
static int heal_stale_relocation(uint8_t *bytes,uint32_t size,uint32_t address)
{
    if(bytes[28]!=1 || size<64) return 0;
    const uint32_t count=(uint32_t)bytes[24]|(uint32_t)bytes[25]<<8|(uint32_t)bytes[26]<<16|(uint32_t)bytes[27]<<24;
    if(!count || count>(size-32u)/8u) return 0;
    const uint32_t base=address+32u;
    uint32_t first;
    memcpy(&first,bytes+32u+4u,4);                                               /* entry 0: {kind, data pointer} */
    const uint32_t tail_start=count*8u+16u;
    if(first>=base+tail_start && first<base+size-32u) return 0;                   /* consistent with the record's own address */
    const uint32_t old_base=first-tail_start;
    const uint32_t delta=base-old_base;
    uint32_t roff,rsize;
    memcpy(&roff,bytes+16,4); memcpy(&rsize,bytes+20,4);
    if(roff>size || rsize>size-roff) return 0;
    const uint8_t *cursor=bytes+roff,*end=cursor+rsize;
    uint8_t *word=bytes+32;                                                      /* the relocation stream counts words from base */
    uint32_t moved=0;
    while(cursor<end) {
        const uint8_t code=*cursor++;
        uint32_t step;
        if(!(code&1)) step=code>>1;
        else if(!(code&2)) { if(cursor>=end) return 0; step=((uint32_t)code|(uint32_t)cursor[0]<<8)>>2; cursor+=1; }
        else if(!(code&4)) { if(cursor+1>=end) return 0; step=((uint32_t)code|(uint32_t)cursor[0]<<8|(uint32_t)cursor[1]<<16)>>3; cursor+=2; }
        else {
            const uint32_t run=(code>>3)+2u;
            for(uint32_t i=0;i<run;++i) {
                word+=4; if(word+4>bytes+size) return 0;
                uint32_t v; memcpy(&v,word,4); v+=delta; memcpy(word,&v,4); ++moved;
            }
            continue;
        }
        word+=(size_t)step*4u; if(word+4>bytes+size) return 0;
        uint32_t v; memcpy(&v,word,4); v+=delta; memcpy(word,&v,4); ++moved;
    }
    fprintf(stderr,"Golden message record 0x%08x (%u bytes): %u pointers fixed up for another address (0x%08x) were moved to the record's own address (stage-A deviation)%c",
            (unsigned)address,(unsigned)size,(unsigned)moved,(unsigned)old_base,10);
    return 1;
}
static void open_record(const void *record,P4GoldenMessage *out,const char *consumer,uint32_t id)
{
    if(!p4_guest_asset_buffer_contains(record,32))
        refuse("message.header-span",consumer,id,NULL);
    const uint32_t address=P4_H2G(record);
    const uint8_t *bytes=record;
    const uint32_t size=(uint32_t)bytes[4]|(uint32_t)bytes[5]<<8|(uint32_t)bytes[6]<<16|(uint32_t)bytes[7]<<24;
    if(size<32 || !p4_guest_asset_buffer_contains(record,size))
        refuse("message.declared-span",consumer,id,NULL);
    heal_stale_relocation((uint8_t *)record,size,address);
    const char *error=p4_golden_message_open_guest(bytes,size,address,out);
    if(error) {
        /* the framing words of the refused record, for the diagnosis of a bank the parser rejects (no text) */
        const uint32_t count=(uint32_t)bytes[24]|(uint32_t)bytes[25]<<8|(uint32_t)bytes[26]<<16|(uint32_t)bytes[27]<<24;
        const size_t header=32+(size_t)count*8;
        uint32_t words[4]={0,0,0,0};
        if(header+16<=size) for(unsigned i=0;i<4;++i) words[i]=(uint32_t)bytes[header+4*i]|(uint32_t)bytes[header+4*i+1]<<8|(uint32_t)bytes[header+4*i+2]<<16|(uint32_t)bytes[header+4*i+3]<<24;
        fprintf(stderr,"Golden message record refused (%s): guest 0x%08x size %u dialogs %u relocated %u speaker header %08x %08x %08x %08x%c",
                error,(unsigned)address,(unsigned)size,(unsigned)count,(unsigned)bytes[28],(unsigned)words[0],(unsigned)words[1],(unsigned)words[2],(unsigned)words[3],10);
        {   /* diagnosis: framing of the refused record */
            uint32_t w[24];
            memcpy(w,bytes,sizeof w);
            fprintf(stderr,"Golden message record header words:");
            for(unsigned i=0;i<8;++i) fprintf(stderr," %08x",(unsigned)w[i]);
            fprintf(stderr," | entries:");
            for(unsigned i=8;i<16;++i) fprintf(stderr," %08x",(unsigned)w[i]);
            const uint32_t roff=(uint32_t)bytes[16]|(uint32_t)bytes[17]<<8|(uint32_t)bytes[18]<<16|(uint32_t)bytes[19]<<24;
            fprintf(stderr," | reloc offset %u:",(unsigned)roff);
            if(roff+32<=size) { uint32_t r[8]; memcpy(r,bytes+roff,sizeof r); for(unsigned i=0;i<8;++i) fprintf(stderr," %08x",(unsigned)r[i]); }
            fprintf(stderr,"%c",10);
        }
        refuse(error,consumer,id,NULL);
    }
}
/* Stage-A text admission (docs/golden_mode/golden-stage-a-deviations.md; docs/golden_mode/specs/re/message-bmd-golden-vs-ps2.md sections 4 and 5).
 * Golden's BMD record is the PS2 message record (same header, directory, page and label tables) and its text is the PS2 stream (ASCII bytes, 0x80.. pairs,
 * F1..FF controls of 1..15 words), so the PS2 window engine runs the page as is. Per dialog (every page and the speaker name are checked before the engine
 * binds): a control the PS2 handler can run on Golden's operands is admitted, a neutral one is skipped at dispatch (its declared argument words are still consumed,
 * the effect is absent), anything else refuses by an exact name, and so does malformed framing. */
static uint8_t seen_skipped[4096/8];
static unsigned admitted_logged;
int p4_golden_text_control_has_ps2_handler(uint32_t command)
{
    /* The PS2 command table (six groups at 0x0063BA00: handler arrays of count + 1 slots, slot 0 null): the last populated slot per group.
     * Groups 0..2 end at slot 7 (slot 8 is null), group 3 has one handler (its slot 2 is not a pointer), group 4 ends at 9, group 5 at 13. */
    static const uint8_t last[6]={7,7,7,1,9,13};
    const unsigned group=(command&0xE0u)>>5, index=command&0x1Fu;
    if((command>>12)!=0xF || ((command>>8)&15u)==0) return 0;
    return group<6 && index>=1 && index<=last[group];
}
/* U(lo,hi) of the native operand decoder (bmd-control-codes.md): ((lo-1)&255) | ((hi==255?0:(hi-1)&255)<<8). */
static unsigned operand(const uint8_t *pair)
{
    return (((unsigned)pair[0]-1u)&255u)|((pair[1]==255?0u:(((unsigned)pair[1]-1u)&255u))<<8);
}
/* Neutral controls: the PS2 handler exists (or the table has no slot) but the operand spaces are Golden's, so the effect is absent in stage A. */
static int neutral(uint32_t command,const uint8_t *arguments,unsigned argument_count)
{
    if(command==0xf5c1 || command==0xf388 || command==0xf689) return 1;
    return command==0xf561 && argument_count && operand(arguments)==5;
}
int p4_golden_text_control_skipped(uint32_t command,const void *arguments)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return 0;
    const unsigned words=(command>>8)&15u;
    if(p4_golden_text_control_has_ps2_handler(command) && !neutral(command,arguments,words>1?words-1:0)) return 0;
    const unsigned key=command&0xfffu;
    if(!(seen_skipped[key>>3]&(1u<<(key&7)))) {
        seen_skipped[key>>3]|=(uint8_t)(1u<<(key&7));
        fprintf(stderr,"Golden text: control %04X is skipped in stage A (neutral, or no PS2 handler): its arguments are consumed, no effect (stage-A deviation)\n",(unsigned)command);
    }
    return 1;
}
typedef struct Scan { unsigned controls,neutral; char id[64]; } Scan;
static const char *scan_refuse(Scan *scan,const P4GoldenToken *token,const char *reason)
{
    snprintf(scan->id,sizeof scan->id,"pending:BMD-%04X:%s",(unsigned)token->code,reason);
    return scan->id;
}
/* One control against the admission list; NULL = admitted (as is, or neutral). `rest` is the page text after the control. */
static const char *control_policy(Scan *scan,const P4GoldenToken *t,P4GoldenText rest)
{
    static const uint8_t counts[6]={8,8,8,2,10,14};
    const unsigned argc=t->argument_count;
    unsigned a[5]={0};
    for(unsigned i=0;i<argc && i<5;++i) a[i]=operand(t->arguments+2*i);
    ++scan->controls;
    if(neutral(t->code,t->arguments,argc)) { ++scan->neutral; return NULL; }
    if(!p4_golden_text_control_has_ps2_handler(t->code))
        return scan_refuse(scan,t,t->group<6 && t->index>counts[t->group]?"ps2-dispatch-assert":"unlisted-control");
    switch(t->code) {
    case 0xf121: case 0xf124: case 0xf141: case 0xf205: case 0xf222: case 0xf226:
    case 0xf181: case 0xf182: case 0xf183: case 0xf306: case 0xf287: case 0xf487: case 0xf223: case 0xf204: case 0xf3a8:
    case 0xf586: case 0xf2a7:
        return NULL;
    case 0xf125:
        /* the PS2 copies the line up to the next LF into a 128-byte buffer without a bound */
        for(size_t i=rest.position;i<rest.size && i-rest.position<0x80;++i) if(rest.bytes[i]==10) return NULL;
        return scan_refuse(scan,t,"copy-line");
    case 0xf201: return a[0]<=3?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf244: return a[0]<32?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf445: return a[2]<32?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf484: return a[2]<1536 || a[2]==4151?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf561: return a[0]==1 || a[0]==3?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf342: return a[0]==1 && a[1]>=1770 && a[1]<=1775?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf385: return (a[0]==1233 || a[0]==4151) && a[1]==1?NULL:scan_refuse(scan,t,"operand-domain");
    case 0xf4ad: return a[2]!=901 && a[2]!=902?NULL:scan_refuse(scan,t,"operand-domain");
    default: return scan_refuse(scan,t,"unlisted-control");
    }
}
static const char *walk(P4GoldenText text,Scan *scan,P4GoldenMessageRefusal *detail,uint16_t page)
{
    for(;;) {
        P4GoldenToken token;
        const size_t offset=text.position;
        const char *error=p4_golden_text_next(&text,&token);
        if(error) return error;
        if(token.kind==P4_GOLDEN_END) return NULL;
        const char *refusal=NULL;
        if(token.kind==P4_GOLDEN_GLYPH) {
            if(token.code>=0xc080) { snprintf(scan->id,sizeof scan->id,"pending:BMD-font-slot-8"); refusal=scan->id; }
            else if(token.glyph>=504) { snprintf(scan->id,sizeof scan->id,"pending:BMD-glyph-%u",(unsigned)token.glyph); refusal=scan->id; }
        } else if(token.kind==P4_GOLDEN_CONTROL) refusal=control_policy(scan,&token,text);
        if(refusal) {
            detail->page=page; detail->byte_offset=offset; detail->token=token; detail->open="stage-A admission";
            return refusal;
        }
    }
}
static int require(const P4GoldenMessage *message,uint32_t id,const char *consumer)
{
    P4GoldenDialog dialog;
    P4GoldenMessageRefusal detail;
    Scan scan;
    memset(&detail,0,sizeof detail); memset(&scan,0,sizeof scan);
    const char *error=p4_golden_message_dialog(message,id,&dialog);
    if(error) refuse(error,consumer,id,NULL);
    if(!dialog.count) return 0;
    for(uint16_t page=0;page<dialog.count && !error;++page) {
        P4GoldenText text;
        error=p4_golden_message_page(&dialog,page,&text);
        if(!error) error=walk(text,&scan,&detail,page);
    }
    if(!error && !dialog.kind && dialog.speaker!=UINT16_MAX) {
        if(dialog.speaker&0x8000u) {
            /* a window slot name: the PS2 window has 32 slots */
            if((dialog.speaker&0x7fffu)>=32) { snprintf(scan.id,sizeof scan.id,"pending:BMD-speaker-slot"); error=scan.id; detail.page=UINT16_MAX; }
        } else {
            P4GoldenText text;
            error=p4_golden_message_speaker(message,dialog.speaker,&text);
            if(!error) error=walk(text,&scan,&detail,UINT16_MAX);
        }
    }
    if(error) refuse(error,consumer,id,&detail);
    if(admitted_logged<64) {
        ++admitted_logged;
        fprintf(stderr,"Golden message %u admitted to the PS2 window engine (consumer %s): %u pages, %s, %u controls, %u neutral\n",
                (unsigned)id,consumer?consumer:"unbound",(unsigned)dialog.count,dialog.kind?"selection":"message",scan.controls,scan.neutral);
    }
    return 1;
}
int p4_golden_message_native_require(const void *record,int32_t id,const char *consumer)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return 0;
    if(id<0) refuse("message.dialog-index",consumer,(uint32_t)id,NULL);
    P4GoldenMessage message;
    open_record(record,&message,consumer,(uint32_t)id);
    return require(&message,(uint32_t)id,consumer);
}
int p4_golden_message_native_row_require(const void *record,const void *dialog,const char *consumer)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return 0;
    P4GoldenMessage message;
    open_record(record,&message,consumer,UINT32_MAX);
    for(uint32_t id=0;id<message.dialogs;++id) {
        P4GoldenDialog view;
        const char *error=p4_golden_message_dialog(&message,id,&view);
        if(error) refuse(error,consumer,id,NULL);
        if(view.label==dialog) return require(&message,id,consumer);
    }
    refuse("message.dialog-owner",consumer,UINT32_MAX,NULL);
}
int32_t p4_golden_skill_help_index(uint32_t port_skill,uint32_t dialog_count)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return (int32_t)port_skill;
    static P4GoldenDomainMap map;
    if(!map.shape.skills) {
        const P4GoldenDomainShape shape={624,472,368,2560,256};
        if(p4_golden_domain_map_build(&map,&shape,NULL,0))
            refuse("message.skill-domain","skill-help",port_skill,NULL);
    }
    uint32_t id;
    if(p4_golden_domain_from_port(&map,P4_GOLDEN_DOMAIN_SKILL,port_skill,&id))
        refuse("message.skill-index","skill-help",port_skill,NULL);
    return id<dialog_count?(int32_t)id:-1;
}
void p4_golden_font_native_require(const char *consumer)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return;
    /* The PS2-shaped adapter font (golden_to_ps2_fnt: 504 glyphs, 32 x 32, the PS2 0x200-byte cells) is the font the legacy builder reads, so PS2-authored raw
     * text cannot overrun a glyph buffer. Golden-authored (BMD) text never reaches this guard: its record entries above always refuse (Q0/T0). */
    if(p4_golden_font_adapter_bound()) return;
    refuse("pending:BMD-T0-native-font-binding",consumer,UINT32_MAX,NULL);
}
void p4_golden_message_native_unbound_require(const char *consumer)
{
    if(p4_game_mode()!=P4_GAME_MODE_GOLDEN) return;
    refuse("pending:BMD-Q0-native-window",consumer,UINT32_MAX,NULL);
}
