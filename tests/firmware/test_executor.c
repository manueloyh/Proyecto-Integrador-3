#include "dali_executor.h"
#include "local_inputs.h"
#include "fakes/gear.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"line %u: %s\n",__LINE__,#x);exit(1); } } while(0)
static void startup(ShbDaliExecutor *e,FakeGear *g,bool ready[2]) {
    for(unsigned i=0;i<10 && !(ready[0]&&ready[1]);++i) {
        ShbDaliEvent event;
        if(shb_dali_step(e,g->now,&event)) {
            CHECK(event.kind==SHB_DALI_PROFILE);
            CHECK(event.actual==0); CHECK(event.minimum==g->minimum[event.request.channel]);
            ready[event.request.channel]=true;
        }
    }
}
int main(void) {
    ShbInputs inputs; shb_inputs_init(&inputs); P3Pot p;
    p3_pot_init(&p,30,2000,false);
    for(unsigned i=0;i<4;++i) (void)p3_pot_sample(&p,1000);
    shb_inputs_sample(&inputs,0,false,false,3,&p);
    shb_inputs_sample(&inputs,30,false,false,3,&p);
    shb_inputs_sample(&inputs,35,true,false,3,&p);
    shb_inputs_sample(&inputs,64,true,false,3,&p); CHECK(!inputs.edit[1].selected);
    shb_inputs_sample(&inputs,65,true,false,3,&p);
    CHECK(inputs.edit[1].selected); CHECK(!inputs.edit[0].selected);
    uint16_t frozen=inputs.edit[1].position;
    shb_inputs_sample(&inputs,70,false,false,3,&p);
    shb_inputs_sample(&inputs,100,false,false,3,&p);
    for(unsigned i=0;i<4;++i) (void)p3_pot_sample(&p,2000);
    shb_inputs_sample(&inputs,105,false,true,3,&p);
    shb_inputs_sample(&inputs,135,false,true,3,&p);
    CHECK(inputs.edit[0].selected); CHECK(!inputs.edit[1].selected);
    CHECK(inputs.edit[1].position==frozen); CHECK(inputs.edit[1].edit_valid);
    shb_inputs_sample(&inputs,140,false,true,0,&p);
    shb_inputs_sample(&inputs,180,false,true,3,&p);
    shb_inputs_sample(&inputs,220,false,true,3,&p);
    CHECK(!inputs.edit[0].selected); /* held across recovery must first open */
    FakeGear g; gear_init(&g); ShbDaliExecutor e; shb_dali_init(&e,gear_port(&g));
    bool ready[2]={false,false};startup(&e,&g,ready); CHECK(ready[0]&&ready[1]);
    CHECK(g.stores[0]==2 && g.stores[1]==2); CHECK(g.fade[0]==0x19 && g.fade[1]==0x19);
    ShbActuation a={0,0,160,2},b={1,1,180,2};
    CHECK(shb_dali_submit(&e,a,g.now)); CHECK(shb_dali_submit(&e,b,g.now));
    ShbDaliEvent ev; CHECK(shb_dali_step(&e,g.now,&ev));CHECK(ev.kind==SHB_DALI_SENT);
    unsigned first=ev.request.channel;
    CHECK(shb_dali_step(&e,g.now,&ev)); CHECK(ev.kind==SHB_DALI_SENT && ev.request.channel!=first);
    CHECK(g.level[0]==160 && g.level[1]==180);
    CHECK(!shb_dali_submit(&e,a,g.now));
    gear_advance(&g,100);
    CHECK(shb_dali_step(&e,g.now,&ev)); CHECK(ev.kind==SHB_DALI_OBSERVED);
    CHECK(shb_dali_query(&e,ev.request));
    CHECK(shb_dali_step(&e,g.now,&ev)); CHECK(ev.kind==SHB_DALI_OBSERVED);
    CHECK(shb_dali_step(&e,g.now,&ev)); CHECK(ev.kind==SHB_DALI_OBSERVED && ev.queried);
    /* Verified steady outputs are not polled every 100 ms. */
    gear_advance(&g,100);uint32_t quiet_frames=g.frames;
    CHECK(!shb_dali_step(&e,g.now,&ev));CHECK(g.frames==quiet_frames);
    /* Coalescing preserves oldest admission deadline, including timer wrap. */
    e.channel[0].monitor=false; g.now=UINT32_MAX-50;
    a.revision=3; CHECK(shb_dali_submit(&e,a,g.now));
    a.revision=4; a.level=200; CHECK(shb_dali_submit(&e,a,g.now+1500));
    gear_advance(&g,2000);bool expired=false;
    for(unsigned i=0;i<3 && !expired;++i) {
        CHECK(shb_dali_step(&e,g.now,&ev));
        expired=ev.kind==SHB_DALI_FAULT && ev.request.channel==0 && ev.result==P3_DEADLINE;
    }
    CHECK(expired); CHECK(e.expired==1);
    /* Failed A cannot prevent B from sending; no automatic repeated NVM writes. */
    g.failed[0]=true; b.revision=3;b.level=200;
    CHECK(shb_dali_submit(&e,b,g.now));
    bool sent=false;
    for(unsigned i=0;i<8;++i) { if(shb_dali_step(&e,g.now,&ev) && ev.kind==SHB_DALI_SENT) sent=true;gear_advance(&g,10); }
    CHECK(sent);CHECK(g.level[1]==200);CHECK(g.stores[0]==2);
    printf("Executor/physical input mapping: %u checks OK; synthetic gear only\n",checks);return 0;
}
