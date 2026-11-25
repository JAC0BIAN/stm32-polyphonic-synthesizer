/*
 * lpf.c
 *
 *  Created on: Oct 18, 2026
 *      Author: JAC0BIAN
 */

#include "lpf.h"

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../dds.h"

void LPF_Init(LPF * f, float cutoff)
{
	f->alpha = cutoff/(cutoff + SAMPLE_RATE_HZ/(2.0f*PI));
	f->stages = LPF_STAGES;
	for (int i = 0; i < LPF_STAGES; i++) f->prev_y[i] = 0.0f;
}

float LPF_Process(LPF *f, float x)
{
	for (int i = 0; i < f->stages; i++) {
	        f->prev_y[i] = (1.0f - f->alpha) * f->prev_y[i] + f->alpha * x;
	        x = f->prev_y[i];   // output of this stage feeds the next
	    }
	return x;
}

void LPF_SetParams(LPF * f, float cutoff, uint8_t stages)
{
	if (cutoff < 20.0f)    cutoff = 20.0f;
	if (cutoff > 20000.0f) cutoff = 20000.0f;
	if (stages < 1u)          stages = 1u;
	if (stages > LPF_STAGES)  stages = LPF_STAGES;

	f->alpha = cutoff/(cutoff + SAMPLE_RATE_HZ/(2.0f*PI));

	if (stages > f->stages) {
		float last = f->prev_y[f->stages - 1];
		for (int i = f->stages; i < stages; i++) f->prev_y[i] = last;
	}
	f->stages = stages;
}



