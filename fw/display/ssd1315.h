#ifndef SSD1315_H__
#define SSD1315_H__

#include <stdbool.h>
#include <stdint.h>

int ssd1315_init(void);
int ssd1315_update(void);

void ssd1315_fill(uint8_t pattern);
void ssd1315_pixel(uint8_t x, uint8_t y, bool en);

void ssd1315_line_h(uint16_t x, uint16_t y, uint16_t length, uint8_t is_filled);
void ssd1315_line_v(uint16_t x, uint16_t y, uint16_t length, uint8_t is_filled);

void ssd1315_set_font(const uint8_t *font);
void ssd1315_char(uint16_t x, uint16_t y, char s, uint8_t is_filled, uint8_t *act_width);
void ssd1315_print_str(uint16_t x, uint16_t y, bool monospace, const char *s);
void ssd1315_print_str_n(uint16_t x, uint16_t y, bool monospace, const char *s, uint32_t len);
void ssd1315_print(uint16_t x, uint16_t y, bool monospace, const char *format, ...) __attribute__((format(printf, 4, 5)));

extern const unsigned char font3x5[];
extern const unsigned char font5x8[];
extern const unsigned char font16x24[];
extern const unsigned char fontSTD_swiss721_outline[];
extern const unsigned char font8x12[];
extern const unsigned char font16x16[];
extern const unsigned char font8x16[];

#endif // SSD1315_H__