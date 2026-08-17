#ifndef USER_TIM_TASK_H_
#define USER_TIM_TASK_H_

#include <stdbool.h>
#include <stdint.h>

#include "cap_com.h"
#include "power_calc.h"

typedef enum
{
  kPowerOutputUnchanged = 0,
  kPowerOutputStop,
  kPowerOutputStart,
} PowerOutputAction;

typedef struct
{
  PowerOutputAction output_action;
  bool send_can_frame;
} PowerSchedulerActions;

typedef struct
{
  uint32_t last_can_tick_ms;
  uint8_t can_timeout_samples;
  uint8_t one_millisecond_divider;
  bool outputs_stopped;
} PowerScheduler;

void power_scheduler_init(PowerScheduler* scheduler, uint32_t current_tick_ms);
void power_scheduler_note_can_received(PowerScheduler* scheduler, uint32_t current_tick_ms);
PowerSchedulerActions power_scheduler_tick(PowerScheduler* scheduler, PowerController* controller,
                                           const SuperCapComm* communication,
                                           uint32_t current_tick_ms);

#endif  // USER_TIM_TASK_H_
