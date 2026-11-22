/*
 * delay.h
 *
 *  Created on: Oct 18, 2026
 *      Author: JAC0BIAN
 */

#ifndef SRC_EFFECTS_DELAY_H_
#define SRC_EFFECTS_DELAY_H_

#include <stdint.h>
#include <stddef.h>

#define	ND			10u
#define D_BUF_SIZE  (1u << 19)          // 262144 samples, power of 2
#define D_BUF_MASK  (D_BUF_SIZE - 1)
#define D_NOTE_COUNT 12u

typedef struct{
    float       gain;
    float		d0;
    float       gain_t;
    float       d0_t;
}D_Voice;

typedef struct{
	D_Voice		voices[ND];
	float		*d_buff;
	uint32_t 	idx;
}Delay;

void 	Delay_Init(Delay * d, float *buf);
float 	Delay_Process(Delay * d, float x);
void 	Delay_SetParams(Delay *d, float bpm, uint32_t note, uint32_t repeats, float damping);

#endif /* SRC_EFFECTS_DELAY_H_ */
