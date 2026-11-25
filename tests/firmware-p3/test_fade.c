#include "p3.h"
#include <stdio.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL fade line %d: %s\n",__LINE__,#x); return 1; } } while(0)
typedef struct {
    uint32_t ms,frames,fail_at,corrupt_at,silent_at,pair_ms,trace_ms[32];
    unsigned fade[64],stores[64],dtr;
    uint16_t pending,trace[32];
    bool wrong_dtr,ignore_store,wrong_rate,slow_pair;
} Fake;
static uint32_t now(void *p) { return ((Fake*)p)->ms; }
static bool wait(void *p,uint32_t n) { ((Fake*)p)->ms+=n; return true; }
static P3Wire exchange(void *p,uint16_t word,bool reply,uint8_t *answer) {
    Fake *f=p;
    uint32_t started=f->ms;
    if (f->frames<32) { f->trace[f->frames]=word; f->trace_ms[f->frames]=started; }
    ++f->frames;
    f->ms+=55;
    if (f->frames==f->fail_at) return P3_TRANSPORT_ERROR;
    if (f->frames==f->corrupt_at) return P3_CORRUPT;
    if (f->frames==f->silent_at) return P3_SILENT;
    if ((word&0xff00u)==0xa300u && !reply) { f->dtr=word&255u; return P3_SILENT; }
    unsigned address=word>>9, data=word&255u;
    if (address>63 || !(word&0x100u)) return P3_TRANSPORT_ERROR;
    if (reply && data==0xa5) { *answer=(uint8_t)f->fade[address]; return P3_ANSWER; }
    if (reply && data==0x98) { *answer=(uint8_t)(f->wrong_dtr ? f->dtr+1 : f->dtr); return P3_ANSWER; }
    if (!reply && data==0x2e) {
        if (f->pending==word && started-f->pair_ms<100u) {
            ++f->stores[address];
            if (!f->ignore_store) f->fade[address]=(f->dtr<<4)|(f->wrong_rate ? 0u : (f->fade[address]&15u));
            f->pending=0;
        } else {
            f->pending=word; f->pair_ms=started;
            if (f->slow_pair) f->ms=started+100u;
        }
        return P3_SILENT;
    }
    return P3_TRANSPORT_ERROR; /* No illumination/reset/commissioning accepted. */
}
static void init(Fake *f) {
    memset(f,0,sizeof *f);
    for (unsigned i=0;i<64;++i) f->fade[i]=0x59;
    f->fade[1]=0x47;
}
static P3Result set(Fake *f,P3Mailbox *box,unsigned address,unsigned code) {
    return p3_set_fade_time((P3Port){f,exchange,now,wait},box,address,code);
}
int main(void) {
    Fake f; P3Mailbox box={0}; init(&f);
    CHECK(set(&f,&box,0,1)==P3_OK);
    CHECK(f.fade[0]==0x19 && f.fade[1]==0x47 && f.stores[0]==1 && f.stores[1]==0);
    CHECK(g_p3_driver.fade_time_rate==0x19 && box.frames==6 && box.answers==3);
    const uint16_t expected[]={0x01a5,0xa301,0x0198,0x012e,0x012e,0x01a5};
    for (unsigned i=0;i<6;++i) CHECK(f.trace[i]==expected[i]);
    CHECK(f.trace_ms[4]-f.trace_ms[3]==55u);
    unsigned count=f.frames;
    CHECK(set(&f,&box,0,1)==P3_OK && f.frames==count+1 && f.stores[0]==1);
    CHECK(set(&f,&box,1,1)==P3_OK && f.fade[1]==0x17 && f.fade[0]==0x19);
    CHECK(f.stores[1]==1 && f.stores[0]==1);
    for (unsigned n=1;n<=6;++n) {
        init(&f); f.fail_at=n;
        CHECK(set(&f,&box,0,1)==P3_IO_ERROR && f.frames==n);
        CHECK(f.stores[1]==0 && f.fade[1]==0x47);
        if (n==6) { /* Lost readback after store: retry must not write again. */
            CHECK(f.stores[0]==1 && f.fade[0]==0x19);
            CHECK(set(&f,&box,0,1)==P3_OK && f.stores[0]==1 && box.frames==1);
        }
    }
    for (unsigned n=1;n<=6;n+=2) {
        init(&f); f.corrupt_at=n;
        CHECK(set(&f,&box,0,1)==(n==5 ? P3_IO_ERROR : P3_BAD_REPLY));
    }
    init(&f); f.silent_at=1; CHECK(set(&f,&box,0,1)==P3_NO_REPLY && !f.stores[0]);
    init(&f); f.wrong_dtr=true; CHECK(set(&f,&box,0,1)==P3_VERIFY_FAILED && f.frames==3 && !f.stores[0]);
    init(&f); f.ignore_store=true; CHECK(set(&f,&box,0,1)==P3_VERIFY_FAILED && f.fade[0]==0x59);
    init(&f); f.wrong_rate=true; CHECK(set(&f,&box,0,1)==P3_VERIFY_FAILED);
    init(&f); f.slow_pair=true; CHECK(set(&f,&box,0,1)==P3_IO_ERROR && f.frames==4 && !f.stores[0]);
    init(&f); CHECK(set(&f,&box,64,1)==P3_BAD_COMMAND && f.frames==0);
    CHECK(set(&f,&box,0,256)==P3_BAD_COMMAND && f.frames==0);
    CHECK(set(&f,&box,0,16)==P3_BAD_COMMAND && f.frames==0);
    for (unsigned code=0;code<=15;++code) {
        init(&f); f.ms=UINT32_MAX-40u;
        CHECK(set(&f,&box,63,code)==P3_OK);
        CHECK(f.fade[63]==((code<<4)|9u));
        CHECK(f.stores[63]==(code==5 ? 0u : 1u) && f.stores[0]==0);
    }
    printf("Addressed fade configuration: %u checks OK; pair timing, DTR, readback, isolation and failures\n",checks);
    return 0;
}
