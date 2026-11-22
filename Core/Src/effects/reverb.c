/*
 * reverb.c
 *
 *  Created on: Oct 22, 2026
 *      Author: JAC0BIAN
 */

#include "reverb.h"

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../dds.h"

void Reverb_Init(Reverb * r)
{
	Allpass_Init(&r->ap[0], 400u, 0.65f);
	Allpass_Init(&r->ap[1], 113u, 0.65f);
	r -> beta = 1.0f / (float)NR;

	for (uint32_t k = 0; k < NR; k++) {
		R_Voice	* v = &r -> voices[k];
		v -> idx = 0;								// reset buffer index;
		for (uint32_t i = 0; i < R_BUF_SIZE; i++) { // Initialize reverb buffer with 0's
			v->r_buff[i] = 0.0f;
		};
	};

	r -> voices[0].d0 	= 1559;
	r -> voices[1].d0 	= 1867;
	r -> voices[2].d0 	= 2053;
	r -> voices[3].d0 	= 2251;
	r -> voices[4].d0 	= 2399;
	r -> voices[5].d0 	= 3513;

	r->ap[0].delay = 400;
	r->ap[0].gain  = 0.65f;
	r->ap[0].idx   = 0;
	r->ap[1].delay = 113;
	r->ap[1].gain  = 0.65f;
	r->ap[1].idx   = 0;

	for (uint32_t k = 0; k < 2u; k++) {
	    for (uint32_t i = 0; i < AP_BUF_SIZE; i++) {
	        r->ap[k].buf[i] = 0.0f;
	    };
	};

	Reverb_SetParams(r, 2.0f, 15000.0f, 0.3f);
}

float Reverb_Process(Reverb *r, float x)
{
    float sum = 0.0f;

    for (uint32_t k = 0; k < NR; k++) {
        R_Voice *v = &r->voices[k];

        uint32_t delay = (uint32_t)v->d0;
        uint32_t read_idx = (v->idx - delay) & R_BUF_MASK;
        float delayed = v->r_buff[read_idx];

        v->r_buff[v->idx] = x + v->gain * delayed;
        sum += delayed;
        v->idx = (v->idx + 1u) & R_BUF_MASK;
    }

    float wet = r->beta * sum;

    for (uint32_t k = 0; k < 2u; k++) {
        wet = Allpass_Process(&r->ap[k], wet);
    }

    wet = LPF_Process(&r->lpf, wet);
    return (1.0f - r->mix) * x + r->mix * wet;
}

void Reverb_SetParams(Reverb *r, float rt60_s, float damp_hz, float mix)
{
	if (rt60_s < 0.2f)     rt60_s = 0.2f;
	if (rt60_s > 20.0f)    rt60_s = 20.0f;
	if (damp_hz < 500.0f)  damp_hz = 500.0f;
	if (damp_hz > 18000.0f) damp_hz = 18000.0f;
	if (mix < 0.0f) mix = 0.0f;
	if (mix > 1.0f) mix = 1.0f;

	for (uint32_t k = 0; k < NR; k++) {
		float d = r->voices[k].d0;
		r->voices[k].gain = powf(10.0f, -3.0f * d / (rt60_s * SAMPLE_RATE_HZ));
	}

	LPF_Init(&r->lpf, damp_hz);
	r->mix = mix;
}
