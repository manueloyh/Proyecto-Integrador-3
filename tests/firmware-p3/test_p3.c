#include "p3.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)
typedef struct { uint32_t random; unsigned address; bool active, withdrawn; } Gear;
typedef struct {
    Gear gears[2]; unsigned count, frames, writes, initialise_pairs, randomise_pairs;
    uint32_t ms, search, pair_ms, last_verify, min_verify_gap;
    uint16_t pending;
    unsigned fail_at, corrupt_at, bad_at, per_frame_ms;
    bool verify_bad, readback_bad, stop_wait, no_compare;
    unsigned minimum, maximum, actual, actual_b, level_writes, off_writes;
    bool wrong_level, ignore_off;
    unsigned status, fade;
    uint16_t trace[256];
} Fake;
static uint32_t ms(void *ctx) { return ((Fake *)ctx)->ms; }
static bool wait(void *ctx, uint32_t n) {
    Fake *f = ctx; f->ms += n; return !f->stop_wait;
}
static P3Wire transact(void *ctx, uint16_t word, bool reply, uint8_t *out) {
    Fake *f = ctx;
    uint32_t started = f->ms;
    f->ms += f->per_frame_ms ? f->per_frame_ms : 55;
    ++f->frames;
    if (f->frames <= 256) f->trace[f->frames-1] = word;
    if (f->frames == f->fail_at) return P3_TRANSPORT_ERROR;
    if (f->frames == f->corrupt_at) return P3_CORRUPT;
    if (f->frames == f->bad_at) { *out=0; return P3_ANSWER; }
    unsigned command = word >> 8, data = word & 255;
    if (word == 0xa100) {
        for (unsigned i=0;i<f->count;++i) f->gears[i].active=false;
        f->pending=0;
        return P3_SILENT;
    }
    if (word == 0xa500 || word == 0xa700) {
        if (f->pending == word && started - f->pair_ms < 100) {
            if (word == 0xa500) {
                ++f->initialise_pairs;
                for (unsigned i=0;i<f->count;++i) {
                    f->gears[i].active=true;
                    f->gears[i].withdrawn=false;
                }
            } else ++f->randomise_pairs;
            f->pending=0;
        } else { f->pending=word; f->pair_ms=started; }
        return P3_SILENT;
    }
    if (f->pending) return P3_TRANSPORT_ERROR; /* No interleaved pair accepted. */
    if (command == 0xb1) f->search=(f->search & 0x00ffffu)|(data<<16);
    else if (command == 0xb3) f->search=(f->search & 0xff00ffu)|(data<<8);
    else if (command == 0xb5) f->search=(f->search & 0xffff00u)|data;
    else if (word == 0xa900) {
        if (f->no_compare) return P3_SILENT;
        for (unsigned i=0;i<f->count;++i)
            if (f->gears[i].active && !f->gears[i].withdrawn && f->gears[i].random<=f->search) {
                *out=255; return P3_ANSWER;
            }
        return P3_SILENT;
    } else if (word == 0xab00) {
        for (unsigned i=0;i<f->count;++i)
            if (f->gears[i].active && f->gears[i].random == f->search)
                f->gears[i].withdrawn=true;
    } else if (command == 0xb7 || command == 0xb9 || command == 0xbb) {
        for (unsigned i=0;i<f->count;++i) {
            Gear *g=&f->gears[i];
            if (!g->active || g->withdrawn || g->random!=f->search) continue;
            if (command == 0xb7) { g->address=data>>1; ++f->writes; }
            else if (command == 0xb9) {
                if (g->address==(data>>1) && !f->verify_bad) { *out=255; return P3_ANSWER; }
            } else { *out=f->readback_bad ? 255 : (uint8_t)(g->address*2+1); return P3_ANSWER; }
        }
        return P3_SILENT;
    } else if ((command==1 || command==3) && data==0) {
        ++f->off_writes;
        if (!f->ignore_off) {
            if (command==1) f->actual=0;
            else f->actual_b=0;
        }
    } else if ((command==1 || command==3) && data==5) {
        ++f->level_writes;
        if (command==1) f->actual=f->maximum;
        else f->actual_b=f->maximum;
    } else if ((command==0 || command==2) && data>0 && data<255) {
        ++f->level_writes;
        unsigned *actual=command==0 ? &f->actual : &f->actual_b;
        *actual=data<f->minimum ? f->minimum : data>f->maximum ? f->maximum : data;
    } else if ((command==1 || command==3) &&
               (data==0xa0 || data==0xa1 || data==0xa2 || data==0xa5 || data==0x90)) {
        bool present=false;
        for (unsigned i=0;i<f->count;++i)
            if (f->gears[i].address==(command>>1)) present=true;
        if (!present) return P3_SILENT;
        unsigned actual=command==1 ? f->actual : f->actual_b;
        *out=(uint8_t)(data==0xa0 ? (f->wrong_level ? 42 : actual) :
                       data==0xa1 ? f->maximum : data==0xa2 ? f->minimum :
                       data==0xa5 ? f->fade : f->status);
        return P3_ANSWER;
    } else if (word == 0xff91) {
        if (f->count) { *out=255; return P3_ANSWER; }
        return P3_SILENT;
    } else if (word == 0xff00) { /* Commissioning OFF only. */ }
    else if (command<128 && (command&1) && data==0x91) {
        if (f->last_verify) {
            uint32_t delta=started-f->last_verify;
            if (delta<f->min_verify_gap) f->min_verify_gap=delta;
        }
        f->last_verify=started;
        for (unsigned i=0;i<f->count;++i) if (f->gears[i].address==(command>>1)) {
            *out=255; return P3_ANSWER;
        }
        return P3_SILENT;
    } else return P3_TRANSPORT_ERROR;
    if (reply) return P3_TRANSPORT_ERROR;
    return P3_SILENT;
}
static Fake one(uint32_t random, unsigned address) {
    Fake f={0}; f.count=1; f.gears[0].random=random; f.gears[0].address=address;
    f.min_verify_gap=0xffffffffu; f.minimum=1; f.maximum=254; return f;
}
static P3Result run(Fake *f, P3Mailbox *b, unsigned op) {
    P3Port p={f,transact,ms,wait}; return p3_execute(p,b,op);
}
static size_t make_reply(unsigned value, unsigned half, uint16_t start, P3Edge edges[24]) {
    bool previous=true; size_t n=0;
    for (unsigned i=0;i<22;++i) {
        unsigned bit=i<2 ? 1 : i<18 ? ((value>>(8-i/2))&1) : 1;
        bool high=i>=18 ? true : (i&1) ? bit!=0 : bit==0;
        if (high!=previous) edges[n++]=(P3Edge){(uint16_t)(start+i*half),(uint8_t)high};
        previous=high;
    }
    return n;
}
int main(void) {
    uint32_t tx[38];
    p3_encode(0xa500,tx);
    CHECK(tx[0]==(1u<<24) && tx[1]==(1u<<8));
    for (unsigned bit=0;bit<16;++bit) {
        bool one_bit=(0xa500u>>(15-bit))&1u;
        CHECK(tx[2+2*bit]==(one_bit ? (1u<<24):(1u<<8)));
        CHECK(tx[3+2*bit]==(one_bit ? (1u<<8):(1u<<24)));
    }
    for (unsigned i=34;i<38;++i) CHECK(tx[i]==(1u<<8));
    for (unsigned value=0;value<256;++value) {
        for (unsigned h=375;h<=458;h+=41) {
            P3Edge edges[24]; uint8_t answer=0;
            size_t n=make_reply(value,h,65000,edges);
            uint16_t now=(uint16_t)(edges[n-1].us+2600);
            CHECK(p3_decode(edges,n,now,&answer) && answer==value);
            CHECK(!p3_decode(edges,n,(uint16_t)(edges[n-1].us+100),&answer));
            edges[1].us=(uint16_t)(edges[0].us+100);
            CHECK(!p3_decode(edges,n,now,&answer));
        }
    }
    P3Edge invalid[2]={{0,0},{417,0}}; uint8_t byte;
    CHECK(!p3_decode(invalid,2,4000,&byte));
    CHECK(!p3_decode(0,0,0,&byte));
    const uint32_t randoms[]={0,1,0x123456,0xfffffe,0xffffff};
    unsigned baseline=0;
    for (unsigned i=0;i<5;++i) for (unsigned addr=0;addr<2;++addr) {
        Fake f=one(randoms[i],99); P3Mailbox box={0};
        CHECK(run(&f,&box,2+addr)==P3_OK);
        CHECK(f.writes==1 && f.gears[0].address==addr);
        CHECK(box.random_address==randoms[i] && box.verified==10);
        CHECK(f.initialise_pairs==2 && f.randomise_pairs==1);
        CHECK(!f.gears[0].active);
        if (i==2 && addr==0) baseline=f.frames;
    }
    Fake f=one(0x123456,12); P3Mailbox box={0};
    CHECK(run(&f,&box,3)==P3_OK && box.old_short==12 && f.gears[0].address==1);
    f=one(3,63); memset(&box,0,sizeof box);
    CHECK(run(&f,&box,1)==P3_OK && box.present_hi==(1u<<31) && f.writes==0);
    f=(Fake){0}; memset(&box,0,sizeof box);
    CHECK(run(&f,&box,1)==P3_OK && box.answers==0);
    CHECK(run(&f,&box,2)==P3_NO_REPLY && f.writes==0);
    f=one(3,99); f.count=2; f.gears[1]=(Gear){42,99,false,false};
    CHECK(run(&f,&box,2)==P3_MULTIPLE && f.writes==0);
    f=one(3,0); f.count=2; f.gears[1]=(Gear){42,1,false,false};
    CHECK(run(&f,&box,2)==P3_MULTIPLE && f.writes==0 && f.initialise_pairs==0);
    f=one(3,99); f.verify_bad=true;
    CHECK(run(&f,&box,2)==P3_VERIFY_FAILED && f.writes==1 && !f.gears[0].active);
    f=one(3,99); f.readback_bad=true;
    CHECK(run(&f,&box,2)==P3_VERIFY_FAILED && f.writes==1);
    f=one(3,99); f.stop_wait=true;
    CHECK(run(&f,&box,2)==P3_IO_ERROR && f.writes==0);
    for (unsigned n=1;n<=baseline;++n) {
        f=one(0x123456,99); f.fail_at=n;
        CHECK(run(&f,&box,2)!=P3_OK);
        f=one(0x123456,99); f.corrupt_at=n;
        CHECK(run(&f,&box,2)!=P3_OK);
        f=one(0x123456,99); f.bad_at=n;
        CHECK(run(&f,&box,2)!=P3_OK);
    }
    f=one(3,99); f.per_frame_ms=150000;
    CHECK(run(&f,&box,2)==P3_DEADLINE && f.writes==0);
    f=one(0,0);
    CHECK(run(&f,&box,4)==P3_OK && box.verified==10 && f.writes==0);
    CHECK(f.min_verify_gap>=1000);
    CHECK(run(&f,&box,5)==P3_VERIFY_FAILED && box.verified==0);
    CHECK(run(&f,&box,0)==P3_BAD_COMMAND);
    CHECK(run(&f,&box,11)==P3_BAD_COMMAND);
    /* Light commands target address 0, use actual-level queries (zero is a
     * valid byte), and always attempt OFF after an admitted operation. */
    f=one(0,0); f.actual=180;
    CHECK(run(&f,&box,6)==P3_OK && f.actual==0 && g_p3_light.off_level==0);
    CHECK(f.trace[0]==0x0100 && f.trace[1]==0x01a0 && box.answers==1);
    for (unsigned level=1;level<=200;++level) {
        f=one(0,0); f.minimum=151;
        CHECK(run(&f,&box,(level<<8)|7)==P3_OK);
        CHECK(g_p3_light.requested==level && g_p3_light.observed==(level<151 ? 151 : level));
        CHECK(g_p3_light.off_level==0 && f.actual==0 && f.level_writes==1);
        CHECK(f.writes==0 && f.initialise_pairs==0 && f.ms>=2000);
        CHECK(f.trace[5]==level && f.trace[f.frames-2]==0x0100);
    }
    f=one(0,0); f.maximum=170;
    CHECK(run(&f,&box,(200u<<8)|7)==P3_OK && g_p3_light.observed==170);
    const unsigned invalid_ops[]={7,11,0x10006,0xc907,0xff07,0x10007,13,0x10c,0xc90d,0x1000d,0x10e,0x10f};
    for (unsigned i=0;i<sizeof invalid_ops/sizeof invalid_ops[0];++i) {
        f=one(0,0);
        CHECK(run(&f,&box,invalid_ops[i])==P3_BAD_COMMAND && f.frames==0);
    }
    /* Missing/wrong gear cannot receive a level, but OFF is still attempted. */
    f=one(0,1);
    CHECK(run(&f,&box,0xa007)==P3_NO_REPLY && f.level_writes==0 && g_p3_light.off_attempted==1);
    f=one(0,0); f.minimum=201;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.level_writes==0 && f.off_writes==1);
    f=one(0,0); f.minimum=0;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.level_writes==0);
    f=one(0,0); f.minimum=180; f.maximum=170;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.level_writes==0);
    f=one(0,0); f.maximum=255;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.level_writes==0);
    f=one(0,0); f.wrong_level=true;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.level_writes==0 && f.off_writes==2);
    f=one(0,0); f.actual=100; f.ignore_off=true;
    CHECK(run(&f,&box,6)==P3_VERIFY_FAILED && g_p3_light.off_level==100);
    /* Baseline 9 frames: present, min/max, OFF/query, DAPC/query, OFF/query. */
    for (unsigned n=1;n<=9;++n) {
        f=one(0,0); f.fail_at=n;
        CHECK(run(&f,&box,0xa007)!=P3_OK && g_p3_light.off_attempted>=1);
        if (n<=7) CHECK(f.actual==0); /* Successful cleanup after injected fault. */
        f=one(0,0); f.corrupt_at=n;
        CHECK(run(&f,&box,0xa007)!=P3_OK && g_p3_light.off_attempted>=1);
    }
    f=one(0,0); f.stop_wait=true;
    CHECK(run(&f,&box,0xa007)==P3_IO_ERROR && f.actual==0 && f.off_writes==2);
    f=one(0,0); f.bad_at=7;
    CHECK(run(&f,&box,0xa007)==P3_VERIFY_FAILED && f.actual==0 && g_p3_light.observed==0);

    /* Driver B shares the bus with A. Every frame, including readback and
     * cleanup after a failure, must use address 1. */
    Fake both=one(0,0);
    both.count=2;
    both.gears[1].address=1;
    both.actual=177;
    both.actual_b=180;
    f=both;
    CHECK(run(&f,&box,12)==P3_OK && f.actual==177 && f.actual_b==0);
    CHECK(f.frames==2 && f.trace[0]==0x0300 && f.trace[1]==0x03a0);
    f=both;
    const uint16_t pulse_b[]={0x0391,0x03a2,0x03a1,0x0300,0x03a0,
                              0x02a0,0x03a0,0x0300,0x03a0};
    CHECK(run(&f,&box,0xa00d)==P3_OK && f.actual==177 && f.actual_b==0);
    CHECK(f.frames==sizeof pulse_b/sizeof pulse_b[0] &&
          memcmp(f.trace,pulse_b,sizeof pulse_b)==0);
    CHECK(g_p3_light.observed==160 && g_p3_light.off_level==0 &&
          g_p3_light.off_attempted==2);
    for (unsigned n=1;n<=9;++n) {
        f=both; f.fail_at=n;
        CHECK(run(&f,&box,0xa00d)==P3_IO_ERROR && f.actual==177);
        CHECK(g_p3_light.off_attempted>=1);
        for (unsigned i=0;i<f.frames;++i) {
            CHECK(f.trace[i]==0x02a0 || (f.trace[i]>>8)==3);
        }
    }

    /* Dedicated maximum pulses use the read-back limit, including 254 and
     * a minimum above the free-form pulse cap, then turn off the same gear. */
    f=both; f.maximum=254; f.minimum=210;
    CHECK(run(&f,&box,14)==P3_OK && f.actual==0 && f.actual_b==180);
    CHECK(f.trace[0]==0x0191 && f.trace[2]==0x01a1 && f.trace[5]==0x0105 &&
          f.trace[7]==0x0100 && f.trace[8]==0x01a0);
    CHECK(g_p3_light.requested==254 && g_p3_light.expected==254 &&
          g_p3_light.observed==254 && g_p3_light.off_level==0);

    f=both; f.maximum=231;
    CHECK(run(&f,&box,15)==P3_OK && f.actual==177 && f.actual_b==0);
    CHECK(f.trace[0]==0x0391 && f.trace[2]==0x03a1 && f.trace[5]==0x0305 &&
          f.trace[7]==0x0300 && f.trace[8]==0x03a0);
    CHECK(g_p3_light.requested==231 && g_p3_light.observed==231 &&
          g_p3_light.off_level==0);

    f=both; f.maximum=255;
    CHECK(run(&f,&box,15)==P3_VERIFY_FAILED && f.level_writes==0 &&
          f.actual==177 && f.actual_b==0);
    CHECK(g_p3_light.requested==256 && g_p3_light.off_level==0);
    f=both; f.fail_at=7;
    CHECK(run(&f,&box,15)==P3_IO_ERROR && f.level_writes==1 &&
          f.actual==177 && f.actual_b==0 && f.trace[7]==0x0300);

    /* Broadcast probe finds a single gear at any short address, including
     * unaddressed sentinel. It never changes light or address/configuration. */
    for (unsigned address=0;address<=64;++address) {
        f=one(0,address==64 ? 255 : address); f.actual=177;
        CHECK(run(&f,&box,8)==P3_OK);
        CHECK(box.frames==1 && box.answers==1 && box.last_tx==0xff91 && box.last_rx==255);
        CHECK(f.actual==177 && f.level_writes==0 && f.off_writes==0 && f.writes==0);
        CHECK(f.gears[0].address==(address==64 ? 255 : address) && f.initialise_pairs==0);
    }
    f=(Fake){0};
    CHECK(run(&f,&box,8)==P3_NO_REPLY && box.answers==0 && box.last_rx==256);
    f=one(0,0); f.bad_at=1;
    CHECK(run(&f,&box,8)==P3_BAD_REPLY);
    f=one(0,0); f.corrupt_at=1;
    CHECK(run(&f,&box,8)==P3_BAD_REPLY);
    f=one(0,0); f.fail_at=1;
    CHECK(run(&f,&box,8)==P3_IO_ERROR);
    f=one(0,0); f.per_frame_ms=150000;
    CHECK(run(&f,&box,8)==P3_DEADLINE);
    /* Profile is read-only; local output checks communication and OFF,
     * while exact dimming remains a separate timed-pulse verification. */
    f=one(0,0); f.status=0x14; f.fade=0x47; f.actual=176;
    CHECK(run(&f,&box,9)==P3_OK && box.frames==6 && f.level_writes==0 && f.off_writes==0);
    CHECK(g_p3_driver.minimum==1 && g_p3_driver.maximum==254 &&
          g_p3_driver.fade_time_rate==0x47 && g_p3_driver.gear_status==0x14 &&
          g_p3_driver.actual_level==176);
    CHECK(run(&f,&box,10)==P3_OK && box.frames==2 && g_p3_driver.actual_level==176);
    for (unsigned n=1;n<=6;++n) {
        f=one(0,0); f.fail_at=n;
        CHECK(run(&f,&box,9)!=P3_OK && f.level_writes==0 && f.off_writes==0);
        f=one(0,0); f.corrupt_at=n;
        CHECK(run(&f,&box,9)!=P3_OK);
    }
    f=one(0,0); f.actual=255;
    CHECK(run(&f,&box,9)==P3_BAD_REPLY);
    f=one(0,0); f.wrong_level=true;
    P3Port port={&f,transact,ms,wait};
    CHECK(p3_set_output(port,&box,0,180)==P3_OK && g_p3_driver.actual_level==42);
    CHECK(f.level_writes==1 && f.off_writes==0); /* does not auto-OFF */
    f.wrong_level=false;
    CHECK(p3_set_output(port,&box,0,0)==P3_OK && g_p3_driver.actual_level==0);
    CHECK(p3_set_output(port,&box,0,255)==P3_BAD_COMMAND);
    CHECK(p3_set_output(port,&box,0,254)==P3_OK && g_p3_driver.actual_level==254);
    f=one(0,0); f.actual=100; f.ignore_off=true; port.context=&f;
    CHECK(p3_set_output(port,&box,0,0)==P3_VERIFY_FAILED);
    /* Fast runtime path sends one frame; it must never pretend to read back. */
    f=one(0,0); port.context=&f;
    CHECK(p3_send_output(port,&box,0,180)==P3_OK && box.frames==1 && box.answers==0);
    CHECK(f.level_writes==1 && f.trace[0]==180);
    f=one(0,1); port.context=&f;
    CHECK(p3_send_output(port,&box,1,254)==P3_OK && f.trace[0]==0x02fe);
    f=one(0,0); f.actual=100; f.ignore_off=true; port.context=&f;
    CHECK(p3_send_output(port,&box,0,0)==P3_OK && box.frames==1 && f.actual==100);
    f=one(0,0); f.fail_at=1; port.context=&f;
    CHECK(p3_send_output(port,&box,0,180)==P3_IO_ERROR);
    CHECK(p3_send_output(port,&box,64,180)==P3_BAD_COMMAND);
    CHECK(p3_send_output(port,&box,0,255)==P3_BAD_COMMAND);
    puts("P3 native: protocol, 256 reply values, wrap/jitter, commissioning and injected failures OK");
    printf("Checks: %u; fault positions: %u\n",checks,baseline);
    return 0;
}
