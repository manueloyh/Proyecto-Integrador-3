#include "p3_local.h"
#include <stdio.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL local line %d: %s\n",__LINE__,#x); return 1; } } while(0)
typedef struct {
    unsigned level, minimum, maximum, fade, status, writes, offs, fade_stores;
    bool closed, offset, zero_readback, present, ignore_fade;
} FakeGear;
typedef struct {
    uint32_t ms, frames, fail_at;
    FakeGear gear[P3_LOCAL_CHANNELS];
    P3Local *local;
    unsigned channels, dtr;
    uint16_t fade_pending;
    uint32_t fade_pair_ms;
} Fake;
static void advance(Fake *f, unsigned n) {
    while (n--) {
        ++f->ms;
        if (f->ms%5u==0) {
            for (unsigned i=0; i<f->channels; ++i)
                p3_local_sample(&f->local[i],f->ms,f->gear[i].closed);
        }
    }
}
static uint32_t now(void *p) { return ((Fake *)p)->ms; }
static bool wait_ms(void *p,uint32_t n) { advance(p,n); return true; }
static P3Wire exchange(void *p,uint16_t w,bool response,uint8_t *answer) {
    Fake *f=p; ++f->frames; advance(f,55);
    if (f->frames==f->fail_at) return P3_TRANSPORT_ERROR;
    if ((w&0xff00u)==0xa300u && !response) { f->dtr=w&255u; return P3_SILENT; }
    unsigned address=w>>9;
    unsigned data=w&255u;
    if (address>=P3_LOCAL_CHANNELS) return P3_TRANSPORT_ERROR;
    FakeGear *gear=&f->gear[address];
    if (!gear->present) return P3_SILENT;
    if (!(w&0x0100u)) {
        if (response || data<1 || data>254) return P3_TRANSPORT_ERROR;
        ++gear->writes;
        gear->level=data<gear->minimum ? gear->minimum :
                    data>gear->maximum ? gear->maximum : data;
        return P3_SILENT;
    }
    if (!response) {
        if (data==0x2e) {
            if (f->fade_pending==w && f->ms-f->fade_pair_ms<100u) {
                ++gear->fade_stores;
                if (!gear->ignore_fade) gear->fade=(f->dtr<<4)|(gear->fade&15u);
                f->fade_pending=0;
            } else { f->fade_pending=w; f->fade_pair_ms=f->ms; }
            return P3_SILENT;
        }
        if (data!=0) return P3_TRANSPORT_ERROR;
        f->fade_pending=0;
        ++gear->offs;
        gear->level=0;
        return P3_SILENT;
    }
    switch(data) {
    case 0x91: *answer=255; break;
    case 0xa2: *answer=(uint8_t)gear->minimum; break;
    case 0xa1: *answer=(uint8_t)gear->maximum; break;
    case 0xa5: *answer=(uint8_t)gear->fade; break;
    case 0x98: *answer=(uint8_t)f->dtr; break;
    case 0x90: *answer=(uint8_t)gear->status; break;
    case 0xa0:
        *answer=(uint8_t)(gear->zero_readback ? 0 :
                         gear->offset && gear->level>4 ? gear->level-4 : gear->level);
        break;
    default: return P3_TRANSPORT_ERROR;
    }
    return P3_ANSWER;
}
static P3Port port(Fake *f) { return (P3Port){f,exchange,now,wait_ms}; }
static void init(Fake *f,P3Local *s,bool closed,uint32_t start) {
    *f=(Fake){.ms=start,.local=s,.channels=1};
    f->gear[0]=(FakeGear){.minimum=149,.maximum=254,.fade=0x47,.closed=closed,.present=true};
    p3_local_init(s,start,0);
    p3_pot_init(&g_p3_pot, 0, 1000, false);
}
static void step(Fake *f,P3Mailbox *b) { p3_local_step(f->local,port(f),b); }
static void run_for(Fake *f,P3Mailbox *b,unsigned duration) {
    uint32_t start=f->ms;
    while (f->ms-start<duration) { advance(f,5); step(f,b); }
}
static void run_pair(Fake *f,P3Mailbox *box,unsigned duration) {
    uint32_t start=f->ms;
    while (f->ms-start<duration) {
        advance(f,5);
        p3_pot_tick(&g_p3_pot, f->ms);
        p3_local_service(f->local,port(f),box);
    }
}
static int two_switches(void) {
    P3Local channels[P3_LOCAL_CHANNELS];
    P3Mailbox box={0};
    Fake f;
    init(&f,channels,true,0);
    f.channels=P3_LOCAL_CHANNELS;
    f.gear[0].level=200; /* Simulate a driver already lit at boot. */
    f.gear[1]=(FakeGear){.minimum=100,.maximum=155,.fade=0x26,.level=155,
                         .closed=true,.present=true};
    p3_local_init(&channels[1],f.ms,1);
    run_pair(&f,&box,1500);
    CHECK(channels[0].phase==LOCAL_WAIT_RELEASE && channels[1].phase==LOCAL_WAIT_RELEASE);
    CHECK(f.gear[0].level==0 && f.gear[1].level==0);
    CHECK(f.gear[0].writes==0 && f.gear[1].writes==0);
    CHECK(channels[0].minimum==149 && channels[1].minimum==100 &&
          channels[0].fade_time_rate==0x47 && channels[1].fade_time_rate==0x26);

    f.gear[1].closed=false;
    run_pair(&f,&box,40);
    f.gear[1].closed=true;
    run_pair(&f,&box,700);
    CHECK(channels[0].phase==LOCAL_WAIT_RELEASE && f.gear[0].level==0 && f.gear[0].writes==0);
    CHECK(channels[1].phase==LOCAL_ACTIVE && f.gear[1].level==155 && channels[1].actual==155);

    f.gear[0].closed=false;
    run_pair(&f,&box,40);
    f.gear[0].closed=true;
    run_pair(&f,&box,700);
    CHECK(f.gear[0].level==160 && f.gear[1].level==155);
    run_pair(&f,&box,2500);
    CHECK(f.gear[0].level==160 && f.gear[1].level==155);
    CHECK(f.gear[0].writes==1 && f.gear[1].writes==1);

    f.gear[1].closed=false;
    run_pair(&f,&box,250);
    CHECK(f.gear[0].level==160 && f.gear[1].level==0 && channels[1].actual==0);

    /* A silent B must not block A or replay B's held switch on recovery. */
    f.gear[1].present=false;
    f.gear[1].closed=true;
    run_pair(&f,&box,1600);
    CHECK(channels[1].faults>0 && f.gear[0].level==160 && channels[0].faults==0);
    f.gear[0].closed=false;
    run_pair(&f,&box,250);
    CHECK(f.gear[0].level==0 && channels[0].actual==0);
    f.gear[0].closed=true;
    run_pair(&f,&box,700);
    CHECK(f.gear[0].level==160 && channels[0].phase==LOCAL_ACTIVE);
    f.gear[1].present=true;
    run_pair(&f,&box,1800);
    CHECK(channels[1].phase==LOCAL_WAIT_RELEASE && f.gear[1].writes==1 && f.gear[1].level==0);

    f.gear[1].closed=false;
    run_pair(&f,&box,40);
    f.gear[1].closed=true;
    run_pair(&f,&box,700);
    CHECK(f.gear[0].level==160 && f.gear[1].level==155);
    channels[0].stop=channels[1].stop=1;
    run_pair(&f,&box,5);
    CHECK(channels[0].phase==LOCAL_STOPPED && channels[1].phase==LOCAL_STOPPED);
    CHECK(f.gear[0].level==0 && f.gear[1].level==0);
    return 0;
}
static int shared_potentiometer(void) {
    P3Local channels[P3_LOCAL_CHANNELS];
    P3Mailbox box={0};
    Fake f;
    init(&f, channels, false, 0);
    f.channels=P3_LOCAL_CHANNELS;
    f.gear[1]=(FakeGear){.minimum=100, .maximum=230, .fade=0x47, .present=true};
    p3_local_init(&channels[1], f.ms, 1);
    g_p3_pot.simulation_enabled=1;
    g_p3_pot.simulated_adc=0;
    run_pair(&f, &box, 1500);
    CHECK(g_p3_pot.ready && g_p3_pot.percent==0);
    CHECK(channels[0].on_level==149 && channels[1].on_level==100);
    CHECK(f.gear[0].writes==0 && f.gear[1].writes==0);

    f.gear[0].closed=true;
    run_pair(&f, &box, 700);
    CHECK(f.gear[0].level==149 && f.gear[1].level==0);
    g_p3_pot.simulated_adc=500;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level==202 && f.gear[1].level==0 && f.gear[1].writes==0);
    CHECK(channels[1].on_level==165);
    unsigned writes_a=f.gear[0].writes;
    g_p3_pot.simulated_adc=503;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level==202 && f.gear[0].writes==writes_a);
    g_p3_pot.simulated_adc=550;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level>202 && f.gear[0].level<254 && f.gear[1].level==0);

    f.gear[1].closed=true;
    run_pair(&f, &box, 700);
    CHECK(f.gear[0].level>202 && f.gear[1].level>165 && f.gear[1].level<230);
    g_p3_pot.simulated_adc=1000;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level==254 && f.gear[1].level==230);
    CHECK(channels[0].on_level==254 && channels[1].on_level==230);
    CHECK(channels[0].sent==254 && channels[1].sent==230);

    f.gear[0].closed=false;
    run_pair(&f, &box, 250);
    CHECK(f.gear[0].level==0 && f.gear[1].level==230);
    writes_a=f.gear[0].writes;
    g_p3_pot.simulated_adc=0;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level==0 && f.gear[0].writes==writes_a && f.gear[1].level==100);
    f.gear[0].closed=true;
    run_pair(&f, &box, 700);
    CHECK(f.gear[0].level==149 && f.gear[1].level==100);

    writes_a=f.gear[0].writes;
    unsigned writes_b=f.gear[1].writes;
    g_p3_pot.simulated_adc=65536;
    run_pair(&f, &box, 1200);
    CHECK(!g_p3_pot.ready && g_p3_pot.rejected_samples>0);
    CHECK(f.gear[0].writes==writes_a && f.gear[1].writes==writes_b);
    CHECK(f.gear[0].level==149 && f.gear[1].level==100);
    g_p3_pot.simulated_adc=500;
    run_pair(&f, &box, 1200);
    CHECK(g_p3_pot.ready && f.gear[0].level==202 && f.gear[1].level==165);

    f.gear[0].closed=f.gear[1].closed=false;
    run_pair(&f, &box, 400);
    CHECK(f.gear[0].level==0 && f.gear[1].level==0);
    writes_a=f.gear[0].writes;
    writes_b=f.gear[1].writes;
    g_p3_pot.simulated_adc=1000;
    run_pair(&f, &box, 1200);
    CHECK(f.gear[0].level==0 && f.gear[1].level==0);
    CHECK(f.gear[0].writes==writes_a && f.gear[1].writes==writes_b);
    return 0;
}
static int short_fade_startup(void) {
    P3Local channels[P3_LOCAL_CHANNELS]; P3Mailbox box={0}; Fake f;
    init(&f,channels,false,0); f.channels=P3_LOCAL_CHANNELS;
    f.gear[1]=(FakeGear){.minimum=100,.maximum=230,.fade=0x26,.present=true};
    p3_local_init(&channels[1],0,1);
    for (unsigned i=0;i<2;++i) channels[i].fade_code=P3_LOCAL_FADE_CODE;
    run_pair(&f,&box,2200);
    CHECK(f.gear[0].fade==0x17 && f.gear[1].fade==0x16);
    CHECK(f.gear[0].fade_stores==1 && f.gear[1].fade_stores==1);
    CHECK(channels[0].fade_before==0x47 && channels[1].fade_before==0x26);
    CHECK(channels[0].fade_result==P3_OK && channels[1].fade_result==P3_OK);
    CHECK(channels[0].phase==LOCAL_ACTIVE && channels[1].phase==LOCAL_ACTIVE);
    CHECK(f.gear[0].level==0 && f.gear[1].level==0 && !f.gear[0].writes && !f.gear[1].writes);
    f.gear[0].closed=f.gear[1].closed=true; run_pair(&f,&box,700);
    CHECK(f.gear[0].level>0 && f.gear[1].level>0);
    f.gear[0].closed=f.gear[1].closed=false; run_pair(&f,&box,400);
    for (unsigned i=0;i<2;++i) { p3_local_init(&channels[i],f.ms,i); channels[i].fade_code=P3_LOCAL_FADE_CODE; }
    run_pair(&f,&box,2000);
    CHECK(f.gear[0].fade_stores==1 && f.gear[1].fade_stores==1); /* No repeat EEPROM writes. */
    /* A rejects its store: recover on existing fade, B still configures/works. */
    init(&f,channels,false,0); f.channels=P3_LOCAL_CHANNELS; f.gear[0].ignore_fade=true;
    f.gear[1]=(FakeGear){.minimum=100,.maximum=230,.fade=0x26,.present=true};
    p3_local_init(&channels[1],0,1);
    for (unsigned i=0;i<2;++i) channels[i].fade_code=P3_LOCAL_FADE_CODE;
    run_pair(&f,&box,4500);
    CHECK(channels[0].fade_result==P3_VERIFY_FAILED && channels[0].fade_attempted==1);
    CHECK(channels[0].phase==LOCAL_ACTIVE && f.gear[0].fade==0x47 && f.gear[0].fade_stores==1);
    CHECK(channels[1].fade_result==P3_OK && f.gear[1].fade==0x16);
    f.gear[1].closed=true; run_pair(&f,&box,700);
    CHECK(f.gear[1].level>0 && !f.gear[0].level);
    run_pair(&f,&box,3000); CHECK(f.gear[0].fade_stores==1);
    return 0;
}
int main(void) {
    Fake f; P3Local s; P3Mailbox box={0};
    init(&f,&s,true,0);
    step(&f,&box); CHECK(s.phase==LOCAL_PROFILE && f.gear[0].level==0 && f.gear[0].writes==0);
    step(&f,&box); CHECK(s.phase==LOCAL_WAIT_RELEASE && f.gear[0].writes==0);
    run_for(&f,&box,1500); CHECK(s.phase==LOCAL_WAIT_RELEASE && f.gear[0].writes==0);
    /* Boot-held switch stays OFF until an open state was debounced. */
    f.gear[0].closed=false; run_for(&f,&box,40); CHECK(s.phase==LOCAL_ACTIVE && f.gear[0].writes==0);
    /* Repeated short bounces do not become an ON; held switch sends one ON. */
    for (unsigned width=5;width<=25;width+=5) {
        f.gear[0].closed=true; advance(&f,width); step(&f,&box);
        f.gear[0].closed=false; run_for(&f,&box,40);
        CHECK(f.gear[0].writes==0 && s.sent==0);
    }
    f.gear[0].closed=true; run_for(&f,&box,600);
    CHECK(f.gear[0].writes==1 && s.sent==160 && s.actual==160 && s.last_result==P3_OK);
    unsigned writes=f.gear[0].writes;
    run_for(&f,&box,2500);
    CHECK(f.gear[0].writes==writes && f.gear[0].level==160 && s.polls>0); /* no two-second OFF */
    CHECK(s.output_matches==1);
    /* A queried dim level differs but binary ON is still confirmed; no ramp restarts. */
    f.gear[0].offset=true; run_for(&f,&box,1200);
    CHECK(s.sent==160 && s.actual==156 && s.last_result==P3_OK && s.output_matches==1);
    CHECK(f.gear[0].writes==writes);
    f.gear[0].offset=false;
    /* OFF bypasses send interval as soon as the open state is debounced. */
    f.gear[0].closed=false; advance(&f,40); unsigned before=f.gear[0].offs; step(&f,&box);
    CHECK(f.gear[0].offs==before+1 && s.sent==0 && s.actual==0 && s.output_matches==1);
    /* An in-flight failed readback becomes unknown and requires OFF recovery. */
    f.gear[0].closed=true; advance(&f,600); f.fail_at=f.frames+2; step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.sent==256 && s.actual==256 && s.faults==1);
    CHECK(s.output_matches==256);
    writes=f.gear[0].writes; run_for(&f,&box,1800);
    CHECK(f.gear[0].level==0 && f.gear[0].writes==writes && s.phase==LOCAL_WAIT_RELEASE);
    f.gear[0].closed=false; run_for(&f,&box,40); f.gear[0].closed=true; run_for(&f,&box,600);
    CHECK(s.phase==LOCAL_ACTIVE && f.gear[0].level>0);
    /* Zero during fade is reported honestly without resending the same target. */
    f.gear[0].zero_readback=true; writes=f.gear[0].writes; run_for(&f,&box,2200);
    CHECK(s.actual==0 && s.output_matches==0 && f.gear[0].writes==writes);
    f.gear[0].zero_readback=false;
    run_for(&f,&box,10000);
    CHECK(s.history_count==P3_LOCAL_HISTORY && s.history_next<P3_LOCAL_HISTORY);
    for (unsigned n=1;n<P3_LOCAL_HISTORY;++n) {
        unsigned a=(s.history_next+n-1)%P3_LOCAL_HISTORY;
        unsigned b=(s.history_next+n)%P3_LOCAL_HISTORY;
        CHECK(s.history[b].ms-s.history[a].ms<=2000);
    }
    s.stop=1; step(&f,&box);
    CHECK(s.phase==LOCAL_STOPPED && s.actual==0 && f.gear[0].level==0);
    unsigned frames=f.frames; run_for(&f,&box,1000); CHECK(f.frames==frames);
    /* Driver limits, control-gear failure and invalid ON code inhibit illumination. */
    init(&f,&s,false,0); f.gear[0].minimum=255;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.gear[0].writes==0);
    init(&f,&s,false,0); f.gear[0].status=1;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.gear[0].writes==0);
    init(&f,&s,false,0); s.on_level=255;
    step(&f,&box); step(&f,&box); CHECK(s.phase==LOCAL_START_OFF && f.gear[0].writes==0);
    init(&f,&s,false,0); f.gear[0].maximum=150;
    step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.gear[0].closed=true; run_for(&f,&box,600); CHECK(s.sent==150);
    /* Regression: reported lamp fault while OFF must not trap startup in retries.
     * Retain the diagnostic and release gate; only an explicit close requests ON. */
    init(&f,&s,true,0); f.gear[0].status=2;
    step(&f,&box); step(&f,&box); run_for(&f,&box,1500);
    CHECK(s.phase==LOCAL_WAIT_RELEASE && s.gear_status==2 && s.faults==0);
    CHECK(f.gear[0].writes==0 && f.gear[0].level==0);
    f.gear[0].closed=false; run_for(&f,&box,40);
    CHECK(s.phase==LOCAL_ACTIVE && f.gear[0].writes==0 && s.released==1);
    CHECK(s.sent==0 && s.actual==0 && s.output_matches==1);
    f.gear[0].closed=true; run_for(&f,&box,600);
    CHECK(f.gear[0].writes==1 && s.sent==160 && s.actual==160 && s.last_result==P3_OK);
    CHECK(s.gear_status==2 && s.history[(s.history_next+7)%8].status==2);
    writes=f.gear[0].writes; run_for(&f,&box,2500);
    CHECK(f.gear[0].writes==writes && s.faults==0 && s.polls>0 && s.gear_status==2);
    f.gear[0].status=0; run_for(&f,&box,1200);
    CHECK(s.gear_status==0 && s.sent==160 && f.gear[0].writes==writes);
    f.gear[0].closed=false; f.gear[0].status=2; run_for(&f,&box,40);
    CHECK(s.actual==0 && s.sent==0 && s.gear_status==2 && s.last_result==P3_OK);
    unsigned offs=f.gear[0].offs; run_for(&f,&box,2200);
    CHECK(f.gear[0].offs==offs && f.gear[0].writes==writes && s.phase==LOCAL_ACTIVE && s.faults==0);
    /* Missing light remains visible as requested/actual mismatch, not false ON. */
    f.gear[0].zero_readback=true; f.gear[0].closed=true; run_for(&f,&box,600);
    CHECK(s.sent==160 && s.actual==0 && s.output_matches==0 && s.gear_status==2);
    writes=f.gear[0].writes; run_for(&f,&box,2200);
    CHECK(f.gear[0].writes==writes && s.actual==0 && s.output_matches==0 && s.faults==0);
    /* Bit0 still inhibits in profile, after output and during periodic polling. */
    init(&f,&s,false,0); f.gear[0].status=3;
    step(&f,&box); step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && f.gear[0].writes==0);
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.gear[0].closed=true; advance(&f,600); f.gear[0].status=1; step(&f,&box);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && s.faults==1);
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.gear[0].status=1; run_for(&f,&box,1200);
    CHECK(s.phase==LOCAL_START_OFF && s.last_result==P3_VERIFY_FAILED && s.faults==1);
    /* Delayed bus startup: OFF retry rate bounded, no queued ON. */
    init(&f,&s,false,0); f.fail_at=1;
    step(&f,&box); frames=f.frames; advance(&f,500); step(&f,&box); CHECK(f.frames==frames);
    run_for(&f,&box,1800); CHECK(s.phase==LOCAL_ACTIVE && f.gear[0].writes==0);
    /* Every output exchange fault position recovers without relighting held switch. */
    for (unsigned n=1;n<=3;++n) {
        init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
        f.gear[0].closed=true; advance(&f,600); f.fail_at=f.frames+n; step(&f,&box);
        CHECK(s.phase==LOCAL_START_OFF && s.sent==256 && s.actual==256);
        writes=f.gear[0].writes; run_for(&f,&box,1800);
        CHECK(f.gear[0].level==0 && f.gear[0].writes==writes && s.phase==LOCAL_WAIT_RELEASE);
    }
    /* Unsigned millisecond wrap across boot and later maintained transitions. */
    init(&f,&s,false,0xffffff00u);
    step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    CHECK(s.phase==LOCAL_ACTIVE && f.gear[0].level==0);
    f.gear[0].closed=true; run_for(&f,&box,600); CHECK(s.sent==160);
    s.stop=1; step(&f,&box); CHECK(s.phase==LOCAL_STOPPED && f.gear[0].level==0);
    /* A stale retry deadline must not block ACTIVE after 2^31 ms uptime. */
    init(&f,&s,false,0); step(&f,&box); step(&f,&box); run_for(&f,&box,40);
    f.gear[0].closed=true; run_for(&f,&box,600);
    f.ms+=0x80000000u; f.gear[0].closed=false; advance(&f,40); step(&f,&box);
    CHECK(s.phase==LOCAL_ACTIVE && s.sent==0 && f.gear[0].level==0);
    if (short_fade_startup()) return 1;
    if (two_switches()) return 1;
    if (shared_potentiometer()) return 1;
    printf("Local maintained switches: %u checks OK; debounce, isolation, recovery and wrap\n",checks);
    return 0;
}
