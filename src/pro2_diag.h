#ifndef PRO2_DIAG_H
#define PRO2_DIAG_H
#include "pro2_trace.h"

/* Mode 6 F5 v1. Offsets are defined here and in web/config.js.
 * Counters saturate. No addresses, button history or arbitrary payloads. */
struct p2_diag {
    uint8_t b[63];
    uint16_t lo[4],hi[4];
};
static inline void p2_count(uint8_t *p) {
    if(p[0]!=255)++p[0];
    else if(p[1]!=255){p[0]=0;++p[1];}
}
static inline void p2_raw(struct p2_diag *d,const uint8_t *p) {
    for(unsigned i=0;i<4;++i) {
        if(!(d->b[2]&1)||p[i]<d->b[20+i])d->b[20+i]=p[i];
        if(p[i]>d->b[24+i])d->b[24+i]=p[i];
    }
    d->b[2]|=1;
}
static inline void p2_submitted(struct p2_diag *d,const uint8_t *p) {
    if(p[0]!=9 && p[0]!=5)return;
    const uint8_t *v=p+(p[0]==9?6:11);
    for(unsigned i=0;i<4;i++) {
        unsigned off=(i/2)*3;
        unsigned x=(i&1)?(v[off+1]>>4)|(v[off+2]<<4):v[off]|((v[off+1]&15)<<8);
        if(!(d->b[2]&6)||x<d->lo[i])d->lo[i]=(uint16_t)x;
        if(x>d->hi[i])d->hi[i]=(uint16_t)x;
    }
    d->b[2]|=p[0]==9?2:4;
}
static inline void p2_changed(struct p2_diag *d,const uint8_t *p,unsigned n,unsigned reply,
                              uint8_t features,uint32_t ms) {
    if(n<8)return;
    if(p[0]==9 && p[3]==7)p2_inc(d->b+11);
    if(p[0]!=12)return;
    if(p[3]>=1 && p[3]<=6)d->b[62]|=(uint8_t)(1u<<p[3]);
    if(!reply || n<9 || p[3]<2 || p[3]>5)return;
    memmove(d->b+7,d->b+5,4);
    d->b[5]=p[3];d->b[6]=p[8];
    if((features&32) && !(d->b[4]&32))p2_time(d->b+60,ms);
    d->b[4]|=features;
}
static inline void p2_haptic(struct p2_diag *d,const uint8_t *p,unsigned n,int enabled,int accepted,int full) {
    if(!n || p[0]!=2)return;
    p2_count(d->b+40);
    p2_count(d->b+(!enabled?42:!accepted?44:46));
    if(accepted && full)p2_count(d->b+48);
    d->b[58]=(uint8_t)n;
    d->b[59]=n>=18?(p[1]&240)|(p[17]>>4):0;
}
static inline void p2_pack(uint8_t *p,const uint16_t *v) {
    for(unsigned i=0;i<4;i+=2,p+=3) {
        p[0]=(uint8_t)v[i];p[1]=(uint8_t)((v[i]>>8)|(v[i+1]<<4));p[2]=(uint8_t)(v[i+1]>>4);
    }
}
static inline void p2_diag_snapshot(const struct p2_diag *d,const struct p2_trace *t,
                                    uint8_t *out,uint8_t mask,uint32_t sent,uint32_t failed) {
    memcpy(out,d->b,63);
    out[0]=0xd3;out[1]=1;out[3]=mask;
    memcpy(out+12,t->first_led.b,8);
    p2_pack(out+28,d->lo);p2_pack(out+34,d->hi);
    p2_time(out+54,sent);p2_time(out+56,failed);
}
#endif
