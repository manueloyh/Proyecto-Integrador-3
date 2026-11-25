#ifndef TEST_GEAR_H
#define TEST_GEAR_H
#include "p3.h"
#include <string.h>
typedef struct {
    uint32_t now,frames,stores[2],queries[2];
    uint8_t level[2],minimum[2],maximum[2],fade[2],status[2],dtr;
    bool failed[2],ignore_output[2];
    void (*yield)(uint32_t);
} FakeGear;
static void gear_init(FakeGear *s) {
    memset(s,0,sizeof(*s));
    s->minimum[0]=149; s->minimum[1]=100;
    s->maximum[0]=254; s->maximum[1]=230;
    s->fade[0]=s->fade[1]=0x59;
}
static void gear_advance(FakeGear *s,uint32_t ms) {
    while(ms--) { ++s->now; if(s->yield) s->yield(s->now); }
}
static uint32_t gear_ms(void *ctx) { return ((FakeGear *)ctx)->now; }
static bool gear_wait(void *ctx,uint32_t ms) { gear_advance(ctx,ms);return true; }
static P3Wire gear_exchange(void *ctx,uint16_t word,bool reply,uint8_t *answer) {
    FakeGear *s=ctx; ++s->frames; unsigned id=(word>>9)&63u; uint8_t cmd=(uint8_t)word;
    gear_advance(s,55);
    if((word&0xff00u)==0xa300u) { s->dtr=cmd; return P3_SILENT; }
    if(id>=2 || s->failed[id]) return reply?P3_SILENT:P3_TRANSPORT_ERROR;
    if(!reply) {
        if(!(word&0x100u) || cmd==0) { if(!s->ignore_output[id]) s->level[id]=(word&0x100u)?0:cmd; }
        else if(cmd==0x2e) { ++s->stores[id];s->fade[id]=(uint8_t)((s->dtr<<4)|(s->fade[id]&15u)); }
        return P3_SILENT;
    }
    ++s->queries[id];
    switch(cmd) {
    case 0x91:*answer=255;break;
    case 0xa2:*answer=s->minimum[id];break;
    case 0xa1:*answer=s->maximum[id];break;
    case 0xa5:*answer=s->fade[id];break;
    case 0xa0:*answer=s->level[id];break;
    case 0x90:*answer=(uint8_t)(s->status[id]|(s->level[id]?4u:0u));break;
    case 0x98:*answer=s->dtr;break;
    default:return P3_SILENT;
    }
    return P3_ANSWER;
}
static P3Port gear_port(FakeGear *s) { return (P3Port){s,gear_exchange,gear_ms,gear_wait}; }
#endif
