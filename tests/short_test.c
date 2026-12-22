#include "ns2_short.h"
#include "audio_retry.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint8_t pkt[142];int8_t pcm[64]={0};
    ns2_short_packet(pkt,pcm,0,0,255);
    const uint8_t crc[]={0x96,0x0c,0xe2,0x26};
    assert(!memcmp(pkt+138,crc,4));
    for(int i=0;i<64;i++)pcm[i]=i-32;
    unsigned frac=0;uint64_t elapsed=0;
    for(unsigned i=0;i<337500;i++){
        ns2_short_packet(pkt,pcm,i,i,16);
        assert(pkt[0]==0x32 && pkt[1]==((i&15)<<4) && pkt[9]==16 && pkt[10]==(i&255));
        assert(pkt[11]==0x92 && pkt[12]==64 && !memcmp(pkt+13,pcm,64));
        for(int j=77;j<138;j++)assert(!pkt[j]);
        elapsed+=ns2_tick_us(&frac);
    }
    assert(elapsed==3600000000ULL);
    puts("0x32 reference CRC, 337500 packets, sequence wrap and 1h clock passed");
}
