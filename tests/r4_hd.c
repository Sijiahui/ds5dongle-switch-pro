#include "pro2.h"
#include "pro2_hd.h"
#include <assert.h>
#include <stdio.h>
static unsigned axis(unsigned v){return v<=128?v*16:2048+(v-128)*2047/127;}
static unsigned y(uint8_t *p){return (p[1]>>4)+16u*p[2];}
static unsigned x(uint8_t *p){return p[0]+256u*(p[1]&15);}
int main(void) {
    struct pro2_state s,pc;struct switch_pro in={0};
    uint8_t init[16]={3,145,0,13,0,8},cmd[12]={11,145,0,7,0,4},reply[96],a[64],b[64];
    pro2_init(&pc);
    for(int k=0;k<2;k++){
        cmd[0]=k?9:11;pro2_init(&s);
        assert(!s.native_y && pro2_command(&s,cmd,12,reply)==8 && !s.native_y);
        assert(pro2_command(&s,init,16,reply)==12 && !s.native_y);
        assert(pro2_command(&s,cmd,12,reply)==8 && s.native_y);
        pro2_disconnect(&s);assert(s.native_y);
        unsigned last=4096;
        for(unsigned i=0;i<256;i++){
            memset(in.ds,i,4);
            s.mode=pc.mode=9;
            pro2_report(&pc,&in,0,a);pro2_report(&s,&in,0,b);
            assert(a[0]==9 && b[0]==9);
            for(unsigned j=6;j<=9;j+=3){
                assert(x(a+j)==axis(i) && x(b+j)==axis(i) && y(a+j)==axis(i));
                unsigned v=y(b+j);
                assert(v<last && v==y(b+6));
                if(i==0||i==128||i==255)assert(v==(i==0?4095:i==128?2048:0));
            }
            last=y(b+6);pc.mode=s.mode=5;
            pro2_report(&pc,&in,0,a);pro2_report(&s,&in,0,b);
            assert(a[0]==5 && b[0]==5 && !memcmp(a+11,b+11,6));
        }
        pro2_init(&s);assert(!s.native_y && !s.usb_initialized);
    }
    struct hd_stats h={0};struct ns2_slots q={0};struct ns2_window w;
    uint8_t p[65]={2,0x70},out[63];p[17]=0x60;
    unsigned lost,replaced;
    for(unsigned l=0;l<16;l++)for(unsigned r=0;r<16;r++)for(unsigned i=0;i<=65;i++){
        p[1]=l<<4;p[17]=r<<4;
        int ok=(l==1||(l>=5&&l<=7)) && (r==1||(r>=5&&r<=7)) && i>=23 && i<=64 && (r<6||i>=18+5*(r-4));
        assert(!!ns2_samples(p,i)==ok);
    }
    p[1]=0x70;p[17]=0x60;
    for(unsigned i=0;i<3;i++){
        unsigned val=385|((i==1?0:225)<<10);
        memcpy(p+2+5*i,&val,4);
        if(i<2)memcpy(p+18+5*i,&val,4);
    }
    assert(ns2_enqueue(&q,p,28,10000,&lost,&replaced) && !lost && !replaced && q.count==3);
    hd_packet(&h,p,28,1,1);
    assert(!ns2_enqueue(&q,p,27,10100,&lost,&replaced)&&q.count==3);
    hd_packet(&h,p,27,1,0);
    ns2_take(&q,&w,31333);
    assert(w.count==3 && w.event[1].us==15000 && w.event[2].us==20000);
    int8_t pcm[128];struct switch_pro synth={0};
    ns2_render(&w,&synth,2,pcm);
    for(int i=15;i<30;i++)assert(!pcm[2*i]&&!pcm[2*i+1]);
    for(int i=30;i<64;i++)assert(!pcm[2*i+1]);
    struct hd_levels z=hd_levels_of(pcm,64);
    assert(z.peak[0]>=62 && z.peak[1]>=62 && !z.limited[0]);
    assert(hd_levels_of(pcm+60,34).peak[0]>=62);
    hd_rendered(&h,&z,2,0);
    z=hd_levels_of((int8_t[]){127,-127,-128,5},2);
    hd_rendered(&h,&z,2,0);hd_rendered(&h,&z,1.5f,1);
    hd_snapshot(&h,out,2,1,1,39);
    assert(out[8]==2 && out[10]==1 && out[12]==225 && out[14]==225);
    assert(out[20]==1 && out[22]==1 && out[24]==1 && out[29]==0x76);
    assert(out[60]==200 && out[61]==150 && out[62]==39);
    assert(ns2_enqueue(&q,p,42,32000,&lost,&replaced));
    p[1]=p[17]=0x10;
    assert(ns2_enqueue(&q,p,42,33000,&lost,&replaced)&&replaced==2&&q.count==2);
    ns2_take(&q,&w,54333);ns2_render(&w,&synth,2,pcm);
    unsigned stop=ns2_at(&w,33000);
    assert(stop>0 && stop<64 && hd_levels_of(pcm,stop).peak[0]);
    z=hd_levels_of(pcm+2*stop,64-stop);
    assert(!z.peak[0] && !z.peak[1]);
    puts("PASS 256 LY/RY, Windows X/Y, dock Y, 05, reset, 16896 header/length combinations, multiframe PCM, gain, stop, counters");
}
