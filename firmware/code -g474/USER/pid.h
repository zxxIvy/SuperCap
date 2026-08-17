#ifndef USER_PID_H_
#define USER_PID_H_

#include <stdint.h>

typedef enum
{
  kPidPosition = 0,
  kPidDelta,
} PidMode;

typedef struct
{
  PidMode mode;
  float kp;
  float ki;
  float kd;
  float max_output;
  float min_output;
  float max_integral;
  float min_integral;
  float setpoint;
  float feedback;
  float output;
  float proportional_output;
  float integral_output;
  float derivative_output;
  float derivative_history[3];
  float error_history[3];
} PidController;

void pid_controller_init(PidController* controller, PidMode mode, float kp, float ki, float kd,
                         float min_output, float max_output, float min_integral,
                         float max_integral);
float pid_controller_calculate(PidController* controller, float feedback, float setpoint);
void pid_controller_reset(PidController* controller);

#endif  // USER_PID_H_
