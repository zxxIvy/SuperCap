#include "pid.h"

#include <stddef.h>

static float clamp(float value, float minimum, float maximum)
{
  if (value < minimum)
  {
    return minimum;
  }
  if (value > maximum)
  {
    return maximum;
  }
  return value;
}

void pid_controller_init(PidController* controller, PidMode mode, float kp, float ki, float kd,
                         float min_output, float max_output, float min_integral, float max_integral)
{
  if (controller == NULL)
  {
    return;
  }

  controller->mode = mode;
  controller->kp = kp;
  controller->ki = ki;
  controller->kd = kd;
  controller->min_output = min_output;
  controller->max_output = max_output;
  controller->min_integral = min_integral;
  controller->max_integral = max_integral;
  pid_controller_reset(controller);
}

float pid_controller_calculate(PidController* controller, float feedback, float setpoint)
{
  if (controller == NULL)
  {
    return 0.0f;
  }

  controller->error_history[2] = controller->error_history[1];
  controller->error_history[1] = controller->error_history[0];
  controller->setpoint = setpoint;
  controller->feedback = feedback;
  controller->error_history[0] = setpoint - feedback;

  controller->derivative_history[2] = controller->derivative_history[1];
  controller->derivative_history[1] = controller->derivative_history[0];

  if (controller->mode == kPidPosition)
  {
    controller->proportional_output = controller->kp * controller->error_history[0];
    controller->integral_output += controller->ki * controller->error_history[0];
    controller->integral_output =
        clamp(controller->integral_output, controller->min_integral, controller->max_integral);
    controller->derivative_history[0] = controller->error_history[0] - controller->error_history[1];
    controller->derivative_output = controller->kd * controller->derivative_history[0];
    controller->output = controller->proportional_output + controller->integral_output +
                         controller->derivative_output;
  }
  else if (controller->mode == kPidDelta)
  {
    controller->proportional_output =
        controller->kp * (controller->error_history[0] - controller->error_history[1]);
    controller->integral_output = controller->ki * controller->error_history[0];
    controller->derivative_history[0] = controller->error_history[0] -
                                        2.0f * controller->error_history[1] +
                                        controller->error_history[2];
    controller->derivative_output = controller->kd * controller->derivative_history[0];
    controller->output += controller->proportional_output + controller->integral_output +
                          controller->derivative_output;
  }

  controller->output = clamp(controller->output, controller->min_output, controller->max_output);
  return controller->output;
}

void pid_controller_reset(PidController* controller)
{
  if (controller == NULL)
  {
    return;
  }

  controller->setpoint = 0.0f;
  controller->feedback = 0.0f;
  controller->output = 0.0f;
  controller->proportional_output = 0.0f;
  controller->integral_output = 0.0f;
  controller->derivative_output = 0.0f;
  for (uint8_t index = 0; index < 3; ++index)
  {
    controller->derivative_history[index] = 0.0f;
    controller->error_history[index] = 0.0f;
  }
}
