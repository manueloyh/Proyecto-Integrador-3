#include "host_control.h"
#include "host_control_vectors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do { ++checks;if(!(x)){fprintf(stderr,"CONTROL line %u: %s\n",__LINE__,#x);exit(1);} }while(0)
static ShbHostControl s;
static ShbBridgeFrame r,out;
static ShbHostSnapshot ready={3,0,3,0};
static void call(const uint8_t *raw,size_t n) {
    r.operation=3;r.length=(uint8_t)n;
    if(n) memcpy(r.payload,raw,n);
    shb_control_exchange(&s,&r,100,&out);
    CHECK(out.operation==0x83 && out.sequence==r.sequence && out.session==r.session && out.length<=60);
}
static void command(uint8_t opcode) {
    ShbKvtFrame f={.type=5,.seq=(uint8_t)r.sequence,.length=2,.payload={1,opcode}};
    uint8_t raw[41];size_t n=shb_kvt_encode(&f,raw);call(raw,n);
}
static void open_ready(uint32_t epoch) {
    shb_control_init(&s);shb_control_tick(&s,0,ready);
    r=(ShbBridgeFrame){.sequence=1,.session=epoch};call(control_hello,sizeof(control_hello));
    CHECK(!shb_control_online(&s));CHECK(memcmp(out.payload,control_ready_closed,sizeof(control_ready_closed))==0);
    r.sequence=2;call(control_activate,sizeof(control_activate));
    CHECK(shb_control_online(&s));CHECK(memcmp(out.payload,control_ready_active,sizeof(control_ready_active))==0);
}
static uint8_t error_code(void) {
    ShbKvtFrame f;CHECK(shb_control_decode(out.payload+19,out.length-19,&f));
    CHECK(f.type==4 && f.length==4 && f.payload[0]==1);return f.payload[1];
}
int main(void) {
    uint8_t raw[41],received[41];size_t n;
    ShbKvtFrame data={.type=1,.seq=0,.length=9,.payload={0xbc,0x10,1,0,2,0xe1,0,0x81,0x30}};
    n=shb_kvt_encode(&data,raw);
    shb_control_init(&s);shb_control_tick(&s,0,ready);r=(ShbBridgeFrame){.sequence=1,.session=77};call(raw,n);
    CHECK(error_code()==SHB_HOST_SESSION && !s.rx_length);
    shb_control_init(&s);shb_control_tick(&s,0,(ShbHostSnapshot){0,0,3,0});
    r=(ShbBridgeFrame){.sequence=1,.session=77};call(control_hello,sizeof(control_hello));
    CHECK(out.payload[9]==0 && !shb_control_online(&s));
    r.sequence=2;call(raw,n);CHECK(error_code()==SHB_HOST_NOT_READY && !shb_control_online(&s));
    open_ready(78);r.sequence=3;call(raw,n);CHECK(s.rx_length==n);
    CHECK(shb_control_read(&s,received,1)==0 && s.rx_length==n);
    CHECK(shb_control_read(&s,received,sizeof(received))==n && memcmp(raw,received,n)==0);
    CHECK(shb_control_read(&s,received,sizeof(received))==0);
    call(raw,n);CHECK(error_code()==SHB_HOST_SEQUENCE && !shb_control_online(&s));
    open_ready(79);r.sequence=3;call(raw,n);r.sequence=4;call(raw,n);
    CHECK(error_code()==SHB_HOST_BUSY && !s.rx_length);
    open_ready(80);data.type=2;data.length=32;n=shb_kvt_encode(&data,raw);
    CHECK(shb_control_write(&s,raw,n));CHECK(!shb_control_write(&s,raw,n));
    r.sequence=3;call(NULL,0);CHECK(out.length==60 && !s.tx_length);
    CHECK(memcmp(out.payload+19,raw,n)==0);
    r.sequence=4;call(NULL,0);CHECK(out.length==19); /* Never replay TX_REQ. */
    ShbKvtFrame confirm={.type=3,.seq=0xff,.length=1,.payload={0}};
    n=shb_kvt_encode(&confirm,raw);r.sequence=5;call(raw,n);
    CHECK(shb_control_read(&s,received,sizeof(received))==n);
    r.sequence=6;command(2);CHECK(!s.opened && !s.tx_length && !s.rx_length);
    /* Closed epochs cannot be resurrected by the last HELLO. */
    r.sequence=1;call(control_hello,sizeof(control_hello));CHECK(!s.opened);
    open_ready(81);s.last_seen_ms=UINT32_MAX-100;
    shb_control_tick(&s,2898,ready);CHECK(shb_control_online(&s));
    shb_control_tick(&s,2899,ready);CHECK(!s.opened && s.error==SHB_HOST_LEASE_EXPIRED);
    open_ready(82);r.session=81;r.sequence=3;call(NULL,0);CHECK(error_code()==SHB_HOST_SESSION && !s.opened);
    open_ready(83);ShbKvtFrame error={.type=4,.seq=9,.length=4,.payload={1,6,1,9}};
    n=shb_kvt_encode(&error,raw);r.sequence=3;call(raw,n);CHECK(out.length==19 && !s.opened); /* No ERROR loops. */
    /* READY degraded means init completed, not a healthy lamp or restored command. */
    open_ready(84);shb_control_tick(&s,101,(ShbHostSnapshot){3,2,3,2});
    CHECK(shb_control_online(&s));r.sequence=3;command(0);CHECK(out.payload[11]==2);
    shb_control_tick(&s,102,(ShbHostSnapshot){3,0,1,0});CHECK(!shb_control_online(&s));
    shb_control_tick(&s,103,ready);CHECK(!shb_control_online(&s)); /* No implicit reopen. */
    error.payload[1]=6;error.payload[2]=1;r.sequence=10;
    n=shb_kvt_encode(&error,raw);call(raw,n);CHECK(out.length==19); /* Closed ERROR also cannot loop. */
    error.payload[2]=2;r.sequence=11;n=shb_kvt_encode(&error,raw);call(raw,n);
    CHECK(out.length==19 && !s.opened); /* Invalid ERROR is closed without an ERROR storm. */
    for(unsigned i=0;i<sizeof(control_hello);++i) {
        shb_control_init(&s);shb_control_tick(&s,0,ready);r=(ShbBridgeFrame){.sequence=1,.session=100+i};
        memcpy(raw,control_hello,sizeof(control_hello));raw[i]^=0x80;
        call(raw,sizeof(control_hello));CHECK(!s.opened && error_code()==SHB_HOST_BAD_REQUEST);
    }
    printf("READY/ERROR session and KVT mailboxes: %u checks OK; shared vectors, gates, replay, lease, corruption, backpressure\n",checks);
    return 0;
}
