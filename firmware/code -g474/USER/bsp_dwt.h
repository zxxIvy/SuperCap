#ifndef USER_BSP_DWT_H_
#define USER_BSP_DWT_H_

#include <stdint.h>

typedef struct
{
  uint32_t cpu_frequency_hz;
  uint32_t wrap_count;
  uint32_t last_cycle;
} DwtClock;

void dwt_clock_init(DwtClock* clock, uint32_t cpu_frequency_mhz);
float dwt_clock_delta_microseconds(const DwtClock* clock, uint32_t* previous_cycle);
double dwt_clock_delta_seconds(const DwtClock* clock, uint32_t* previous_cycle);
float dwt_clock_timeline_seconds(DwtClock* clock);

#endif  // USER_BSP_DWT_H_
