#include "overdrive.h"

#include <stdint.h>
#include <math.h>
#include "../dds.h"

#define Q15_MAX 			32767
#define FLOAT_TO_Q15		32768.0f
#define Q15_TO_FLOAT		(1.0f / 32768.0f)


void overdrive_init(Overdrive *ov){
	ov -> lpf_z = 0;
	overdrive_set_params(ov, 29.0f, 6000.0f, 0.061f);
}

float overdrive_process(Overdrive *ov, float x){
	if (x >  2.0f) x =  2.0f;
	if (x < -2.0f) x = -2.0f;						// avoid przepełnienie (spooky)
	int32_t y = (int32_t)(x * FLOAT_TO_Q15);		// conversion to int (it may improve performance)(i hope it does)

	y = (y * ov -> gain) >> 8;

	if(y > Q15_MAX) 	y = Q15_MAX;
	if(y < -Q15_MAX)	y = -Q15_MAX;

	// soft clip: f(y) = 1.5*(y - y^3/3) = (3y - y^3)/2
	int32_t y2 = (y*y) >> 15;
	int32_t y3 = (y2*y) >>15;
	y = (3*y-y3) >> 1;

	if(y > Q15_MAX) 	y = Q15_MAX;
	if(y < -Q15_MAX)	y = -Q15_MAX;

	ov -> lpf_z += (ov -> tone * (y - ov -> lpf_z)) >> 15;

	int32_t out = (ov -> lpf_z * ov -> level) >> 15;
	return (float)out * Q15_TO_FLOAT;

}

void overdrive_set_params(Overdrive *ov, float gain_db, float tone_hz, float level) {
    if (gain_db < 0.0f)  gain_db = 0.0f;
    if (gain_db > 40.0f) gain_db = 40.0f;
    ov->gain = (int32_t)(powf(10.0f, gain_db / 20.0f) * 256.0f + 0.5f);

    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    ov->level = (int32_t)(level * Q15_MAX);			// Not more than 32767

    if (tone_hz < 100.0f)   tone_hz = 100.0f;
    if (tone_hz > 20000.0f) tone_hz = 20000.0f;			// for lpf
    float a = 205887.0f * tone_hz / (float)SAMPLE_RATE_HZ;
    if (a > (float)Q15_MAX) a = (float)Q15_MAX;
    ov->tone = (int32_t)a;
}

