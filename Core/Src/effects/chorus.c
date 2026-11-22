/*
 * chorus.c
 *
 *  Created on: Oct 16, 2026
 *      Author: JAC0BIAN
 */

#include "chorus.h"

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../dds.h"

#define CH_STAGGER      15.0f
#define CH_RATE_SPREAD  0.3f
#define CH_SLEW         0.0002f

static inline float slew(float cur, float tgt) {
	float diff = tgt - cur;
	if (diff > -1e-3f && diff < 1e-3f) return tgt;
	return cur + diff * CH_SLEW;
}

void Chorus_SetParams(Chorus *ch, uint32_t voices, float rate_hz, float depth_ms, float delay_ms, float mix) {
	if (voices < 1u) voices = 1u;
	if (voices > N) voices = N;
	if (rate_hz < 0.05f)  rate_hz = 0.05f;
	if (rate_hz > 10.0f)  rate_hz = 10.0f;
	if (depth_ms < 0.1f)  depth_ms = 0.1f;
	if (depth_ms > 6.0f)  depth_ms = 6.0f;
	if (delay_ms < 5.0f)  delay_ms = 5.0f;
	if (delay_ms > 30.0f) delay_ms = 30.0f;
	if (mix < 0.0f) mix = 0.0f;
	if (mix > 1.0f) mix = 1.0f;

	const float spms  = SAMPLE_RATE_HZ / 1000.0f;
	float base  = delay_ms * spms;
	float depth = depth_ms * spms;
	if (depth > base - 2.0f) depth = base - 2.0f;

	const float g = mix / sqrtf((float)voices);

	for (uint32_t i = 0; i < N; i++) {
		CH_Voice *v  = &ch->voices[i];
		v->d0_t       = base + CH_STAGGER * (float)i;
		v->lfo_gain_t = depth;
		v->gain_t     = (i < voices) ? g : 0.0f;
		v->phase_inc  = freq_to_phase_inc(rate_hz * v->rate_mul, SAMPLE_RATE_HZ);
	}
}

void Chorus_Init(Chorus * ch, const float *sine_lut) {
	ch -> sine_lut 	= sine_lut;		// pass existing sine LUT to chorus effect (sine is used for LFOs)
	ch -> idx 		= 0;			// reset buffer index;

	for (uint32_t i = 0; i < CH_BUF_SIZE; i++) { // Initialize chorus buffer with 0's
		ch->ch_buff[i] = 0.0f;
	};

	for (uint32_t i = 0; i < N; i++) {
		CH_Voice *v = &ch->voices[i];
		float freq = 2.0f + (float)rand() / (float)RAND_MAX - 1.0f; //random frequency: [1,2]Hz (LFO)
		v -> rate_mul = 1.0f + CH_RATE_SPREAD * freq;
		v -> d0 	= 600.0f + 15.0f * (float)i;   // base delay
		v -> gain 	= 0.5f;		// initially all voices have this gain
		v -> lfo_gain = 60.0f; 	// LFO modulation gain
		v -> lfo_phase = (uint32_t)(((uint64_t)i << 32) / N);
		v -> phase_inc = freq_to_phase_inc(freq, SAMPLE_RATE_HZ);		// random frequency makes each voice slightly different
	};

	Chorus_SetParams(ch, 3u, 1.5f, 1.25f, 12.5f, 0.85f);
}

float Chorus_Process(Chorus * ch, float x) {
	ch->ch_buff[ch->idx] = x;	// save current sample to the buffer
	float sum = 0.0f;

	for (uint32_t i = 0; i < N; i++){
		CH_Voice *v = &ch->voices[i];
		v->gain = slew(v->gain, v->gain_t);
		if (v->gain == 0.0f && v->gain_t == 0.0f) continue;

		v->d0       = slew(v->d0,       v->d0_t);
		v->lfo_gain = slew(v->lfo_gain, v->lfo_gain_t);

		float lfo = lut_sine_direct(ch->sine_lut, v->lfo_phase);// LFO from sine LUT
		float delay = v->d0 + v->lfo_gain * lfo;				// delay: D = A*sin(lfo_phase)
		uint32_t d_int = (uint32_t)delay;						// change delay to integer (will be used as an index)
		float frac = delay - (float)d_int;

		uint32_t index    = (ch->idx - d_int) & CH_BUF_MASK;
		uint32_t idx_prev = (index - 1) & CH_BUF_MASK;

		float a = ch->ch_buff[index];
		float b = ch->ch_buff[idx_prev];
		sum += v->gain * (a + frac * (b - a));
		v->lfo_phase += v->phase_inc; // phase update
	}
	ch->idx = (ch->idx + 1) & CH_BUF_MASK;
	return x + sum;
}


