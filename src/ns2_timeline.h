#ifndef NS2_TIMELINE_H
#define NS2_TIMELINE_H
#include "ns2_bridge.h"

/* One 64-pair stereo packet at 3 kHz. Use USB arrival times, not the
 * number of reports, since the host also leaves gaps between effects. */
enum { NS2_DEPTH = 16, NS2_PAIRS = 64 };
struct ns2_event { struct ns2_frame frame; uint64_t us; };
struct ns2_slots {
    struct ns2_event ring[NS2_DEPTH], held;
    unsigned head, count;
    uint64_t last_tx;
};
struct ns2_window {
    struct ns2_event event[NS2_DEPTH+1];
    unsigned count;
    uint64_t start;
    uint32_t span;
};
/* 5 ms subframe spacing is experimental. New reports supersede future
 * subframes immediately, especially stop packets. Keep the original ring size. */
static inline bool ns2_enqueue(struct ns2_slots *q,const uint8_t *p,unsigned n,uint64_t us,
                               unsigned *overwritten,unsigned *superseded) {
    *overwritten=*superseded=0;
    unsigned count=ns2_samples(p,n);
    if(!count)return false;
    while(q->count && q->ring[(q->head+q->count-1)%NS2_DEPTH].us>=us) {
        --q->count;++*superseded;
    }
    for(unsigned i=0;i<count;i++) {
        struct ns2_event e={.us=us+5000u*i};
        ns2_unpack(&e.frame,p,i,(uint32_t)(e.us/1000));
        if(q->count==NS2_DEPTH) {
            q->head=(q->head+1)%NS2_DEPTH;--q->count;++*overwritten;
        }
        q->ring[(q->head+q->count++)%NS2_DEPTH]=e;
    }
    return true;
}
static inline bool ns2_push(struct ns2_slots *q,const uint8_t *p,unsigned n,uint64_t us) {
    unsigned lost,replaced;
    return ns2_enqueue(q,p,n,us,&lost,&replaced);
}
/* Called with USB interrupts masked. No floating point or allocation here.
 * A long pause discards historical motion instead of replaying a backlog. */
static inline void ns2_take(struct ns2_slots *q,struct ns2_window *w,uint64_t now)
{
    uint64_t elapsed=now-q->last_tx;
    w->span=q->last_tx && elapsed>=16000 && elapsed<=26000 ? (uint32_t)elapsed : 21333;
    w->start=now>w->span ? now-w->span : 0;
    w->count=1;
    w->event[0]=q->held;
    while(q->count) {
        struct ns2_event e=q->ring[q->head];
        if(e.us>=now) break;
        q->head=(q->head+1)%NS2_DEPTH;
        --q->count;
        q->held=e;
        if(e.us<=w->start) w->event[0]=e;
        else w->event[w->count++]=e;
    }
    q->last_tx=now;
}
static inline unsigned ns2_at(const struct ns2_window *w,uint64_t t)
{
    if(t<=w->start) return 0;
    if(t>=w->start+w->span) return NS2_PAIRS;
    return ((uint32_t)(t-w->start)*NS2_PAIRS+w->span/2)/w->span;
}
static inline void ns2_render(const struct ns2_window *w,struct switch_pro *s,
                              float gain,int8_t *pcm)
{
    memset(pcm,0,NS2_PAIRS*2);
    for(unsigned i=0;i<w->count;i++) {
        const struct ns2_event *e=&w->event[i];
        unsigned from=ns2_at(w,e->us);
        unsigned to=i+1<w->count ? ns2_at(w,w->event[i+1].us) : NS2_PAIRS;
        unsigned expire=ns2_at(w,e->us+250000);
        if(to>expire) to=expire;
        if(!e->frame.valid || from>=to) continue;
        ns2_decode(s,&e->frame);
        switch_pro_render(s,e->frame.ms,gain,pcm+2*from,to-from);
    }
}
#endif
