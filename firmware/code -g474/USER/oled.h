#ifndef USER_OLED_H_
#define USER_OLED_H_

#include <stdbool.h>
#include <stdint.h>

#define OLED_I2C_ADDRESS 0x78U

void oled_init(void);
void oled_display_on(void);
void oled_display_off(void);
void oled_set_position(uint8_t x, uint8_t page);
void oled_refresh(void);
void oled_clear(void);
void oled_draw_point(uint8_t x, uint8_t y, bool enabled);
void oled_show_char(uint8_t x, uint8_t y, uint8_t character);
void oled_show_string(uint8_t x, uint8_t y, const uint8_t* text);
void oled_printf(uint8_t x, uint8_t y, const char* format, ...);
void oled_show_logo(void);

#endif  // USER_OLED_H_
