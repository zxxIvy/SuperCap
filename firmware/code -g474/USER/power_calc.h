#ifndef USER_POWER_CALC_H_
#define USER_POWER_CALC_H_

#include <stddef.h>
#include <stdint.h>

#include "bsp_dwt.h"
#include "cap_com.h"
#include "filter.h"
#include "pid.h"

enum
{
  kAdcBufferLength = 8,
};

typedef enum
{
  kElectricalVoltage = 0,
  kElectricalCurrent,
  kElectricalInputCurrent,
} ElectricalType;

typedef struct
{
  ElectricalType type;
  double calibration_reference_1;
  double calibration_measurement_1;
  double calibration_reference_2;
  double calibration_measurement_2;
  float offset;
  float ratio;
  uint16_t raw_values[kAdcBufferLength];
  uint16_t filtered_raw_value;
  MedianWindowFilter median_filter;
  float output;
} ElectricalChannel;

typedef struct
{
  ElectricalChannel capacitor_current_channel;
  ElectricalChannel capacitor_voltage_channel;
  ElectricalChannel input_current_channel;
  ElectricalChannel input_voltage_channel;
  ElectricalChannel chassis_current_channel;
  float input_voltage;
  float input_current;
  float input_power;
  float output_voltage;
  float output_current;
  float output_power;
  float converter_voltage;
  float converter_current;
  float converter_power;
  float capacitor_voltage;
  float capacitor_current;
  float capacitor_power;
} PowerSamples;

typedef struct
{
  PidController input_power_loop;
  PidController output_current_loop;
  PidController output_voltage_loop;
  LowPassFilter input_voltage_filter;
  DwtClock clock;
  uint32_t control_cycle_count;
  float calculation_time_us;
  float power_setpoint;
  float target_power_setpoint;
  float power_buffer;
  float converter_power_setpoint;
  float converter_current_setpoint;
  float maximum_converter_current;
  float maximum_capacitor_voltage;
  float maximum_capacitor_current;
  float voltage_loop_ratio;
  float current_loop_ratio;
  float voltage_ratio;
} PowerControl;

typedef enum
{
  kCapacitorCharging = 1,
  kCapacitorDischarging,
  kCapacitorCutoff,
} CapacitorMode;

typedef enum
{
  kLoopConstantVoltage = 1,
  kLoopConstantCurrent,
} ControlLoopMode;

typedef struct
{
  ControlLoopMode loop_mode;
  CapacitorMode capacitor_mode;
  uint8_t capacitor_percent;
} PowerStatus;

typedef struct
{
  float data[20];
  uint8_t tail[4];
} PowerDebugFrame;

typedef struct
{
  PowerSamples samples;
  PowerControl control;
  PowerStatus status;
  PowerDebugFrame debug_frame;
  uint16_t startup_tick;
  float previous_input_voltage;
  float buck_duty;
  float boost_duty;
  float debug_loop_step;
  uint8_t first_sample;
  uint8_t power_loop_divider;
} PowerController;

void power_controller_init(PowerController* controller);
void power_controller_fast_tick(PowerController* controller, SuperCapComm* communication);
void power_controller_update_capacity(PowerController* controller);
void power_controller_prepare_debug_frame(PowerController* controller,
                                          const SuperCapComm* communication);
void power_controller_apply_chassis_message(PowerController* controller,
                                            const ChassisToSuperCapMessage* message);
void power_controller_reset_loops(PowerController* controller);

float electrical_channel_convert(ElectricalChannel* channel);

#endif  // USER_POWER_CALC_H_
