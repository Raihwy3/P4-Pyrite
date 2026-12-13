/* Execution admission from committed bmd-control-codes.md/json, 0bc083eef.
 * Six null slots use the owner-authorized counted bounded-skip disposition. */
#include "p4pc/golden_message_runtime.h"
#include <stdio.h>
#include <string.h>

static const P4GoldenControlRule rules[]={
    {0xf104,"A0,T0"}, {0xf10a,"LOOKAHEAD,T0"}, {0xf10b,"LOOKAHEAD,T0,V0"},
    {0xf110,"S0,D3"}, {0xf121,"Q0"}, {0xf124,"Q0,S1"}, {0xf125,"Q0,S1"},
    {0xf12f,"LOOKAHEAD,G0"}, {0xf131,"LOOKAHEAD,V0"}, {0xf138,"LOOKAHEAD,R0"}, {0xf13f,"LOOKAHEAD,C0,N0"},
    {0xf141,"T0"}, {0xf181,"N0,S1"}, {0xf182,"N0,S1"}, {0xf183,"N0,S1"},
    {0xf201,"K0,S1"}, {0xf202,""}, {0xf203,"S1"}, {0xf204,"T0,S1"},
    {0xf205,""}, {0xf207,"A1"}, {0xf208,"S0,D1"}, {0xf214,"B0,N0"},
    {0xf219,"LOOKAHEAD,V0"}, {0xf21d,"N0"}, {0xf222,"T0,S1"},
    {0xf223,"T0,V0"}, {0xf226,"T0,S1"}, {0xf22e,""},
    {0xf244,"B0,N0,S1"}, {0xf287,"R0"}, {0xf2a7,"C0,S1"}, {0xf306,"T0"},
    {0xf31a,"S0,D3"}, {0xf324,"Q0,S1"}, {0xf329,"T0"}, {0xf330,"S0,D3"},
    {0xf342,"G0,S1"}, {0xf343,"G0,S1"}, {0xf385,"I0,S1"}, {0xf388,"R1,S1"},
    {0xf3a8,"C1,S1"}, {0xf420,"S0,D2"}, {0xf445,"B0,K0,N0,S1"},
    {0xf484,"K0,N0,S1"}, {0xf487,"R0"}, {0xf4ad,"C1,S1"}, {0xf51f,"I0"},
    {0xf547,"G0,S1"}, {0xf561,"V0,T0"}, {0xf586,"R0"},
    {0xf5c1,"X0,R1,T0,V0,S1"}, {0xf63c,"S0,D0"}, {0xf689,"R1"}
};
size_t p4_golden_control_rule_count(void) { return sizeof rules/sizeof *rules; }
const P4GoldenControlRule *p4_golden_control_rule_at(size_t index)
{ return index<p4_golden_control_rule_count()?&rules[index]:NULL; }
static const P4GoldenControlRule *rule(uint16_t code)
{
    size_t low=0,high=p4_golden_control_rule_count();
    while(low<high) {
        size_t middle=low+(high-low)/2;
        if(rules[middle].code<code) low=middle+1; else high=middle;
    }
    return low<p4_golden_control_rule_count() && rules[low].code==code?&rules[low]:NULL;
}
const char *p4_golden_control_operand(const P4GoldenToken *token,unsigned index,uint16_t *out)
{
    if(!token || !out || token->kind!=P4_GOLDEN_CONTROL ||
       index>=token->argument_count || !token->arguments) return "text.operand-index";
    const uint8_t *p=token->arguments+(size_t)index*2;
    uint32_t low=((uint32_t)p[0]-1u)&255u;
    uint32_t high=p[1]==255?0u:(((uint32_t)p[1]-1u)&255u);
    *out=(uint16_t)(low|(high<<8)); return NULL;
}
static const char *check_text(P4GoldenText text,uint32_t message_id,uint16_t page,
    P4GoldenMessageRefusal *out)
{
    for(;;) {
        size_t offset=text.position;
        P4GoldenToken token;
        const char *error=p4_golden_text_next(&text,&token);
        if(error) return error;
        if(token.kind==P4_GOLDEN_END) return NULL;
        if(token.kind!=P4_GOLDEN_CONTROL) continue;
        /* The null-slot disposition is not a claimed native no-op. */
        if(token.code==0xf110 || token.code==0xf208 || token.code==0xf31a ||
           token.code==0xf330 || token.code==0xf420 || token.code==0xf63c) {
            ++out->null_slot_diagnostics;
            fprintf(stderr,"pending:BMD-%u-%04X-native-null-slot message=%u page=%u offset=%zu\n",
                    (unsigned)token.group,(unsigned)token.code,message_id,(unsigned)page,offset);
            continue;
        }
        /* F22E's admitted Switch-derived target returns zero and ignores its pair. */
        if(token.code==0xf202 || token.code==0xf205 || token.code==0xf22e) continue;
        const P4GoldenControlRule *entry=rule(token.code);
        /* Unknown corpus variants are refused too; absence is never admission. */
        out->open=entry?entry->open:"unspecified-control";
        out->message_id=message_id; out->page=page; out->byte_offset=offset; out->token=token;
        snprintf(out->id,sizeof out->id,"pending:BMD-%u-%04X",(unsigned)token.group,(unsigned)token.code);
        return out->id;
    }
}
const char *p4_golden_message_runtime_preflight(const P4GoldenMessage *message,
    uint32_t message_id,P4GoldenMessageRefusal *out)
{
    if(!out) return "text.refusal-output";
    memset(out,0,sizeof *out);
    P4GoldenDialog dialog;
    const char *error=p4_golden_message_dialog(message,message_id,&dialog);
    if(error) return error;
    for(uint16_t page=0;page<dialog.count;++page) {
        P4GoldenText text;
        error=p4_golden_message_page(&dialog,page,&text);
        if(error) return error;
        error=check_text(text,message_id,page,out);
        if(error) return error;
    }
    if(!dialog.kind && dialog.speaker!=UINT16_MAX) {
        /* Native presentation spec: high-bit names are window-owned slots,
         * not indices into the auxiliary speaker table. Their producer/lifetime
         * is OPEN; never reinterpret the slot word as a string or speaker ID. */
        if(dialog.speaker & 0x8000u) {
            snprintf(out->id,sizeof out->id,"pending:BMD-T0-native-font-binding");
            out->open="B0,T0-name"; out->message_id=message_id; out->page=UINT16_MAX;
            return out->id;
        }
        P4GoldenText text;
        error=p4_golden_message_speaker(message,dialog.speaker,&text);
        if(error) return error;
        error=check_text(text,message_id,UINT16_MAX,out);
        if(error) return error;
    }
    return NULL;
}
