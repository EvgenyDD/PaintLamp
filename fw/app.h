#ifndef APP_H__
#define APP_H__

#include <stdint.h>

#define NTC_COEF 3380.0f
// NTC -> lo side
#define NTC_RES_LO_SIDE(adc_val) ((adc_val * 10000.0f) / (4095 - adc_val))
#define NTC_TEMP_LO_SIDE(adc_raw, coef) (1.0f / ((logf_fast(NTC_RES_LO_SIDE(adc_raw) / 10000.0f) / coef) + (1.0 / 298.15f)) - 273.15f)
static inline int __float_as_int(float in)
{
	union fi
	{
		int i;
		float f;
	} conv;
	conv.f = in;
	return conv.i;
}

static inline float __int_as_float(int in)
{
	union fi
	{
		int i;
		float f;
	} conv;
	conv.i = in;
	return conv.f;
}

static inline float logf_fast(float a)
{
	float m, r, s, t, i, f;
	int32_t e;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"
	e = (__float_as_int(a) - 0x3f2aaaab) & 0xff800000;
#pragma GCC diagnostic pop
	m = __int_as_float(__float_as_int(a) - e);
	i = (float)e * 1.19209290e-7f; // 0x1.0p-23
	/* m in [2/3, 4/3] */
	f = m - 1.0f;
	s = f * f;
	/* Compute log1p(f) for f in [-1/3, 1/3] */
	r = (0.230836749f * f - 0.279208571f); // 0x1.d8c0f0p-3, -0x1.1de8dap-2
	t = (0.331826031f * f - 0.498910338f); // 0x1.53ca34p-2, -0x1.fee25ap-2
	r = (r * s + t);
	r = (r * s + f);
	r = (i * 0.693147182f + r); // 0x1.62e430p-1 // log(2)
	return r;
}

void init(void);
void loop(void);

#endif // APP_H__