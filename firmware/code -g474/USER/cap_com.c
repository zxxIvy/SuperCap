#include "cap_com.h"

#include <stddef.h>

static uint16_t encode_fixed_point(float value)
{
  if (value <= 0.0f)
  {
    return 0U;
  }
  if (value >= 655.35f)
  {
    return UINT16_MAX;
  }
  return (uint16_t)(value * 100.0f);
}

void supercap_comm_init(SuperCapComm* communication, uint32_t transmit_id, uint32_t receive_id)
{
  if (communication == NULL)
  {
    return;
  }

  *communication = (SuperCapComm){0};
  communication->transmit_id = transmit_id;
  communication->receive_id = receive_id;
  communication->transmit_message.power_source = kPowerSourceReferee;
}

bool supercap_comm_decode(SuperCapComm* communication, const uint8_t data[8], uint32_t message_id)
{
  if (communication == NULL || data == NULL || message_id != communication->receive_id)
  {
    return false;
  }

  communication->received_message.power_buffer = (uint16_t)((uint16_t)data[0] << 8U) | data[1];
  communication->received_message.power_limit = (uint16_t)((uint16_t)data[2] << 8U) | data[3];
  communication->received_message.robot_hp = (uint16_t)((uint16_t)data[4] << 8U) | data[5];
  const uint16_t chassis_power = (uint16_t)((uint16_t)data[6] << 8U) | data[7];
  communication->received_message.chassis_power = (float)chassis_power / 100.0f;
  return true;
}

void supercap_comm_encode(const SuperCapComm* communication, uint8_t data[8])
{
  if (communication == NULL || data == NULL)
  {
    return;
  }

  const uint16_t remaining_percent =
      encode_fixed_point(communication->transmit_message.remaining_percent);
  const uint16_t measured_power =
      encode_fixed_point(communication->transmit_message.measured_chassis_power);
  const uint16_t capacitor_voltage =
      encode_fixed_point(communication->transmit_message.capacitor_voltage);

  data[0] = (uint8_t)(remaining_percent >> 8U);
  data[1] = (uint8_t)remaining_percent;
  data[2] = (uint8_t)communication->transmit_message.power_source;
  data[3] = (uint8_t)(measured_power >> 8U);
  data[4] = (uint8_t)measured_power;
  data[5] = (uint8_t)(capacitor_voltage >> 8U);
  data[6] = (uint8_t)capacitor_voltage;
  data[7] = 0U;
}

void supercap_comm_set_transmit_message(SuperCapComm* communication,
                                        const SuperCapToChassisMessage* message)
{
  if (communication == NULL || message == NULL)
  {
    return;
  }
  communication->transmit_message = *message;
}

const ChassisToSuperCapMessage* supercap_comm_received_message(const SuperCapComm* communication)
{
  return communication == NULL ? NULL : &communication->received_message;
}
