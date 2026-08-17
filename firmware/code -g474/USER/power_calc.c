#include "power_calc.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "hrtim.h"

#define ADC_MAX_VALUE 4095.0f
#define ADC_REFERENCE_VOLTAGE 3.0f
#define ADC_CONVERSION_FACTOR (ADC_REFERENCE_VOLTAGE / ADC_MAX_VALUE)
#define BOARD_NUMBER 5
#define CAPACITOR_CURRENT_SHUNT_INVERSE 500.0f
#define CHASSIS_CURRENT_SHUNT_INVERSE 400.0f
#define CURRENT_BIAS 2047
#define CURRENT_GAIN (1.0f / 20.0f)
#define DUTY_LIMIT 0.96f
#define DUTY_LIMIT_DOUBLE (2.0f * DUTY_LIMIT)
#define HRTIM_PWM_PERIOD 27200U
#define INPUT_CURRENT_SHUNT_INVERSE 200.0f
#define LOW_PASS_FILTER_ENABLED 0
#define MAXIMUM_PWM_COMPARE ((uint32_t)(DUTY_LIMIT * HRTIM_PWM_PERIOD))
#define MAXIMUM_VOLTAGE_RATIO 1.32f
#define MINIMUM_PWM_COMPARE ((uint32_t)((1.0f - DUTY_LIMIT) * HRTIM_PWM_PERIOD))
#define MINIMUM_VOLTAGE_RATIO 0.05f
#define OPEN_LOOP_ENABLED 0
#define PRECALIBRATION_ENABLED 0
#define SOFT_START_TIME_MS 10U
#define VOLTAGE_GAIN 20.0f

static void electrical_channel_calibrate(ElectricalChannel* channel, double reference_1,
                                         double measurement_1, double reference_2,
                                         double measurement_2);
static void buckboost_pwm_update(PowerController* controller, float voltage_ratio);

void power_controller_prepare_debug_frame(PowerController* controller,
                                          const SuperCapComm* communication)
{
  if (controller == NULL || communication == NULL)
  {
    return;
  }

  PowerDebugFrame* frame = &controller->debug_frame;
  frame->data[0] = controller->samples.input_voltage;
  frame->data[1] = controller->samples.input_current;
  frame->data[2] = controller->samples.output_current;
  frame->data[3] = controller->samples.capacitor_voltage;
  frame->data[4] = controller->samples.capacitor_current;
  frame->data[5] = controller->samples.input_power;
  frame->data[6] = controller->control.power_setpoint + controller->debug_loop_step;
  frame->data[7] = controller->samples.converter_current;
  frame->data[8] = controller->control.converter_current_setpoint;
  frame->data[9] = controller->control.converter_power_setpoint;
  frame->data[10] = (float)controller->status.loop_mode;
  frame->data[11] = 0.0f;
  frame->data[12] = controller->debug_loop_step;
  frame->data[13] = controller->buck_duty / 1000.0f;
  frame->data[14] = controller->boost_duty / 1000.0f;
  frame->data[15] = communication->received_message.chassis_power;
  frame->data[16] = controller->control.power_buffer;
  frame->data[17] = controller->control.current_loop_ratio;
  frame->data[18] = controller->control.voltage_loop_ratio;
  frame->data[19] = (float)controller->startup_tick;
}

void power_controller_update_capacity(PowerController* controller)
{
  float capacitor_percent;

  if (controller == NULL)
  {
    return;
  }

  // 计算电容�??大电�??
  // 为防止电容电压过低影响最大电�??, 设定�??大电流的�??小�??1A
  controller->control.maximum_converter_current = fmaxf(
      (controller->samples.capacitor_voltage / (controller->samples.converter_voltage + 2.5f)) *
          (controller->control.maximum_capacitor_current - 1.0f),
      1.0f);

  //	if (controller->startup_tick <= SOFT_START_TIME_MS) {
  //		controller->control.maximum_converter_current = 3.0f;
  //	}

  // 计算电容剩余能量
  capacitor_percent =
      ((controller->samples.capacitor_voltage * controller->samples.capacitor_voltage) /
       (26.0f * 26.0f)) *
      100.0f;
  if (capacitor_percent < 1.0f)
  {
    capacitor_percent = 0.0f;
  }
  else if (capacitor_percent > 100.0f)
  {
    capacitor_percent = 100.0f;
  }
  controller->status.capacitor_percent = (uint8_t)capacitor_percent;
}

void power_controller_apply_chassis_message(PowerController* controller,
                                            const ChassisToSuperCapMessage* message)
{
  if (controller == NULL || message == NULL)
  {
    return;
  }

  uint16_t power_limit = message->power_limit;
  if (power_limit > 130U)
  {
    power_limit = 130U;
  }
  if (power_limit < 30U)
  {
    power_limit = 30U;
  }

  controller->control.power_buffer = (float)message->power_buffer;
  if (message->power_buffer >= 100U)
  {
    controller->control.target_power_setpoint = (float)power_limit + 30.0f;
  }
  else if (message->power_buffer >= 35U)
  {
    controller->control.target_power_setpoint = (float)power_limit + 15.0f;
  }
  else if (message->power_buffer <= 25U)
  {
    controller->control.target_power_setpoint = (float)power_limit - 10.0f;
  }
}

void power_controller_reset_loops(PowerController* controller)
{
  if (controller == NULL)
  {
    return;
  }

  pid_controller_reset(&controller->control.output_current_loop);
  pid_controller_reset(&controller->control.input_power_loop);
  pid_controller_reset(&controller->control.output_voltage_loop);
  controller->startup_tick = 0U;
  controller->first_sample = 0U;
}

static void electrical_channel_calibrate(ElectricalChannel* channel, double reference_1,
                                         double measurement_1, double reference_2,
                                         double measurement_2)
{
  if (channel == NULL)
  {
    return;
  }

  double a, b;
  channel->calibration_measurement_1 = measurement_1;
  channel->calibration_reference_1 = reference_1;
  channel->calibration_measurement_2 = measurement_2;
  channel->calibration_reference_2 = reference_2;
  if ((channel->calibration_measurement_2 - channel->calibration_measurement_1 == 0.0) ||
      (channel->calibration_reference_2 - channel->calibration_reference_1 == 0.0))
  {
    return;
  }

  a = (channel->calibration_reference_2 - channel->calibration_reference_1) /
      (channel->calibration_measurement_2 - channel->calibration_measurement_1);
  b = (channel->calibration_reference_1 - channel->calibration_measurement_1 * a);

  channel->ratio = a * channel->ratio;
  channel->offset = b;

  median_window_filter_init(&channel->median_filter);
}

void power_controller_init(PowerController* controller)
{
  if (controller == NULL)
  {
    return;
  }

  memset(controller, 0, sizeof(*controller));
  controller->debug_frame.tail[0] = 0x00;
  controller->debug_frame.tail[1] = 0x00;
  controller->debug_frame.tail[2] = 0x80;
  controller->debug_frame.tail[3] = 0x7F;
  dwt_clock_init(&controller->control.clock, 170U);

  controller->samples.input_voltage_channel.type = kElectricalVoltage;
  controller->samples.input_voltage_channel.ratio = ADC_CONVERSION_FACTOR * VOLTAGE_GAIN;
  controller->samples.capacitor_voltage_channel.type = kElectricalVoltage;
  controller->samples.capacitor_voltage_channel.ratio = ADC_CONVERSION_FACTOR * VOLTAGE_GAIN;
  controller->samples.capacitor_current_channel.type = kElectricalCurrent;
  controller->samples.capacitor_current_channel.ratio =
      ADC_CONVERSION_FACTOR * CURRENT_GAIN * CAPACITOR_CURRENT_SHUNT_INVERSE;
  controller->samples.input_current_channel.type = kElectricalInputCurrent;
  controller->samples.input_current_channel.ratio =
      ADC_CONVERSION_FACTOR * CURRENT_GAIN * INPUT_CURRENT_SHUNT_INVERSE;
  controller->samples.chassis_current_channel.type = kElectricalCurrent;
  controller->samples.chassis_current_channel.ratio =
      ADC_CONVERSION_FACTOR * CURRENT_GAIN * CHASSIS_CURRENT_SHUNT_INVERSE;

  // buckboost.max_power_lim = 47.0f;
  controller->control.power_setpoint = 40.0f;
  controller->control.maximum_capacitor_voltage = 26.3f;
  controller->control.maximum_capacitor_current = 30.0f;

#if PRECALIBRATION_ENABLED == 0
// real1, get1, real2, get2
#if BOARD_NUMBER == 1  // ok
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.804, 23.736, 14.916,
                               14.863);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.271, 23.368,
                               14.552, 14.509);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.085, 1.500,
                               1.600);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.190, 1.170, 1.680,
                               1.611);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.398, 1.500,
                               1.913);  // ok
#endif
#if BOARD_NUMBER == 2  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.742, 24.516, 15.000,
                               14.783);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.757, 23.458,
                               14.916, 14.711);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.35, 3.001,
                               3.35);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.02, 0.846, 1.59,
                               1.413);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.333, 3,
                               3.37);  // ok
#endif
#if BOARD_NUMBER == 3  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.845, 24.722, 14.711,
                               14.608);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.926, 23.707,
                               23.88, 23.663);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 1.0, 1.319, 1.5,
                               1.813);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 2.058, 1.802, 1.574,
                               1.319);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 1.0, 1.363, 1.5,
                               1.861);  // ok
#endif
#if BOARD_NUMBER == 4  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.64, 23.428, 14.916,
                               14.754);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.926, 23.751,
                               14.547, 14.403);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.300, 1.5,
                               1.795);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.637, 1.319, 5.173,
                               4.821);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.333, 1.5,
                               1.846);  // ok
#endif
#if BOARD_NUMBER == 5  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.885, 23.78, 14.957,
                               14.813);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.926, 23.78,
                               14.916, 14.798);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.318, 1.5,
                               1.832);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.153, 0.879, 5.365,
                               4.996);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.304, 1.5,
                               1.802);  // ok
#endif
#if BOARD_NUMBER == 6  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 24.003, 23.795, 14.588,
                               14.418);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.845, 23.472,
                               14.916, 14.637);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.355, 1.5,
                               1.868);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.153, 0.879, 5.365,
                               4.996);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.289, 1.5,
                               1.802);  // ok
#endif

#if BOARD_NUMBER == 7  // ok0728
  electrical_channel_calibrate(&controller->samples.input_voltage_channel, 23.921, 23.824, 14.67,
                               14.593);
  electrical_channel_calibrate(&controller->samples.capacitor_voltage_channel, 23.804, 23.59,
                               14.793, 14.623);
  electrical_channel_calibrate(&controller->samples.capacitor_current_channel, 0.999, 1.374, 1.5,
                               1.868);  // ok
  electrical_channel_calibrate(&controller->samples.input_current_channel, 1.153, 1.011, 5.344,
                               5.184);  // ok
  electrical_channel_calibrate(&controller->samples.chassis_current_channel, 0.999, 1.274, 1.5,
                               1.772);  // ok
#endif

#endif

  pid_controller_init(&controller->control.output_current_loop, kPidDelta, 0.7f, 0.012f, 0.0f,
                      -100.0f, 100.0f, -25.0f,
                      25.0f);  // 电流环
  pid_controller_init(&controller->control.output_voltage_loop, kPidDelta, 1.5f, 0.042f, 0.0f,
                      -100.0f, 100.0f, -30.0f,
                      30.0f);  // 电压环
  pid_controller_init(&controller->control.input_power_loop, kPidDelta, 0.25f, 0.008f, 0.0f,
                      -600.0f, 600.0f, -50.0f, 50.0f);  // 输入功率环

#if LOW_PASS_FILTER_ENABLED == 1
  low_pass_filter_init(&controller->control.input_voltage_filter, 20e3f, 2e2f);
#endif
}

CCMRAM float electrical_channel_convert(ElectricalChannel* channel)
{
  if (channel == NULL)
  {
    return 0.0f;
  }

  switch (channel->type)
  {
    case kElectricalVoltage:
      channel->filtered_raw_value =
          filter_trimmed_mean_u16(channel->raw_values, kAdcBufferLength, 1);
      channel->output = ((float)median_window_filter_update(&channel->median_filter,
                                                            channel->filtered_raw_value)) *
                            channel->ratio +
                        channel->offset;
      break;
    case kElectricalCurrent:
      channel->filtered_raw_value =
          filter_trimmed_mean_u16(channel->raw_values, kAdcBufferLength, 1);
      channel->output =
          ((float)median_window_filter_update(
              &channel->median_filter, (int32_t)channel->filtered_raw_value - CURRENT_BIAS)) *
              channel->ratio +
          channel->offset;
      break;
    case kElectricalInputCurrent:
      // channel->filtered_raw_value = middle_filter(channel->raw_values, kAdcBufferLength, 1);
      channel->filtered_raw_value = channel->raw_values[0];
      channel->output =
          ((float)median_window_filter_update(
              &channel->median_filter, (int32_t)channel->filtered_raw_value - CURRENT_BIAS)) *
              channel->ratio +
          channel->offset;
  }
  return channel->output;
}

/**
 * @brief          电容充放电控制闭环
 * @retval         无
 */
void power_controller_fast_tick(PowerController* controller, SuperCapComm* communication)
{
  if (controller == NULL || communication == NULL)
  {
    return;
  }

  dwt_clock_delta_microseconds(&controller->control.clock,
                               &controller->control.control_cycle_count);
  // ADC原始数据转换为真实数据并滤波
  electrical_channel_convert(&controller->samples.input_voltage_channel);
  electrical_channel_convert(&controller->samples.chassis_current_channel);
  electrical_channel_convert(&controller->samples.input_current_channel);
  electrical_channel_convert(&controller->samples.capacitor_current_channel);
  electrical_channel_convert(&controller->samples.capacitor_voltage_channel);

#if LOW_PASS_FILTER_ENABLED == 1
  const float input_voltage = controller->samples.input_voltage_channel.output;
  // lpf[1].Input = controller->samples.input_current_channel.output;
  // lpf[2].Input = controller->samples.chassis_current_channel.output;
  // lpf[3].Input = controller->samples.capacitor_voltage_channel.output;
  // lpf[4].Input = controller->samples.capacitor_current_channel.output;
  // for (char i = 0; i < 5; i++)
  // {
  //   low_filter_calc(&lpf[i]);
  // }
  controller->samples.input_voltage_channel.output =
      low_pass_filter_update(&controller->control.input_voltage_filter, input_voltage);
  // controller->samples.input_current_channel.output = lpf[1].Output;
  // controller->samples.chassis_current_channel.output = lpf[2].Output;
  // controller->samples.capacitor_voltage_channel.output = lpf[3].Output;
  // controller->samples.capacitor_current_channel.output = lpf[4].Output;
#endif
  if (controller->startup_tick >= SOFT_START_TIME_MS)
  {
    if (controller->first_sample == 0)
    {
      controller->samples.input_voltage =
          controller->samples.input_voltage_channel.output;  // 输入电压直接测得
      controller->previous_input_voltage = controller->samples.input_voltage_channel.output;
      controller->first_sample = 1;
    }
    else
    {
      controller->samples.input_voltage_channel.output =
          0.386f * controller->samples.input_voltage_channel.output +
          0.614f * controller->previous_input_voltage;
      controller->previous_input_voltage = controller->samples.input_voltage_channel.output;
      controller->samples.input_voltage =
          controller->samples.input_voltage_channel.output;  // 输入电压直接测得
    }
  }
  else
  {
    controller->samples.input_voltage =
        controller->samples.input_voltage_channel.output;  // 输入电压直接测得
  }

  // IN
  controller->samples.input_current =
      controller->samples.input_current_channel.output;  // 输入电流直接测得
  controller->samples.input_power =
      controller->samples.input_voltage * controller->samples.input_current;  // 计算输入功率
  // OUT
  controller->samples.output_voltage =
      controller->samples.input_voltage_channel.output;  // 输出电压与输入电压一致
  controller->samples.output_current =
      controller->samples.chassis_current_channel.output;  // 输出电流直接测得
  controller->samples.output_power =
      controller->samples.output_voltage * controller->samples.output_current;  // 计算输出功率
  // DCDC
  controller->samples.converter_voltage =
      controller->samples.input_voltage_channel.output;  // dcdc输入电压与输入电压一致
  controller->samples.converter_current =
      controller->samples.input_current -
      controller->samples.output_current;  // dcdc电流由输入电流-输出电流得到
  controller->samples.converter_power = controller->samples.converter_voltage *
                                        controller->samples.converter_current;  // 计算dcdc输入功率
  // CAP
  controller->samples.capacitor_voltage =
      controller->samples.capacitor_voltage_channel.output;  // 电容电压直接测得
  controller->samples.capacitor_current =
      controller->samples.capacitor_current_channel.output;  // 电容电流直接测得
  controller->samples.capacitor_power = controller->samples.capacitor_voltage *
                                        controller->samples.capacitor_current;  // 计算电容功率

  communication->transmit_message.measured_chassis_power = controller->samples.output_power;
  communication->transmit_message.remaining_percent = controller->status.capacitor_percent;
  communication->transmit_message.capacitor_voltage = controller->samples.capacitor_voltage;

  if (controller->samples.capacitor_voltage < 0.1f)
  {
    controller->samples.capacitor_voltage = 0.1f;
  }
  if (controller->samples.input_voltage < 0.1f)
  {
    controller->samples.input_voltage = 0.1f;
  }

#if OPEN_LOOP_ENABLED
  buckboost_pwm_update(controller, 1.0f);
#else
  // 外环功率环, 得到dcdc充放电功率
  if (controller->power_loop_divider >= 2U)
  {
    if (controller->startup_tick < SOFT_START_TIME_MS)
    {
      controller->control.target_power_setpoint = 30;
    }
    else
    {
      if (controller->control.target_power_setpoint > controller->control.power_setpoint)
        controller->control.power_setpoint = controller->control.power_setpoint + 0.05f;
      if (controller->control.target_power_setpoint < controller->control.power_setpoint)
        controller->control.power_setpoint = controller->control.power_setpoint - 0.5f;
      if (controller->control.power_setpoint > 120)
        controller->control.power_setpoint = 120;
      if (controller->control.power_setpoint < 30)
        controller->control.power_setpoint = 30;
    }
    controller->control.converter_power_setpoint = pid_controller_calculate(
        &controller->control.input_power_loop, controller->samples.input_power,
        controller->control.power_setpoint);
    //			controller->control.converter_power_setpoint=0.1f*controller->control.converter_power_setpoint+0.9f*dcdc_power;
    //			dcdc_power=controller->control.converter_power_setpoint;
    controller->power_loop_divider = 0U;
  }

  ++controller->power_loop_divider;

  controller->control.converter_current_setpoint = fmaxf(
      fminf(controller->control.converter_power_setpoint / controller->samples.converter_voltage,
            controller->control.maximum_converter_current),
      -controller->control.maximum_converter_current);

  // 判断充放电
  if (controller->control.converter_power_setpoint > 0)
  {
    // 充电
    controller->status.capacitor_mode = kCapacitorCharging;
    communication->transmit_message.power_source = kPowerSourceReferee;

    // 电压电流环并行计算
    controller->control.current_loop_ratio =
        pid_controller_calculate(&controller->control.output_current_loop,
                                 controller->samples.converter_current,
                                 controller->control.converter_current_setpoint) /
        controller->samples.converter_voltage;
    controller->control.voltage_loop_ratio =
        pid_controller_calculate(&controller->control.output_voltage_loop,
                                 controller->samples.capacitor_voltage,
                                 controller->control.maximum_capacitor_voltage) /
        controller->samples.converter_voltage;

    // 判断使用哪个环数据
    if (controller->control.voltage_loop_ratio <= controller->control.current_loop_ratio)
    {
      // 恒压
      controller->control.voltage_ratio = controller->control.voltage_loop_ratio;
      controller->status.loop_mode = kLoopConstantVoltage;
    }
    else
    {
      // 恒流
      controller->control.voltage_ratio = controller->control.current_loop_ratio;
      controller->status.loop_mode = kLoopConstantCurrent;
    }
    // 更新PWM
    buckboost_pwm_update(controller, controller->control.voltage_ratio);
  }
  else if (controller->control.converter_power_setpoint < 0)
  {
    // 放电
    controller->status.capacitor_mode = kCapacitorDischarging;
    communication->transmit_message.power_source = kPowerSourceSuperCap;
    controller->status.loop_mode = kLoopConstantCurrent;
    // 单电流环PID
    controller->control.current_loop_ratio =
        pid_controller_calculate(&controller->control.output_current_loop,
                                 controller->samples.converter_current,
                                 controller->control.converter_current_setpoint) /
        controller->samples.converter_voltage;
    controller->control.voltage_ratio = controller->control.current_loop_ratio;
    // 更新PWM
    buckboost_pwm_update(controller, controller->control.voltage_ratio);
  }
#endif

  controller->control.calculation_time_us = dwt_clock_delta_microseconds(
      &controller->control.clock, &controller->control.control_cycle_count);
}

/**
 * @brief          计算并更新buckboost的pwm
 * @param[in,out]  volt_ratio: 电压比值 (Vout/Vin)
 * @retval         无
 */
static void buckboost_pwm_update(PowerController* controller, float voltage_ratio)
{
  volatile unsigned int CompareValue;
  volatile unsigned int buck_duty;
  volatile unsigned int boost_duty;
  volatile unsigned int buck_min_duty;
  volatile unsigned int boost_min_duty;
  voltage_ratio = fminf(MAXIMUM_VOLTAGE_RATIO, voltage_ratio);
  voltage_ratio = fmaxf(MINIMUM_VOLTAGE_RATIO, voltage_ratio);

  /*
   * 升降压的PWM方案：
   * 1.由于MOS采用自举电容驱动方式，故上管不能100%占空比导通，这里我们设为95%。
   * 2.本函数的输入参数为总的占空比，需要分别算出两个半桥的占空比。
   * 3.降压工作时，BOOST的半桥的占空比是固定的为95%，通过改变BUCK半桥占空比实现稳压。
   * 3.升压或等压工作时，BUCK半桥的占空比是固定的为95%，通过改变BOOST半桥占空比实现稳压。
   */
  if (voltage_ratio >= 1.0f)
    CompareValue = HRTIM_PWM_PERIOD * (DUTY_LIMIT_DOUBLE - DUTY_LIMIT / voltage_ratio);
  else
    CompareValue = DUTY_LIMIT * voltage_ratio * HRTIM_PWM_PERIOD;

  // 计算boost半桥占空比
  if ((float)CompareValue > DUTY_LIMIT * HRTIM_PWM_PERIOD)
  {
    // BOOST半桥占空比，Dboost = D总 - Dbuck
    boost_duty = DUTY_LIMIT_DOUBLE * HRTIM_PWM_PERIOD - (float)CompareValue;
    if (controller->startup_tick < SOFT_START_TIME_MS)
      boost_min_duty =
          (controller->samples.input_voltage / (controller->samples.capacitor_voltage + 2.5f)) *
          HRTIM_PWM_PERIOD;
    else
      boost_min_duty = MINIMUM_PWM_COMPARE;
  }
  else
  {
    // BUCK模式下boost_duty给固定占空比
    boost_duty = DUTY_LIMIT * HRTIM_PWM_PERIOD;
    boost_min_duty = MINIMUM_PWM_COMPARE;
  }

  // 计算buck半桥占空比
  if ((float)CompareValue > DUTY_LIMIT * HRTIM_PWM_PERIOD)
  {
    // BOOST模式下buck_duty固定占空比
    buck_duty = DUTY_LIMIT * HRTIM_PWM_PERIOD;
    buck_min_duty = MINIMUM_PWM_COMPARE;
  }
  else
  {
    // BUCK半桥占空比
    buck_duty = CompareValue;
    if (controller->startup_tick < SOFT_START_TIME_MS)
      buck_min_duty =
          (controller->samples.capacitor_voltage / (controller->samples.input_voltage + 2.5f)) *
          HRTIM_PWM_PERIOD;
    else
      buck_min_duty = MINIMUM_PWM_COMPARE;
  }

  // 占空比限制
  if (boost_min_duty >= MAXIMUM_PWM_COMPARE)
    boost_min_duty = MAXIMUM_PWM_COMPARE;
  if (buck_min_duty >= MAXIMUM_PWM_COMPARE)
    buck_min_duty = MAXIMUM_PWM_COMPARE;
  if (boost_duty > MAXIMUM_PWM_COMPARE)
    boost_duty = MAXIMUM_PWM_COMPARE;
  if (boost_duty < boost_min_duty)
    boost_duty = boost_min_duty;
  if (buck_duty > MAXIMUM_PWM_COMPARE)
    buck_duty = MAXIMUM_PWM_COMPARE;
  if (buck_duty < buck_min_duty)
    buck_duty = buck_min_duty;

  controller->buck_duty = buck_duty;
  controller->boost_duty = boost_duty;

  // 更新比较寄存器
  HRTIM1->sMasterRegs.MCMP1R = (HRTIM1->sMasterRegs.MPER - buck_duty) / 2u;
  HRTIM1->sMasterRegs.MCMP2R = (HRTIM1->sMasterRegs.MPER + buck_duty) / 2u;
  HRTIM1->sMasterRegs.MCMP3R = (HRTIM1->sMasterRegs.MPER - boost_duty) / 2u;  //
  HRTIM1->sMasterRegs.MCMP4R = (HRTIM1->sMasterRegs.MPER + boost_duty) / 2u;
}
