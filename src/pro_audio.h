#ifndef PRO_AUDIO_H
#define PRO_AUDIO_H
#include <stdint.h>
#include <stdbool.h>
/* USB stereo -> existing DS5 interleaved PCM layout. Work backwards in-place. */
static inline unsigned pro_expand_pcm(int16_t *data, unsigned bytes)
{
    if (bytes > 196 || bytes % 4) return 0;
    for (unsigned i=bytes/4; i; --i) {
        unsigned j=i-1;
        data[4*j+1]=data[2*j+1];
        data[4*j]=data[2*j];
        data[4*j+2]=data[4*j+3]=0;
    }
    return bytes*2;
}
#endif
