#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ds5_usb_audio.h"
#include "usbd_audio.h"
#include "pro_audio.h"
static struct usbd_endpoint *in,*out;
static uint8_t *tx,*rx;
static bool enabled, fail;
static uint64_t now;
static unsigned reads,writes;
uint64_t bflb_mtimer_get_time_us(void){return now;}
void state_mgr_set_spk_active(bool b){(void)b;}
void state_mgr_set_volume(uint8_t a,uint8_t b){(void)a;(void)b;}
void state_mgr_set_mute(bool b){(void)b;}
void usb_gamepad_audio_stream_changed(bool b){(void)b;}
void audio_reset_encoder(void){}
void audio_set_mic_active(bool b){enabled=b;}
void usbd_add_endpoint(uint8_t bus,struct usbd_endpoint *ep){
    assert(!bus);
    if(ep->ep_addr==0x82) in=ep;
    else { assert(ep->ep_addr==3); out=ep; }
}
int usbd_ep_start_write(uint8_t bus,uint8_t ep,uint8_t *p,uint32_t n){
    assert(!bus && ep==0x82 && n==192); tx=p; writes++; return fail?-1:0;
}
int usbd_ep_start_read(uint8_t bus,uint8_t ep,uint8_t *p,uint32_t n){
    assert(!bus && ep==3 && n==196); rx=p; reads++; return fail?-1:0;
}
int main(void){
    usb_audio_register_pro_mic(0);
    assert(in && out);
    usbd_audio_open(0,2);usbd_audio_open(0,3);
    int16_t pair[96],pcm[4096];
    for(int i=0;i<96;i++)pair[i]=(i%2)?-123:321;
    for(unsigned i=0;i<10000;i++){
        unsigned a=reads,b=writes;
        for(unsigned j=0;j<22;j++){
            memcpy(rx,pair,192);out->ep_cb(0,3,192);
            usb_audio_mic_write(pair,48);in->ep_cb(0,0x82,192);
            assert(!memcmp(tx,pair,192));
        }
        assert(usb_audio_read(pcm));
        for(int k=0;k<4096;k++)assert(pcm[k]==(k%4<2?pair[k%2]:0));
        usb_audio_suspend();usb_audio_suspend();
        assert(!enabled && !usb_audio_is_active() && !usb_audio_read(pcm));
        usb_audio_resume(0);usb_audio_resume(0);
        assert(enabled && reads==a+23 && writes==b+23);
        for(int k=0;k<192;k++)assert(tx[k]==0);
    }
    assert(!pro_expand_pcm(pcm,197)&&!pro_expand_pcm(pcm,198)&&!pro_expand_pcm(pcm,190));
    usbd_audio_set_mute(0,0x82,0,true);
    usb_audio_mic_write(pair,48);in->ep_cb(0,0x82,192);
    for(int k=0;k<192;k++)assert(!tx[k]);
    fail=true;
    in->ep_cb(0,0x82,192);out->ep_cb(0,3,0);
    unsigned a=reads,b=writes;
    fail=false;now=9999;usb_audio_retry(0);
    assert(a==reads && b==writes);
    now=10000;usb_audio_retry(0);
    now=20000;usb_audio_retry(0);
    assert(a+1==reads && b+1==writes);
    usbd_audio_close(0,2);usb_audio_suspend();usb_audio_resume(0);
    assert(!enabled && usb_audio_stream_open());
    usb_audio_suspend();usb_audio_stop();usb_audio_resume(0);
    assert(!enabled && !usb_audio_stream_open());
    puts("USB headset: 10000 suspend cycles and 220000 duplex packets passed.");
}
