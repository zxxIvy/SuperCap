#include "oled.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "i2c.h"
#include "main.h"
#include "oledfont.h"

#define OLED_COMMAND 0x00U
#define OLED_DATA 0x01U
#define OLED_WIDTH 128U
#define OLED_HEIGHT 64U
#define OLED_PAGE_COUNT 8U

static uint8_t oled_gram[OLED_WIDTH][OLED_PAGE_COUNT];

static void oled_write_byte(uint8_t control, uint8_t data)
{
  uint8_t buffer[2];
  buffer[0] = control == OLED_DATA ? 0x40U : 0x00U;
  buffer[1] = data;
  HAL_I2C_Master_Transmit(&hi2c1, OLED_I2C_ADDRESS, buffer, 2U, 100U);
}

void oled_init(void)
{
  static const uint8_t commands[] = {
      0xAEU, 0x20U, 0x02U, 0x00U, 0x10U, 0xB0U, 0xA8U, 0x3FU, 0xD3U, 0x00U,
      0x40U, 0xA1U, 0xC8U, 0xDAU, 0x12U, 0x81U, 0xFFU, 0xA4U, 0xA6U, 0xD5U,
      0xF0U, 0xD9U, 0x22U, 0xDBU, 0x20U, 0x8DU, 0x14U, 0xAFU, 0x20U, 0x00U,
  };
  size_t index;
  for (index = 0U; index < sizeof(commands); ++index)
  {
    oled_write_byte(OLED_COMMAND, commands[index]);
  }
  oled_clear();
}

void oled_display_on(void)
{
  oled_write_byte(OLED_COMMAND, 0x8DU);
  oled_write_byte(OLED_COMMAND, 0x14U);
  oled_write_byte(OLED_COMMAND, 0xAFU);
}

void oled_display_off(void)
{
  oled_write_byte(OLED_COMMAND, 0x8DU);
  oled_write_byte(OLED_COMMAND, 0x10U);
  oled_write_byte(OLED_COMMAND, 0xAEU);
}

void oled_set_position(uint8_t x, uint8_t page)
{
  oled_write_byte(OLED_COMMAND, (uint8_t)(0xB0U + page));
  oled_write_byte(OLED_COMMAND, (uint8_t)(((x & 0xF0U) >> 4U) | 0x10U));
  oled_write_byte(OLED_COMMAND, x & 0x0FU);
}

CCMRAM void oled_refresh(void)
{
  uint8_t page;
  uint8_t x;
  for (page = 0U; page < OLED_PAGE_COUNT; ++page)
  {
    oled_set_position(0U, page);
    for (x = 0U; x < OLED_WIDTH; ++x)
    {
      oled_write_byte(OLED_DATA, oled_gram[x][page]);
    }
  }
}

CCMRAM void oled_clear(void)
{
  memset(oled_gram, 0, sizeof(oled_gram));
  oled_refresh();
}

CCMRAM void oled_draw_point(uint8_t x, uint8_t y, bool enabled)
{
  uint8_t page;
  uint8_t row;
  if (x >= OLED_WIDTH || y >= OLED_HEIGHT)
  {
    return;
  }

  page = y / 8U;
  row = y % 8U;
  if (enabled)
  {
    oled_gram[x][page] |= (uint8_t)(1U << row);
  }
  else
  {
    oled_gram[x][page] &= (uint8_t) ~(1U << row);
  }
}

CCMRAM void oled_show_char(uint8_t x, uint8_t y, uint8_t character)
{
  uint8_t column;
  uint8_t row;
  uint8_t index;
  uint16_t pixels;
  if (character < ' ' || character > '~')
  {
    return;
  }

  index = character - ' ';
  for (column = 0U; column < 6U; ++column)
  {
    pixels =
        (uint16_t)((ascii_1206[index][2U * column] << 8U) + ascii_1206[index][2U * column + 1U]);
    for (row = 0U; row < 12U; ++row)
    {
      oled_draw_point((uint8_t)(x + column), (uint8_t)(y + row), (pixels & 0x8000U) != 0U);
      pixels <<= 1U;
    }
  }
}

CCMRAM void oled_show_string(uint8_t x, uint8_t y, const uint8_t* text)
{
  size_t index = 0U;
  if (text == NULL)
  {
    return;
  }

  while (text[index] != '\0')
  {
    oled_show_char(x, y, text[index]);
    x = (uint8_t)(x + 6U);
    if (x > 120U)
    {
      x = 0U;
      y = (uint8_t)(y + 12U);
    }
    ++index;
  }
}

CCMRAM void oled_printf(uint8_t x, uint8_t y, const char* format, ...)
{
  char buffer[128];
  va_list arguments;
  if (format == NULL)
  {
    return;
  }

  va_start(arguments, format);
  vsnprintf(buffer, sizeof(buffer), format, arguments);
  va_end(arguments);
  oled_show_string(x, y, (const uint8_t*)buffer);
}

void oled_show_logo(void)
{
  uint8_t page;
  uint8_t x;
  uint8_t row;
  uint8_t pixels;
  for (page = 0U; page < OLED_PAGE_COUNT; ++page)
  {
    for (x = 0U; x < OLED_WIDTH; ++x)
    {
      pixels = LOGO2_DUT0BUG[x][page];
      for (row = 0U; row < 8U; ++row)
      {
        oled_draw_point(x, (uint8_t)(page * 8U + row), (pixels & 0x80U) != 0U);
        pixels <<= 1U;
      }
    }
  }
  oled_refresh();
}
