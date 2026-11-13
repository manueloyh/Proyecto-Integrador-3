#include "p3_local.h"
#include <stdio.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL local line %d: %s\n",__LINE__,#x); return 1; } } while(0)
typedef struct {
    uint32_t ms, frames, writes, offs, fail_at;
    unsigned level, minimum, maximum, fade, status;
    bool closed, offset, zero_readback;
    P3Local *local;
} Fake;
static void advance(Fake *f, unsigned n) {
    while (n--) {
        ++f->ms;
        if (f->ms%5u==0) p3_local_sample(f->local,f->ms,f->closed);
    }
}
static uint32_t now(void *p) { return ((Fake *)p)->ms; }
static bool wait_ms(void *p,uint32_t n) { advance(p,n); return true; }
static P3Wire exchange(void *p,uint16_t w,bool response,uint8_t *answer) {
    Fake *f=p; ++f->frames; advance(f,55);
    if (f->frames==f->fail_at) return P3_TRANSPORT_ERROR;
    switch(w) {
    case 0x0191: *answer=255; return P3_ANSWER;
    case 0x01a2: *answer=(uint8_t)f->minimum; return P3_ANSWER;
    case 0x01a1: *answer=(uint8_t)f->maximum; return P3_ANSWER;
    case 0x01a5: *answer=(uint8_t)f->fade; return P3_ANSWER;
    case 0x0190: *answer=(uint8_t)f->status; return P3_ANSWER;
    case 0x01a0:
        *answer=(uint8_t)(f->zero_readback ? 0 : f->offset && f->level>4 ? f->level-4 : f->level);
        return P3_ANSWER;
    case 0x0100: ++f->offs; f->level=0; return response ? P3_TRANSPORT_ERROR : P3_SILENT;
    default:
        if (w>=1 && w<=200 && !response) {
            ++f->writes;
            f->level=w<f->minimum ? f->minimum : w>f->maximum ? f->maximum : w;
            return P3_SILENT;
        }
        return P3_TRANSPORT_ERROR; /* rejects all configuration and commissioning writes */
    }
}
static P3Port port(Fake *f) { return (P3Port){f,exchange,now,wait_ms}; }
static void init(Fake *f,P3Local *s,bool closed,uint32_t start) {
    *f=(Fake){.ms=start,.minimum=149,.maximum=254,.fade=0x47,.closed=closed,.local=s};
    p3_local_init(s,start);
}
static void step(Fake *f,P3Mailbox *b) { p3_local_step(f->local,port(f),b); }
static void run_for(Fake *f,P3Mailbox *b,unsigned duration) {
    uint32_t start=f->ms;
    while (f->ms-start<duration) { advance(f,5); step(f,b); }
}
int main(void) {
    Fake f; P3Local s; P3Mailbox box={0};
    init(&f,&s,true,0);
    step(&f,&box); CHECK(s.phase==LOCAL_PROFILE && f.level==0 && f.writes==0);
    step(&f,&box); CHECK(s.phase==LOCAL_WAIT_RELEASE && f.writes==0);
    run_for(&f,&box,1500); CHECK(s.phase==LOCAL_WAIT_RELEASE && f.writes==0);
    /* Boot-held switch stays OFF until an open state was debounced. */
    f.closed=false; run_for(&f,&box,40); CHECK(s.phase==LOCAL_ACTIVE && f.writes==0);
    /* Repeated short bounces do not become an ON; held switch sends one ON. */
    for (unsigned width=5;width<=25;width+=5) {
        f.closed=true; advance(&f,width); step(&f,&box);
        f.closed=false; run_for(&f,&box,40);
        CHECK(f.writes==0 && s.sent==0);
    }
    f.closed=true; run_for(&f,&box,600);
    CHECK(f.writes==1 && s.sent==160 && s.actual==160 && s.last_result==P3_OK);
    unsigned writes=f.writes;
    run_for(&f,&box,2500);
    CHECK(f.writes==writes && f.level==160 && s.polls>0); /* no two-second OFF */
    CHECK(s.output_matches==1);
    /* A queried dim level differs but binary ON is still confirmed; no ramp restarts. */
    f.offset=true; run_for(&f,&box,1200);
    CHECK(s.sent==160 && s.actual==156 && s.last_result==P3_OK && s.output_matches==1);
    CHECK(f.writes==writes);
    f.offset=false;
    /* OFF bypasses send interval as soon as the open state is debounced. */
    f.closed=false; advance(&f,40); unsigned before=f.offs; step(&f,&box);
    CHECK(f.offs==before+1 && s.sent==0 && s.actual==0 && s.output_matches==1);
    /* An in-flight failed readback becomes unknown and requires OFF recovery. */
    f.closed=true; advance(&f,600); f.fail_at=f.frames+2; step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.sent==256 && s.actual==256 && s.faults==1);
    CHECK(s.output_matches==256);
    writes=f.writes; run_for(&f,&box,1800);
    CHECK(f.level==0 && f.writes==writes && s.phase==LOCAL_WAIT_RELEASE);
    f.closed=false; run_for(&f,&box,40); f.closed=true; run_for(&f,&box,600);
    CHECK(s.phase==LOCAL_ACTIVE && f.level>0);
    /* Zero during fade is reported honestly without resending the same target. */
    f.zero_readback=true; writes=f.writes; run_for(&f,&box,2200);
    CHECK(s.actual==0 && s.output_matches==0 && f.writes==writes);
    f.zero_readback=false;
    run_for(&f,&box,10000);
    CHECK(s.history_count==P3_LOCAL_HISTORY && s.history_next<P3_LOCAL_HISTORY);
    for (unsigned n=1;n<P3_LOCAL_HISTORY;++n) {
        unsigned a=(s.history_next+n-1)%P3_LOCAL_HISTORY;
        unsigned b=(s.history_next+n)%P3_LOCAL_HISTORY;
        CHECK(s.history[b].ms-s.history[a].ms<=2000);
    }
    s.stop=1; step(&f,&box);
    CHECK(s.phase==LOCAL_STOPPED && s.actual==0 && f.level==0);
    unsigned frames=f.frames; run_for(&f,&box,1000); CHECK(f.frames==frames);
    /* Driver limits, control-gear failure and invalid ON code inhibit illumination. */
    init(&f,&s,false,0); f.minimum=201;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.writes==0);
    init(&f,&s,false,0); f.status=1;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.writes==0);
    init(&f,&s,false,0); s.on_level=201;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.writes==0);
    init(&f,&s,false,0); f.maximum=150;
    step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.closed=true; run_for(&f,&box,600); CHECK(s.sent==150);
    /* Regression: reported lamp fault while OFF must not trap startup in retries.
     * Retain the diagnostic and release gate; only an explicit close requests ON. */
    init(&f,&s,true,0); f.status=2;
    step(&f,&box); step(&f,&box); run_for(&f,&box,1500);
    CHECK(s.phase==LOCAL_WAIT_RELEASE && s.gear_status==2 && s.faults==0);
    CHECK(f.writes==0 && f.level==0);
    f.closed=false; run_for(&f,&box,40);
    CHECK(s.phase==LOCAL_ACTIVE && f.writes==0 && s.released==1);
    CHECK(s.sent==0 && s.actual==0 && s.output_matches==1);
    f.closed=true; run_for(&f,&box,600);
    CHECK(f.writes==1 && s.sent==160 && s.actual==160 && s.last_result==P3_OK);
    CHECK(s.gear_status==2 && s.history[(s.history_next+7)%8].status==2);
    writes=f.writes; run_for(&f,&box,2500);
    CHECK(f.writes==writes && s.faults==0 && s.polls>0 && s.gear_status==2);
    f.status=0; run_for(&f,&box,1200);
    CHECK(s.gear_status==0 && s.sent==160 && f.writes==writes);
    f.closed=false; f.status=2; run_for(&f,&box,40);
    CHECK(s.actual==0 && s.sent==0 && s.gear_status==2 && s.last_result==P3_OK);
    unsigned offs=f.offs; run_for(&f,&box,2200);
    CHECK(f.offs==offs && f.writes==writes && s.phase==LOCAL_ACTIVE && s.faults==0);
    /* Missing light remains visible as requested/actual mismatch, not false ON. */
    f.zero_readback=true; f.closed=true; run_for(&f,&box,600);
    CHECK(s.sent==160 && s.actual==0 && s.output_matches==0 && s.gear_status==2);
    writes=f.writes; run_for(&f,&box,2200);
    CHECK(f.writes==writes && s.actual==0 && s.output_matches==0 && s.faults==0);
    /* Bit0 still inhibits in profile, after output and during periodic polling. */
    init(&f,&s,false,0); f.status=3;
    step(&f,&box); step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && f.writes==0);
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.closed=true; advance(&f,600); f.status=1; step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && s.faults==1);
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.status=1; run_for(&f,&box,1200);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && s.faults==1);
    /* Delayed bus startup: OFF retry rate bounded, no queued ON. */
    init(&f,&s,false,0); f.fail_at=1;
    step(&f,&box); frames=f.frames; advance(&f,500); step(&f,&box); CHECK(f.frames==frames);
    run_for(&f,&box,1800); CHECK(s.phase==LOCAL_ACTIVE && f.writes==0);
    /* Every output exchange fault position recovers without relighting held switch. */
    for (unsigned n=1;n<=3;++n) {
        init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
        f.closed=true; advance(&f,600); f.fail_at=f.frames+n; step(&f,&box);
        CHECK(s.phase==LOCAL_START_OFF && s.sent==256 && s.actual==256);
        writes=f.writes; run_for(&f,&box,1800);
        CHECK(f.level==0 && f.writes==writes && s.phase==LOCAL_WAIT_RELEASE);
    }
    /* Unsigned millisecond wrap across boot and later maintained transitions. */
    init(&f,&s,false,0xffffff00u);
    step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    CHECK(s.phase==LOCAL_ACTIVE && f.level==0);
    f.closed=true; run_for(&f,&box,600); CHECK(s.sent==160);
    s.stop=1; step(&f,&box); CHECK(s.phase==LOCAL_STOPPED && f.level==0);
    /* A stale retry deadline must not block ACTIVE after 2^31 ms uptime. */
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.closed=true; run_for(&f,&box,600);
    f.ms+=0x80000000u; f.closed=false; advance(&f,40); step(&f,&box);
    CHECK(s.phase==LOCAL_ACTIVE && s.sent==0 && f.level==0);
    printf("Local maintained switch: %u checks OK; debounce, persistent ON, readback, recovery and wrap\n",checks);
    return 0;
}
