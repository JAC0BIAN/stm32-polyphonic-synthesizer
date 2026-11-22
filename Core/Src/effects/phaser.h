/*
 * phaser.h
 *
 *  Created on: Oct 22, 2026
 *      Author: JAC0BIAN
 */

#ifndef SRC_EFFECTS_PHASER_H_
#define SRC_EFFECTS_PHASER_H_

#include <stdint.h>
#include "../filters/allpass.h"

#define PHASER_STAGES 	8u

typedef struct {
    Allpass1 	stages[PHASER_STAGES];
    float       stage_w[PHASER_STAGES];
    float       stage_w_t[PHASER_STAGES];
    uint32_t 	lfo_phase;
    uint32_t 	phase_inc;
    const float *sine_lut;
    float 		depth;
    float		depth_t;
    float       center;
    float		center_t;
    float 		feedback;
    float		feedback_t;
    float 		mix;
    float		mix_t;
    float 		fb_sample;
} Phaser;

void Phaser_Init(Phaser *p, const float *sine_lut);
float Phaser_Process(Phaser *p, float x);
void Phaser_SetParams(Phaser *p, float rate_hz, float depth, float center, float feedback, uint32_t stages, float mix);

#endif /* SRC_EFFECTS_PHASER_H_ */
