#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "filter.h"
#include "pid.h"

static void test_pid_delta_clamps_output(void)
{
  PidController controller;
  pid_controller_init(&controller, kPidDelta, 1.0f, 0.0f, 0.0f, -1.0f, 1.0f, -0.5f, 0.5f);

  assert(pid_controller_calculate(&controller, 0.0f, 5.0f) == 1.0f);
  assert(pid_controller_calculate(&controller, 0.0f, -5.0f) == -1.0f);

  pid_controller_reset(&controller);
  assert(controller.output == 0.0f);
  assert(controller.error_history[0] == 0.0f);
}

static void test_pid_position_clamps_integral(void)
{
  PidController controller;
  pid_controller_init(&controller, kPidPosition, 0.0f, 1.0f, 0.0f, -10.0f, 10.0f, -2.0f, 2.0f);

  for (int index = 0; index < 5; ++index)
  {
    pid_controller_calculate(&controller, 0.0f, 1.0f);
  }
  assert(controller.integral_output == 2.0f);
}

static void test_median_window_preserves_ring_samples(void)
{
  MedianWindowFilter filter;
  median_window_filter_init(&filter);
  const int32_t samples[] = {6, 1, 5, 2, 4, 3};
  int32_t output = 0;
  for (size_t index = 0; index < sizeof(samples) / sizeof(samples[0]); ++index)
  {
    output = median_window_filter_update(&filter, samples[index]);
  }
  assert(output == 3);
}

static void test_trimmed_mean_and_low_pass_edges(void)
{
  uint16_t samples[] = {100, 1, 3, 5, 7, 9};
  assert(filter_trimmed_mean_u16(samples, 6, 1) == 6U);
  assert(filter_trimmed_mean_u16(samples, 6, 3) == 0U);

  LowPassFilter filter;
  low_pass_filter_init(&filter, 0.0f, 0.0f);
  assert(low_pass_filter_update(&filter, 12.5f) == 12.5f);
}

int main(void)
{
  test_pid_delta_clamps_output();
  test_pid_position_clamps_integral();
  test_median_window_preserves_ring_samples();
  test_trimmed_mean_and_low_pass_edges();
  puts("firmware algorithm tests passed");
  return 0;
}
