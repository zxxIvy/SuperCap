#include "bsp_dwt.h"

#include <stddef.h>
#include <stdint.h>

#include "main.h"

void dwt_clock_init(DwtClock* clock, uint32_t cpu_frequency_mhz)
{
  if (clock == NULL)
  {
    return;
  }

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  clock->cpu_frequency_hz = cpu_frequency_mhz * 1000000U;
  clock->wrap_count = 0U;
  clock->last_cycle = 0U;
}

CCMRAM float dwt_clock_delta_microseconds(const DwtClock* clock, uint32_t* previous_cycle)
{
  if (clock == NULL || previous_cycle == NULL || clock->cpu_frequency_hz == 0U)
  {
    return 0.0f;
  }

  const uint32_t current_cycle = DWT->CYCCNT;
  const uint32_t elapsed_cycles = current_cycle - *previous_cycle;
  *previous_cycle = current_cycle;
  return ((float)elapsed_cycles * 1000000.0f) / (float)clock->cpu_frequency_hz;
}

double dwt_clock_delta_seconds(const DwtClock* clock, uint32_t* previous_cycle)
{
  if (clock == NULL || previous_cycle == NULL || clock->cpu_frequency_hz == 0U)
  {
    return 0.0;
  }

  const uint32_t current_cycle = DWT->CYCCNT;
  const uint32_t elapsed_cycles = current_cycle - *previous_cycle;
  *previous_cycle = current_cycle;
  return (double)elapsed_cycles / (double)clock->cpu_frequency_hz;
}

float dwt_clock_timeline_seconds(DwtClock* clock)
{
  if (clock == NULL || clock->cpu_frequency_hz == 0U)
  {
    return 0.0f;
  }

  const uint32_t current_cycle = DWT->CYCCNT;
  if (current_cycle < clock->last_cycle)
  {
    ++clock->wrap_count;
  }

  const uint64_t total_cycles = ((uint64_t)clock->wrap_count << 32U) + current_cycle;
  clock->last_cycle = current_cycle;
  return (float)total_cycles / (float)clock->cpu_frequency_hz;
}
