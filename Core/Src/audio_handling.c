/*
 * audio_handling.c
 *
 * Created on: Jul 24, 2026
 * Author: JAC0BIAN
 * Author: ARTUR-MICHNA
 */

#include "audio_handling.h"
#include "main.h"
#include "touchgfx_board.h"
#include <stdio.h>

static volatile uint32_t dbg_last_cyc      = 0;	// CYCCNT at previous callback
static volatile uint32_t dbg_gap_max_cyc   = 0;	// max distance between callbacks		should be ~1333 us
static volatile uint32_t dbg_blocks        = 0;	// number of blocks generated			should be ~750
static volatile uint64_t dbg_total_sum_cyc = 0;	// sum of whole-callback time
static volatile uint32_t dbg_total_max_cyc = 0;	// max whole-callback time
static volatile uint32_t dbg_synth_max_cyc = 0;	// max synth_generate_block_i16 time
static volatile uint32_t dbg_midi_max_cyc  = 0;	// max midi_queue_pop time
static volatile uint32_t dbg_overruns      = 0;	// blocks that exceeded the budget
static volatile uint32_t dbg_voices_max    = 0;	// max active voices seen

#define SCOPE_SIZE 4096u
static int16_t scope_buf[SCOPE_SIZE];
static volatile uint32_t scope_head = 0;

static uint32_t dbg_budget_cyc = 1;			// set in audio_init()
static volatile int32_t dbg_margin_min = 0x7FFFFFFF;

static inline void note_margin(int32_t left) {
    if (left < dbg_margin_min) dbg_margin_min = left;
}

static int16_t audio_dma_buffer[AUDIO_BUFFER_SIZE] __attribute__((aligned(32)));
static Synth synth;
static Voice voice[MAX_VOICES];
static int16_t mono_cache[AUDIO_BLOCK_SIZE];

_Static_assert((int)AUDIO_SYNTH_SUB == (int)SUB && (int)AUDIO_SYNTH_ADD == (int)ADD, "AudioSynthType must match SynthType");
_Static_assert((int)AUDIO_WAVE_TRAPEZ == (int)TRAPEZ && (int)AUDIO_WAVE_SAW == (int)SAW, "AudioWave must match WaveType");

static volatile SynthType patch_type      = BASIC;
static volatile WaveType  patch_wave      = SAW;
static volatile uint8_t   patch_harmonics = 4;

static volatile uint16_t * const fx_flag[AUDIO_FX_COUNT] = {
    &synth.lowpass,
    &synth.highpass,
    &synth.chorus_on,
    &synth.flanger_on,
    &synth.phaser_on,
    &synth.delay_on,
    &synth.reverb_on,
    &synth.overdrive_on,
    &synth.distortion_on,
    &synth.compressor_on,
};

void audio_set_effect(AudioFx fx, uint8_t on) {
    if (fx >= AUDIO_FX_COUNT) return;
    *fx_flag[fx] = on ? 1u : 0u;
}

uint8_t audio_get_effect(AudioFx fx) {
    if (fx >= AUDIO_FX_COUNT) return 0;
    return (uint8_t)*fx_flag[fx];
}

void audio_set_synth_type(AudioSynthType t) { patch_type = (SynthType)t; }
void audio_set_wave(AudioWave w)            { patch_wave = (WaveType)w; }
void audio_set_harmonics(uint8_t n) {
    if (n < 1u) n = 1u;
    if (n > MAX_HARMONICS) n = MAX_HARMONICS;
    patch_harmonics = n;
}

static float clamp_time(float t) { return (t < 0.001f) ? 0.001f : t; }

void audio_set_attack(float t)  { synth.env.attack_t  = clamp_time(t); }
void audio_set_decay(float t)   { synth.env.decay_t   = clamp_time(t); }
void audio_set_release(float t) { synth.env.release_t = clamp_time(t); }
void audio_set_sustain(float l) {
    if (l < 0.0f) l = 0.0f;
    if (l > 1.0f) l = 1.0f;
    synth.env.sustain = l;
}

float audio_get_attack(void)  { return synth.env.attack_t; }
float audio_get_decay(void)   { return synth.env.decay_t; }
float audio_get_sustain(void) { return synth.env.sustain; }
float audio_get_release(void) { return synth.env.release_t; }

static struct {
    uint16_t en;
    WaveType wave;
    float    semi, detune, level;
} osc2_cfg = { 0u, SAW, 0.0f, 0.0f, 0.5f };

static volatile uint8_t osc2_dirty = 0;

void audio_set_osc2_enable(uint8_t on)       { osc2_cfg.en     = on ? 1u : 0u;   __DMB(); osc2_dirty = 1; }
void audio_set_osc2_wave(AudioWave w)        { osc2_cfg.wave   = (WaveType)w;    __DMB(); osc2_dirty = 1; }
void audio_set_osc2_semitones(float semi)    { osc2_cfg.semi   = semi;           __DMB(); osc2_dirty = 1; }
void audio_set_osc2_detune(float cents)      { osc2_cfg.detune = cents;          __DMB(); osc2_dirty = 1; }
void audio_set_osc2_level(float level)       { osc2_cfg.level  = level;          __DMB(); osc2_dirty = 1; }

// ----------------------------- REVERB ---------------------------------------
static struct { float rt60, damp_hz, mix; } reverb_cfg = { 0.8f, 5000.0f, 0.5f };
static volatile uint8_t reverb_dirty = 0;

void audio_set_reverb_decay(float s)   { reverb_cfg.rt60    = s;   __DMB(); reverb_dirty = 1; }
void audio_set_reverb_damping(float f) { reverb_cfg.damp_hz = f;   __DMB(); reverb_dirty = 1; }
void audio_set_reverb_mix(float m)     { reverb_cfg.mix     = m;   __DMB(); reverb_dirty = 1; }

float audio_get_reverb_decay(void)     { return reverb_cfg.rt60; 	}
float audio_get_reverb_damping(void)   { return reverb_cfg.damp_hz; }
float audio_get_reverb_mix(void)       { return reverb_cfg.mix; 	}
// ----------------------------- DELAY ---------------------------------------
static struct { float bpm; uint8_t note, repeats; float damping;} delay_cfg = { 120.0f, 6u, 6u, 0.7f};
static volatile uint8_t delay_dirty = 0;

void audio_set_delay_bpm(float v)        { delay_cfg.bpm      = v; __DMB(); delay_dirty = 1; }
void audio_set_delay_note(uint8_t v)     { delay_cfg.note     = v; __DMB(); delay_dirty = 1; }
void audio_set_delay_repeats(uint8_t v)  { delay_cfg.repeats  = v; __DMB(); delay_dirty = 1; }
void audio_set_delay_damping(float v)    { delay_cfg.damping  = v; __DMB(); delay_dirty = 1; }

float   audio_get_delay_bpm(void)      	 { return delay_cfg.bpm; 	}
uint8_t audio_get_delay_note(void)     	 { return delay_cfg.note; 	}
uint8_t audio_get_delay_repeats(void)  	 { return delay_cfg.repeats;}
float   audio_get_delay_damping(void)  	 { return delay_cfg.damping;}
// ----------------------------- CHORUS ---------------------------------------
static struct { uint8_t voices; float rate, depth_ms, delay_ms, mix; } chorus_cfg = { 3u, 1.5f, 1.25f, 12.5f, 0.85f };
static volatile uint8_t chorus_dirty = 0;

void audio_set_chorus_voices(uint8_t n) { chorus_cfg.voices   = n; __DMB(); chorus_dirty = 1; }
void audio_set_chorus_rate(float hz)    { chorus_cfg.rate     = hz; __DMB(); chorus_dirty = 1; }
void audio_set_chorus_depth(float ms)   { chorus_cfg.depth_ms = ms; __DMB(); chorus_dirty = 1; }
void audio_set_chorus_delay(float ms)   { chorus_cfg.delay_ms = ms; __DMB(); chorus_dirty = 1; }
void audio_set_chorus_mix(float m)      { chorus_cfg.mix      = m;  __DMB(); chorus_dirty = 1; }
// ----------------------------- FLANGER --------------------------------------
static struct { float rate, depth_ms, delay_ms, feedback, mix; } flanger_cfg = { 0.3f, 10.0f, 0.4f, 0.42f, 0.7f };
static volatile uint8_t flanger_dirty = 0;

void audio_set_flanger_rate(float v)     { flanger_cfg.rate     = v; __DMB(); flanger_dirty = 1; }
void audio_set_flanger_depth(float v)    { flanger_cfg.depth_ms = v; __DMB(); flanger_dirty = 1; }
void audio_set_flanger_delay(float v)    { flanger_cfg.delay_ms = v; __DMB(); flanger_dirty = 1; }
void audio_set_flanger_feedback(float v) { flanger_cfg.feedback = v; __DMB(); flanger_dirty = 1; }
void audio_set_flanger_mix(float v)      { flanger_cfg.mix      = v; __DMB(); flanger_dirty = 1; }

float audio_get_flanger_rate(void)     { return flanger_cfg.rate; }
float audio_get_flanger_depth(void)    { return flanger_cfg.depth_ms; }
float audio_get_flanger_delay(void)    { return flanger_cfg.delay_ms; }
float audio_get_flanger_feedback(void) { return flanger_cfg.feedback; }
float audio_get_flanger_mix(void)      { return flanger_cfg.mix; }
// ----------------------------- PHASER ---------------------------------------
static struct { float rate, depth, center, feedback; uint8_t stages; float mix; } phaser_cfg = { 0.1f, 0.9f, 0.06f, 0.4f, 8u, 0.8f };
static volatile uint8_t phaser_dirty = 0;

void audio_set_phaser_rate(float v)     { phaser_cfg.rate     = v; __DMB(); phaser_dirty = 1; }
void audio_set_phaser_depth(float v)    { phaser_cfg.depth    = v; __DMB(); phaser_dirty = 1; }
void audio_set_phaser_center(float v)   { phaser_cfg.center   = v; __DMB(); phaser_dirty = 1; }
void audio_set_phaser_feedback(float v) { phaser_cfg.feedback = v; __DMB(); phaser_dirty = 1; }
void audio_set_phaser_stages(uint8_t v) { phaser_cfg.stages   = v; __DMB(); phaser_dirty = 1; }
void audio_set_phaser_mix(float v)      { phaser_cfg.mix      = v; __DMB(); phaser_dirty = 1; }

float   audio_get_phaser_rate(void)     { return phaser_cfg.rate; }
float   audio_get_phaser_depth(void)    { return phaser_cfg.depth; }
float   audio_get_phaser_center(void)   { return phaser_cfg.center; }
float   audio_get_phaser_feedback(void) { return phaser_cfg.feedback; }
uint8_t audio_get_phaser_stages(void)   { return phaser_cfg.stages; }
float   audio_get_phaser_mix(void)      { return phaser_cfg.mix; }
// --------------------------- OVERDRIVE --------------------------------------
static struct { float gain_db, tone_hz, level; } overdrive_cfg = { 29.0f, 6000.0f, 0.061f };
static volatile uint8_t overdrive_dirty = 0;

void audio_set_overdrive_gain(float v)  { overdrive_cfg.gain_db = v; __DMB(); overdrive_dirty = 1; }
void audio_set_overdrive_tone(float v)  { overdrive_cfg.tone_hz = v; __DMB(); overdrive_dirty = 1; }
void audio_set_overdrive_level(float v) { overdrive_cfg.level   = v; __DMB(); overdrive_dirty = 1; }

float audio_get_overdrive_gain(void)  { return overdrive_cfg.gain_db; }
float audio_get_overdrive_tone(void)  { return overdrive_cfg.tone_hz; }
float audio_get_overdrive_level(void) { return overdrive_cfg.level; }
// --------------------------- DISTORTION -------------------------------------
static struct { float gain_db, thresh, tone_hz, level; } distortion_cfg = { 33.4f, 0.5f, 3000.0f, 0.5f };
static volatile uint8_t distortion_dirty = 0;

void audio_set_distortion_gain(float v)   { distortion_cfg.gain_db = v; __DMB(); distortion_dirty = 1; }
void audio_set_distortion_thresh(float v) { distortion_cfg.thresh  = v; __DMB(); distortion_dirty = 1; }
void audio_set_distortion_tone(float v)   { distortion_cfg.tone_hz = v; __DMB(); distortion_dirty = 1; }
void audio_set_distortion_level(float v)  { distortion_cfg.level   = v; __DMB(); distortion_dirty = 1; }

float audio_get_distortion_gain(void)   { return distortion_cfg.gain_db; }
float audio_get_distortion_thresh(void) { return distortion_cfg.thresh; }
float audio_get_distortion_tone(void)   { return distortion_cfg.tone_hz; }
float audio_get_distortion_level(void)  { return distortion_cfg.level; }
// --------------------------- COMPRESSOR -------------------------------------
static struct { float threshold_db, ratio, knee_db, attack_ms, release_ms, makeup_db; }
    compressor_cfg = { -26.0f, 4.0f, 6.0f, 10.0f, 100.0f, 4.0f };
static volatile uint8_t compressor_dirty = 0;

void audio_set_compressor_threshold(float v) { compressor_cfg.threshold_db = v; __DMB(); compressor_dirty = 1; }
void audio_set_compressor_ratio(float v)     { compressor_cfg.ratio        = v; __DMB(); compressor_dirty = 1; }
void audio_set_compressor_knee(float v)      { compressor_cfg.knee_db      = v; __DMB(); compressor_dirty = 1; }
void audio_set_compressor_attack(float v)    { compressor_cfg.attack_ms    = v; __DMB(); compressor_dirty = 1; }
void audio_set_compressor_release(float v)   { compressor_cfg.release_ms   = v; __DMB(); compressor_dirty = 1; }
void audio_set_compressor_makeup(float v)    { compressor_cfg.makeup_db    = v; __DMB(); compressor_dirty = 1; }

float audio_get_compressor_threshold(void) { return compressor_cfg.threshold_db; }
float audio_get_compressor_ratio(void)     { return compressor_cfg.ratio; }
float audio_get_compressor_knee(void)      { return compressor_cfg.knee_db; }
float audio_get_compressor_attack(void)    { return compressor_cfg.attack_ms; }
float audio_get_compressor_release(void)   { return compressor_cfg.release_ms; }
float audio_get_compressor_makeup(void)    { return compressor_cfg.makeup_db; }
// ----------------------------- FILTERS --------------------------------------
static struct { float cutoff_hz; uint8_t stages; } lpf_cfg = { 5000.0f, 8u };
static struct { float cutoff_hz; uint8_t stages; } hpf_cfg = { 100.0f,  8u };
static volatile uint8_t lpf_dirty = 1;
static volatile uint8_t hpf_dirty = 1;

void audio_set_lpf_cutoff(float v)   { lpf_cfg.cutoff_hz = v; __DMB(); lpf_dirty = 1; }
void audio_set_lpf_stages(uint8_t v) { lpf_cfg.stages    = v; __DMB(); lpf_dirty = 1; }
void audio_set_hpf_cutoff(float v)   { hpf_cfg.cutoff_hz = v; __DMB(); hpf_dirty = 1; }
void audio_set_hpf_stages(uint8_t v) { hpf_cfg.stages    = v; __DMB(); hpf_dirty = 1; }

float   audio_get_lpf_cutoff(void) { return lpf_cfg.cutoff_hz; }
uint8_t audio_get_lpf_stages(void) { return lpf_cfg.stages; }
float   audio_get_hpf_cutoff(void) { return hpf_cfg.cutoff_hz; }
uint8_t audio_get_hpf_stages(void) { return hpf_cfg.stages; }
// ----------------------------------------------------------------------------

uint8_t audio_get_chorus_voices(void) { return chorus_cfg.voices; }
float   audio_get_chorus_rate(void)   { return chorus_cfg.rate; }
float   audio_get_chorus_depth(void)  { return chorus_cfg.depth_ms; }
float   audio_get_chorus_delay(void)  { return chorus_cfg.delay_ms; }
float   audio_get_chorus_mix(void)    { return chorus_cfg.mix; }

AudioSynthType audio_get_synth_type(void)     { return (AudioSynthType)patch_type; }
AudioWave      audio_get_wave(void)           { return (AudioWave)patch_wave; }
uint8_t        audio_get_harmonics(void)      { return patch_harmonics; }

uint8_t        audio_get_osc2_enable(void)    { return (uint8_t)osc2_cfg.en; }
AudioWave      audio_get_osc2_wave(void)      { return (AudioWave)osc2_cfg.wave; }
float          audio_get_osc2_semitones(void) { return osc2_cfg.semi; }
float          audio_get_osc2_detune(void)    { return osc2_cfg.detune; }
float          audio_get_osc2_level(void)     { return osc2_cfg.level; }

void audio_set_volume(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    synth.volume = v;
}

float audio_get_volume(void) {
    return synth.volume;
}

void    audio_set_mute(uint8_t on) { synth.mute = on ? 1u : 0u; }
uint8_t audio_get_mute(void)       { return (uint8_t)synth.mute; }

// Midi queue
#define MIDI_QUEUE_LENGHT 16u

typedef enum {
    MIDI_EVENT_NOTE_ON,
    MIDI_EVENT_NOTE_OFF,
    MIDI_EVENT_PITCH_BEND,
	MIDI_EVENT_ALL_NOTES_OFF

} MIDI_event_type;

typedef struct {
	MIDI_event_type type;
	uint8_t note;
	uint8_t velocity;		// pressed key dynamics
	uint16_t pitch_bend;
} MIDI_event;

static volatile MIDI_event	midi_queue[MIDI_QUEUE_LENGHT];
static volatile uint32_t	midi_queue_head = 0;
static volatile uint32_t	midi_queue_tail = 0;
//static volatile uint8_t		midi_queue_count = 0;

static void midi_queue_push(uint8_t note, uint8_t velocity, MIDI_event_type type){
	uint32_t head = midi_queue_head;
	uint32_t next = (head+1u)%(MIDI_QUEUE_LENGHT);

	if ((next == midi_queue_tail)){
		return;			// Return instead of overwriting
	}

	// Assign values and pass into queue
	midi_queue[head].type = type;
	midi_queue[head].note = note;
	midi_queue[head].velocity = velocity;
	midi_queue[head].pitch_bend = 0;
	__DMB();		// Force memory order (snippet z stackOverflow)
	midi_queue_head = next;
	//if(midi_queue_count < MIDI_QUEUE_LENGHT) midi_queue_count++;
}// queueueueueuue

static void midi_queue_pop(void){
	while (midi_queue_tail != midi_queue_head){
		__DMB();
		MIDI_event temp = midi_queue[midi_queue_tail];
		midi_queue_tail = (midi_queue_tail+1u)%(MIDI_QUEUE_LENGHT);

		switch (temp.type) {
		case MIDI_EVENT_NOTE_ON: {
			//last 3 parameters below are: number of voices in additive, basic waveform type (for basic synth type), synth type (basic, add, sub)
			synth_note_on(&synth, voice, temp.note, temp.velocity, patch_harmonics, patch_wave, patch_type);
			}
			break;
		case MIDI_EVENT_NOTE_OFF: {
			synth_note_off(&synth, voice, temp.note);
			}
			break;
		case MIDI_EVENT_PITCH_BEND: {
		    synth_pitch_bend(&synth, voice, temp.pitch_bend);
			}
		    break;
		case MIDI_EVENT_ALL_NOTES_OFF: {
		    synth_all_notes_off(&synth, voice);
		    break;
		}
		default: break;
		}
		//midi_queue_count--;
	}
}// queuo

//----------------------------------------------
static void midi_queue_push_pitch_bend(uint16_t value) {
    uint32_t head = midi_queue_head;
    uint32_t next = (head + 1u) % MIDI_QUEUE_LENGHT;

    if (next == midi_queue_tail)
        return;

    midi_queue[head].type = MIDI_EVENT_PITCH_BEND;
    midi_queue[head].pitch_bend = value;

    __DMB();

    midi_queue_head = next;
}
//----------------------------------------------

uint32_t audio_scope_copy(int16_t *dst, uint32_t count) {
    uint32_t start = scope_head - count;
    for (uint32_t i = 0; i < count; i++) dst[i] = scope_buf[(start + i) & (SCOPE_SIZE - 1u)];
    return count;
}

static void fill_stereo_block(int16_t *dst, size_t frames)
{
	// ---- profiling: start ----
	uint32_t t_start = DWT->CYCCNT;

	if (dbg_last_cyc != 0){
	    uint32_t gap = t_start - dbg_last_cyc;
	    if (gap > dbg_gap_max_cyc) dbg_gap_max_cyc = gap;
	}
	dbg_last_cyc = t_start;
	// ----------------------------------------------------------------------------------------------------- osc2
	if (osc2_dirty) {
	    osc2_dirty = 0;
	    synth_set_osc2(&synth, osc2_cfg.en, osc2_cfg.wave, osc2_cfg.semi, osc2_cfg.detune, osc2_cfg.level);
	}
	// ----------------------------------------------------------------------------------------------------- filters
		if (lpf_dirty) {
		    lpf_dirty = 0;
		    LPF_SetParams(&synth.lpf, lpf_cfg.cutoff_hz, lpf_cfg.stages);
		}
		if (hpf_dirty) {
		    hpf_dirty = 0;
		    HPF_SetParams(&synth.hpf, hpf_cfg.cutoff_hz, hpf_cfg.stages);
		}
	// ----------------------------------------------------------------------------------------------------- reverb
	if (reverb_dirty) {
	    reverb_dirty = 0;
	    Reverb_SetParams(&synth.reverb, reverb_cfg.rt60, reverb_cfg.damp_hz, reverb_cfg.mix);
	}
	// ----------------------------------------------------------------------------------------------------- delay
	if (delay_dirty) {
	    delay_dirty = 0;
	    Delay_SetParams(&synth.delay, delay_cfg.bpm, delay_cfg.note, delay_cfg.repeats, delay_cfg.damping);
	}
	// ----------------------------------------------------------------------------------------------------- chorus
	if (chorus_dirty) {
	    chorus_dirty = 0;
	    Chorus_SetParams(&synth.chorus, chorus_cfg.voices, chorus_cfg.rate, chorus_cfg.depth_ms, chorus_cfg.delay_ms, chorus_cfg.mix);
	}
	// ----------------------------------------------------------------------------------------------------- flanger
	if (flanger_dirty) {
	    flanger_dirty = 0;
	    Flanger_SetParams(&synth.flanger, flanger_cfg.rate, flanger_cfg.depth_ms, flanger_cfg.delay_ms, flanger_cfg.feedback, flanger_cfg.mix);
	}
	// ----------------------------------------------------------------------------------------------------- phaser
	if (phaser_dirty) {
	    phaser_dirty = 0;
	    Phaser_SetParams(&synth.phaser, phaser_cfg.rate, phaser_cfg.depth, phaser_cfg.center, phaser_cfg.feedback, phaser_cfg.stages, phaser_cfg.mix);
	}
	// ----------------------------------------------------------------------------------------------------- overdrive
	if (overdrive_dirty) {
	    overdrive_dirty = 0;
	    overdrive_set_params(&synth.overdrive, overdrive_cfg.gain_db, overdrive_cfg.tone_hz, overdrive_cfg.level);
	}
	// ----------------------------------------------------------------------------------------------------- distortion
	if (distortion_dirty) {
	    distortion_dirty = 0;
	    distortion_set_params(&synth.distortion, distortion_cfg.gain_db, distortion_cfg.thresh, distortion_cfg.tone_hz, distortion_cfg.level);
	}
	// ----------------------------------------------------------------------------------------------------- compressor
	if (compressor_dirty) {
	    compressor_dirty = 0;
	    compressor_set_params(&synth.compressor, compressor_cfg.threshold_db, compressor_cfg.ratio,
	    		compressor_cfg.knee_db, compressor_cfg.attack_ms, compressor_cfg.release_ms, compressor_cfg.makeup_db);
	}
	// -----------------------------------------------------------------------------------------------------
	midi_queue_pop();
	uint32_t t_midi = DWT->CYCCNT;

    synth_generate_block_i16(&synth, voice, mono_cache, frames);
    uint32_t h = scope_head;
    for (size_t n = 0; n < frames; n++) scope_buf[(h + n) & (SCOPE_SIZE - 1u)] = mono_cache[n];
    scope_head = h + frames;
    uint32_t t_synth = DWT->CYCCNT;

    // Duplicate mono channel to emulate stereo
    // TODO move stereo generation to synth
    for (size_t n = 0; n < frames; n++) {
        dst[2 * n]     = mono_cache[n];
        dst[2 * n + 1] = mono_cache[n];
    }

    // ---- profiling: end ----
    uint32_t t_end = DWT->CYCCNT;

    uint32_t midi_cyc  = t_midi  - t_start;
    uint32_t synth_cyc = t_synth - t_midi;
    uint32_t total_cyc = t_end   - t_start;

    if (midi_cyc  > dbg_midi_max_cyc)  dbg_midi_max_cyc  = midi_cyc;
    if (synth_cyc > dbg_synth_max_cyc) dbg_synth_max_cyc = synth_cyc;
    if (total_cyc > dbg_total_max_cyc) dbg_total_max_cyc = total_cyc;
    if (total_cyc > dbg_budget_cyc)    dbg_overruns++;
    if (synth.active_voices > dbg_voices_max) dbg_voices_max = synth.active_voices;

    dbg_total_sum_cyc += total_cyc;
    dbg_blocks++;
    // ------------------------

}


void audio_init(void)
{
	if (BSP_SDRAM_Init() != SDRAM_OK)
	{
		TouchGFX_LogError("BOOT ERROR: SDRAM init failed\r\n");
		Error_Handler();
	}
	TouchGFX_LogError("BOOT: SDRAM init OK\r\n");
    synth_init(&synth, voice);

    // voice.num_harmonics = 0;

    // ---- additional oscillators (config BEFORE audio begins) ----
    synth_set_osc2(&synth, osc2_cfg.en, osc2_cfg.wave, osc2_cfg.semi, osc2_cfg.detune, osc2_cfg.level);


    // ---- DWT cycle counter ----
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    *(volatile uint32_t *)0xE0001FB0 = 0xC5ACCE55;	// DWT->LAR unlock
    //DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    // cycles available for one block
    dbg_budget_cyc = (uint32_t)(((uint64_t)SystemCoreClock * AUDIO_BLOCK_SIZE) / 48000u);
    // ---------------------------


    fill_stereo_block(&audio_dma_buffer[0], AUDIO_BLOCK_SIZE);
    fill_stereo_block(&audio_dma_buffer[AUDIO_BLOCK_SIZE * 2], AUDIO_BLOCK_SIZE);

    SCB_CleanDCache_by_Addr((uint32_t*)audio_dma_buffer, sizeof(audio_dma_buffer));

    if (BSP_AUDIO_OUT_Init(OUTPUT_DEVICE_HEADPHONE, 70, AUDIO_FREQUENCY_48K) != AUDIO_OK)
    {
        TouchGFX_LogError("BOOT ERROR: audio codec init failed\r\n");
        return;
    }

    HAL_NVIC_SetPriority(DMA2_Stream4_IRQn, 1, 0);

    BSP_AUDIO_OUT_SetAudioFrameSlot(CODEC_AUDIOFRAME_SLOT_02);
    // ------------------------------- debug ---------------------------------------------------------------
    __disable_irq();
    dbg_last_cyc = 0; dbg_gap_max_cyc = 0; dbg_blocks = 0; dbg_total_sum_cyc = 0;
    dbg_total_max_cyc = 0; dbg_synth_max_cyc = 0; dbg_midi_max_cyc = 0;
    dbg_overruns = 0; dbg_voices_max = 0; dbg_margin_min = INT32_MAX;
    __enable_irq();

    if (BSP_AUDIO_OUT_Play((uint16_t *)audio_dma_buffer, sizeof(audio_dma_buffer)) != AUDIO_OK)
    {
        TouchGFX_LogError("BOOT ERROR: audio playback start failed\r\n");
        return;
    }
    TouchGFX_LogError("BOOT: audio playback started\r\n");
    // -----------------------------------------------------------------------------------------------------
//        BSP_AUDIO_OUT_Play((uint16_t *)audio_dma_buffer, AUDIO_BUFFER_SIZE);
}

void audio_note_on(uint8_t note, uint8_t velocity) {
	if (velocity == 0) { // velocity 0 is note-off in MIDI standard
		if (note < 21u || note > 108u) return;
	    audio_note_off(note);
	    return;
	}

    midi_queue_push(note, velocity, MIDI_EVENT_NOTE_ON);
}

void audio_note_off(uint8_t note) {
	if (note < 21u || note > 108u) return;
    midi_queue_push(note, 0, MIDI_EVENT_NOTE_OFF);
}

void audio_all_notes_off(void) {
    midi_queue_push(0, 0, MIDI_EVENT_ALL_NOTES_OFF);
}

void audio_pitch_bend(uint16_t value) {
    midi_queue_push_pitch_bend(value);
}

// - debug attempt - -> now used for performance checks
AudioDebugData audio_debug_print(void)
{
    AudioDebugData data;

    __disable_irq();

    uint32_t blocks    = dbg_blocks;
    uint64_t sum_cyc   = dbg_total_sum_cyc;
    uint32_t total_max = dbg_total_max_cyc;
    uint32_t synth_max = dbg_synth_max_cyc;
    uint32_t midi_max  = dbg_midi_max_cyc;
    uint32_t overruns  = dbg_overruns;
    uint32_t voices    = dbg_voices_max;
    uint32_t gap_max   = dbg_gap_max_cyc;
    int32_t margin     = dbg_margin_min;

    dbg_blocks = 0;
    dbg_total_sum_cyc = 0;
    dbg_total_max_cyc = 0;
    dbg_synth_max_cyc = 0;
    dbg_midi_max_cyc = 0;
    dbg_overruns = 0;
    dbg_voices_max = 0;
    dbg_gap_max_cyc = 0;
    dbg_margin_min = INT32_MAX;

    __enable_irq();

    uint32_t avg_cyc = blocks ? (uint32_t)(sum_cyc / blocks) : 0;

    data.avg_load = (uint32_t)(((uint64_t)avg_cyc * 1000u) / dbg_budget_cyc);
    data.max_load = (uint32_t)(((uint64_t)total_max * 1000u) / dbg_budget_cyc);

    data.synth_max = synth_max;
    data.midi_max  = midi_max;
    data.budget    = dbg_budget_cyc;
    data.overruns  = overruns;
    data.voices    = voices;
    data.gap_us    = gap_max / (SystemCoreClock / 1000000u);

    data.margin_pct = (margin == INT32_MAX)
        ? 0
        : (margin * 100) / (int32_t)(AUDIO_BLOCK_SIZE * 2);

    data.blocks = blocks;

    return data;
}
// -----------------

void BSP_AUDIO_OUT_HalfTransfer_CallBack(void)
{
    int16_t *ptr = &audio_dma_buffer[0];
    fill_stereo_block(ptr, AUDIO_BLOCK_SIZE);
    SCB_CleanDCache_by_Addr((uint32_t *)ptr, AUDIO_BLOCK_SIZE * 2 * sizeof(int16_t));
    note_margin((int32_t)DMA2_Stream4->NDTR);
}

void BSP_AUDIO_OUT_TransferComplete_CallBack(void)
{
    int16_t *ptr = &audio_dma_buffer[AUDIO_BLOCK_SIZE * 2];
    fill_stereo_block(ptr, AUDIO_BLOCK_SIZE);
    SCB_CleanDCache_by_Addr((uint32_t *)ptr, AUDIO_BLOCK_SIZE * 2 * sizeof(int16_t));
    note_margin((int32_t)DMA2_Stream4->NDTR - AUDIO_BLOCK_SIZE*2);
}
