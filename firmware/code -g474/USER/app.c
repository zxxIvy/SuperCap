#include "app.h"

#include <stddef.h>
#include <stdint.h>

#include "adc.h"
#include "cap_com.h"
#include "fdcan.h"
#include "fmac.h"
#include "fmac_filter.h"
#include "hrtim.h"
#include "iwdg.h"
#include "oled.h"
#include "opamp.h"
#include "power_calc.h"
#include "referee_system.h"
#include "tim.h"
#include "tim_task.h"
#include "usart.h"

#define SUPERCAP_CAN_RECEIVE_ID 0x111U
#define SUPERCAP_CAN_TRANSMIT_ID 0x112U

typedef struct
{
  PowerController power;
  PowerScheduler scheduler;
  RefereeSystem referee;
  SuperCapComm communication;
  uint16_t fmac_output_size;
  uint16_t referee_start_position;
  uint8_t referee_parse_divider;
  bool initialized;
} App;

static App app;

static bool start_adc_dma(ADC_HandleTypeDef* adc, uint16_t* buffer)
{
  if (HAL_ADCEx_Calibration_Start(adc, ADC_SINGLE_ENDED) != HAL_OK)
  {
    return false;
  }
  HAL_Delay(10U);
  return HAL_ADC_Start_DMA(adc, (uint32_t*)buffer, kAdcBufferLength) == HAL_OK;
}

static bool start_power_hardware(void)
{
  if (!start_adc_dma(&hadc1, app.power.samples.input_voltage_channel.raw_values))
  {
    return false;
  }

  if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) != HAL_OK)
  {
    return false;
  }
  HAL_Delay(10U);
  if (HAL_ADC_Start_DMA(&hadc2, (uint32_t*)&hfmac.Instance->WDATA, 1U) != HAL_OK)
  {
    return false;
  }

  if (!start_adc_dma(&hadc3, app.power.samples.chassis_current_channel.raw_values) ||
      !start_adc_dma(&hadc4, app.power.samples.capacitor_voltage_channel.raw_values) ||
      !start_adc_dma(&hadc5, app.power.samples.capacitor_current_channel.raw_values))
  {
    return false;
  }

  if (HAL_OPAMP_Start(&hopamp2) != HAL_OK || HAL_OPAMP_Start(&hopamp3) != HAL_OK ||
      HAL_OPAMP_Start(&hopamp5) != HAL_OK)
  {
    return false;
  }

  app.fmac_output_size = 1U;
  return fmac_filter_configure(&hfmac, (int16_t*)app.power.samples.input_current_channel.raw_values,
                               &app.fmac_output_size) == HAL_OK;
}

static bool start_user_interfaces(void)
{
  if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2) != HAL_OK ||
      HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3) != HAL_OK ||
      HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK)
  {
    return false;
  }
  TIM1->CCR2 = 0U;
  TIM1->CCR3 = 0U;
  TIM1->CCR4 = 0U;

  oled_init();
  return HAL_UART_Receive_DMA(&huart5, referee_buf, REFEREE_BUF_LEN) == HAL_OK;
}

static bool start_control_timers(void)
{
  if (HAL_HRTIM_WaveformCounterStart(
          &hhrtim1, HRTIM_TIMERID_TIMER_B | HRTIM_TIMERID_TIMER_A | HRTIM_TIMERID_MASTER) != HAL_OK)
  {
    return false;
  }
  if (HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2 |
                                                  HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2) != HAL_OK)
  {
    return false;
  }
  if (HAL_TIM_Base_Start_IT(&htim7) != HAL_OK || HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
  {
    return false;
  }
  can_filter_init();
  return true;
}

bool app_init(void)
{
  power_controller_init(&app.power);
  power_scheduler_init(&app.scheduler, HAL_GetTick());
  referee_system_init(&app.referee);
  supercap_comm_init(&app.communication, SUPERCAP_CAN_TRANSMIT_ID, SUPERCAP_CAN_RECEIVE_ID);

  if (!start_power_hardware() || !start_user_interfaces() || !start_control_timers())
  {
    return false;
  }
  app.initialized = true;
  return true;
}

void app_run_once(void)
{
  __WFI();
}

static void apply_scheduler_actions(PowerSchedulerActions actions)
{
  const uint32_t outputs =
      HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2 | HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2;
  if (actions.output_action == kPowerOutputStop)
  {
    HAL_HRTIM_WaveformOutputStop(&hhrtim1, outputs);
  }
  else if (actions.output_action == kPowerOutputStart)
  {
    HAL_HRTIM_WaveformOutputStart(&hhrtim1, outputs);
  }
}

static void send_can_frame(void)
{
  FDCAN_TxHeaderTypeDef header = {0};
  uint8_t data[8] = {0};
  header.Identifier = app.communication.transmit_id;
  header.IdType = FDCAN_STANDARD_ID;
  header.TxFrameType = FDCAN_DATA_FRAME;
  header.DataLength = FDCAN_DLC_BYTES_8;
  header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  header.BitRateSwitch = FDCAN_BRS_OFF;
  header.FDFormat = FDCAN_CLASSIC_CAN;
  header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;

  SuperCapToChassisMessage message = app.communication.transmit_message;
  if (app.power.status.capacitor_mode == kCapacitorCutoff)
  {
    message.remaining_percent = 0.0f;
  }
  supercap_comm_set_transmit_message(&app.communication, &message);
  supercap_comm_encode(&app.communication, data);
  HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &header, data);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* timer)
{
  if (!app.initialized)
  {
    return;
  }

  if (timer == &htim7)
  {
    power_controller_fast_tick(&app.power, &app.communication);
    return;
  }
  if (timer != &htim2)
  {
    return;
  }

  const PowerSchedulerActions actions =
      power_scheduler_tick(&app.scheduler, &app.power, &app.communication, HAL_GetTick());
  apply_scheduler_actions(actions);
  if (actions.send_can_frame)
  {
    send_can_frame();
  }

  power_controller_prepare_debug_frame(&app.power, &app.communication);
  HAL_UART_Transmit_DMA(&huart3, (uint8_t*)&app.power.debug_frame, sizeof(app.power.debug_frame));
  power_controller_update_capacity(&app.power);
  ++app.referee_parse_divider;
  if (app.referee_parse_divider >= 20U)
  {
    app.referee_parse_divider = 0U;
    referee_system_parse_next(&app.referee);
  }
}

void app_on_referee_uart_idle(void)
{
  if (!app.initialized || !__HAL_UART_GET_FLAG(&huart5, UART_FLAG_IDLE))
  {
    return;
  }

  __HAL_UART_CLEAR_IDLEFLAG(&huart5);
  const uint16_t end_position = REFEREE_BUF_LEN - (uint16_t)__HAL_DMA_GET_COUNTER(&hdma_uart5_rx);
  referee_system_push_dma_span(&app.referee, referee_buf, REFEREE_BUF_LEN,
                               app.referee_start_position, end_position);
  app.referee_start_position = end_position;
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* fdcan, uint32_t interrupts)
{
  if (!app.initialized || fdcan != &hfdcan2 || (interrupts & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U)
  {
    return;
  }

  while (HAL_FDCAN_GetRxFifoFillLevel(fdcan, FDCAN_RX_FIFO0) > 0U)
  {
    FDCAN_RxHeaderTypeDef header;
    uint8_t data[8];
    if (HAL_FDCAN_GetRxMessage(fdcan, FDCAN_RX_FIFO0, &header, data) != HAL_OK)
    {
      break;
    }
    if (supercap_comm_decode(&app.communication, data, header.Identifier))
    {
      power_controller_apply_chassis_message(&app.power, &app.communication.received_message);
      power_scheduler_note_can_received(&app.scheduler, HAL_GetTick());
      HAL_IWDG_Refresh(&hiwdg);
    }
  }

  HAL_FDCAN_ActivateNotification(&hfdcan2, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0U);
  HAL_FDCAN_ActivateNotification(&hfdcan2, FDCAN_IT_BUS_OFF, 0U);
}
