#ifndef AUDIO_RETRY_H
#define AUDIO_RETRY_H
#include <stdint.h>

/* Pro haptic output congestion is not evidence that input has disconnected.
 * Drop stale waveforms and bound retries; the input/link watchdog owns teardown. */
static inline uint32_t pro_audio_retry_delay_us(uint32_t *failures, int result)
{
    if(!result) { *failures=0;return 21333; }
    if(*failures<50) ++*failures;
    return *failures>=50?1000000:*failures>=10?250000:*failures>=3?100000:21333;
}
/* Carry small RTOS wake-up errors forward without catch-up bursts. */
static inline uint64_t pro_audio_deadline(uint64_t now,uint64_t prev,uint32_t delay,int result)
{
    return (!result && prev && now-prev<2000 ? prev : now) + delay;
}
/* 32 / 3000 seconds. Carry the 2/3 microsecond remainder. */
static inline uint32_t ns2_tick_us(unsigned *fraction)
{
    *fraction+=2;
    if (*fraction<3) return 10666;
    *fraction-=3;
    return 10667;
}
#endif
