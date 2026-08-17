#ifndef USER_CAP_COM_H_
#define USER_CAP_COM_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
  kPowerSourceSuperCap,
  kPowerSourceReferee,
} PowerSource;

typedef struct
{
  uint16_t power_buffer;
  uint16_t power_limit;
  uint16_t robot_hp;
  float chassis_power;
} ChassisToSuperCapMessage;

typedef struct
{
  float remaining_percent;
  float measured_chassis_power;
  PowerSource power_source;
  float capacitor_voltage;
} SuperCapToChassisMessage;

typedef struct
{
  uint32_t transmit_id;
  uint32_t receive_id;
  ChassisToSuperCapMessage received_message;
  SuperCapToChassisMessage transmit_message;
} SuperCapComm;

void supercap_comm_init(SuperCapComm* communication, uint32_t transmit_id, uint32_t receive_id);
bool supercap_comm_decode(SuperCapComm* communication, const uint8_t data[8], uint32_t message_id);
void supercap_comm_encode(const SuperCapComm* communication, uint8_t data[8]);
void supercap_comm_set_transmit_message(SuperCapComm* communication,
                                        const SuperCapToChassisMessage* message);
const ChassisToSuperCapMessage* supercap_comm_received_message(const SuperCapComm* communication);

#endif  // USER_CAP_COM_H_
