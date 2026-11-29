#include "local_inputs.h"
#include "../../../board_profile.h"
#include <string.h>
void shb_inputs_init(ShbInputs *s) { memset(s,0,sizeof(*s)); }
void shb_inputs_sample(ShbInputs *s,uint32_t now,bool j1,bool j2,uint8_t ready,const volatile P3Pot *p) {
    bool closed[2]; closed[SHB_SWITCH_J1_CHANNEL]=j1; closed[SHB_SWITCH_J2_CHANNEL]=j2;
    for (unsigned i=0;i<2;++i) {
        bool available=(ready&(1u<<i))!=0 && p->ready;
        if (!available) {
            s->released[i]=s->was_ready[i]=false;
            s->candidate[i]=s->stable[i]=closed[i]; s->since[i]=now;
            if (s->edit[i].selected || s->edit[i].edit_valid) {
                s->edit[i].selected=s->edit[i].edit_valid=false; ++s->edit[i].sequence;
            }
            continue;
        }
        if (!s->was_ready[i]) { s->since[i]=now; s->candidate[i]=closed[i]; s->was_ready[i]=true; }
        if (closed[i]!=s->candidate[i]) { s->candidate[i]=closed[i]; s->since[i]=now; }
        if (now-s->since[i]<30) continue;
        if (!closed[i]) s->released[i]=true;
        bool selected=closed[i] && s->released[i];
        bool moved=p->revision!=s->pot_revision[i];
        if (selected!=s->edit[i].selected || (selected && moved)) {
            /* Release retains the last selected snapshot, not a later unselected pot. */
            if (selected) { s->edit[i].position=(uint16_t)p->committed_position; s->edit[i].off=p->output_off!=0; }
            s->edit[i].edit_valid=selected || s->edit[i].selected;
            s->edit[i].selected=selected; ++s->edit[i].sequence;
        }
        s->stable[i]=closed[i]; s->pot_revision[i]=p->revision;
    }
}
