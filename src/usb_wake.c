#include "usb_wake.h"
#include "ns2_bridge.h"
#include "usb_gamepad.h"
#include "bt_hid_host.h"
#include "config.h"
#include "usbd_core.h"
#include "bflb_mtimer.h"
#include <string.h>
#include "debug_log.h"

#define WAKE_KEYCODE_F15        0x68

#define WAKE_SETTLE_US          150000ULL
#define WAKE_KEY_HOLD_US         80000ULL
#define WAKE_KEY_UP_SETTLE_US   200000ULL
#define WAKE_REQUEST_TIMEOUT_US 5000000ULL
#define WAKE_KEY_ATTEMPTS       2
#define WAKE_POWEROFF_DEBOUNCE_US 5000000ULL

typedef enum {
    WAKE_IDLE,
    WAKE_PENDING_PRESS,
    WAKE_REQUESTED,
    WAKE_KEY_DOWN,
    WAKE_KEY_UP_SENT,
    WAKE_DONE,
} wake_state_t;

static volatile bool     host_suspended   = false;
static volatile bool     host_resumed     = false;
static volatile wake_state_t state        = WAKE_IDLE;
static volatile uint64_t state_entered_us = 0;
static uint8_t           key_attempts     = 0;
static volatile uint64_t suspend_at_us    = 0;
static volatile bool     poweroff_sent    = false;

/*
 * Last-seen DualSense button bytes (USB payload offsets 7/8/9).
 * Defaults match idle controller: D-pad released (0x08), no buttons.
 */
static uint8_t prev_b7 = 0x08;
static uint8_t prev_b8 = 0x00;
static uint8_t prev_b9 = 0x00;

extern int bt_settings_get_bin(const char *, uint8_t *, size_t, size_t *);
extern int bt_settings_set_bin(const char *, const uint8_t *, size_t);
static uint8_t target[6];
static bool learned, dirty, advertising;
static volatile bool wake_pending;
static volatile bool pad_present, resume_pad, reconnect_pending;
bool usb_wake_take_reconnect(void)
{
    if (!reconnect_pending || host_suspended) return false;
    reconnect_pending = false;
    return !pad_present;
}
static uint64_t stop_at, retry_at, save_at, stop_retry_at;
static uint8_t staged[6], attempts, last_result;
static volatile bool staged_valid, dock_seen, lost_dock;
static volatile uint32_t loss_ms;

/* CherryUSB suppresses SUSPEND after a reset clears the USB address.
 * Only allow a new user action after a previously registered dock went away. */
void usb_wake_on_loss(void)
{
    staged_valid=false;
    if (dock_seen && !lost_dock) {
        loss_ms=(uint32_t)(bflb_mtimer_get_time_us()/1000);
        lost_dock=true;
    }
}
static bool wake_window(void)
{
    return !usb_gamepad_configured() && (host_suspended ||
        (lost_dock && (uint32_t)(bflb_mtimer_get_time_us()/1000-loss_ms)>=2000));
}
static void record_result(uint8_t code)
{
    if(last_result!=code && !bt_settings_set_bin("ns2_result",&code,1)) last_result=code;
}
uint8_t usb_wake_diagnostic(void)
{
    return (config_wake_enabled()?128:0) | (ns2_valid_address(target)?64:0) | (last_result&63);
}

/* Called by USB task under its command lock. No flash or HCI here. */
void usb_wake_learn(const uint8_t *p, unsigned len)
{
    if(!config_wake_enabled() || len<8 || p[1]!=0x91) return;
    if(p[0]==3 && p[3]==13 && len==16 && ns2_valid_address(p+10)) dock_seen=true;
    if(p[0]==0x15 && p[3]==1) {
        staged_valid=len>=16 && p[9] && len==10u+6u*p[9] && ns2_valid_address(p+10);
        if(staged_valid) memcpy(staged,p+10,6);
    } else if(p[0]==0x15 && p[3]==3 && len==9 && staged_valid) {
        staged_valid=false;dock_seen=true;
        if(memcmp(target,staged,6)) { memcpy(target,staged,6); learned=dirty=true; }
    } else if(ns2_learn(target,p,len)) learned=dirty=true;
}

static void console_task(uint64_t now)
{
    if (!usb_gamepad_pro2_mode() && !advertising) return;
    bool enabled = usb_gamepad_pro2_mode() && config_wake_enabled();
    if (enabled && !learned) {
        size_t actual = 0;
        if (bt_settings_get_bin("ns2_addr",target,6,&actual) || actual != 6)
            memset(target,0,6);
        learned = true;
    }
    if (dirty && now >= save_at) {
        dirty = bt_settings_set_bin("ns2_addr",target,6) != 0;
        save_at = now + 5000000;
    }
    bool asleep = enabled && wake_window();
    if (advertising && now >= stop_retry_at && (!asleep || now >= stop_at)) {
        int err = bt_ns2_advertise(NULL);
        advertising = err != 0;
        stop_retry_at = now + 100000;
        LOG_INF("[NS2] wake stop %d\n",err);
    }
    if (!wake_pending) return;
    if (!asleep || advertising) { wake_pending=false; attempts=0; return; }
    if (!ns2_valid_address(target)) { wake_pending=false; record_result(1); return; }
    if (now < retry_at) return;
    wake_pending = false;
    static uint8_t manufacturer[26];
    ns2_manufacturer(manufacturer,target);
    int err = bt_ns2_advertise(manufacturer);
    advertising = !err;
    if(err && ++attempts<3) wake_pending=true;
    else { attempts=0; record_result(!err?(host_suspended?2:4):3); }
    stop_at = now + 3000000;
    retry_at = now + (err ? 500000 : 4000000);
    LOG_INF("[NS2] wake start %d\n",err);
}

static uint64_t now_us(void)
{
    return bflb_mtimer_get_time_us();
}

static void enter_state(wake_state_t s)
{
    state = s;
    state_entered_us = now_us();
}

static void bt_power_off_controller(void)
{
    uint8_t payload[47];
    memset(payload, 0, sizeof(payload));
    payload[0] = 0x02;
    bt_hid_host_set_feature_crc(0x08, payload, sizeof(payload));
}

static void request_host_wake(const char *reason)
{
    if (!config_wake_enabled())
        return;

    int ret = usbd_send_remote_wakeup(0);
    if (ret == 0) {
        enter_state(WAKE_REQUESTED);
        LOG_INF("[WAKE] %s -> REQUESTED\n", reason);
    } else if (host_suspended) {
        usbd_set_remote_wakeup(0);
        enter_state(WAKE_REQUESTED);
        LOG_WRN("[WAKE] %s -> REQUESTED (forced)\n", reason);
    }
}

/* ---- Public API called from USB event handler (ISR context) ---- */

void usb_wake_init(void)
{
    size_t size=0;
    if(bt_settings_get_bin("ns2_result",&last_result,1,&size) || size!=1) last_result=0;
    state = WAKE_IDLE;
    host_suspended = false;
    host_resumed = false;
    suspend_at_us = 0;
    poweroff_sent = false;
}

void usb_wake_on_suspend(void)
{
    if (host_suspended) return;
    staged_valid=false;
    resume_pad = pad_present || reconnect_pending;
    reconnect_pending = false;
    host_suspended = true;
    host_resumed = false;
    suspend_at_us = now_us();
    poweroff_sent = false;

    state = WAKE_PENDING_PRESS;
    state_entered_us = now_us();
    prev_b7 = 0x08;
    prev_b8 = 0x00;
    prev_b9 = 0x00;
    key_attempts = 0;
    LOG_INF("[WAKE] USB suspended -> PENDING_PRESS\n");
}

static volatile bool radio_wake_pending = false;

void usb_wake_on_resume(void)
{
    wake_pending=false; attempts=0; staged_valid=false; lost_dock=false;
    if (host_suspended && resume_pad && !pad_present) reconnect_pending = true;
    resume_pad = false;
    if (poweroff_sent && !pad_present) radio_wake_pending = true;
    host_suspended = false;
    host_resumed = true;
    suspend_at_us = 0;
    poweroff_sent = false;
    LOG_INF("[WAKE] USB resumed\n");
}

void usb_wake_on_configured(void)
{
    dock_seen=false;
    wake_pending=false; attempts=0; staged_valid=false; lost_dock=false;
    if (host_suspended && resume_pad && !pad_present) reconnect_pending = true;
    resume_pad = false;
    if (poweroff_sent && !pad_present) radio_wake_pending = true;
    host_suspended = false;
    host_resumed = true;
    suspend_at_us = 0;
    poweroff_sent = false;
}

bool usb_wake_radio_wake_pending(void)
{
    if (radio_wake_pending) {
        radio_wake_pending = false;
        return true;
    }
    return false;
}

/* ---- Public API called from FreeRTOS task context ---- */

void usb_wake_on_bt_connect(void)
{
    pad_present = true;
    reconnect_pending = false;
    if (usb_gamepad_pro2_mode()) {
        if (wake_window()) wake_pending = true;
        return;
    }
    bool should_wake = host_suspended &&
        (state == WAKE_IDLE || state == WAKE_DONE ||
         state == WAKE_PENDING_PRESS);

    if (should_wake)
        request_host_wake("BT reconnect while suspended");
}

void usb_wake_on_bt_disconnect(void)
{
    if (pad_present && host_suspended && !poweroff_sent &&
        bt_hid_host_last_disconnect_reason()==0x13) resume_pad=false;
    pad_present = false;
    state = WAKE_IDLE;
    prev_b7 = 0x08;
    prev_b8 = 0x00;
    prev_b9 = 0x00;
}

bool usb_wake_host_suspended(void)
{
    return host_suspended;
}

void usb_wake_on_bt_input(const uint8_t *payload, uint16_t len)
{
    if (len < 10)
        return;

    uint8_t b7 = payload[7];
    uint8_t b8 = payload[8];
    uint8_t b9 = payload[9];

    if (usb_gamepad_pro2_mode()) {
        if ((b9 & 1) && !(prev_b9 & 1) && wake_window())
            wake_pending = true;
        prev_b9 = b9;
        return;
    }
    bool changed = (b7 != prev_b7) || (b8 != prev_b8) || (b9 != prev_b9);
    bool armable = (state == WAKE_IDLE || state == WAKE_DONE ||
                    state == WAKE_PENDING_PRESS);
    prev_b7 = b7;
    prev_b8 = b8;
    prev_b9 = b9;

    if (changed && armable && host_suspended)
        request_host_wake("button event");
}

void usb_wake_task(void)
{
    const uint64_t now = now_us();
    console_task(now);
    /* Keep page scan alive: the controller may reconnect while USB sleeps. */
    bool listen = usb_gamepad_pro2_mode() && config_wake_enabled();
    if (listen && (advertising || wake_pending)) suspend_at_us = now;

    /*
     * Controller power-off after sustained suspend (battery-save).
     * Runs independently of the wake-UP FSM: if the host has been
     * suspended for longer than the debounce window, power off the
     * controller so it doesn't drain its battery during sleep/shutdown.
     * Transient hub-induced suspends are cancelled by resume/configured
     * clearing suspend_at_us before the timer fires.
     */
    if (suspend_at_us != 0 && host_suspended && !poweroff_sent &&
        now - suspend_at_us >= WAKE_POWEROFF_DEBOUNCE_US) {
        poweroff_sent = true;
        if (pad_present) bt_power_off_controller();
        if (!listen && host_suspended) bt_hid_host_radio_idle();
        if (!host_suspended) radio_wake_pending = true;
    }

    switch (state) {
    case WAKE_IDLE:
    case WAKE_DONE:
        return;

    case WAKE_PENDING_PRESS:
        if (!host_suspended) {
            enter_state(WAKE_DONE);
            LOG_INF("[WAKE] Host resumed externally -> DONE\n");
        }
        return;

    case WAKE_REQUESTED: {
        if (host_resumed || !host_suspended) {
            enter_state(WAKE_DONE);
            LOG_INF("[WAKE] Host resumed -> DONE\n");
        } else if (now - state_entered_us > WAKE_REQUEST_TIMEOUT_US) {
            enter_state(WAKE_DONE);
            LOG_INF("[WAKE] REQUESTED timeout -> DONE\n");
        }
        return;
    }

    case WAKE_KEY_DOWN:
    case WAKE_KEY_UP_SENT: {
        /* F15 key path removed — USB resume signal is sufficient on Windows 10/11 */
        enter_state(WAKE_DONE);
        return;
    }
    }
}
