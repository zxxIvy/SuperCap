#include "filter.h"

#include <stddef.h>

#define TWO_PI 6.28318530f

static void sort_i32(int32_t* values, size_t count)
{
  for (size_t end = count; end > 1; --end)
  {
    for (size_t index = 1; index < end; ++index)
    {
      if (values[index - 1] > values[index])
      {
        int32_t temporary = values[index - 1];
        values[index - 1] = values[index];
        values[index] = temporary;
      }
    }
  }
}

static void sort_u16(uint16_t* values, size_t count)
{
  for (size_t end = count; end > 1; --end)
  {
    for (size_t index = 1; index < end; ++index)
    {
      if (values[index - 1] > values[index])
      {
        uint16_t temporary = values[index - 1];
        values[index - 1] = values[index];
        values[index] = temporary;
      }
    }
  }
}

void median_window_filter_init(MedianWindowFilter* filter)
{
  if (filter == NULL)
  {
    return;
  }

  filter->next_index = 0;
  for (size_t index = 0; index < kMedianWindowSize; ++index)
  {
    filter->samples[index] = 0;
  }
}

int32_t median_window_filter_update(MedianWindowFilter* filter, int32_t sample)
{
  if (filter == NULL)
  {
    return sample;
  }

  filter->samples[filter->next_index] = sample;
  filter->next_index = (filter->next_index + 1U) % kMedianWindowSize;

  int32_t sorted_samples[kMedianWindowSize];
  for (size_t index = 0; index < kMedianWindowSize; ++index)
  {
    sorted_samples[index] = filter->samples[index];
  }
  sort_i32(sorted_samples, kMedianWindowSize);
  return (sorted_samples[2] + sorted_samples[3]) / 2;
}

uint32_t filter_trimmed_mean_u16(uint16_t* values, size_t count, size_t trim_count)
{
  if (values == NULL || count == 0 || trim_count * 2U >= count)
  {
    return 0;
  }

  sort_u16(values, count);
  uint32_t sum = 0;
  for (size_t index = trim_count; index < count - trim_count; ++index)
  {
    sum += values[index];
  }
  return sum / (count - 2U * trim_count);
}

void low_pass_filter_init(LowPassFilter* filter, float sample_frequency_hz,
                          float cutoff_frequency_hz)
{
  if (filter == NULL)
  {
    return;
  }

  filter->output = 0.0f;
  if (sample_frequency_hz <= 0.0f || cutoff_frequency_hz <= 0.0f)
  {
    filter->input_weight = 1.0f;
    filter->history_weight = 0.0f;
    return;
  }

  const float time_constant = 1.0f / (TWO_PI * cutoff_frequency_hz);
  filter->input_weight = 1.0f / (1.0f + time_constant * sample_frequency_hz);
  filter->history_weight = 1.0f - filter->input_weight;
}

float low_pass_filter_update(LowPassFilter* filter, float input)
{
  if (filter == NULL)
  {
    return input;
  }

  filter->output = filter->input_weight * input + filter->history_weight * filter->output;
  return filter->output;
}
