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
    uint32_t trace[64],trace_count;
} Fake;
static void advance(Fake *f, unsigned n) {
    while (n--) {
        ++f->ms;
        p3_pot_tick(&g_p3_pot,f->ms);
        if (f->ms%5u==0) {
            for (unsigned i=0; i<f->channels; ++i)
                p3_local_sample(&f->local[i],f->ms,f->gear[i].closed);
        }
    }
}
static uint32_t now(void *p) { return ((Fake *)p)->ms; }
static bool wait_ms(void *p,uint32_t n) { advance(p,n); return true; }
static P3Wire exchange(void *p,uint16_t w,bool response,uint8_t *answer) {
    Fake *f=p;
    if (f->trace_count<64) f->trace[f->trace_count++]=w|(response ? 0x10000u : 0u);
    ++f->frames; advance(f,55);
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
    g_p3_pot.simulation_enabled=1;
    g_p3_pot.simulated_adc=500;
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
static void setup(Fake *f,P3Local s[2],unsigned count,uint32_t start) {
    init(f,s,false,start); f->channels=count;
    if (count==2) {
        f->gear[1]=(FakeGear){.minimum=100,.maximum=230,.fade=0x26,.present=true};
        p3_local_init(&s[1],start,1);
    }
}
static void run(Fake *f,P3Mailbox *box,unsigned duration) {
    if (f->channels==2) run_pair(f,box,duration); else run_for(f,box,duration);
}
static int selection_and_hold(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,2,0);
    f.gear[0].closed=f.gear[1].closed=true;
    f.gear[0].level=200; f.gear[1].level=180;
    run(&f,&box,1800);
    CHECK(s[0].phase==LOCAL_WAIT_RELEASE && s[1].phase==LOCAL_WAIT_RELEASE);
    CHECK(!f.gear[0].level && !f.gear[1].level && !f.gear[0].writes && !f.gear[1].writes);
    f.gear[0].closed=false; run(&f,&box,80);
    CHECK(s[0].phase==LOCAL_ACTIVE && s[1].phase==LOCAL_WAIT_RELEASE);
    g_p3_pot.simulated_adc=1000; run(&f,&box,500);
    CHECK(!s[0].requested && !f.gear[0].writes); /* No selection: pot has no target. */
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(s[0].selected && s[0].requested==254 && f.gear[0].level==254);
    CHECK(!f.gear[1].level && !f.gear[1].writes);
    f.gear[0].closed=false; run(&f,&box,200);
    CHECK(!s[0].selected && s[0].requested==254 && f.gear[0].level==254);
    unsigned a_writes=f.gear[0].writes, a_offs=f.gear[0].offs;
    g_p3_pot.simulated_adc=500; run(&f,&box,1200);
    CHECK(f.gear[0].level==254 && f.gear[0].writes==a_writes && f.gear[0].offs==a_offs);
    f.gear[1].closed=false; run(&f,&box,80);
    f.gear[1].closed=true; run(&f,&box,700);
    CHECK(s[1].selected && f.gear[1].level==163 && f.gear[0].level==254);
    f.gear[1].closed=false; run(&f,&box,100);
    g_p3_pot.simulated_adc=0; run(&f,&box,700);
    CHECK(f.gear[0].level==254 && f.gear[1].level==163); /* Both retain different levels. */
    f.gear[0].closed=true; run(&f,&box,500);
    CHECK(!f.gear[0].level && f.gear[1].level==163 && !s[0].requested);
    f.gear[0].closed=false; run(&f,&box,100);
    CHECK(!f.gear[0].level && f.gear[1].level==163); /* OFF is retained too. */
    f.gear[0].closed=f.gear[1].closed=true; run(&f,&box,500);
    CHECK(!f.gear[0].level && !f.gear[1].level);
    g_p3_pot.simulated_adc=1000; run(&f,&box,1000);
    CHECK(f.gear[0].level==254 && f.gear[1].level==230);
    f.gear[0].closed=false; run(&f,&box,100);
    g_p3_pot.simulated_adc=500; run(&f,&box,1000);
    CHECK(f.gear[0].level==254 && f.gear[1].level==163);
    unsigned revision=g_p3_pot.revision;
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(g_p3_pot.revision==revision); /* Reselect without any pot movement. */
    CHECK(f.gear[0].level==200 && f.gear[1].level==163);
    a_writes=f.gear[0].writes; unsigned b_writes=f.gear[1].writes;
    g_p3_pot.simulated_adc=503; run(&f,&box,1200);
    CHECK(f.gear[0].writes==a_writes && f.gear[1].writes==b_writes);
    CHECK(s[0].history_count<=8 && s[0].history_next<8);
    return 0;
}
static int frozen_release_snapshot(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,1,0);
    run(&f,&box,1200); g_p3_pot.simulated_adc=1000;
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(f.gear[0].level==254);
    /* Input ISR keeps running while foreground cannot service the channel. */
    g_p3_pot.simulated_adc=500; advance(&f,120);
    f.gear[0].closed=false; advance(&f,50);
    unsigned frozen=s[0].edit_position;
    CHECK(!s[0].selected && frozen==2048);
    g_p3_pot.simulated_adc=1000; advance(&f,100);
    CHECK(s[0].edit_position==frozen && g_p3_pot.committed_position==4095);
    s[0].last_io_ms=f.ms; /* Represents a just completed bus exchange. */
    step(&f,&box);
    CHECK(s[0].requested==200 && s[0].sent==254 && f.gear[0].level==254);
    advance(&f,500); step(&f,&box);
    CHECK(!s[0].selected && f.gear[0].level==200 && s[0].sent==200);
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(f.gear[0].level==254); /* Current pot, not the previously retained level. */
    /* A complete short edit can end before the foreground sees either edge. */
    f.gear[0].closed=false; run(&f,&box,100);
    g_p3_pot.simulated_adc=500; advance(&f,100);
    f.gear[0].closed=true; advance(&f,50);
    f.gear[0].closed=false; advance(&f,50);
    g_p3_pot.simulated_adc=1000; advance(&f,100);
    advance(&f,500); step(&f,&box);
    CHECK(!s[0].selected && f.gear[0].level==200);
    return 0;
}
static int adc_and_debounce(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,1,0);
    run(&f,&box,1300);
    g_p3_pot.simulation_enabled=0; (void)p3_pot_sample(&g_p3_pot,65536);
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(!g_p3_pot.ready && !f.gear[0].level && !f.gear[0].writes);
    g_p3_pot.simulated_adc=1000; g_p3_pot.simulation_enabled=1;
    run(&f,&box,700); CHECK(f.gear[0].level==254);
    g_p3_pot.simulation_enabled=0; (void)p3_pot_sample(&g_p3_pot,65536);
    run(&f,&box,1000); CHECK(f.gear[0].level==254 && s[0].requested==254);
    f.gear[0].closed=false; run(&f,&box,80);
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(f.gear[0].level==254); /* Invalid ADC cannot replace a stored level. */
    g_p3_pot.simulated_adc=0; g_p3_pot.simulation_enabled=1;
    run(&f,&box,500); CHECK(!f.gear[0].level);
    f.gear[0].closed=false; run(&f,&box,100);
    g_p3_pot.simulated_adc=1000; advance(&f,100);
    for (unsigned i=0;i<4;++i) { f.gear[0].closed=true; advance(&f,10); f.gear[0].closed=false; advance(&f,10); }
    run(&f,&box,300); CHECK(!s[0].selected && !f.gear[0].level);
    f.gear[0].closed=true; run(&f,&box,700); CHECK(f.gear[0].level==254);
    /* OFF bypasses the ON rate limit. */
    g_p3_pot.simulated_adc=0; advance(&f,100); s[0].last_io_ms=f.ms;
    step(&f,&box); CHECK(!f.gear[0].level && !s[0].requested);
    return 0;
}
static int faults_and_stop(void) {
    for (unsigned n=1;n<=3;++n) {
        Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,2,0);
        run(&f,&box,1600); f.gear[0].closed=f.gear[1].closed=true;
        run(&f,&box,900); CHECK(f.gear[0].level==200 && f.gear[1].level==163);
        f.gear[1].closed=false; run(&f,&box,100);
        g_p3_pot.simulated_adc=1000; advance(&f,650);
        f.fail_at=f.frames+n; p3_local_step(&s[0],port(&f),&box);
        if (s[0].phase==LOCAL_ACTIVE) { advance(&f,P3_LOCAL_VERIFY_IDLE_MS); p3_local_step(&s[0],port(&f),&box); }
        CHECK(s[0].phase==LOCAL_START_OFF && !s[0].requested && !s[0].edit_valid);
        run(&f,&box,2200);
        CHECK(s[0].phase==LOCAL_WAIT_RELEASE && !f.gear[0].level && f.gear[1].level==163);
        f.gear[0].closed=false; run(&f,&box,100);
        f.gear[0].closed=true; run(&f,&box,700);
        CHECK(f.gear[0].level==254 && f.gear[1].level==163);
    }
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,1,0);
    run(&f,&box,1300); f.gear[0].status=2; f.gear[0].closed=true;
    run(&f,&box,700); CHECK(f.gear[0].level==200 && !s[0].faults);
    unsigned writes=f.gear[0].writes;
    f.gear[0].offset=true; run(&f,&box,1500);
    CHECK(s[0].actual==196 && s[0].output_matches==1 && f.gear[0].writes==writes);
    f.gear[0].zero_readback=true; run(&f,&box,1500);
    CHECK(s[0].actual==0 && !s[0].output_matches && f.gear[0].writes==writes);
    f.gear[0].zero_readback=false; f.gear[0].offset=false;
    s[0].stop=1; step(&f,&box); CHECK(s[0].phase==LOCAL_STOPPED && !f.gear[0].level);
    unsigned frames=f.frames; run(&f,&box,2000); CHECK(f.frames==frames);
    setup(&f,s,2,0); f.gear[1].present=false; run(&f,&box,2000);
    f.gear[0].closed=true; run(&f,&box,700);
    CHECK(f.gear[0].level==200 && s[1].faults>0);
    setup(&f,s,1,0); run(&f,&box,1300); f.gear[0].status=1;
    advance(&f,1200); step(&f,&box);
    CHECK(s[0].phase==LOCAL_START_OFF && s[0].faults==1);
    return 0;
}
static int clocks_and_invalid_targets(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,1,UINT32_MAX-800u);
    run(&f,&box,1600); g_p3_pot.simulated_adc=1000; f.gear[0].closed=true;
    run(&f,&box,700); CHECK(f.gear[0].level==254);
    f.gear[0].closed=false; run(&f,&box,100);
    f.ms+=0x80000000u; g_p3_pot.simulated_adc=0;
    run(&f,&box,500); CHECK(f.gear[0].level==254);
    f.gear[0].closed=true; run(&f,&box,500); CHECK(!f.gear[0].level);
    s[0].edit_position=4096; s[0].edit_valid=1; ++s[0].edit_revision;
    step(&f,&box); CHECK(s[0].last_result==P3_BAD_COMMAND && s[0].phase==LOCAL_START_OFF);
    return 0;
}
static int short_fade_startup(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,2,0);
    for (unsigned i=0;i<2;++i) s[i].fade_code=P3_LOCAL_FADE_CODE;
    run(&f,&box,2000);
    CHECK(f.gear[0].fade==((P3_LOCAL_FADE_CODE<<4)|7u) && f.gear[1].fade==((P3_LOCAL_FADE_CODE<<4)|6u));
    CHECK(f.gear[0].fade_stores==1 && f.gear[1].fade_stores==1);
    CHECK(s[0].fade_result==P3_OK && s[1].fade_result==P3_OK);
    CHECK(s[0].fade_before==0x47 && s[1].fade_before==0x26);
    CHECK(!f.gear[0].level && !f.gear[1].level && !f.gear[0].writes && !f.gear[1].writes);
    for (unsigned i=0;i<2;++i) { p3_local_init(&s[i],f.ms,i); s[i].fade_code=P3_LOCAL_FADE_CODE; }
    run(&f,&box,2000);
    CHECK(f.gear[0].fade_stores==1 && f.gear[1].fade_stores==1);
    setup(&f,s,2,0); f.gear[0].ignore_fade=true;
    for (unsigned i=0;i<2;++i) s[i].fade_code=P3_LOCAL_FADE_CODE;
    run(&f,&box,4500);
    CHECK(s[0].fade_result==P3_VERIFY_FAILED && s[0].fade_attempted==1);
    CHECK(s[0].phase==LOCAL_ACTIVE && f.gear[0].fade_stores==1);
    CHECK(s[1].fade_result==P3_OK && f.gear[1].fade==((P3_LOCAL_FADE_CODE<<4)|6u));
    f.gear[1].closed=true; run(&f,&box,700);
    CHECK(f.gear[1].level==163 && !f.gear[0].level);
    return 0;
}
static int fast_output_and_deferred_checks(void) {
    Fake f; P3Local s[2]; P3Mailbox box={0}; setup(&f,s,2,0);
    run(&f,&box,1600); g_p3_pot.simulated_adc=1000;
    f.gear[0].closed=f.gear[1].closed=true; advance(&f,60);
    for (unsigned i=0;i<2;++i) { s[i].last_observed_ms=f.ms; s[i].last_io_ms=f.ms-P3_LOCAL_UPDATE_MS; }
    f.trace_count=0; uint32_t started=f.ms;
    p3_local_service(s,port(&f),&box);
    CHECK(f.trace_count==2 && f.trace[0]==254 && f.trace[1]==0x02e6);
    CHECK(f.ms-started==110); /* Two 55-ms simulated exchanges, no query in between. */
    CHECK(f.gear[0].level==254 && f.gear[1].level==230);
    CHECK(s[0].actual==256 && s[1].actual==256 && s[0].output_matches==256);
    CHECK(s[0].polls==0 && s[1].polls==0); /* Sent is not verified. */
    advance(&f,P3_LOCAL_VERIFY_IDLE_MS);
    p3_local_service(s,port(&f),&box);
    CHECK(s[0].polls==1 && s[1].polls==0 && s[0].actual==254);
    p3_local_service(s,port(&f),&box);
    CHECK(s[1].polls==1 && s[1].actual==230);
    g_p3_pot.simulated_adc=0; advance(&f,25); f.trace_count=0;
    p3_local_service(s,port(&f),&box);
    CHECK(f.trace[0]==0x0100 && f.trace[1]==0x0300 && f.trace_count==2);
    CHECK(s[0].actual==256 && s[1].actual==256);
    p3_local_service(s,port(&f),&box);
    CHECK(f.trace_count==2); /* Unknown readback never causes an OFF storm. */
    advance(&f,P3_LOCAL_VERIFY_IDLE_MS); p3_local_service(s,port(&f),&box); p3_local_service(s,port(&f),&box);
    CHECK(!s[0].actual && !s[1].actual);
    unsigned polls_a=s[0].polls,polls_b=s[1].polls;
    started=f.ms;
    while (f.ms-started<3500) {
        g_p3_pot.simulated_adc=(f.ms/100u)%2 ? 350 : 850;
        advance(&f,20); p3_local_service(s,port(&f),&box);
    }
    CHECK(s[0].polls>polls_a && s[1].polls>polls_b);
    CHECK(f.ms-s[0].last_observed_ms<P3_LOCAL_POLL_MS+500u);
    CHECK(f.ms-s[1].last_observed_ms<P3_LOCAL_POLL_MS+500u);
    /* Delayed verification still detects an OFF that the gear ignored. */
    setup(&f,s,1,0); run(&f,&box,1300); f.gear[0].closed=true;
    g_p3_pot.simulated_adc=1000; run(&f,&box,700);
    g_p3_pot.simulated_adc=0; advance(&f,25);
    step(&f,&box); f.gear[0].level=254; /* Inject ignored OFF after transport completed. */
    advance(&f,P3_LOCAL_VERIFY_IDLE_MS); step(&f,&box);
    CHECK(s[0].phase==LOCAL_START_OFF && s[0].last_result==P3_VERIFY_FAILED);
    return 0;
}
int main(void) {
    if (selection_and_hold() || frozen_release_snapshot() || adc_and_debounce() ||
        faults_and_stop() || clocks_and_invalid_targets() || short_fade_startup() ||
        fast_output_and_deferred_checks()) return 1;
    printf("Local selection switches: %u checks OK; independent retention, pot OFF, snapshots, failures and fade\n",checks);
    return 0;
}
