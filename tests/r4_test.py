"""Build and exercise selected production USB paths with a one-slot mock queue."""
from pathlib import Path
import os,subprocess,tempfile,shlex,sys
os.chdir(Path(__file__).resolve().parents[1])
src=Path('src/usb_gamepad.c').read_text('utf8')
def span(a,b):
    i=src.index(a)
    return src[i:src.index(b,i)]
unit=r'''
#include <assert.h>
#include <stdio.h>
#include "pro2.h"
#include "host_trace.h"
#include "pro2_trace.h"
#define pdTRUE 1
#define BT_HID_STATE_CONNECTED 1
#define bt_hid_host_get_state() 1
#define taskENTER_CRITICAL()
#define taskEXIT_CRITICAL()
#define usb_wake_learn(a,b) ((void)0)
static struct host_trace host_trace;
#include "pro2_diag.h"
#include "pro2_hd.h"
static struct hd_stats hd_log;
static struct fake{float haptics_gain;} fake_cfg={2.0f};
#define config_get() (&fake_cfg)
static struct p2_diag p2_io;
static struct p2_trace p2_log;
#define audio_haptic_packets_sent() 719
#define audio_haptic_packets_failed() 2
static uint8_t saved_host_trace[315],pro2_bulk_reply[PRO2_REPLY_MAX],pro2_user_calibration[PRO2_USER_CAL_SIZE];
static struct pro2_state pro2;
static struct switch_pro pro;
static struct ns2_slots hd2;
static unsigned pro_generation,pro_output_count,pro_reply_count,input_sent_count,sensor_samples;
static unsigned host_rumble_packets,host_rumble_ms,pro2_reply_len,pro2_reply_offset;
static int pro2_cal_save_pending,pro2_bulk_busy,usb_configured=1,current_pro2_mode=1,current_switch_mode;
static int pro_output_queue=1,queued,fail_write,fail_save,writes;
static uint32_t now;
static uint64_t bflb_mtimer_get_time_us(void) {return 1000ull*now;}
static uint32_t trace_ms(void) {return now;}
static void ds5_write_le32(uint8_t *p,uint32_t v) {memcpy(p,&v,4);}
static int bt_settings_set_bin(const char *key,const uint8_t *p,size_t n) {
    assert(!strcmp(key,"host_trace") && n==315 && p[252]==0xd4 && p[189]==0xd3 && p[63]==0xd1 && p[126]==0xd2);
    writes++;return fail_save;
}
static int usbd_ep_start_write(int bus,int ep,const uint8_t *b,unsigned n) {
    assert(ep==PRO2_BULK_IN && b==pro2_bulk_reply+pro2_reply_offset && n==pro2_reply_len-pro2_reply_offset);
    return -fail_write;
}
''' +span('typedef struct {\n    uint8_t bytes[PRO2_COMMAND_MAX]', 'static struct switch_pro pro;')+r'''
static pro_output_entry_t slot;
static int xQueueSendFromISR(int q,pro_output_entry_t *p,void *w) {
    if(queued)return 0;
    slot=*p;queued=1;return 1;
}
static int xQueueReceive(int q,pro_output_entry_t *p,int w) {
    if(!queued)return 0;
    *p=slot;queued=0;return 1;
}
''' +span('static void pro_receive_isr(', 'static void xbox_receive_isr(')+span('static void pro2_bulk_try_send(', 'static void pro2_bulk_out_handler(')+'''
static void poll_bulk(void) {
    pro_output_entry_t item;
''' +span('        if(!pro2_bulk_busy && pro2_reply_offset','        static uint32_t last_pro2_us;')+'''
}
static void checkpoint(void) {
''' +span('    if(((current_switch_mode && usb_configured)', '    if(local_test_pending)')+r'''
}
static void receive(unsigned cmd,unsigned sub,unsigned payload) {
    uint8_t p[16]={cmd,0x91,0,sub,0,payload,0,0};
    if(cmd==11 && sub==7 && payload==4)memcpy(p+8,(uint8_t[]){1,2,3,4},4);
    struct pro2_rx rx={0};
    assert(pro2_rx_feed(&rx,p,payload+8)==payload+8);
    pro_receive_isr(rx.data,rx.used);
}
int main(void) {
    host_trace_init(&host_trace,6,0);pro2_init(&pro2);
    p2_event_log(&p2_log,P2_RESET,1);p2_event_log(&p2_log,P2_CONFIG,2);
    const unsigned seq[][4]={{3,13,8,12},{7,1,0,9},{22,1,0,32},{11,7,4,8}};
    for(unsigned i=0;i<4;++i) {
        now=10+10*i;receive(seq[i][0],seq[i][1],seq[i][2]);fail_write=i==3;
        poll_bulk();
        assert(pro2_reply_len==seq[i][3]);
        if(i==3) {
            assert(!pro2_bulk_busy && p2_log.first07.b[6]==P2_RETRY);
            assert(!memcmp(pro2_bulk_reply,(uint8_t[]){11,1,0,7,0,248,0,0},8));
            ++now;fail_write=0;poll_bulk();
            pro2_bulk_in_handler(0,0,5);
            assert(pro_reply_count==3 && p2_log.first07.b[6]==P2_SUBMITTED);
        }
        assert(pro2_bulk_busy);++now;
        pro2_bulk_in_handler(0,0,pro2_reply_len-pro2_reply_offset);
        assert(pro_reply_count==i+1 && !pro2_bulk_busy);
    }
    now=7999;checkpoint();assert(!writes);
    now=8000;checkpoint();assert(writes==1 && saved_host_trace[16]==4);
    const uint8_t *fd=saved_host_trace+63;
    assert(fd[2]==1 && fd[8]==1 && fd[21]==P2_COMPLETE && fd[22]==2);
    printf("simulated FD ");
    for(int i=0;i<63;i++)printf("%02x",fd[i]);
    puts("");
    uint8_t q[12]={11,0x91,0,7,0,0,0,0,0};
    struct pro2_state before=pro2;
    assert(pro2_command(&pro2,q,8,pro2_bulk_reply)==8);
    q[5]=4;
    for(int i=0;i<256;i++){
        for(int j=0;j<4;j++)q[8+j]=(uint8_t)(i+31*j);
        assert(pro2_command(&pro2,q,12,pro2_bulk_reply)==8);
        assert(!memcmp(pro2_bulk_reply,(uint8_t[]){11,1,0,7,0,248,0,0},8));
    }
    assert(!pro2_command(&pro2,q,8,pro2_bulk_reply));
    q[5]=0;
    for(int k=1;k<8;k++) {
        q[k]^=1;assert(!pro2_command(&pro2,q,8,pro2_bulk_reply));q[k]^=1;
    }
    q[5]=1;assert(!pro2_command(&pro2,q,9,pro2_bulk_reply));
    assert(!pro2_command(&pro2,q,7,pro2_bulk_reply));
    assert(!memcmp(&pro2,&before,sizeof(pro2)));
    for(int n=8;n<=20;n++) for(int j=0;j<256;j++){
        uint8_t req[20]={9,0x91,0,7,0,n-8,0,0,j},led[48];
        unsigned m=pro2_command(&pro2,req,n,pro2_bulk_reply);
        if(n==12||n==16) {
            assert(m==8&&!memcmp(pro2_bulk_reply,(uint8_t[]){9,1,0,7,0,248,0,0},8));
            assert(pro2.player_leds==(j&15)&&pro2_take_led(&pro2,led));
        } else assert(!m&&!pro2.led_pending);
    }
    now=8010;receive(9,7,4);poll_bulk();assert(pro2_reply_len==8);pro2_bulk_in_handler(0,0,8);
    now=8020;receive(11,7,4);poll_bulk();assert(pro2_reply_len==8);pro2_bulk_in_handler(0,0,8);
    now=8030;
    uint8_t rum[42]={2,0x50};rum[17]=0x10;
    p2_haptic(&p2_io,rum,42,0,0,0);
    p2_haptic(&p2_io,rum,42,1,0,0);
    p2_haptic(&p2_io,rum,42,1,1,1);
    p2_count(p2_io.b+50);
    p2_raw(&p2_io,(uint8_t[]){0,1,2,3});
    p2_raw(&p2_io,(uint8_t[]){255,254,253,252});
    uint8_t stick[64]={9};
    p2_submitted(&p2_io,stick);
    p2_pack(stick+6,(uint16_t[]){4095,2048,777,1});p2_submitted(&p2_io,stick);
    uint8_t ctl[12]={12,0x91,0,2,0,4,0,0,0x27};
    for(int i=2;i<=4;i+=2){
        ctl[3]=i;pro_receive_isr(ctl,12);poll_bulk();assert(pro2_reply_len==12);
        pro2_bulk_in_handler(0,0,12);
    }
    assert(pro2.features==0x27);
    for(int i=0;i<10;i++) {receive(11,8,0);poll_bulk();assert(p2_log.recent[0].b[6]==P2_NO_REPLY);}
    receive(11,7,0);receive(11,7,0);poll_bulk();
    assert(p2_log.recent[0].b[6]==P2_DROPPED);
    now=9000;p2_event_log(&p2_log,P2_SUSPEND,now);usb_configured=0;
    now=30000;fail_save=1;checkpoint();assert(writes==2);
    now=30999;checkpoint();assert(writes==2);
    now=31000;fail_save=0;checkpoint();assert(writes==3);
    assert(fd[2]==0 && fd[5]==1 && fd[9]==1 && fd[13]==1);
    assert(fd[21]==P2_COMPLETE && fd[29]==P2_DROPPED && fd[37]==P2_CANCELLED);
    const uint8_t *fe=saved_host_trace+126;
    assert(fe[2]==4 && !memcmp(fe+3,(uint8_t[]){1,2,3,4},4));
    assert(fe[9]==9 && fe[13]==P2_COMPLETE && fe[17]==11 && fe[21]==P2_COMPLETE);
    assert(fe[57]==11 && fe[58]==8 && fe[61]==P2_NO_REPLY);
    printf("simulated FE ");
    for(int i=0;i<63;i++)printf("%02x",fe[i]);
    puts("");
    puts("PASS 256 12-byte queries + empty request -> 8-byte ACK, follow-up, first failed command");
    const uint8_t *game=saved_host_trace+189;
    assert(game[11]==1 && game[16]==12 && game[17]==8 && game[18]==P2_COMPLETE);
    assert(game[4]==39 && game[62]==20 && game[5]==4 && game[7]==2);
    assert(game[40]==3 && game[42]==1 && game[44]==1 && game[46]==1 && game[48]==1);
    printf("simulated F5 ");
    for(int i=0;i<63;i++)printf("%02x",game[i]);
    puts("");
    puts("PASS 09/07 ACK (12/16-byte, 256 values), sticks, rumble counters, features, 315-byte checkpoint");
    assert(saved_host_trace[254]==3 && saved_host_trace[255]==200);
    printf("simulated F4 ");
    for(int i=0;i<63;i++)printf("%02x",saved_host_trace[252+i]);
    puts("");
    now=40000;checkpoint();assert(writes==3);
    host_trace_init(&host_trace,6,0);host_trace.pc=1;host_trace.bytes[3]=1;
    checkpoint();assert(writes==3);
    puts("PASS synthetic 03/0D 07/01 16/01 0B/07, retry, partial completion, malformed query, queue drop, suspend, persistence, PC guard");
}
'''
with tempfile.TemporaryDirectory() as d:
    f=Path(d)/'r4.c'
    f.write_text(unit,encoding='utf8')
    exe=Path(d)/('test.exe' if os.name=='nt' else 'test')
    cc=sys.argv[1:] or shlex.split(os.getenv('CC','cc'))
    subprocess.run(cc+['-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Isrc',str(f)]+
        ['src/'+s+'.c' for s in 'pro2 pro2_motion ns2_motion_pdu ns2_pairing_crypto xbox switch_pro'.split()]+['-lm','-o',str(exe)],check=True)
    subprocess.run([exe],check=True)
