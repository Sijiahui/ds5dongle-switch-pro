#ifndef PRO2_HD_H
#define PRO2_HD_H
#include "pro2_diag.h"
#include "ns2_timeline.h"

/* F4 saved, F3 live. Keep aggregate metrics only. No raw USB payloads. */
struct hd_stats { uint8_t b[63]; };
static inline void hd_add(uint8_t *p,unsigned n) {
    p2_time(p,p[0]+256u*p[1]+n);
}
static inline void hd_peak(uint8_t *p,unsigned v) {
    if(v>p[0]+256u*p[1])p2_time(p,v);
}
static inline void hd_packet(struct hd_stats *s,const uint8_t *p,unsigned n,int enabled,int accepted) {
    if(!enabled || !n || p[0]!=2)return;
    uint8_t *b=s->b;
    unsigned l=n>1?p[1]>>4:0,r=n>17?p[17]>>4:0;
    if(!accepted){
        int bad_len=n<23 || n>64 || (r>=5 && r<=7 && n<18+5*(r-4));
        p2_count(b+(bad_len?24:26));
        if(!b[28]){ b[28]=(uint8_t)n;b[29]=(uint8_t)(16*l+r); }
        b[30]=(uint8_t)n;b[31]=(uint8_t)(16*l+r);
        if(n>1)p2_inc(b+32+l);
        if(n>17)p2_inc(b+32+r);
        return;
    }
    for(unsigned c=0;c<2;c++) {
        unsigned count=ns2_count(c?r:l);
        p2_count(b+16+2*count);
        for(unsigned j=0;j<count;j++) {
            const uint8_t *f=p+2+c*16+5*j;
            hd_peak(b+12+2*c,(f[1]>>2)|((f[2]&15u)<<6));
            hd_peak(b+12+2*c,(f[3]>>6)|(f[4]<<2));
        }
    }
}
/* Scan in the audio task outside the critical section. */
struct hd_levels { uint8_t peak[2]; unsigned limited[2]; };
static inline struct hd_levels hd_levels_of(const int8_t *data,unsigned frames) {
    struct hd_levels a={0};
    for(unsigned i=0;i<frames*2;i++) {
        unsigned c=i&1,v=data[i]<0?-data[i]:data[i];
        if(a.peak[c]<v)a.peak[c]=(uint8_t)v;
        if(v>=127)++a.limited[c];
    }
    return a;
}
static inline uint8_t hd_gain(float gain) {
    return (gain>=1.f && gain<=2.f)?(uint8_t)(gain*100.f+0.5f):0;
}
static inline void hd_rendered(struct hd_stats *s,const struct hd_levels *a,float gain,int local) {
    uint8_t *b=s->b;
    b[local?5:4]=hd_gain(gain);
    p2_count(b+(local?54:52));
    for(unsigned c=0;c<2;c++){
        uint8_t *peak=b+(local?56:6)+c;
        if(a->peak[c]>*peak)*peak=a->peak[c];
        if(!local)hd_add(b+8+2*c,a->limited[c]);
    }
    if(a->peak[0] || a->peak[1])b[local?61:60]=hd_gain(gain);
}
static inline void hd_snapshot(const struct hd_stats *s,uint8_t *out,float configured,
                               int init,int native,uint8_t features) {
    memcpy(out,s->b,63);out[0]=0xd4;out[1]=1;
    out[2]=(uint8_t)((init?1:0)|(native?2:0));out[3]=hd_gain(configured);
    out[62]=features;
}
#endif
