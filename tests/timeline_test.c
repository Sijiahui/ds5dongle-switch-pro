#include "ns2_timeline.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
int main(void) {
    struct ns2_slots q={0};
    struct ns2_window w;
    struct switch_pro s={0};
    int8_t pcm[128];
    uint8_t p[64]={2,0x50};
    p[17]=0x50;
    for(unsigned c=0;c<2;c++) {
        uint64_t bits=(c?481:385) | (225ULL<<10);
        for(unsigned i=0;i<5;i++) p[2+c*16+i]=(uint8_t)(bits>>(8*i));
    }
    /* Exercise 1 hour at 250 Hz, crossing the 32-bit microsecond boundary.
       Every sample must match the independent analytic reference. */
    uint64_t start=UINT32_MAX-1000000ULL,next=start;
    unsigned crossings[2]={0}; int prev[2]={0};
    int max_error=0;
    for(unsigned k=1;k<=168750;k++) {
        uint64_t now=start+(uint64_t)k*64000/3;
        while(next<now) {
            assert(ns2_push(&q,p,64,next));next+=4000;
        }
        ns2_take(&q,&w,now);
        ns2_render(&w,&s,1,pcm);
        for(unsigned i=0;i<64;i++) for(unsigned c=0;c<2;c++) {
            int v=pcm[2*i+c];
            if(prev[c]<=0 && v>0) ++crossings[c];
            prev[c]=v;
            unsigned sample=(k-1)*64+i;
            int ref=(int)(31.5*sin(6.283185307179586*(c?320:160)*(sample%3000)/3000));
            int err=abs(v-ref);
            if(err>max_error)max_error=err;
        }
    }
    printf("1h 900000 updates; crossings %u/%u, peak absolute PCM error %d\n",crossings[0],crossings[1],max_error);
    assert(max_error<=1);
    assert(crossings[0]>=575999 && crossings[0]<=576001);
    assert(crossings[1]>=1151999 && crossings[1]<=1152001);
    ns2_take(&q,&w,next+1000000);
    ns2_render(&w,&s,1,pcm);
    for(unsigned i=0;i<128;i++) assert(!pcm[i]);
    return 0;
}
