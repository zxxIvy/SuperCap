#include "tim_task.h"

#include <stddef.h>
#include <string.h>

#define CAN_TIMEOUT_MS 1000U
#define CAN_TIMEOUT_SAMPLE_LIMIT 5U
#define MINIMUM_INPUT_VOLTAGE 16.0f
#define STARTUP_TICK_LIMIT 200U

void power_scheduler_init(PowerScheduler* scheduler, uint32_t current_tick_ms)
{
  if (scheduler == NULL)
  {
    return;
  }

  memset(scheduler, 0, sizeof(*scheduler));
  scheduler->last_can_tick_ms = current_tick_ms;
}

void power_scheduler_note_can_received(PowerScheduler* scheduler, uint32_t current_tick_ms)
{
  if (scheduler == NULL)
  {
    return;
  }

  scheduler->last_can_tick_ms = current_tick_ms;
  scheduler->can_timeout_samples = 0U;
}

PowerSchedulerActions power_scheduler_tick(PowerScheduler* scheduler, PowerController* controller,
                                           const SuperCapComm* communication,
                                           uint32_t current_tick_ms)
{
  PowerSchedulerActions actions;
  actions.output_action = kPowerOutputUnchanged;
  actions.send_can_frame = false;
  if (scheduler == NULL || controller == NULL || communication == NULL)
  {
    return actions;
  }

  if (current_tick_ms - scheduler->last_can_tick_ms > CAN_TIMEOUT_MS)
  {
    if (scheduler->can_timeout_samples < UINT8_MAX)
    {
      ++scheduler->can_timeout_samples;
    }
  }
  else
  {
    scheduler->can_timeout_samples = 0U;
  }

  const bool can_timed_out = scheduler->can_timeout_samples > CAN_TIMEOUT_SAMPLE_LIMIT;
  const bool should_stop = communication->received_message.robot_hp == 0U || can_timed_out ||
                           controller->samples.input_voltage < MINIMUM_INPUT_VOLTAGE;
  if (should_stop && !scheduler->outputs_stopped)
  {
    scheduler->outputs_stopped = true;
    actions.output_action = kPowerOutputStop;
    power_controller_reset_loops(controller);
  }
  else if (!should_stop && scheduler->outputs_stopped)
  {
    scheduler->outputs_stopped = false;
    actions.output_action = kPowerOutputStart;
  }

  ++scheduler->one_millisecond_divider;
  if (scheduler->one_millisecond_divider >= 2U)
  {
    scheduler->one_millisecond_divider = 0U;
    if (controller->startup_tick < STARTUP_TICK_LIMIT)
    {
      ++controller->startup_tick;
    }
    actions.send_can_frame = true;
  }

  return actions;
}
