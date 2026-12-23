#include "ns2_timeline.h"
#include "usb_wake.h"
#include "config.h"
#include <assert.h>
#include <stdio.h>
static struct config_body cfg;
static bool ready, mode=true;
static uint64_t clock_us=100;
static unsigned starts, stops, saves, pc;
static uint8_t reason=8,result;
static unsigned reject;
uint8_t bt_hid_host_last_disconnect_reason(void) {return reason;}
static uint8_t address[6]={1,2,3,4,5,6};
struct config_body *config_get(void) { return &cfg; }
uint64_t bflb_mtimer_get_time_us(void) { return clock_us; }
bool usb_gamepad_configured(void) { return ready; }
bool usb_gamepad_pro2_mode(void) { return mode; }
int usbd_send_remote_wakeup(int bus) { ++pc; return bus; }
void usbd_set_remote_wakeup(int bus) { (void)bus; assert(0); }
int bt_hid_host_set_feature_crc(uint8_t id,const uint8_t *p,uint16_t n)
{ (void)id; (void)p; (void)n; return 0; }
void bt_hid_host_radio_idle(void) { assert(0); }
int bt_settings_get_bin(const char *key,uint8_t *p,size_t n,size_t *actual)
{ if(!strcmp(key,"ns2_result")){assert(n==1);*p=result;*actual=1;return 0;} assert(!strcmp(key,"ns2_addr") && n==6); memcpy(p,address,n); *actual=n; return 0; }
int bt_settings_set_bin(const char *key,const uint8_t *p,size_t n)
{ if(!strcmp(key,"ns2_result")){assert(n==1);result=*p;return 0;} assert(!strcmp(key,"ns2_addr") && n==6); memcpy(address,p,n); ++saves; return 0; }
int bt_ns2_advertise(const uint8_t *p)
{
    if (!p) { ++stops; return 0; }
    assert(!memcmp(p+12,address,6) && p[0]==0x53 && p[1]==5 && p[18]==15);
    assert(p[7]==0x69 && p[8]==0x20);
    ++starts;
    if(reject){--reject;return -16;}
    return 0;
}
static void wake_test(void)
{
    uint8_t button[10]={0};
    usb_wake_init();
    usb_wake_on_suspend();
    usb_wake_on_bt_connect();
    usb_wake_task();
    assert(!starts);
    cfg.enable_wake=1;
    uint8_t first[]={3,0x91,0,13,0,8,0,0,1,0,1,2,3,4,5,6};
    memset(address,0,6);
    usb_wake_on_bt_connect();usb_wake_task();
    assert(!starts && result==1 && usb_wake_diagnostic()==129);
    usb_wake_learn(first,16);usb_wake_task();
    assert(saves==1 && !starts);
    saves=0;
    button[7]=1;
    usb_wake_on_bt_input(button,10);
    usb_wake_task();
    assert(!starts);
    button[9]=1;
    usb_wake_on_bt_input(button,10);
    usb_wake_task();
    assert(starts==1 && !pc && result==2);
    clock_us+=3100000;
    usb_wake_task();
    assert(stops==1);
    uint8_t reg[]={3,0x91,0,13,0,8,0,0,1,0,0,0,0,0,0,0};
    usb_wake_learn(reg,16);
    memset(reg+10,255,6);
    usb_wake_learn(reg,16);
    usb_wake_task();
    assert(!saves);
    reg[10]=3;
    usb_wake_learn(reg,15);
    usb_wake_learn(reg,16);
    usb_wake_learn(reg,16);
    clock_us+=2100000;
    usb_wake_on_bt_connect();
    usb_wake_task();
    assert(saves==1 && starts==2 && address[0]==3);
    ready=true;
    usb_wake_on_resume();
    usb_wake_task();
    assert(stops==2);
    for(unsigned i=0;i<10000;i++) {
        usb_wake_on_suspend();
        usb_wake_on_suspend();
        usb_wake_on_bt_disconnect();
        assert(!usb_wake_take_reconnect());
        if (i%2) usb_wake_on_resume(); else usb_wake_on_configured();
        assert(usb_wake_take_reconnect());
        assert(!usb_wake_take_reconnect());
        usb_wake_on_bt_connect();
    }
    usb_wake_on_suspend();
    reason=0x13;
    usb_wake_on_bt_disconnect();
    usb_wake_on_resume();
    assert(!usb_wake_take_reconnect());
    uint8_t hosts[22]={0x15,0x91,0,1,0,14,0,0,0,2,9,8,7,6,5,4,1,2,3,4,5,6};
    uint8_t finish[9]={0x15,0x91,0,3,0,1};
    clock_us+=6000000;
    usb_wake_learn(hosts,22);usb_wake_task();assert(address[0]==3);
    usb_wake_learn(finish,9);usb_wake_task();assert(address[0]==9);
    ready=false;usb_wake_on_suspend();reject=3;
    usb_wake_on_bt_connect();
    unsigned before=starts;
    for(unsigned i=0;i<5;i++){usb_wake_task();clock_us+=500000;}
    assert(starts==before+3 && result==3 && usb_wake_diagnostic()==195);
    reject=1;usb_wake_on_bt_connect();usb_wake_task();
    clock_us+=500000;usb_wake_task();assert(result==2 && starts==before+5);
    ready=true;usb_wake_on_resume();usb_wake_task();
    /* A dock reset can leave the USB address at zero, without SUSPEND. */
    usb_wake_on_configured();ready=false;usb_wake_on_loss();
    clock_us+=5000000;before=starts;usb_wake_on_bt_connect();usb_wake_task();
    assert(starts==before);
    ready=true;usb_wake_on_configured();usb_wake_learn(reg,16);
    ready=false;usb_wake_on_loss();usb_wake_on_bt_connect();usb_wake_task();
    assert(starts==before);
    clock_us+=2100000;usb_wake_task();assert(starts==before);
    button[9]=0;usb_wake_on_bt_input(button,10);
    button[9]=1;usb_wake_on_bt_input(button,10);usb_wake_task();
    assert(starts==before+1 && result==4);
    ready=true;usb_wake_on_configured();usb_wake_task();
    mode=false;
    usb_wake_on_suspend();
    usb_wake_on_bt_connect();
    assert(pc==1);
}
int main(void)
{
    wake_test();
    struct ns2_frame frame={0};
    struct switch_pro s={0};
    uint8_t p[64]={2,0x51};
    p[17]=0x12;
    uint64_t bits=385ULL | (225ULL<<10) | (481ULL<<20) | (450ULL<<30);
    for (unsigned i=0;i<5;i++) p[2+i]=(uint8_t)(bits>>(8*i));
    for (unsigned n=0;n<23;n++) assert(!ns2_capture(&frame,p,n,1));
    assert(ns2_capture(&frame,p,42,10));
    ns2_decode(&s,&frame);
    assert(s.motor[0].hz[0]==160 && s.motor[0].hz[1]==320);
    assert(s.motor[0].amp[0]==0.5f && s.motor[0].amp[1]==1.f);
    int8_t samples[128];
    switch_pro_render(&s,10,1,samples,64);
    assert(samples[2]!=0);
    for(unsigned i=1;i<128;i+=2) assert(!samples[i]);
    switch_pro_render(&s,260,1,samples,64);
    for(unsigned i=0;i<128;i++) assert(!samples[i]);
    p[17]=0xf0;
    assert(!ns2_capture(&frame,p,64,300) && frame.ms==10);
    p[1]=p[17]=0x10;
    assert(ns2_capture(&frame,p,64,400));
    ns2_decode(&s,&frame);
    switch_pro_render(&s,400,1,samples,64);
    for(unsigned i=0;i<128;i++) assert(!samples[i]);
    struct ns2_slots q={0};
    p[1]=0x50;
    struct ns2_window w;
    assert(ns2_push(&q,p,42,410000));
    p[1]=0x10;
    assert(ns2_push(&q,p,42,414000));
    ns2_take(&q,&w,420000);
    assert(w.count==3 && ns2_at(&w,414000)-ns2_at(&w,410000)==12);
    ns2_render(&w,&s,1,samples);
    for(unsigned i=0;i<64;i++){
        if (i<34 || i>=46) assert(!samples[i*2]);
        assert(!samples[i*2+1]);
    }
    assert(samples[35*2]);
    /* Saturation: newest stop wins, stale pulses cannot reappear. */
    p[1]=0x50;
    for (unsigned i=0;i<100;i++) assert(ns2_push(&q,p,42,422000+4000*i));
    assert(q.count==NS2_DEPTH);
    p[1]=0x10;assert(ns2_push(&q,p,42,822000));
    ns2_take(&q,&w,1000000);
    ns2_render(&w,&s,1,samples);
    for(unsigned i=0;i<128;i++) assert(!samples[i]);
    p[1]=0x50;
    uint64_t t=(UINT64_C(1)<<32)*1000-2000;
    assert(ns2_push(&q,p,42,t));
    ns2_take(&q,&w,t+16000);ns2_render(&w,&s,1,samples);
    assert(samples[100] || samples[102]);
    ns2_take(&q,&w,t+280000);ns2_render(&w,&s,1,samples);
    for(unsigned i=0;i<128;i++) assert(!samples[i]);
    ns2_test_tone(&s,2,500);
    switch_pro_render(&s,500,1,samples,64);
    for(unsigned i=0;i<128;i+=2) assert(!samples[i]);
    assert(samples[3]!=0);
    puts("NS2 wake and stereo synthesis passed");
    return 0;
}
