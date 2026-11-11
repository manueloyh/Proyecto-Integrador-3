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
    } else if (word == 0xff00) { /* OFF allowed, never ON. */ }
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
    f.min_verify_gap=0xffffffffu; return f;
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
    CHECK(run(&f,&box,6)==P3_BAD_COMMAND);
    puts("P3 native: protocol, 256 reply values, wrap/jitter, commissioning and injected failures OK");
    printf("Checks: %u; fault positions: %u\n",checks,baseline);
    return 0;
}
