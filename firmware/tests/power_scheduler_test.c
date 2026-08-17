#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "tim_task.h"

void power_controller_reset_loops(PowerController* controller)
{
  controller->startup_tick = 0U;
}

static void test_periodic_send_and_startup_tick(void)
{
  PowerScheduler scheduler;
  PowerController controller = {0};
  SuperCapComm communication = {0};
  controller.samples.input_voltage = 24.0f;
  communication.received_message.robot_hp = 100U;
  power_scheduler_init(&scheduler, 0U);

  PowerSchedulerActions actions = power_scheduler_tick(&scheduler, &controller, &communication, 1U);
  assert(!actions.send_can_frame);
  actions = power_scheduler_tick(&scheduler, &controller, &communication, 1U);
  assert(actions.send_can_frame);
  assert(controller.startup_tick == 1U);
}

static void test_timeout_stops_and_valid_can_restarts(void)
{
  PowerScheduler scheduler;
  PowerController controller = {0};
  SuperCapComm communication = {0};
  controller.samples.input_voltage = 24.0f;
  communication.received_message.robot_hp = 100U;
  power_scheduler_init(&scheduler, 0U);

  PowerSchedulerActions actions = {0};
  for (int index = 0; index < 6; ++index)
  {
    actions = power_scheduler_tick(&scheduler, &controller, &communication, 1001U);
  }
  assert(actions.output_action == kPowerOutputStop);
  assert(scheduler.outputs_stopped);

  power_scheduler_note_can_received(&scheduler, 1002U);
  actions = power_scheduler_tick(&scheduler, &controller, &communication, 1002U);
  assert(actions.output_action == kPowerOutputStart);
  assert(!scheduler.outputs_stopped);
}

int main(void)
{
  test_periodic_send_and_startup_tick();
  test_timeout_stops_and_valid_can_restarts();
  puts("power scheduler tests passed");
  return 0;
}
