#ifndef USER_FILTER_H_
#define USER_FILTER_H_

#include <stddef.h>
#include <stdint.h>

enum
{
  kMedianWindowSize = 6,
};

typedef struct
{
  int32_t samples[kMedianWindowSize];
  size_t next_index;
} MedianWindowFilter;

typedef struct
{
  float output;
  float input_weight;
  float history_weight;
} LowPassFilter;

void median_window_filter_init(MedianWindowFilter* filter);
int32_t median_window_filter_update(MedianWindowFilter* filter, int32_t sample);
uint32_t filter_trimmed_mean_u16(uint16_t* values, size_t count, size_t trim_count);

void low_pass_filter_init(LowPassFilter* filter, float sample_frequency_hz,
                          float cutoff_frequency_hz);
float low_pass_filter_update(LowPassFilter* filter, float input);

#endif  // USER_FILTER_H_
