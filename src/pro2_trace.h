#ifndef PRO2_TRACE_H
#define PRO2_TRACE_H
#include <stdint.h>
#include <string.h>

/* FD v1 retains metadata only. FE v1 additionally saves only the four bytes of the first USB 0B/07. Access in the USB ISR or
 * with interrupts masked in the deferred USB task. FC remains v1. */
enum p2_stage { P2_QUEUED=1, P2_DROPPED, P2_NO_REPLY, P2_READY, P2_RETRY,
                P2_SUBMITTED, P2_COMPLETE, P2_CANCELLED };
enum p2_event { P2_CONFIG=1, P2_RESET, P2_SUSPEND, P2_RESUME, P2_DISCONNECT };
struct p2_entry {
    uint32_t id;
    uint8_t b[8]; /* receive ms LE, cmd, sub, rx bytes, tx bytes, stage, elapsed ms */
};
struct p2_trace {
    uint8_t meta[15];
    uint32_t sequence, active;
    struct p2_entry first_led, first07, recent[5], follow[6], first_failure;
    uint8_t count07, query[4], followed;
};
static inline void p2_inc(uint8_t *p) { if(*p<255)++*p; }
static inline void p2_time(uint8_t *p,uint32_t ms) {
    if(ms>65535)ms=65535;
    p[0]=(uint8_t)ms;p[1]=(uint8_t)(ms>>8);
}
static inline uint32_t p2_received(struct p2_trace *t,const uint8_t *p,unsigned n,uint32_t ms) {
    if(n<8)return 0;
    uint32_t id=++t->sequence;
    if(!id)id=++t->sequence;
    memmove(t->recent+1,t->recent,4*sizeof(t->recent[0]));
    struct p2_entry *e=t->recent;
    *e=(struct p2_entry){id,{0,0,p[0],p[3],(uint8_t)n,0,P2_QUEUED,0}};
    p2_time(e->b,ms);
    if(p[0]==9 && p[3]==7 && !t->first_led.id)t->first_led=*e;
    if(t->first07.id && t->followed<6)t->follow[t->followed++]=*e;
    if(p[0]==11 && p[3]==7)p2_inc(&t->count07);
    if(p[0]==11 && p[3]==7 && !t->first07.id) {
        if(n==12 && p[1]==0x91 && !p[2] && !p[4] && p[5]==4 && !p[6] && !p[7])
            memcpy(t->query,p+8,4);
        t->first07=*e;
        if(p[2])t->meta[2]|=2;
        if(p[4])t->meta[2]|=4;
    }
    return id;
}
static inline struct p2_entry *p2_slot(struct p2_trace *t,unsigned i) {
    if(!i)return &t->first07;
    if(i==6)return &t->first_led;
    return i<=5 ? &t->recent[i-1] : &t->follow[i-7];
}
static inline void p2_mark(struct p2_trace *t,uint32_t id,unsigned stage,unsigned len,uint32_t ms) {
    if(!id)return;
    if(stage==P2_RETRY)p2_inc(t->meta+8);
    if(stage==P2_DROPPED)p2_inc(t->meta+9);
    for(unsigned i=0;i<7u+t->followed;i++) {
        struct p2_entry *e=p2_slot(t,i);
        if(e->id!=id)continue;
        unsigned elapsed=ms-(e->b[0]+256u*e->b[1]);
        if(len)e->b[5]=(uint8_t)len;
        e->b[6]=(uint8_t)stage;
        e->b[7]=(uint8_t)(elapsed<255?elapsed:255);
        if(t->first07.id && id>=t->first07.id && !t->first_failure.id &&
           (stage==P2_NO_REPLY || stage==P2_DROPPED || stage==P2_CANCELLED))
            t->first_failure=*e;
    }
}
static inline void p2_event_log(struct p2_trace *t,unsigned event,uint32_t ms) {
    p2_inc(t->meta+2+event);
    t->meta[10]=(uint8_t)event;p2_time(t->meta+11,ms);
    if(event==P2_RESET || event==P2_DISCONNECT || event==P2_SUSPEND) {
        for(unsigned i=0;i<7u+t->followed;i++) {
            struct p2_entry *e=p2_slot(t,i);
            unsigned s=e->b[6];
            if(s==P2_QUEUED || (s>=P2_READY && s<=P2_SUBMITTED))
                p2_mark(t,e->id,P2_CANCELLED,0,ms);
        }
        t->active=0;
    }
}
static inline void p2_snapshot(const struct p2_trace *t,uint8_t out[63],int configured,uint8_t features) {
    memcpy(out,t->meta,15);out[0]=0xd1;out[1]=1;
    if(configured)out[2]|=1;
    out[14]=features;
    memcpy(out+15,t->first07.b,8);
    for(unsigned i=0;i<5;i++)memcpy(out+23+8*i,t->recent[i].b,8);
}
/* FE v1: preserve first six requests following 0B/07 including retries,
 * plus first observed terminal failure even after the FD ring rolls over. */
static inline void p2_follow_snapshot(const struct p2_trace *t,uint8_t out[63]) {
    out[0]=0xd2;out[1]=1;out[2]=t->count07;
    memcpy(out+3,t->query,4);
    for(unsigned i=0;i<6;i++)memcpy(out+7+8*i,t->follow[i].b,8);
    memcpy(out+55,t->first_failure.b,8);
}
#endif
