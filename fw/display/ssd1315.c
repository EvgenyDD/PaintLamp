#include "ssd1315.h"
#include "main.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// 0.42" 0.42 Inch White OLED Display LCD Module 72X40 Serial Screen White Color I2C IIC/SPI Interface SSD1315 72*40

extern I2C_HandleTypeDef hi2c1;

#define SSD1315_ADDR (0x3C << 1)

static uint8_t buffer[1 + 128 * 8] = {0x40, 0};
static char buf_print[255];

static struct
{
	const uint8_t *font;
	uint8_t x_size;
	uint8_t y_size;
	uint8_t offset;
	uint8_t numchars;
	uint8_t inverse;
} cfont;

static uint8_t init_seq[] = {
	0x00,			  // Send commands
	0xAE,			  // Set Display ON/OFF - AE=OFF, AF=ON
	0xD5, 0xf0,		  // Set display clock divide ratio/oscillator frequency, set divide ratio
	0xA8, 40 - 1,	  // Set multiplex ratio (1 to 64) ... (height - 1)
	0xD3, 0x00,		  // Set display offset. 00 = no offset
	0x40 | 0x00,	  // Set start line address, at 0.
	0x8D, 0x14,		  // Charge Pump Setting, 14h = Enable Charge Pump
	0x20, 0x00,		  // Set Memory Addressing Mode - 00=Horizontal, 01=Vertical, 10=Page, 11=Invalid
	0xA0 | 0x00,	  // Set Segment Re-map
	0xC8 | 0x00,	  // Set COM Output Scan Direction
	0xDA, 0x12,		  // Set COM Pins Hardware Configuration - 128x32:0x02, 128x64:0x12
	0x81, 0x80,		  // Set contrast control register
	0xD9, 0x22,		  // Set pre-charge period (0x22 or 0xF1)
	0xDB, 0x20,		  // Set Vcomh Deselect Level - 0x00: 0.65 x VCC, 0x20: 0.77 x VCC (RESET), 0x30: 0.83 x VCC
	0xA4,			  // Entire Display ON (resume) - output RAM to display
	0xA6,			  // Set Normal/Inverse Display mode. A6=Normal; A7=Inverse
	0x2E,			  // Deactivate Scroll command
	0x21, 0x00, 0x7F, // Set column range
	0x22, 0x00, 0x07, // Set page range
	0xAF,			  // Set Display ON/OFF - AE=OFF, AF=ON
};

int ssd1315_init(void)
{
	int sts = 0;
	for(uint32_t i = 0; i < 2048; i++)
	{
		sts = HAL_I2C_Master_Transmit(&hi2c1, SSD1315_ADDR, init_seq, sizeof(init_seq), HAL_MAX_DELAY);
		if(!sts) return sts;
	}
	for(uint32_t i = 0; i < 5; i++)
	{
		sts = HAL_I2C_Master_Transmit(&hi2c1, SSD1315_ADDR, init_seq, sizeof(init_seq), HAL_MAX_DELAY);
	}
	return sts;
}

int ssd1315_update(void)
{
	return HAL_I2C_Master_Transmit(&hi2c1, SSD1315_ADDR, buffer, sizeof(buffer), HAL_MAX_DELAY);
}

void ssd1315_fill(uint8_t pattern)
{
	memset(buffer + 1, pattern, sizeof(buffer) - 1);
}

void ssd1315_pixel(uint8_t x, uint8_t y, bool en)
{
	if(x >= 72 || y >= 40) return;
	x = 71 - x;
	y = 39 - y;
	en ? (buffer[1 + 28 + ((y >> 3) << 7) + x] |= (1 << (y & 0x7)))
	   : (buffer[1 + 28 + ((y >> 3) << 7) + x] &= ~(1 << (y & 0x7)));
}

void ssd1315_line_h(uint16_t x, uint16_t y, uint16_t length, uint8_t is_filled)
{
	for(uint16_t i = 0; i < length; i++)
	{
		ssd1315_pixel(x + i, y, is_filled);
	}
}

void ssd1315_line_v(uint16_t x, uint16_t y, uint16_t length, uint8_t is_filled)
{
	for(uint16_t i = 0; i < length; i++)
	{
		ssd1315_pixel(x, y + i, is_filled);
	}
}

void ssd1315_set_font(const uint8_t *font)
{
	cfont.font = font;
	cfont.x_size = cfont.font[0];
	cfont.y_size = cfont.font[1];
	cfont.offset = cfont.font[2];
	cfont.numchars = cfont.font[3];
	cfont.inverse = cfont.font[4];
}

#define BitIsSet(x, y) ((x) & (1 << (y)))

void ssd1315_char(uint16_t x, uint16_t y, char s, uint8_t is_filled, uint8_t *act_width)
{
#define FONT_WIDTH cfont.x_size
#define FONT_HEIGHT cfont.y_size
	*act_width = 0;
	if(s >= cfont.offset + cfont.numchars) return;

	uint8_t scale = 1;
	uint8_t _transparent = 0;

	uint32_t temp = (uint32_t)((s - cfont.offset) * FONT_WIDTH * (FONT_HEIGHT < 8 ? 8 : FONT_HEIGHT) / 8) + 5;

	if(BitIsSet(cfont.inverse, 7))
	{ // STD FONTS
		for(int16_t j = FONT_HEIGHT * scale - 1; j > -1; j--)
		{
			for(int8_t k = 0; k < FONT_WIDTH / 8; k++)
			{
				char frame = cfont.font[temp++];
				for(uint8_t i = 0; i < 8 * scale; i++)
				{
					if(BitIsSet(frame, cfont.inverse & 0x01 ? (7 - i) : (i)))
					{
						ssd1315_pixel(x + k * 8 * scale + 8 * scale - 1 - i, y + j, is_filled);
						if(*act_width < k * 8 * scale + 8 * scale - 1 - i) *act_width = k * 8 * scale + 8 * scale - 1 - i;
					}
					else if(!_transparent)
					{
						ssd1315_pixel(x + k * 8 * scale + 8 * scale - 1 - i, y + j, !is_filled);
					}
				}
			}
			if(j % (scale) != 0) temp -= 2;
		}
	}
	else
	{
		for(uint16_t j = 0; j < FONT_WIDTH * (FONT_HEIGHT / 8 + FONT_HEIGHT % 8 ? 1 : 0) * scale; j++)
		{
			char frame = cfont.font[temp];

			for(uint8_t i = 0; i < FONT_HEIGHT * scale; i++)
			{
				if(BitIsSet(frame, cfont.inverse & 0x01 ? (7 - i / scale) : (i / scale)))
				{
					ssd1315_pixel(x + j, y + i, is_filled);
					if(*act_width < j) *act_width = j;
				}
				else if(!_transparent)
				{
					ssd1315_pixel(x + j, y + i, !is_filled);
				}
			}
			if(j % scale == (scale - 1)) temp++;
		}
	}
}

void ssd1315_print_str(uint16_t x, uint16_t y, bool monospace, const char *s)
{
	for(const char *it = s; *it; it++)
	{
		uint8_t act_width;
		ssd1315_char(x, y, *it, 1, &act_width);
		x += (monospace ? cfont.x_size : (act_width + 1)) + 1;
	}
}

void ssd1315_print_str_n(uint16_t x, uint16_t y, bool monospace, const char *s, uint32_t len)
{
	for(uint32_t i = 0; i < len; i++)
	{
		uint8_t act_width;
		ssd1315_char(x, y, s[i], 1, &act_width);
		x += (monospace ? cfont.x_size : (act_width + 1)) + 1;
	}
}

void ssd1315_print(uint16_t x, uint16_t y, bool monospace, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vsnprintf(buf_print, sizeof(buf_print) + 1, format, args);
	va_end(args);
	ssd1315_print_str(x, y, monospace, buf_print);
}
