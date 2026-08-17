#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "cap_com.h"

static void test_decode_checks_identifier_and_fields(void)
{
  SuperCapComm communication;
  supercap_comm_init(&communication, 0x112U, 0x111U);
  const uint8_t data[8] = {0x00, 0x23, 0x00, 0x78, 0x01, 0xF4, 0x04, 0xD2};

  assert(!supercap_comm_decode(&communication, data, 0x110U));
  assert(supercap_comm_decode(&communication, data, 0x111U));
  assert(communication.received_message.power_buffer == 35U);
  assert(communication.received_message.power_limit == 120U);
  assert(communication.received_message.robot_hp == 500U);
  assert(communication.received_message.chassis_power > 12.339f);
  assert(communication.received_message.chassis_power < 12.341f);
}

static void test_encode_initializes_all_bytes(void)
{
  SuperCapComm communication;
  supercap_comm_init(&communication, 0x112U, 0x111U);
  communication.transmit_message.remaining_percent = 73.25f;
  communication.transmit_message.measured_chassis_power = 42.5f;
  communication.transmit_message.power_source = kPowerSourceSuperCap;
  communication.transmit_message.capacitor_voltage = 24.0f;

  uint8_t data[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  supercap_comm_encode(&communication, data);
  assert(data[0] == 0x1CU && data[1] == 0x9DU);
  assert(data[2] == (uint8_t)kPowerSourceSuperCap);
  assert(data[3] == 0x10U && data[4] == 0x9AU);
  assert(data[5] == 0x09U && data[6] == 0x60U);
  assert(data[7] == 0U);
}

int main(void)
{
  test_decode_checks_identifier_and_fields();
  test_encode_initializes_all_bytes();
  puts("supercap communication tests passed");
  return 0;
}
