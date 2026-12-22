#ifndef NS2_SHORT_H
#define NS2_SHORT_H
#include "ds5_protocol.h"
/* DualSense 0x32 single-frame PCM. See ds5-native docs/protocol.md.
 * Keep the full HID length including padding before the checksum. */
static inline void ns2_short_packet(uint8_t pkt[DS5_BT_OUTPUT_EXT_SIZE],
                                    const int8_t pcm[64],uint8_t seq,
                                    uint8_t counter,uint8_t depth)
{
    memset(pkt,0,DS5_BT_OUTPUT_EXT_SIZE);
    pkt[0]=DS5_BT_OUTPUT_REPORT_ID_EXT;
    pkt[1]=(seq&15)<<4;
    pkt[2]=0x91;pkt[3]=7;pkt[4]=0xfe;
    pkt[9]=depth;pkt[10]=counter;
    pkt[11]=0x92;pkt[12]=64;
    memcpy(pkt+13,pcm,64);
    ds5_write_le32(pkt+138,ds5_crc32(DS5_BT_OUTPUT_CRC_SEED,pkt,138));
}
#endif
