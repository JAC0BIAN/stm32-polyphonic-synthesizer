/*
 * flanger.c
 *
 *  Created on: Oct 18, 2026
 *      Author: JAC0BIAN
 */

#include "flanger.h"

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../dds.h"

#define F_SLEW 0.0003f

static inline float slew(float cur, float tgt) {
	float diff = tgt - cur;
	if (diff > -1e-4f && diff < 1e-4f) return tgt;
	return cur + diff * F_SLEW;
}

void Flanger_SetParams(Flanger *f, float rate_hz, float depth_ms, float delay_ms, float feedback, float mix) {
	if (rate_hz < 0.05f)   rate_hz = 0.05f;
	if (rate_hz > 5.0f)    rate_hz = 5.0f;
	if (depth_ms < 0.1f)   depth_ms = 0.1f;
	if (depth_ms > 10.0f)  depth_ms = 10.0f;
	if (delay_ms < 0.2f)   delay_ms = 0.2f;
	if (delay_ms > 10.0f)  delay_ms = 10.0f;
	if (feedback < -0.9f)  feedback = -0.9f;
	if (feedback > 0.9f)   feedback = 0.9f;
	if (mix < 0.0f) mix = 0.0f;
	if (mix > 1.0f) mix = 1.0f;

	const float spms = SAMPLE_RATE_HZ / 1000.0f;
	F_Voice *v = &f->voice;

	v->d0_t       = delay_ms * spms;
	v->lfo_gain_t = 0.5f * depth_ms * spms;
	v->gain_t     = mix;
	v->phase_inc  = freq_to_phase_inc(rate_hz, SAMPLE_RATE_HZ); // random frequency makes each voice slightly different
	f->beta_t     = feedback;
}

void Flanger_Init(Flanger * f, const float *sine_lut) {
	f -> sine_lut 	= sine_lut;		// pass existing sine LUT to flanger effect (sine is used for LFOs)
	f -> idx 		= 0;			// reset buffer index;
	f -> beta 		= 0.6f;

	for (uint32_t i = 0; i < F_BUF_SIZE; i++) { // Initialize flanger buffer with 0's
		f->f_buff[i] = 0.0f;
	};

	F_Voice * v = &f -> voice;
	v -> lfo_phase 	= 0x40000000u;

	Flanger_SetParams(f, 0.3f, 10.0f, 0.4f, 0.42f, 0.7f);

	v -> d0        = v->d0_t;
	v -> lfo_gain  = v->lfo_gain_t;
	v -> gain      = v->gain_t;
	f -> beta      = f->beta_t;
}

float Flanger_Process(Flanger * f, float x) {
	F_Voice * v = &f -> voice;

	v->d0       = slew(v->d0,       v->d0_t);
	v->lfo_gain = slew(v->lfo_gain, v->lfo_gain_t);
	v->gain     = slew(v->gain,     v->gain_t);
	f->beta     = slew(f->beta,     f->beta_t);

	float lfo = lut_sine_direct(f->sine_lut, v->lfo_phase); // LFO from sine LUT
	float delay = v->d0 + v->lfo_gain * (1.0f - lfo);		// delay: D = dmin + A*(1-cos(lfo_phase))
	if (delay < 2.0f) delay = 2.0f;
	uint32_t d_int = (uint32_t)delay;						// change delay to integer (will be used as an index)
	float frac = delay - (float)d_int;

	uint32_t index    = (f->idx - d_int) & F_BUF_MASK;
	uint32_t idx_prev = (index - 1) & F_BUF_MASK;

	float a = f->f_buff[index];
	float b = f->f_buff[idx_prev];
	float delayed = a + frac * (b - a);
	float sum = v->gain * delayed;
	f->f_buff[f->idx] = x + f->beta * sum;
	float y = x + sum;

	v->lfo_phase += v->phase_inc; // phase update

	f->idx = (f->idx + 1) & F_BUF_MASK;

	return y;
}





