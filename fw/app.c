#include "app.h"
#include "debounce.h"
#include "main.h"
#include "ssd1315.h"

extern TIM_HandleTypeDef htim1;
extern ADC_HandleTypeDef hadc1;

static uint32_t sel_light = 3;
static uint32_t light_pwr = 5;

static debounce_t btn[3]; // SEL, -, +

static const uint8_t gamma8[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2,
	2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5,
	5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10,
	10, 10, 11, 11, 11, 12, 12, 13, 13, 13, 14, 14, 15, 15, 16, 16,
	17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 24, 24, 25,
	25, 26, 27, 27, 28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 35, 36,
	37, 38, 39, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 50,
	51, 52, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68,
	69, 70, 72, 73, 74, 75, 77, 78, 79, 81, 82, 83, 85, 86, 87, 89,
	90, 92, 93, 95, 96, 98, 99, 101, 102, 104, 105, 107, 109, 110, 112, 114,
	115, 117, 119, 120, 122, 124, 126, 127, 129, 131, 133, 135, 137, 138, 140, 142,
	144, 146, 148, 150, 152, 154, 156, 158, 160, 162, 164, 167, 169, 171, 173, 175,
	177, 180, 182, 184, 186, 189, 191, 193, 196, 198, 200, 203, 205, 208, 210, 213,
	215, 218, 220, 223, 225, 228, 231, 233, 236, 239, 241, 244, 247, 249, 252, 255};

static void upd_light_pwr(void)
{
	uint32_t s = 128 + light_pwr * 128 / 5;
	if(s > 255) s = 255;
	TIM1->CCR1 = (sel_light & 2) ? gamma8[s] : 0; // right (from the USB-C side)
	TIM1->CCR4 = (sel_light & 1) ? gamma8[s] : 0; // left (from the USB-C side)
}

void init(void)
{
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);

	upd_light_pwr();

	for(uint32_t i = 0; i < 3; i++)
		debounce_init(&btn[i], 3000);

	ssd1315_init();
	ssd1315_update();

	HAL_Delay(100);

	HAL_ADCEx_Calibration_Start(&hadc1);
}

void loop(void)
{
	static uint32_t tick_ms_prev = 0;
	uint32_t diff_ms = (HAL_GetTick() - tick_ms_prev);
	if(diff_ms > 0x7FFFFFFF) diff_ms = 0xFFFFFFFF - tick_ms_prev + HAL_GetTick();
	tick_ms_prev = HAL_GetTick();

	debounce_update(&btn[0], !(GPIOA->IDR & (1 << 6)), diff_ms);
	debounce_update(&btn[1], !(GPIOA->IDR & (1 << 5)), diff_ms);
	debounce_update(&btn[2], !(GPIOA->IDR & (1 << 4)), diff_ms);

	static uint32_t upd_display = 0;
	upd_display += diff_ms;
	if(upd_display >= 200)
	{
		upd_display = 0;
		ssd1315_fill(0);

		// frame around the screen
		ssd1315_line_h(0, 0, 72, 1);
		ssd1315_line_h(0, 39, 72, 1);
		ssd1315_line_v(0, 0, 40, 1);
		ssd1315_line_v(71, 0, 40, 1);

		HAL_ADC_Start(&hadc1);
		HAL_ADC_PollForConversion(&hadc1, 10);
		HAL_ADC_GetValue(&hadc1);

		ADC_ChannelConfTypeDef adc_cfg = {0};
		adc_cfg.Rank = ADC_REGULAR_RANK_1;
		adc_cfg.SamplingTime = ADC_SAMPLETIME_39CYCLES_5;
		adc_cfg.Channel = ADC_CHANNEL_0;
		HAL_ADC_ConfigChannel(&hadc1, &adc_cfg);
		HAL_ADC_Start(&hadc1);
		HAL_ADC_PollForConversion(&hadc1, 10);
		uint32_t t_100mC = NTC_TEMP_LO_SIDE(HAL_ADC_GetValue(&hadc1), NTC_COEF) * 10.0;

		adc_cfg.Channel = ADC_CHANNEL_1;
		HAL_ADC_ConfigChannel(&hadc1, &adc_cfg);
		HAL_ADC_Start(&hadc1);
		HAL_ADC_PollForConversion(&hadc1, 10);
		uint32_t vbat_100mv = HAL_ADC_GetValue(&hadc1) * 176 / 1365;

		ssd1315_set_font(font5x8);
		ssd1315_print(3, 2, true, "%ld.%ldC", t_100mC / 10, t_100mC % 10);
		ssd1315_print(38, 2, true, "%ld.%ldV", vbat_100mv / 10, vbat_100mv % 10);

		ssd1315_set_font(font16x24);
		ssd1315_print(5, 10, true, "%ld", (sel_light & 1) ? light_pwr : 0);
		ssd1315_print(38, 10, true, "%ld", (sel_light & 2) ? light_pwr : 0);

		for(uint32_t s = 1, xoff = 0; s <= 2; s++) // draw BARs
		{
			if(sel_light & s)
			{
				for(uint32_t k = 0, off = 14; k < 5; k++)
				{
					for(uint32_t x = 0; x < 5 + k * 2; x++)
					{
						for(uint32_t y = 0; y < 3; y++)
						{
							if(y == 1 && x > 0 && x < 5 + k * 2 - 1)
								ssd1315_pixel(21 + xoff + x + 5 - k, off + y, light_pwr > k); // BAR fill
							else
								ssd1315_pixel(21 + xoff + x + 5 - k, off + y, 1); // BAR frame
						}
					}
					off += 4;
				}
			}
			xoff += 38 - 5;
		}

		ssd1315_update();
	}

	if(btn[0].state == BTN_PRESS_SHOT) // SEL
	{
		sel_light++;
		if(sel_light > 3) sel_light = 1;
		upd_light_pwr();
		upd_display = 1000;
	}
	if(btn[1].state == BTN_PRESS_SHOT) // -
	{
		light_pwr--;
		if(light_pwr > 5 || light_pwr < 1) light_pwr = 1;
		upd_light_pwr();
		upd_display = 1000;
	}
	if(btn[2].state == BTN_PRESS_SHOT) // +
	{
		light_pwr++;
		if(light_pwr > 5) light_pwr = 5;
		upd_light_pwr();
		upd_display = 1000;
	}
}