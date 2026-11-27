#include "host_control.h"
#include <string.h>
void shb_control_init(ShbHostControl *s) { memset(s,0,sizeof(*s)); }
void shb_control_abort(ShbHostControl *s,uint8_t error) {
    s->opened=s->enabled=false; s->rx_length=s->tx_length=0; s->error=error;
}
bool shb_control_online(const ShbHostControl *s) {
    return s->opened && s->enabled && s->status.done==3 && s->status.config==3;
}
void shb_control_tick(ShbHostControl *s,uint32_t now,ShbHostSnapshot status) {
    bool previously_online=shb_control_online(s);
    status.done&=3; status.failed&=status.done; status.config&=3; s->status=status;
    if(previously_online && (status.done!=3 || status.config!=3))
        shb_control_abort(s,SHB_HOST_NOT_READY);
    if(s->opened && now-s->last_seen_ms>=SHB_HOST_LEASE_MS)
        shb_control_abort(s,SHB_HOST_LEASE_EXPIRED);
    if(!shb_control_online(s)) s->rx_length=s->tx_length=0;
}
bool shb_control_decode(const uint8_t *raw,size_t size,ShbKvtFrame *f) {
    if(!raw || !f || size<9 || size>SHB_KVT_FRAME || raw[0]!=0xa5 || raw[1]!=0x5a || raw[2]!=1) return false;
    size_t n=raw[5]|((size_t)raw[6]<<8);
    if(n>SHB_KVT_PAYLOAD || size!=n+9 || shb_kvt_crc(raw+2,n+5)!=(uint16_t)(raw[n+7]|((uint16_t)raw[n+8]<<8))) return false;
    f->type=raw[3]; f->seq=raw[4]; f->length=(uint8_t)n;
    memcpy(f->payload,raw+7,n); return true;
}
static size_t status_frame(const ShbHostControl *s,uint8_t sequence,uint8_t *out) {
    ShbKvtFrame f={.type=5,.seq=sequence,.length=10};
    f.payload[0]=1; f.payload[1]=0x81;
    f.payload[2]=(s->status.done==3?1u:0u)|(shb_control_online(s)?2u:0u);
    f.payload[3]=s->status.done; f.payload[4]=s->status.failed; f.payload[5]=s->status.config;
    for(unsigned i=0;i<4;++i) f.payload[6+i]=(uint8_t)(s->status.faults>>(8*i));
    return shb_kvt_encode(&f,out);
}
void shb_control_exchange(ShbHostControl *s,const ShbBridgeFrame *r,uint32_t now,ShbBridgeFrame *out) {
    *out=(ShbBridgeFrame){.operation=0x83,.sequence=r->sequence,.session=r->session};
    ShbKvtFrame f={0}; uint8_t error=0,reference=0xff;
    bool has=r->length!=0,decoded=!has || shb_control_decode(r->payload,r->length,&f);
    bool hello=decoded && has && f.type==5 && f.length==4 && f.payload[0]==1 && f.payload[1]==1;
    if(has && decoded) reference=f.seq;
    if(!r->session || !r->sequence || !decoded || (has && f.type==5 && f.seq!=(uint8_t)r->sequence)) error=SHB_HOST_BAD_REQUEST;
    else if(hello && r->session!=s->epoch) {
        uint16_t source=(uint16_t)(f.payload[2]|((uint16_t)f.payload[3]<<8));
        if(!source) error=SHB_HOST_BAD_REQUEST;
        else { shb_control_abort(s,0); s->opened=true; s->epoch=r->session;
               s->source=source; s->last_sequence=r->sequence; s->last_seen_ms=now; }
    } else if(!s->opened || r->session!=s->epoch) error=s->error?s->error:SHB_HOST_SESSION;
    else if((int32_t)(r->sequence-s->last_sequence)<=0 || hello) error=SHB_HOST_SEQUENCE;
    else {
        s->last_sequence=r->sequence; s->last_seen_ms=now;
        if(has && f.type==5) {
            if(f.length!=2 || f.payload[0]!=1 || f.payload[1]>3) error=SHB_HOST_BAD_REQUEST;
            else if(f.payload[1]==2) shb_control_abort(s,0);
            else if(f.payload[1]==3) {
                if(s->status.done!=3 || s->status.config!=3) error=SHB_HOST_NOT_READY;
                else s->enabled=true;
            } else if(f.payload[1]!=0) error=SHB_HOST_BAD_REQUEST;
        } else if(has && f.type==4) {
            if(f.length!=4 || f.payload[0]!=1 || f.payload[1]<1 || f.payload[1]>8 || f.payload[2]>1) error=SHB_HOST_BAD_REQUEST;
            else shb_control_abort(s,f.payload[1]); /* Never answer ERROR with ERROR. */
        } else if(has) {
            if(!shb_control_online(s)) error=SHB_HOST_NOT_READY;
            else if((f.type!=1 && f.type!=3) || (f.type==3 && (f.length!=1 || f.payload[0]>2))) error=SHB_HOST_BAD_REQUEST;
            else if(s->rx_length) error=SHB_HOST_BUSY;
            else { memcpy(s->rx,r->payload,r->length); s->rx_length=r->length; }
        }
    }
    if(error) { ++s->errors; shb_control_abort(s,error); }
    out->length=(uint8_t)status_frame(s,(uint8_t)r->sequence,out->payload);
    if(error && !(has && decoded && f.type==4)) {
        ShbKvtFrame e={.type=4,.seq=reference,.length=4,.payload={1,error,0,reference}};
        out->length+=(uint8_t)shb_kvt_encode(&e,out->payload+out->length);
    } else if(shb_control_online(s) && s->tx_length) {
        memcpy(out->payload+out->length,s->tx,s->tx_length);
        out->length+=s->tx_length; s->tx_length=0;
    }
}
size_t shb_control_read(ShbHostControl *s,uint8_t *out,size_t capacity) {
    if(!shb_control_online(s) || capacity<s->rx_length) return 0;
    size_t n=s->rx_length; memcpy(out,s->rx,n); s->rx_length=0; return n;
}
bool shb_control_write(ShbHostControl *s,const uint8_t *raw,size_t n) {
    ShbKvtFrame f;
    if(!shb_control_online(s) || s->tx_length || !shb_control_decode(raw,n,&f) || f.type!=2) return false;
    memcpy(s->tx,raw,n); s->tx_length=(uint8_t)n; return true;
}
