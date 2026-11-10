#include "host_session.h"
void shb_host_connect(ShbHostSession *s, uint32_t correlation) {
    s->state = SHB_HOST_WAIT_READY; s->correlation = correlation;
}
bool shb_host_status(ShbHostSession *s, uint32_t correlation, bool ready, bool valid) {
    if ((s->state != SHB_HOST_WAIT_READY && s->state != SHB_HOST_ACTIVE) || correlation != s->correlation) return false;
    s->state = ready && valid ? SHB_HOST_ACTIVE : SHB_HOST_WAIT_READY; return true;
}
void shb_host_fault(ShbHostSession *s) { s->state = SHB_HOST_RECOVERING; }
bool shb_host_accepts(const ShbHostSession *s, bool ready) { return ready && s->state == SHB_HOST_ACTIVE; }
