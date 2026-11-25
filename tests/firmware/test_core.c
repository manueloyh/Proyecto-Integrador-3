#include "gateway.h"
#include "host_ingress.h"
#include "bench_mapping.h"
#include "p3_pot.h"
#include "vectors.h"
#include "ets_vectors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while (0)
/* B limits are synthetic; only address1 and its KNX mapping were observed. */
static const ShbChannelConfig config[2] = {{true,0,149,254},{true,1,100,230}};
static ShbActuation action(ShbGateway *g, uint8_t id, uint32_t now) {
    ShbActuation r = {0}; CHECK(shb_gateway_target(g,id,now,&r)); return r;
}
static void setup(ShbGateway *g) {
    CHECK(shb_gateway_init(g,config,SHB_RELATIVE_TRAVEL_MS));
    for (uint8_t i=0;i<2;++i) {
        CHECK(!g->channel[i].ready);
        ShbActuation r=action(g,i,0); CHECK(r.level==0 && r.address==i);
        CHECK(shb_gateway_observe(g,&r,true,false,true,0,0));
        CHECK(g->channel[i].ready);
    }
}
static void edit(ShbGateway *g, uint8_t id, uint32_t seq, bool selected, uint16_t p, bool off) {
    ShbLocalEdit e={seq,p,selected,true,off}; CHECK(shb_gateway_local(g,id,&e)==SHB_OK);
}
static void brightness(void) {
    for (unsigned c=0;c<2;++c)
        for (unsigned p=0;p<=4095;++p)
            for (unsigned off=0;off<2;++off)
                CHECK(shb_local_level((uint16_t)p,off!=0,config[c].minimum,config[c].maximum)==
                    p3_pot_output(p,off!=0,config[c].minimum,config[c].maximum));
    CHECK(shb_local_level(4096,false,149,254)==SHB_LEVEL_UNKNOWN);
    CHECK(shb_local_level(0,true,0,254)==SHB_LEVEL_UNKNOWN);
    CHECK(!shb_limits_valid(0,254) && !shb_limits_valid(200,100) && !shb_limits_valid(1,255));
    for (unsigned n=1;n<=6400;++n) {
        uint8_t a=shb_position_level((uint16_t)n,149,254);
        CHECK(a>=149 && a<=254);
        CHECK(shb_position_level((uint16_t)n,254,254)==254);
        if (n>1) CHECK(a>=shb_position_level((uint16_t)(n-1),149,254));
    }
    for (unsigned n=149;n<=254;++n)
        CHECK(shb_position_level(shb_level_position((uint8_t)n,149,254),149,254)==n);
}
static void local_priority(void) {
    ShbGateway g; setup(&g);
    CHECK(shb_gateway_onoff(&g,0,true,0)==SHB_HOST_OFFLINE);
    edit(&g,0,1,true,4095,false); CHECK(g.channel[0].target==254 && g.channel[1].target==0);
    shb_gateway_host(&g,true,0);
    ShbChannelState before=g.channel[0];
    CHECK(shb_gateway_onoff(&g,0,false,1)==SHB_LOCAL_PRIORITY);
    CHECK(shb_gateway_relative(&g,0,5,1)==SHB_LOCAL_PRIORITY);
    CHECK(memcmp(&before,&g.channel[0],sizeof(before))==0);
    CHECK(shb_gateway_onoff(&g,1,true,1)==SHB_OK && g.channel[1].target==100);
    edit(&g,0,2,false,123,false); CHECK(g.channel[0].target==149);
    shb_gateway_tick(&g,10000); CHECK(g.channel[0].target==149); /* No replay. */
    CHECK(shb_gateway_onoff(&g,0,false,10000)==SHB_OK && !g.channel[0].target);
    edit(&g,0,3,true,2500,false); uint8_t retained=g.channel[0].target;
    edit(&g,1,1,true,2500,false); CHECK(g.channel[1].target>=100 && g.channel[1].target<=230);
    edit(&g,0,4,false,2500,false);
    edit(&g,1,2,true,4095,false); CHECK(g.channel[0].target==retained && g.channel[1].target==230);
    edit(&g,0,5,true,4095,false); CHECK(g.channel[0].target==254); /* Reselect without motion. */
    ShbLocalEdit invalid={6,60000,true,false,false};
    CHECK(shb_gateway_local(&g,0,&invalid)==SHB_OK && g.channel[0].target==254);
    invalid=(ShbLocalEdit){7,4096,true,true,false};
    CHECK(shb_gateway_local(&g,0,&invalid)==SHB_INVALID);
    invalid=(ShbLocalEdit){5,0,false,true,true};
    CHECK(shb_gateway_local(&g,0,&invalid)==SHB_STALE && g.channel[0].selected);
    edit(&g,0,8,false,0,true); CHECK(!g.channel[0].target && !g.channel[0].selected);
    CHECK(shb_gateway_local(&g,0,&(ShbLocalEdit){8,4095,true,true,false})==SHB_STALE);
    /* A whole edit may end before Gateway is served: producer retains its final snapshot. */
    setup(&g); edit(&g,0,45,false,3300,false); CHECK(g.channel[0].target>149 && !g.channel[0].selected);
    setup(&g); edit(&g,0,UINT32_MAX,true,4095,false); edit(&g,0,0,false,123,false);
    CHECK(g.channel[0].target==149 && !g.channel[0].selected);
}
static void adc_snapshots(void) {
    ShbGateway g; setup(&g); P3Pot pot;
    p3_pot_init(&pot,30,2000,false);
    for (unsigned i=0;i<4;++i) (void)p3_pot_sample(&pot,2000);
    CHECK(pot.ready && !pot.output_off);
    edit(&g,0,1,true,(uint16_t)pot.committed_position,pot.output_off!=0);
    ShbLocalEdit final={2,(uint16_t)pot.committed_position,false,true,pot.output_off!=0};
    for (unsigned i=0;i<4;++i) (void)p3_pot_sample(&pot,30); /* Motion AFTER release. */
    CHECK(pot.output_off && shb_gateway_local(&g,0,&final)==SHB_OK);
    CHECK(g.channel[0].target==254 && !g.channel[0].selected);
    edit(&g,0,3,true,(uint16_t)pot.committed_position,pot.output_off!=0);
    CHECK(!g.channel[0].target);
}
static void relative(void) {
    ShbGateway g;
    for (unsigned raw=0;raw<16;++raw) {
        setup(&g); shb_gateway_host(&g,true,0); edit(&g,0,1,false,2100,false);
        uint16_t start=g.channel[0].position; uint8_t old=g.channel[0].target;
        CHECK(shb_gateway_relative(&g,0,(uint8_t)raw,100)==SHB_OK);
        unsigned step=raw&7u;
        if (!step) { CHECK(!g.channel[0].relative_active); continue; }
        unsigned delta=6400u>>(step-1);
        unsigned end=(raw&8u) ? start+delta : start>delta ? start-delta : 1;
        if (end>6400) end=6400;
        uint32_t duration=g.channel[0].relative_duration_ms;
        CHECK(duration>0 && duration<=4000);
        uint8_t last=old;
        for (unsigned t=0;t<=duration+5;t+=5) {
            shb_gateway_tick(&g,100+t); uint8_t level=g.channel[0].target;
            CHECK(level>=149 && level<=254);
            CHECK((raw&8u) ? level>=last : level<=last); last=level;
        }
        CHECK(g.channel[0].position==end && !g.channel[0].relative_active);
        shb_gateway_tick(&g,100000); CHECK(g.channel[0].position==end); /* Finite step, no lost-STOP runaway. */
    }
    for (unsigned stop=0;stop<=8;stop+=8) {
        setup(&g); shb_gateway_host(&g,true,0);
        CHECK(shb_gateway_relative(&g,0,9,0)==SHB_OK); /* OFF -> MIN, then full up. */
        CHECK(g.channel[0].target==149 && g.channel[0].relative_duration_ms==4000);
        CHECK(shb_gateway_relative(&g,0,(uint8_t)stop,1000)==SHB_OK);
        uint8_t stopped=g.channel[0].target;
        CHECK(stopped>149 && stopped<254 && !g.channel[0].relative_active);
        shb_gateway_tick(&g,10000); CHECK(g.channel[0].target==stopped);
    }
    setup(&g); shb_gateway_host(&g,true,0);
    CHECK(shb_gateway_relative(&g,0,5,0)==SHB_OK && !g.channel[0].target && !g.channel[0].relative_active);
    CHECK(shb_gateway_relative(&g,0,13,0)==SHB_OK && g.channel[0].relative_duration_ms==250);
    shb_gateway_tick(&g,250); CHECK(g.channel[0].position==401);
    CHECK(shb_gateway_relative(&g,0,1,250)==SHB_OK); shb_gateway_tick(&g,5000);
    CHECK(g.channel[0].target==149); /* Down stops at lit minimum. */
    CHECK(shb_gateway_onoff(&g,0,false,5001)==SHB_OK && !g.channel[0].target);
    CHECK(shb_gateway_onoff(&g,0,true,5002)==SHB_OK && g.channel[0].target==149);
    CHECK(shb_gateway_relative(&g,0,16,5003)==SHB_INVALID);
    CHECK(shb_gateway_relative(&g,0,9,UINT32_MAX-100)==SHB_OK);
    shb_gateway_tick(&g,3899); CHECK(g.channel[0].target==254 && !g.channel[0].relative_active);
    CHECK(shb_gateway_relative(&g,0,1,3900)==SHB_OK);
    shb_gateway_host(&g,false,4900); uint8_t held=g.channel[0].target;
    CHECK(!g.channel[0].relative_active && held<254);
    shb_gateway_tick(&g,9000); CHECK(g.channel[0].target==held);
    shb_gateway_host(&g,true,9001); shb_gateway_tick(&g,20000); CHECK(g.channel[0].target==held);
    CHECK(shb_gateway_relative(&g,0,9,20001)==SHB_OK);
    edit(&g,0,1,true,123,false); shb_gateway_tick(&g,24001);
    CHECK(g.channel[0].target==149 && !g.channel[0].relative_active);
}
static void observations(void) {
    ShbGateway g; setup(&g); shb_gateway_host(&g,true,0);
    CHECK(shb_gateway_onoff(&g,0,true,0)==SHB_OK);
    ShbActuation first=action(&g,0,0); CHECK(shb_gateway_sent(&g,&first,0));
    CHECK(!shb_gateway_sent(&g,&first,1) && g.channel[0].last_sent_ms==0);
    CHECK(!g.channel[0].on_valid && g.channel[0].operation==SHB_PENDING);
    ShbActuation tmp; CHECK(!shb_gateway_target(&g,0,1000,&tmp)); /* Sent once; observation pending. */
    edit(&g,0,1,true,4095,false);
    CHECK(!shb_gateway_observe(&g,&first,true,true,true,149,10));
    CHECK(!shb_gateway_target(&g,0,49,&tmp)); CHECK(shb_gateway_target(&g,0,50,&tmp));
    CHECK(tmp.level==254 && shb_gateway_sent(&g,&tmp,50));
    ShbActuation wrong=tmp; wrong.address=63;
    CHECK(!shb_gateway_observe(&g,&wrong,true,true,true,254,60));
    CHECK(shb_gateway_observe(&g,&tmp,true,true,true,254,60));
    CHECK(g.channel[0].operation==SHB_VERIFIED && g.channel[0].on_valid);
    CHECK(!shb_gateway_observe(&g,&tmp,true,false,true,0,61)); /* Duplicate cannot rewrite. */
    edit(&g,0,2,false,0,true); tmp=action(&g,0,61); /* OFF bypasses50ms target interval. */
    CHECK(shb_gateway_observe(&g,&tmp,true,true,true,254,62));
    CHECK(g.channel[0].operation==SHB_FAILED && g.channel[0].observed_on);
    uint32_t failed=g.channel[0].revision;
    CHECK(shb_gateway_onoff(&g,0,false,103)==SHB_OK && g.channel[0].revision!=failed);
    tmp=action(&g,0,103);
    CHECK(shb_gateway_observe(&g,&tmp,false,false,true,255,104));
    CHECK(!g.channel[0].on_valid && !g.channel[0].level_valid && g.channel[0].observed_level==256);
    shb_gateway_recover(&g,0); CHECK(!g.channel[0].ready && g.channel[1].ready);
    CHECK(shb_gateway_onoff(&g,0,true,104)==SHB_NOT_READY);
    CHECK(shb_gateway_onoff(&g,1,true,104)==SHB_OK);
    tmp=action(&g,0,104); CHECK(tmp.level==0);
    CHECK(shb_gateway_observe(&g,&tmp,true,false,true,0,105) && g.channel[0].ready);
    CHECK(shb_gateway_init(&g,config,4000));
    tmp=action(&g,0,0); CHECK(shb_gateway_observe(&g,&tmp,false,false,false,256,10));
    CHECK(!g.channel[0].ready); tmp=action(&g,1,10);
    CHECK(shb_gateway_observe(&g,&tmp,true,false,true,0,20) && g.channel[1].ready);
    ShbChannelConfig bad[2]; memcpy(bad,config,sizeof(bad)); bad[1].address=0;
    CHECK(!shb_gateway_init(&g,bad,4000) && !shb_gateway_target(&g,0,0,&tmp));
    CHECK(!shb_gateway_init(&g,config,0)); CHECK(!shb_gateway_init(&g,config,60001));
}
typedef struct { unsigned count; ShbKvtFrame last; ShbGateway *gateway; ShbResult result; uint32_t now; } Sink;
static void sink(void *ctx,const ShbKvtFrame *frame) {
    Sink *s=ctx; ++s->count; s->last=*frame;
    if (s->gateway) s->result=shb_host_command(s->gateway,&shb_bench_mapping,frame,s->now,NULL);
}
static void protocol(void) {
    uint8_t bytes[41];
    for (unsigned v=0;v<VECTOR_COUNT;++v) {
        const TestVector *vector=&vectors[v];
        for (unsigned split=0;split<=vector->length;++split) {
            ShbKvtParser p={0}; Sink s={0};
            shb_kvt_feed(&p,vector->bytes,split,0,sink,&s);
            shb_kvt_feed(&p,vector->bytes+split,vector->length-split,1,sink,&s);
            CHECK(s.count==1 && shb_kvt_encode(&s.last,bytes)==vector->length);
            CHECK(memcmp(bytes,vector->bytes,vector->length)==0 && p.used==0);
        }
    }
    ShbKvtFrame f={.type=7,.seq=255,.length=32};
    for (unsigned i=0;i<32;++i) f.payload[i]=(uint8_t)i;
    f.payload[0]=0xa5;f.payload[1]=0x5a;
    size_t n=shb_kvt_encode(&f,bytes); CHECK(n==41);
    ShbKvtParser p={0};Sink s={0};
    shb_kvt_feed(&p,bytes,n,0,sink,&s);CHECK(s.count==1 && s.last.seq==255);
    shb_kvt_feed(&p,bytes,n,1,sink,&s);CHECK(s.count==2);
    bytes[n-1]^=1;shb_kvt_feed(&p,bytes,n,2,sink,&s);CHECK(s.count==2 && p.invalid>0);
    shb_kvt_reset(&p);bytes[n-1]^=1;
    uint8_t concat[82];memcpy(concat,bytes,n);memcpy(concat+n,bytes,n);
    shb_kvt_feed(&p,concat,2*n,3,sink,&s);CHECK(s.count==4 && p.used==0);
    uint8_t oversized[]={0xa5,0x5a,1,1,0,33,0};
    shb_kvt_feed(&p,oversized,sizeof(oversized),4,sink,&s);
    shb_kvt_feed(&p,bytes,n,5,sink,&s);CHECK(s.count==5);
    shb_kvt_feed(&p,bytes,8,UINT32_MAX-50,sink,&s);
    shb_kvt_poll(&p,48,sink,&s);CHECK(p.used==8);
    shb_kvt_poll(&p,49,sink,&s);CHECK(p.timeouts>0 && p.used==1 && p.bytes[0]==0xa5);
    /* The final payload byte could start the next header; retain it, then resync. */
    shb_kvt_feed(&p,bytes,n,50,sink,&s);CHECK(s.count==6 && p.used==0);
    for (unsigned i=0;i<10000;++i) { uint8_t noise=0xff;shb_kvt_feed(&p,&noise,1,50,sink,&s);CHECK(p.used<=41); }
    f.length=33;CHECK(!shb_kvt_encode(&f,bytes));
}
static void mapping(void) {
    CHECK(shb_knx_mapping_valid(&shb_bench_mapping));
    for (unsigned v=0;v<ETS_VECTOR_COUNT;++v) {
        const EtsVector *vector=&ets_vectors[v]; Sink s={0};ShbKvtParser p={0};
        for (unsigned j=0;j<vector->length;++j) shb_kvt_feed(&p,vector->bytes+j,1,j,sink,&s);
        CHECK(s.count==1);ShbKnxGroup group;ShbKnxEvent e;
        CHECK(shb_knx_decode(s.last.payload,s.last.length,&group));
        CHECK(group.destination==vector->ga && group.size==6 && group.value==vector->value);
        CHECK(shb_knx_map(&shb_bench_mapping,&group,&e));
        CHECK(e.channel==(v>=6 ? 1 : 0) && e.object==(vector->size==1 ? SHB_CMD_ONOFF : SHB_CMD_RELATIVE));
        ShbGateway g;setup(&g);shb_gateway_host(&g,true,0);
        CHECK(shb_host_command(&g,&shb_bench_mapping,&s.last,0,NULL)==SHB_OK);
        uint8_t original=s.last.payload[8];s.last.payload[8]^=1;
        CHECK(shb_host_command(&g,&shb_bench_mapping,&s.last,0,NULL)==SHB_INVALID);
        s.last.payload[8]=original;
    }
    ShbGateway g;setup(&g);shb_gateway_host(&g,true,0);
    for (unsigned raw=0;raw<256;++raw) {
        uint8_t tp[10];ShbKnxGroup a={0x1001,14,SHB_GROUP_WRITE,4,(uint8_t)raw},b;
        size_t n=shb_knx_encode(&a,tp);CHECK((n!=0)==(raw<16));
        if (!n) continue;
        CHECK(shb_knx_decode(tp,n,&b)); ShbKnxEvent e;
        CHECK(shb_knx_map(&shb_bench_mapping,&b,&e) && e.value==raw);
        for (unsigned bit=0;bit<72;++bit) {
            tp[bit/8]^=(uint8_t)(1u<<(bit%8));
            CHECK(!shb_knx_decode(tp,n,&b));tp[bit/8]^=(uint8_t)(1u<<(bit%8));
        }
    }
    for (unsigned value=0;value<64;++value) {
        uint8_t tp[10]; ShbKnxGroup a={0x1001,14,SHB_GROUP_WRITE,4,(uint8_t)(value&15)},b;
        CHECK(shb_knx_encode(&a,tp)==9);
        tp[7]=(uint8_t)(0x80|value);tp[8]=0xff;
        for (unsigned i=0;i<8;++i) tp[8]^=tp[i];
        CHECK(shb_knx_decode(tp,9,&b));ShbKnxEvent e;
        CHECK(shb_knx_map(&shb_bench_mapping,&b,&e)==(value<16));
        b.destination=2;CHECK(shb_knx_map(&shb_bench_mapping,&b,&e)==(value<2));
    }
    ShbKnxEvent e;ShbKnxGroup group={0x1001,3,SHB_GROUP_READ,0,0};
    CHECK(shb_knx_map(&shb_bench_mapping,&group,&e) && e.read);
    ShbKvtFrame f={.type=1};f.length=(uint8_t)shb_knx_encode(&group,f.payload);
    edit(&g,0,1,true,4095,false);
    CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,&e)==SHB_QUERY_REQUIRED && e.channel==0);
    CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,NULL)==SHB_INVALID);
    group.operation=SHB_GROUP_WRITE;group.size=1;group.value=1;
    f.length=(uint8_t)shb_knx_encode(&group,f.payload);
    CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,&e)==SHB_INVALID); /* No feedback loop. */
    group.destination=2;group.operation=SHB_GROUP_RESPONSE;
    f.length=(uint8_t)shb_knx_encode(&group,f.payload);
    CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,&e)==SHB_INVALID);
    group.operation=SHB_GROUP_WRITE;group.size=8;
    f.length=(uint8_t)shb_knx_encode(&group,f.payload);
    CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,&e)==SHB_INVALID);
    for (unsigned type=2;type<=5;++type) { f.type=(uint8_t)type;CHECK(shb_host_command(&g,&shb_bench_mapping,&f,0,&e)==SHB_UNSUPPORTED); }
    ShbKnxMapping bad=shb_bench_mapping;bad.channel[1].ga[0]=2;
    CHECK(!shb_knx_mapping_valid(&bad));bad=shb_bench_mapping;bad.channel[0].ga[0]=0xffff;
    CHECK(!shb_knx_mapping_valid(&bad));bad.channel[0].enabled=false;CHECK(shb_knx_mapping_valid(&bad));
    CHECK(!shb_knx_encode(&(ShbKnxGroup){0,0,(ShbKnxOperation)-1,1,0},f.payload));
}
static void feedback_pipeline(void) {
    ShbGateway g;setup(&g);ShbKvtFrame feedback;
    CHECK(!shb_host_onoff(&g,&shb_bench_mapping,0,0x10ff,42,false,&feedback));
    shb_gateway_host(&g,true,0);
    for (unsigned v=0;v<ETS_VECTOR_COUNT;++v) {
        const EtsVector *vector=&ets_vectors[v];
        uint32_t now=v*6000u;
        ShbKvtParser parser={0};Sink s={.gateway=&g,.now=now};
        shb_kvt_feed(&parser,vector->bytes,vector->length,now,sink,&s); CHECK(s.result==SHB_OK);
        shb_gateway_tick(&g,now+4000); /* Simulated scheduler; no hardware. */
        uint8_t id=(uint8_t)(v>=6 ? 1 : 0); ShbActuation r;
        if (shb_gateway_target(&g,id,now+5000,&r)) {
            CHECK(shb_gateway_sent(&g,&r,now+5000));
            CHECK(!g.channel[id].on_valid);
            CHECK(!shb_host_onoff(&g,&shb_bench_mapping,id,0x10ff,(uint8_t)v,false,&feedback));
            /* Fake DALI port returns independent valid observations. */
            CHECK(shb_gateway_observe(&g,&r,true,r.level!=0,true,r.level,now+5055));
        }
        CHECK(shb_host_onoff(&g,&shb_bench_mapping,id,0x10ff,(uint8_t)v,false,&feedback));
        ShbKnxGroup decoded;CHECK(feedback.type==2 && feedback.seq==v);
        CHECK(shb_knx_decode(feedback.payload,feedback.length,&decoded));
        CHECK(decoded.source==0x10ff && decoded.destination==(id ? 8 : 3));
        CHECK(decoded.operation==SHB_GROUP_WRITE && decoded.value==(g.channel[id].observed_on ? 1 : 0));
    }
    CHECK(shb_host_onoff(&g,&shb_bench_mapping,0,0x10ff,255,true,&feedback));
    ShbKnxGroup decoded;CHECK(shb_knx_decode(feedback.payload,feedback.length,&decoded));
    CHECK(decoded.operation==SHB_GROUP_RESPONSE && feedback.seq==255);
    CHECK(!shb_host_onoff(&g,&shb_bench_mapping,0,0,1,false,&feedback));
    shb_gateway_recover(&g,0);
    CHECK(!shb_host_onoff(&g,&shb_bench_mapping,0,0x10ff,1,false,&feedback));
}
int main(void) {
    brightness();local_priority();adc_snapshots();relative();observations();protocol();mapping();feedback_pipeline();
    printf("Principal core: %u checks OK; ETS A/B, selection, bounded relative ramps, observations, KVT and feedback (simulated)\n",checks);
    return 0;
}
