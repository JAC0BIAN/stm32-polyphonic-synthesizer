/*
 * phaser.c
 *
 *  Created on: Oct 22, 2026
 *      Author: JAC0BIAN
 */
#include "phaser.h"
#include "../dds.h"
#include <math.h>

#define P_SLEW   0.0005f
#define P_SLEW_W 0.002f

static inline float slew(float cur, float tgt, float k) {
    float diff = tgt - cur;
    if (diff > -1e-4f && diff < 1e-4f) return tgt;
    return cur + diff * k;
}

void Phaser_SetParams(Phaser *p, float rate_hz, float depth, float center, float feedback, uint32_t stages, float mix) {
    if (rate_hz < 0.05f)   rate_hz = 0.05f;
    if (rate_hz > 5.0f)    rate_hz = 5.0f;
    if (center < -0.5f)    center = -0.5f;
    if (center > 0.5f)     center = 0.5f;
    if (depth < 0.0f)      depth = 0.0f;
    if (depth > 0.95f)     depth = 0.95f;
    if (feedback < -0.9f)  feedback = -0.9f;
    if (feedback > 0.9f)   feedback = 0.9f;
    if (stages < 2u)       stages = 2u;
    if (stages > PHASER_STAGES) stages = PHASER_STAGES;
    if (mix < 0.0f) mix = 0.0f;
    if (mix > 1.0f) mix = 1.0f;

    float max_depth = 0.99f - fabsf(center);
    if (depth > max_depth) depth = max_depth;

    p->phase_inc  = freq_to_phase_inc(rate_hz, SAMPLE_RATE_HZ);
    p->depth_t    = depth;
    p->center_t   = center;
    p->feedback_t = feedback;
    p->mix_t      = mix;
    for (uint32_t i = 0; i < PHASER_STAGES; i++) {
        p->stage_w_t[i] = (i < stages) ? 1.0f : 0.0f;
    }
}

void Phaser_Init(Phaser *p, const float *sine_lut)
{
    p->sine_lut  = sine_lut;
    p->lfo_phase = 0.0f;
    p->fb_sample = 0.0f;

    for (uint32_t i = 0; i < PHASER_STAGES; i++) {
        Allpass1_Init(&p->stages[i], 0.0f);
    }

    Phaser_SetParams(p, 0.1f, 0.9f, 0.06f, 0.4f, 8u, 0.8f);

    p->depth    = p->depth_t;
    p->center   = p->center_t;
    p->feedback = p->feedback_t;
    p->mix      = p->mix_t;
    for (uint32_t i = 0; i < PHASER_STAGES; i++) p->stage_w[i] = p->stage_w_t[i];
}

float Phaser_Process(Phaser *p, float x)
{
	p->depth    = slew(p->depth,    p->depth_t,    P_SLEW);
    p->center   = slew(p->center,   p->center_t,   P_SLEW);
    p->feedback = slew(p->feedback, p->feedback_t, P_SLEW);
    p->mix      = slew(p->mix,      p->mix_t,      P_SLEW);
    float lfo = lut_sine_direct(p->sine_lut, p->lfo_phase);

    float a = p->center + p->depth * lfo;
    if (a > 0.99f)  a = 0.99f;
    if (a < -0.99f) a = -0.99f;
    float wet = x + p->feedback * p->fb_sample;

    for (uint32_t i = 0; i < PHASER_STAGES; i++) {
    	float w = slew(p->stage_w[i], p->stage_w_t[i], P_SLEW_W);
    	p->stage_w[i] = w;
    	if (w == 0.0f) continue;

    	Allpass1_SetCoeff(&p->stages[i], a);
    	float ap = Allpass1_Process(&p->stages[i], wet);
    	wet += w * (ap - wet);
    }
    p->fb_sample = wet;
    p->lfo_phase += p->phase_inc;
    return x + 0.5f * p->mix * (wet - x);
}
