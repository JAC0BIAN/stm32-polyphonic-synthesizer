/*
 * audio_params.h
 *
 *  Created on: Nov 15, 2026
 *      Author: JAC0BIAN
 */

#ifndef AUDIO_PARAMS_H_
#define AUDIO_PARAMS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t avg_load;
    uint32_t max_load;
    uint32_t synth_max;
    uint32_t midi_max;
    uint32_t budget;
    uint32_t overruns;
    uint32_t voices;
    uint32_t gap_us;
    int32_t  margin_pct;
    uint32_t blocks;

} AudioDebugData;
// --------------------------------- EFFECTS --------------------------------------
typedef enum {
    AUDIO_FX_LPF = 0,
    AUDIO_FX_HPF,
    AUDIO_FX_CHORUS,
    AUDIO_FX_FLANGER,
    AUDIO_FX_PHASER,
    AUDIO_FX_DELAY,
    AUDIO_FX_REVERB,
    AUDIO_FX_OVERDRIVE,
    AUDIO_FX_DISTORTION,
    AUDIO_FX_COMPRESSOR,
    AUDIO_FX_COUNT
} AudioFx;

typedef enum { AUDIO_SYNTH_BASIC = 0, AUDIO_SYNTH_ADD, AUDIO_SYNTH_SUB } AudioSynthType;
typedef enum { AUDIO_WAVE_SINE = 0, AUDIO_WAVE_SAW, AUDIO_WAVE_SQUARE,
               AUDIO_WAVE_TRIANGLE, AUDIO_WAVE_TRAPEZ } AudioWave;

void    audio_set_effect(AudioFx fx, uint8_t on);
uint8_t audio_get_effect(AudioFx fx);
// ----------------------------- REVERB ---------------------------------------
void  	audio_set_reverb_decay(float seconds);
void  	audio_set_reverb_damping(float hz);
void  	audio_set_reverb_mix(float mix);
float 	audio_get_reverb_decay(void);
float 	audio_get_reverb_damping(void);
float 	audio_get_reverb_mix(void);
// ----------------------------  DELAY ------------------------------------------
void  	audio_set_delay_bpm(float bpm);
void  	audio_set_delay_note(uint8_t note);
void  	audio_set_delay_repeats(uint8_t n);
void  	audio_set_delay_damping(float f);
float   audio_get_delay_bpm(void);
uint8_t audio_get_delay_note(void);
uint8_t audio_get_delay_repeats(void);
float   audio_get_delay_damping(void);
// ----------------------------- CHORUS -----------------------------------------
void  audio_set_chorus_voices(uint8_t n);
void  audio_set_chorus_rate(float hz);
void  audio_set_chorus_depth(float ms);
void  audio_set_chorus_delay(float ms);
void  audio_set_chorus_mix(float m);

uint8_t audio_get_chorus_voices(void);
float   audio_get_chorus_rate(void);
float   audio_get_chorus_depth(void);
float   audio_get_chorus_delay(void);
float   audio_get_chorus_mix(void);
// ----------------------------- FLANGER -----------------------------------------
void  audio_set_flanger_rate(float hz);
void  audio_set_flanger_depth(float ms);
void  audio_set_flanger_delay(float ms);
void  audio_set_flanger_feedback(float fb);
void  audio_set_flanger_mix(float mix);
float audio_get_flanger_rate(void);
float audio_get_flanger_depth(void);
float audio_get_flanger_delay(void);
float audio_get_flanger_feedback(void);
float audio_get_flanger_mix(void);
// ----------------------------- PHASER ------------------------------------------
void  audio_set_phaser_rate(float hz);
void  audio_set_phaser_depth(float d);
void  audio_set_phaser_center(float c);
void  audio_set_phaser_feedback(float fb);
void  audio_set_phaser_stages(uint8_t n);
void  audio_set_phaser_mix(float m);
float   audio_get_phaser_rate(void);
float   audio_get_phaser_depth(void);
float   audio_get_phaser_center(void);
float   audio_get_phaser_feedback(void);
uint8_t audio_get_phaser_stages(void);
float   audio_get_phaser_mix(void);
// --------------------------- OVERDRIVE -----------------------------------------
void  audio_set_overdrive_gain(float db);
void  audio_set_overdrive_tone(float hz);
void  audio_set_overdrive_level(float l);
float audio_get_overdrive_gain(void);
float audio_get_overdrive_tone(void);
float audio_get_overdrive_level(void);
// --------------------------- DISTORTION ----------------------------------------
void  audio_set_distortion_gain(float db);
void  audio_set_distortion_thresh(float t);
void  audio_set_distortion_tone(float hz);
void  audio_set_distortion_level(float l);
float audio_get_distortion_gain(void);
float audio_get_distortion_thresh(void);
float audio_get_distortion_tone(void);
float audio_get_distortion_level(void);
// --------------------------- COMPRESSOR ----------------------------------------
void  audio_set_compressor_threshold(float db);
void  audio_set_compressor_ratio(float r);
void  audio_set_compressor_knee(float db);
void  audio_set_compressor_attack(float ms);
void  audio_set_compressor_release(float ms);
void  audio_set_compressor_makeup(float db);
float audio_get_compressor_threshold(void);
float audio_get_compressor_ratio(void);
float audio_get_compressor_knee(void);
float audio_get_compressor_attack(void);
float audio_get_compressor_release(void);
float audio_get_compressor_makeup(void);
// ----------------------------- FILTERS ----------------------------------------
void    audio_set_lpf_cutoff(float hz);
void    audio_set_lpf_stages(uint8_t n);
float   audio_get_lpf_cutoff(void);
uint8_t audio_get_lpf_stages(void);

void    audio_set_hpf_cutoff(float hz);
void    audio_set_hpf_stages(uint8_t n);
float   audio_get_hpf_cutoff(void);
uint8_t audio_get_hpf_stages(void);
// -------------------------------------------------------------------------------

void    audio_set_synth_type(AudioSynthType t);
void    audio_set_wave(AudioWave w);
void    audio_set_harmonics(uint8_t n);

void 	audio_set_osc2_enable(uint8_t on);
void 	audio_set_osc2_wave(AudioWave w);
void 	audio_set_osc2_semitones(float semi);
void 	audio_set_osc2_detune(float cents);
void 	audio_set_osc2_level(float level);

void  	audio_set_volume(float v);
float 	audio_get_volume(void);

void    audio_set_mute(uint8_t on);
uint8_t audio_get_mute(void);

AudioSynthType audio_get_synth_type(void);
AudioWave      audio_get_wave(void);
uint8_t        audio_get_harmonics(void);
uint8_t        audio_get_osc2_enable(void);
AudioWave      audio_get_osc2_wave(void);
float          audio_get_osc2_semitones(void);
float          audio_get_osc2_detune(void);
float          audio_get_osc2_level(void);

AudioDebugData audio_debug_print(void);
// ----------------------------- ENVELOPE ---------------------------------------
void  audio_set_attack(float seconds);
void  audio_set_decay(float seconds);
void  audio_set_sustain(float level);
void  audio_set_release(float seconds);

float audio_get_attack(void);
float audio_get_decay(void);
float audio_get_sustain(void);
float audio_get_release(void);
// ------------------------------------------------------------------------------
uint32_t audio_scope_copy(int16_t *dst, uint32_t count);
void  audio_all_notes_off(void);
#ifdef __cplusplus
}
#endif

#endif /* AUDIO_PARAMS_H_ */
