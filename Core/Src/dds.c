/*
 * dds.c
 *
 *  Created on: Aug 22, 2026
 *      Author: ARTUR-MICHNA
 */


/* Common DDS and synthesis utilities */

#include <stdint.h>
#include <stddef.h>
#include <math.h>

#include "dds.h"


int16_t float_to_int16(float x)
{
    float scaled = x * 32767.0f;

    if (scaled > 32767.0f) return 32767;
    if (scaled < -32768.0f) return -32768;

    return (int16_t)scaled;
}


uint32_t freq_to_phase_inc(float f, float fs)
{
    // Increments phase based on the frequency

    double v = ((double)f * 4294967296.0f) / (double)fs;

    // Faza inc = 2^32 / częstotliwość
    // bo jeden okres to pełen zakres fazy czyli 2^32

    if (v < 0.0f) v = 0.0f;
    if (v > 4294967295.0f) v = 4294967295.0f;

    return (uint32_t)(v + 0.5f);
}

float lut_sine_direct(const float *lut, uint32_t phase)
{
    const uint32_t shift = 32u - LUT_BITS;
    const uint32_t i     = phase >> shift;
    const float    frac  = (float)(phase & ((1u << shift) - 1u)) * (1.0f / (float)(1u << shift));
    const float    a     = lut[i];
    const float    b     = lut[(i + 1u) & LUT_MASK];
    return a + frac * (b - a);
}

void generate_sine_lut(float *lut, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) {
        lut[i] = sinf(
            2.0f * PI * (float)i / (float)size
        );
    }
}
