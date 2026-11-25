#include "distorsion.h"

#include <stdint.h>
#include <math.h>
#include "../dds.h"

#define Q15_MAX 			32767
#define FLOAT_TO_Q15		32768.0f
#define Q15_TO_FLOAT		(1.0f / 32768.0f)


void distortion_init(Distortion *di){
	di -> lpf_z = 0;
	distortion_set_params(di, 33.4f, 0.5f, 3000.0f, 0.5f);
}

float distortion_process(Distortion *di, float x){
	if (x >  2.0f) x =  2.0f;
	if (x < -2.0f) x = -2.0f;						// avoid przepełnienie (spooky)
	int32_t y = (int32_t)(x * FLOAT_TO_Q15);		// conversion to int (it may improve performance)(i hope it does)

	y = (y * di -> gain) >> 8;

	// hard clip
	if(y > di -> thresh) 	y = di -> thresh;
	if(y < -di -> thresh)	y = -di -> thresh;

	di -> lpf_z += (di -> tone * (y - di -> lpf_z)) >> 15;

	int32_t out = (di -> lpf_z * di -> level) >> 15;
	return (float)out * Q15_TO_FLOAT;

}

void distortion_set_params(Distortion *di, float gain_db, float thresh, float tone_hz, float level) { //setting GUI params
    if (gain_db < 0.0f)  gain_db = 0.0f;
    if (gain_db > 40.0f) gain_db = 40.0f;
    di->gain = (int32_t)(powf(10.0f, gain_db / 20.0f) * 256.0f + 0.5f);

    if (thresh < 0.01f) thresh = 0.01f;
    if (thresh > 1.0f)  thresh = 1.0f;
    di->thresh = (int32_t)(thresh * Q15_MAX); 	// threshold for clipping

    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    di->level = (int32_t)(level * Q15_MAX); 	// Not more than 32767

    if (tone_hz < 100.0f)   tone_hz = 100.0f;
    if (tone_hz > 20000.0f) tone_hz = 20000.0f;
    float a = 205887.0f * tone_hz / (float)SAMPLE_RATE_HZ;
    if (a > (float)Q15_MAX) a = (float)Q15_MAX;
    di->tone = (int32_t)a;
}

