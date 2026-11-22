/*
 * delay.c
 *
 *  Created on: Oct 18, 2026
 *      Author: JAC0BIAN
 */

#include "delay.h"

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../dds.h"

#define D_SLEW 0.0003f
static const float D_NOTE_BEATS[D_NOTE_COUNT] = {
	    4.0f,       // 1/1       Whole note
	    2.0f,       // 1/2       Half note
	    1.5f,       // 1/2 D     Dotted half
	    1.0f,       // 1/4       Quarter note
	    0.75f,      // 1/4 D     Dotted quarter
	    2.0f/3.0f,  // 1/4 T     Quarter triplet
	    0.5f,       // 1/8       Eighth note
	    0.375f,     // 1/8 D     Dotted eighth
		1.0f/3.0f,  // 1/8 T     Eighth triplet
	    0.25f,      // 1/16      Sixteenth note
	    0.1875f,    // 1/16 D    Dotted sixteenth
		1.0f/6.0f  // 1/16 T    Sixteenth triplet
	};

static inline float slew(float cur, float tgt)
{
	float diff = tgt - cur;
	if (diff > -1e-4f && diff < 1e-4f) return tgt;
	return cur + diff * D_SLEW;
}

void Delay_SetParams(Delay *d, float bpm, uint32_t note, uint32_t repeats, float damping)
{
	if (bpm < 40.0f)  bpm = 40.0f;
	if (bpm > 240.0f) bpm = 240.0f;
	if (note >= D_NOTE_COUNT) note = D_NOTE_COUNT - 1u;
	if (repeats < 1u)  repeats = 1u;
	if (repeats > ND)  repeats = ND;
	if (damping < 0.0f)  damping = 0.0f;
	if (damping > 0.9f) damping = 0.9f;

	const float max_d = (float)(D_BUF_SIZE - 1u);
	float base_d = (SAMPLE_RATE_HZ * 60.0f / bpm) * D_NOTE_BEATS[note];
	if (base_d > max_d) base_d = max_d;

	uint32_t fit = (uint32_t)(max_d / base_d);
	if (fit < 1u) fit = 1u;
	if (repeats > fit) repeats = fit;

	for (uint32_t i = 0; i < ND; i++) {
		float dt = base_d * (float)(i + 1u);
		if (dt > max_d) dt = max_d;
		d->voices[i].d0_t   = dt;
		d->voices[i].gain_t = (i < repeats) ? powf(damping, (float)i) : 0.0f;
	}
}

void Delay_Init(Delay * d, float *buf)
{
	d -> d_buff = buf;
	d -> idx = 0;			// reset buffer index;

	for (uint32_t i = 0; i < D_BUF_SIZE; i++) { // Initialize delay buffer with 0's
		d->d_buff[i] = 0.0f;
	};

	Delay_SetParams(d, 120.0f, 2u, ND, 0.7f);

	for (uint32_t i = 0; i < ND; i++){
		D_Voice *v	= &d->voices[i];
		v -> d0   = d->voices[i].d0_t;   // delay, multiplied for next voices
		v -> gain = d->voices[i].gain_t; // exponentially decaying amplitude for next voices
	};
}

float Delay_Process(Delay * d, float x)
{
	d->d_buff[d->idx] = x;	// save current sample to the buffer
	float sum = 0.0f;

	for (uint32_t i = 0; i < ND; i++){
		D_Voice *v = &d->voices[i];

		v->d0   = slew(v->d0,   v->d0_t);
		v->gain = slew(v->gain, v->gain_t);

		float delay = v->d0;				// delay
		uint32_t d_int = (uint32_t)delay;	// change delay to integer (will be used as an index)
		float frac = delay - (float)d_int;

		uint32_t index    = (d->idx - d_int) & D_BUF_MASK;
		uint32_t idx_prev = (index - 1) & D_BUF_MASK;

		float a = d->d_buff[index];
		float b = d->d_buff[idx_prev];
		sum += v->gain * (a + frac * (b - a));
	}
	d->idx = (d->idx + 1) & D_BUF_MASK;
	return x + sum;
}
