#include "referee_system.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void build_game_result_frame(uint8_t frame[10], uint8_t sequence, uint8_t winner)
{
  frame[0] = 0xA5U;
  frame[1] = 1U;
  frame[2] = 0U;
  frame[3] = sequence;
  frame[4] = 0U;
  frame[5] = 0x02U;
  frame[6] = 0x00U;
  frame[7] = winner;
  frame[8] = 0U;
  frame[9] = 0U;
  referee_crc8_append(frame, 5U);
  referee_crc16_append(frame, 10U);
}

static void test_crc_round_trip(void)
{
  uint8_t data[6] = {1U, 2U, 3U, 4U, 0U, 0U};
  referee_crc16_append(data, sizeof(data));
  assert(referee_crc16_verify(data, sizeof(data)));
  data[2] ^= 0x01U;
  assert(!referee_crc16_verify(data, sizeof(data)));
}

static void test_fifo_and_parser(void)
{
  RefereeSystem system;
  referee_system_init(&system);
  uint8_t dma_buffer[32] = {0};
  build_game_result_frame(dma_buffer, 1U, 2U);

  referee_system_push_dma_span(&system, dma_buffer, sizeof(dma_buffer), 0U, 10U);
  assert(system.fifo_count == 1U);
  referee_system_parse_next(&system);
  assert(system.fifo_count == 0U);
  assert(system.status.game_result.recv_cnt == 1U);
  assert(system.status.game_result.winner == 2U);
}

static void test_fifo_full_counts_dropped_segment(void)
{
  RefereeSystem system;
  referee_system_init(&system);
  const uint8_t data[2] = {1U, 2U};
  for (size_t index = 0; index < REFEREE_FIFO_BUF_NUM; ++index)
  {
    referee_system_push_dma_span(&system, data, sizeof(data), 0U, 1U);
  }
  referee_system_push_dma_span(&system, data, sizeof(data), 0U, 1U);
  assert(system.fifo_count == REFEREE_FIFO_BUF_NUM);
  assert(system.dropped_segments == 1U);
}

int main(void)
{
  test_crc_round_trip();
  test_fifo_and_parser();
  test_fifo_full_counts_dropped_segment();
  puts("referee system tests passed");
  return 0;
}
