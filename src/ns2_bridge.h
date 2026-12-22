#ifndef NS2_BRIDGE_H
#define NS2_BRIDGE_H
#include "switch_pro.h"
#include <math.h>
#include <string.h>

/* Console address is already in advertising wire order. See Pico-NS2-Waker. */
static inline bool ns2_valid_address(const uint8_t addr[6])
{
    unsigned any = 0, all = 255;
    for (unsigned i = 0; i < 6; ++i) {
        any |= addr[i];
        all &= addr[i];
    }
    return any && all != 255;
}

static inline bool ns2_learn(uint8_t addr[6], const uint8_t *p, unsigned len)
{
    static const uint8_t header[] = {3,0x91,0,13,0,8,0,0,1,0};
    if (len != 16 || memcmp(p, header, sizeof(header)) ||
        !ns2_valid_address(p+10) || !memcmp(addr, p+10, 6)) return false;
    memcpy(addr, p+10, 6);
    return true;
}

/* Manufacturer data only; the BLE stack adds length, type and Flags. */
static inline void ns2_manufacturer(uint8_t out[26], const uint8_t addr[6])
{
    static const uint8_t data[26] = {
        0x53,5,1,0,3,0x7e,5,0x66,0x20,0,1,0x81,
        0,0,0,0,0,0,0x0f
    };
    memcpy(out, data, sizeof(data));
    memcpy(out+12, addr, 6);
}

/* USB interrupt handler only copies codes. Exponentiation belongs in audio task. */
struct ns2_frame {
    uint8_t band[2][5];
    uint32_t ms;
    bool valid;
};

/* Block header high nibble: 1=stop, 5/6/7=one/two/three packed
 * dual-band samples. Validate both blocks before queuing any samples. */
static inline unsigned ns2_count(unsigned h) {return h==1?0:h>=5 && h<=7?h-4:4;}
static inline unsigned ns2_samples(const uint8_t *p,unsigned n) {
    if(!p || n<23 || n>64 || p[0]!=2)return 0;
    unsigned l=ns2_count(p[1]>>4),r=ns2_count(p[17]>>4);
    if(l>3 || r>3 || n<18+5*r)return 0;
    return l>r?l:r?r:1;
}
static inline void ns2_unpack(struct ns2_frame *f,const uint8_t *p,unsigned index,uint32_t ms) {
    *f=(struct ns2_frame){.ms=ms,.valid=true};
    for(unsigned c=0;c<2;c++) {
        const uint8_t *block=p+1+16*c;
        unsigned n=ns2_count(block[0]>>4);
        if(n)memcpy(f->band[c],block+1+5*(index<n?index:n-1),5);
    }
}
static inline bool ns2_capture(struct ns2_frame *f,const uint8_t *p,unsigned n,uint32_t ms) {
    if(!ns2_samples(p,n))return false;
    ns2_unpack(f,p,0,ms);
    return true;
}

/* joy2-protocol's default 96 codes/octave curve; amplitudes use linear
 * normalization to its 450-code ceiling. This is a synthesis approximation. */
static inline void ns2_decode(struct switch_pro *player, const struct ns2_frame *frame)
{
    player->rumble_ms = frame->ms;
    player->vibration = frame->valid;
    for (unsigned c=0; c<2; ++c) {
        const uint8_t *f = frame->band[c];
        unsigned freq[] = {f[0] | ((f[1]&3u)<<8), (f[2]>>4) | ((f[3]&63u)<<4)};
        unsigned amp[] = {(f[1]>>2) | ((f[2]&15u)<<6), (f[3]>>6) | (f[4]<<2)};
        for (unsigned b=0; b<2; ++b) {
            float hz = 10.f * exp2f(((float)freq[b]-1.f)/96.f);
            if (hz < 40.f) hz = 40.f;
            player->motor[c].hz[b] = hz > 1252.f ? 1252.f : hz;
            if (!freq[b]) amp[b] = 0;
            player->motor[c].amp[b] = amp[b] > 450 ? 1.f : amp[b]/450.f;
        }
    }
}

/* Send a modest 160 + 320 Hz fixture through the actual report decoder. */
static inline void ns2_test_tone(struct switch_pro *player, unsigned mask, uint32_t ms)
{
    uint8_t report[42] = {2};
    uint64_t bits = 385ULL | (130ULL<<10) | (481ULL<<20) | (90ULL<<30);
    for (unsigned c=0; c<2; ++c) {
        unsigned offset = 1+16*c;
        report[offset] = mask & (1u<<c) ? 0x50 : 0x10;
        for (unsigned i=0; i<5; ++i) report[offset+1+i] = (uint8_t)(bits>>(8*i));
    }
    struct ns2_frame frame;
    if (ns2_capture(&frame, report, sizeof(report), ms)) ns2_decode(player, &frame);
}
#endif
