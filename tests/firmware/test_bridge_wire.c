#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bridge_wire.h"
static unsigned checks;
#define CHECK(x) do { ++checks;if(!(x)){printf("Bridge line %u\n",__LINE__);exit(1);} }while(0)
int main(void) {
    uint8_t bytes[SHB_BRIDGE_FRAME];
    ShbBridgeFrame input={.operation=1,.sequence=1,.session=0x12345678};
    size_t length=shb_bridge_encode(&input,bytes);
    const uint8_t golden[]={0x53,0x42,1,1,1,0,0,0,0x78,0x56,0x34,0x12,0,0x5d,0xb9};
    CHECK(length==sizeof(golden) && !memcmp(bytes,golden,length));
    for(unsigned n=0;n<=64;++n) {
        input.length=(uint8_t)n;
        for(unsigned i=0;i<n;++i) input.payload[i]=(uint8_t)i;
        length=shb_bridge_encode(&input,bytes);
        ShbBridgeParser parser={0};ShbBridgeFrame output={0};unsigned frames=0;
        for(size_t i=0;i<length;++i) if(shb_bridge_feed(&parser,bytes[i],10,&output)) ++frames;
        CHECK(frames==1 && output.sequence==input.sequence && output.session==input.session);
        CHECK(output.length==n && !memcmp(output.payload,input.payload,n));
    }
    input.length=0;length=shb_bridge_encode(&input,bytes);
    for(size_t corrupt=0;corrupt<length;++corrupt) {
        uint8_t bad[SHB_BRIDGE_FRAME];memcpy(bad,bytes,length);bad[corrupt]^=128;
        ShbBridgeParser parser={0};ShbBridgeFrame output={0};unsigned frames=0;
        for(size_t i=0;i<length;++i) if(shb_bridge_feed(&parser,bad[i],0,&output)) ++frames;
        for(size_t i=0;i<length;++i) if(shb_bridge_feed(&parser,bytes[i],201,&output)) ++frames;
        CHECK(frames==1 && output.session==input.session);
    }
    input.length=65;CHECK(shb_bridge_encode(&input,bytes)==0);
    printf("Bridge C/Python reference, lengths and corruption: %u checks OK\n",checks);
    return 0;
}
