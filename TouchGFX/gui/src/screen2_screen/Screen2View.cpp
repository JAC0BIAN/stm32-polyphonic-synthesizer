#include <gui/screen2_screen/Screen2View.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Texts.hpp>
#include <gui/common/FrontendApplication.hpp>
#include <cstdint>

static int s_presetPage = 0;

Screen2View::Screen2View()
{
	volumeButton.forceState(audio_get_mute());
	volumeButton.invalidate();
}

void Screen2View::setupScreen()
{
    Screen2ViewBase::setupScreen();

    volume.setValue((int)(audio_get_volume() * 100.0f + 0.5f));
    volume.invalidate();

    language.forceState(touchgfx::Texts::getLanguage() == PL);
    language.invalidate();

    midiShown = midi_is_connected();
    MIDIstatus.setVisible(midiShown);
    MIDIstatus.invalidate();

    presets.setSelectedPage(s_presetPage);
    lastPage = s_presetPage;
}

void Screen2View::tearDownScreen()
{
    Screen2ViewBase::tearDownScreen();
}

void Screen2View::volumeChanged(int value) {
    audio_set_volume(value / 100.0f);
}

void Screen2View::muteToggled()
{
    audio_set_mute(volumeButton.getState());
}

void Screen2View::toggleLanguage()
{
    touchgfx::Texts::setLanguage(touchgfx::Texts::getLanguage() == GB ? PL : GB);

    langText.resizeToCurrentText();
    infoText.resizeToCurrentText();
    invalidate();
}

void Screen2View::handleGestureEvent(const touchgfx::GestureEvent& evt) {
    if (wrapTarget < 0 && evt.getType() == touchgfx::GestureEvent::SWIPE_HORIZONTAL) {
        int16_t v = evt.getVelocity();
        int page  = presets.getSelectedPage();
        int last  = presets.getNumberOfPages() - 1;

        if (page == 0 && v > 5)          { wrapTarget = last; wrapDelay = WRAP_DELAY_TICKS; }
        else if (page == last && v < -5) { wrapTarget = 0;    wrapDelay = WRAP_DELAY_TICKS; }
    }
    Screen2ViewBase::handleGestureEvent(evt);
}

namespace {
    constexpr uint16_t fxBit(AudioFx f) { return (uint16_t)(1u << (unsigned)f); }

    struct Preset {
        AudioSynthType synth     = AUDIO_SYNTH_BASIC;
        AudioWave      wave      = AUDIO_WAVE_SAW;
        uint8_t        harmonics = 4;

        AudioWave osc2Wave   = AUDIO_WAVE_SAW;
        float     osc2Semi   = 0.0f;
        float     osc2Detune = 0.0f;
        float     osc2Level  = 0.5f;

        // ---- ADSR ----
        float attack  = 0.40f;
        float decay   = 0.50f;
        float sustain = 0.50f;
        float release = 0.45f;

        // ---- filters ----
        float   lpfCutoff = 5024.0f;  uint8_t lpfStages = 8;
        float   hpfCutoff = 98.0f;   uint8_t hpfStages = 8;

        // ---- reverb ----
        float revDecay = 0.8f, revDamp = 5000.0f, revMix = 0.5f;

        // ---- delay ----
        float dlyBpm = 120.0f;  uint8_t dlyNote = 6, dlyRepeats = 6;  float dlyDamping = 0.7f;

        // ---- chorus ----
        uint8_t choVoices = 3;
        float choRate = 1.5f, choDepth = 1.25f, choDelay = 12.5f, choMix = 0.85f;

        // ---- flanger ----
        float flaRate = 0.3f, flaDepth = 10.0f, flaDelay = 0.4f, flaFeedback = 0.42f, flaMix = 0.7f;

        // ---- phaser ----
        float phaRate = 0.1f, phaDepth = 0.9f, phaCenter = 0.06f, phaFeedback = 0.4f;
        uint8_t phaStages = 8;
        float phaMix = 0.8f;

        // ---- overdrive ----
        float odGain = 29.0f, odTone = 6000.0f, odLevel = 0.061f;

        // ---- distortion ----
        float diGain = 33.4f, diThresh = 0.5f, diTone = 3000.0f, diLevel = 0.5f;

        // ---- compressor ----
        float coThreshold = -26.0f, coRatio = 4.0f, coKnee = 6.0f;
        float coAttack = 10.0f, coRelease = 100.0f, coMakeup = 4.0f;

        // ---- enables ----
        bool     osc2On = false;
        uint16_t fxMask = 0;
    };

    void applyPreset(const Preset& p)
    {
        audio_all_notes_off();

        audio_set_synth_type(p.synth);
        audio_set_wave(p.wave);
        audio_set_harmonics(p.harmonics);

        audio_set_osc2_wave(p.osc2Wave);
        audio_set_osc2_semitones(p.osc2Semi);
        audio_set_osc2_detune(p.osc2Detune);
        audio_set_osc2_level(p.osc2Level);
        audio_set_osc2_enable(p.osc2On);

        audio_set_attack(p.attack);
        audio_set_decay(p.decay);
        audio_set_sustain(p.sustain);
        audio_set_release(p.release);

        audio_set_lpf_cutoff(p.lpfCutoff);  audio_set_lpf_stages(p.lpfStages);
        audio_set_hpf_cutoff(p.hpfCutoff);  audio_set_hpf_stages(p.hpfStages);

        audio_set_reverb_decay(p.revDecay);
        audio_set_reverb_damping(p.revDamp);
        audio_set_reverb_mix(p.revMix);

        audio_set_delay_bpm(p.dlyBpm);
        audio_set_delay_note(p.dlyNote);
        audio_set_delay_repeats(p.dlyRepeats);
        audio_set_delay_damping(p.dlyDamping);

        audio_set_chorus_voices(p.choVoices);
        audio_set_chorus_rate(p.choRate);
        audio_set_chorus_depth(p.choDepth);
        audio_set_chorus_delay(p.choDelay);
        audio_set_chorus_mix(p.choMix);

        audio_set_flanger_rate(p.flaRate);
        audio_set_flanger_depth(p.flaDepth);
        audio_set_flanger_delay(p.flaDelay);
        audio_set_flanger_feedback(p.flaFeedback);
        audio_set_flanger_mix(p.flaMix);

        audio_set_phaser_rate(p.phaRate);
        audio_set_phaser_depth(p.phaDepth);
        audio_set_phaser_center(p.phaCenter);
        audio_set_phaser_feedback(p.phaFeedback);
        audio_set_phaser_stages(p.phaStages);
        audio_set_phaser_mix(p.phaMix);

        audio_set_overdrive_gain(p.odGain);
        audio_set_overdrive_tone(p.odTone);
        audio_set_overdrive_level(p.odLevel);

        audio_set_distortion_gain(p.diGain);
        audio_set_distortion_thresh(p.diThresh);
        audio_set_distortion_tone(p.diTone);
        audio_set_distortion_level(p.diLevel);

        audio_set_compressor_threshold(p.coThreshold);
        audio_set_compressor_ratio(p.coRatio);
        audio_set_compressor_knee(p.coKnee);
        audio_set_compressor_attack(p.coAttack);
        audio_set_compressor_release(p.coRelease);
        audio_set_compressor_makeup(p.coMakeup);

        for (int i = 0; i < (int)AUDIO_FX_COUNT; i++)
            audio_set_effect((AudioFx)i, (p.fxMask >> i) & 1u);
    }

    void loadPreset(int page)
    {
        switch (page)
        {
        case 0:     // initPreset: all parameters set to default, osc2, effects and filters disabled
            applyPreset(Preset());
            break;

        case 1: { // preset 1: FM-Style Piano
             Preset p;
             p.synth     	= AUDIO_SYNTH_ADD;
             p.harmonics 	= 3;
             p.attack    	= 0.02f;
             p.decay    	= 0.50f;
             p.sustain    	= 0.10f;
             p.release    	= 0.15f;
             p.osc2On    	= false;
             p.lpfCutoff	= 3557.0f;
             p.lpfStages	= 2;
             p.revDecay		= 1.1f;
             p.revDamp		= 1100.0f;
             p.revMix		= 0.14f;
             p.choVoices	= 2;
             p.choRate		= 0.3f;
             p.choDepth		= 0.6f;
             p.choDelay		= 13.0f;
             p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_LPF);
             applyPreset(p);
        } break;
        case 2: { // preset 2: Home Piano
             Preset p;
             p.synth     	= AUDIO_SYNTH_ADD;
             p.harmonics 	= 5;
             p.attack    	= 0.02f;
             p.decay    	= 0.50f;
             p.sustain    	= 0.15f;
             p.release    	= 0.21f;
             p.osc2On    	= false;
             p.lpfCutoff	= 390.0f;
             p.lpfStages	= 3;
             p.revDecay		= 1.0f;
             p.revDamp		= 5000.0f;
             p.revMix		= 0.55f;
             p.coThreshold  = -60.0f;
             p.coRatio		= 20.0f;
			 p.coKnee		= 12.0f;
			 p.coAttack		= 15.0f;
			 p.coRelease	= 201.0f;
			 p.coMakeup		= 24.0f;
             p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
             applyPreset(p);
       } break;
       case 3: { // preset 3: Dreamy Piano
             Preset p;
             p.synth     	= AUDIO_SYNTH_ADD;
             p.harmonics 	= 5;
             p.attack    	= 0.02f;
             p.decay    	= 0.50f;
             p.sustain    	= 0.15f;
             p.release    	= 0.21f;
             p.osc2On    	= false;
             p.revDecay		= 10.5f;
             p.revDamp		= 1000.0f;
             p.revMix		= 1.00f;
             p.coThreshold  = -60.0f;
             p.coRatio		= 20.0f;
			 p.coKnee		= 12.0f;
			 p.coAttack		= 50.0f;
			 p.coRelease	= 201.0f;
			 p.coMakeup		= 18.0f;
             p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR);
             applyPreset(p);
      } break;
      case 4: { // preset 4: Synth Brass
           	 Preset p;
             p.synth     	= AUDIO_SYNTH_BASIC;
             p.wave			= AUDIO_WAVE_SAW;
             p.osc2Wave     = AUDIO_WAVE_SAW;
             p.attack    	= 0.06f;
             p.decay    	= 0.25f;
             p.sustain    	= 0.70f;
             p.release    	= 0.12f;
             p.osc2On    	= true;
             p.osc2Level	= 0.75f;
			 p.osc2Detune	= 7.0f;
			 p.osc2Semi		= 0.0f;
             p.choVoices	= 4;
             p.choRate		= 0.3f;
             p.choDepth		= 6.0f;
             p.choDelay		= 30.0f;
             p.choMix		= 0.70;
             p.lpfCutoff	= 20000.0f;
             p.lpfStages	= 4;
             p.odGain		= 10.0f;
			 p.odLevel		= 0.12f;
			 p.odTone		= 700.0f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 8.0f;
             p.fxMask    	= fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_OVERDRIVE) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
             applyPreset(p);
      } break;
      case 5: { // preset 5: String ensemble
    	  	 Preset p;
             p.synth     	= AUDIO_SYNTH_ADD;
             p.harmonics	= 6;
             p.attack    	= 0.24f;
             p.decay    	= 0.30f;
             p.sustain    	= 0.80f;
             p.release    	= 0.87f;
             p.osc2On    	= false;
             p.choVoices	= 8;
             p.choRate		= 0.4f;
             p.choDepth		= 6.0f;
             p.choDelay		= 28.0f;
             p.choMix		= 0.60;
             p.lpfCutoff	= 3000.0f;
             p.lpfStages	= 5;
             p.revDamp		= 16000.0f;
             p.revDecay		= 0.9f;
             p.revMix		= 0.5f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 4.0f;
             p.fxMask    	= fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
             applyPreset(p);
      } break;
      case 6: { // preset 6: Finger plucked bass
    	  	 Preset p;
    	  	 p.synth     	= AUDIO_SYNTH_BASIC;
             p.wave			= AUDIO_WAVE_SAW;
             p.osc2Wave     = AUDIO_WAVE_TRAPEZ;
    	  	 p.attack    	= 0.02f;
    	     p.decay    	= 0.24f;
    	 	 p.sustain    	= 0.30f;
    	 	 p.release    	= 0.09f;
    	 	 p.osc2Semi     = -24.0f;
    	 	 p.osc2Level    = 0.49f;
    	 	 p.osc2Detune	= 0.0f;
    	 	 p.osc2On		= true;
    	 	 p.lpfCutoff	= 1100.0f;
    	 	 p.lpfStages	= 8;
    	 	 p.odGain		= 30.0f;
			 p.odLevel		= 0.08f;
			 p.odTone		= 900.0f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = -6.0f;
    	 	 p.fxMask      = fxBit(AUDIO_FX_OVERDRIVE) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
    	 	 applyPreset(p);
      } break;
      case 7: { // preset 7: Synth Flute
    	  	 Preset p;
  	  	 	 p.synth     	= AUDIO_SYNTH_BASIC;
  	  	 	 p.wave			= AUDIO_WAVE_SINE;
  	  	 	 p.attack    	= 0.24f;
  	  	 	 p.decay    	= 0.14f;
  	  	 	 p.sustain    	= 0.75f;
  	  	 	 p.release    	= 0.21f;
  	  	 	 p.lpfCutoff    = 1800.0f;
  	  	 	 p.lpfStages	= 8;
  	  	 	 p.lpfCutoff    = 550.0f;
  	  	   	 p.lpfStages	= 1;
  	  	 	 p.revDamp		= 1000.0f;
  	  	 	 p.revDecay		= 0.7f;
  	  	 	 p.revMix		= 0.5f;
  	  	 	 p.choVoices 	= 4;
  	  	 	 p.choRate		= 1.8f;
  	  	 	 p.choDepth		= 0.5f;
  	  	 	 p.choDelay		= 6.0f;
  	  	 	 p.choMix		= 0.45f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 12.0f;
  	  	 	 p.fxMask    	= fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF) | fxBit(AUDIO_FX_HPF);
  	  	 	 applyPreset(p);
      } break;
      case 8: { // preset 8: An oddly familiar sound?
    	  	 Preset p;
  	  	 	 p.synth     	= AUDIO_SYNTH_BASIC;
   	  	 	 p.wave			= AUDIO_WAVE_SAW;
   	  	 	 p.osc2On		= true;
   	  	 	 p.osc2Wave		= AUDIO_WAVE_SQUARE;
   	  	 	 p.osc2Level	= 1.00f;
   	  	 	 p.osc2Detune	= 6.0f;
   	  	 	 p.osc2Semi		= 24.0f;
   	  	 	 p.attack    	= 0.02f;
   	  	 	 p.decay    	= 0.02f;
   	  	 	 p.sustain    	= 1.00f;
   	  	 	 p.release    	= 0.03f;
   	  	 	 p.revDamp		= 2000.0f;
   	  	 	 p.revDecay		= 0.8f;
   	  	 	 p.revMix		= 0.30f;
   	  	 	 p.diGain		= 30.0f;
   	  	 	 p.diThresh		= 0.63f;
   	  	 	 p.diTone		= 800.0f;
   	  	 	 p.diLevel		= 0.60f;
   	  	 	 p.coThreshold = -12.0f;
   	  	 	 p.coRatio     = 1.2f;
   	  	 	 p.coKnee      = 6.0f;
   	  	 	 p.coAttack    = 20.0f;
   	  	 	 p.coRelease   = 153.0f;
   	  	 	 p.coMakeup    = -16.0f;
   	  	 	 p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_DISTORTION);
   	  	 	 applyPreset(p);
        } break;
      case 9: { // preset 9: Home organ
    	  	 Preset p;
	  	 	 p.synth     	= AUDIO_SYNTH_ADD;
	  	 	 p.harmonics	= 3;
 	  	 	 p.osc2On		= false;
 	  	 	 p.attack    	= 0.02f;
 	  	 	 p.decay    	= 0.02f;
 	  	 	 p.sustain    	= 1.00f;
 	  	 	 p.release    	= 0.12f;
 	  	 	 p.choVoices	= 4;
 	  	 	 p.choRate		= 0.3f;
 	  	 	 p.choDepth		= 0.4f;
 	  	 	 p.choDelay		= 5.0f;
 	  	 	 p.choMix		= 0.50f;
 	  	 	 p.hpfCutoff	= 69.0f;
 	  	 	 p.hpfStages	= 3;
 	  	 	 p.phaRate		= 0.95f;
 	  	 	 p.phaRate		= 0.76f;
 	  	 	 p.phaCenter	= 0.01f;
 	  	 	 p.phaFeedback	= 0.36f;
 	  	 	 p.phaStages    = 8;
 	  	 	 p.phaMix		= 0.5f;
 	  	 	 p.fxMask    	= fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_PHASER) |fxBit(AUDIO_FX_HPF);
 	  	 	 applyPreset(p);
      } break;
      case 10: { // preset 10: Nylon Guitar
    	  	 Preset p;
	  	 	 p.synth     	= AUDIO_SYNTH_ADD;
	  	 	 p.harmonics	= 8;
 	  	 	 p.osc2On		= false;
 	  	 	 p.attack    	= 0.02f;
 	  	 	 p.decay    	= 0.30f;
 	  	 	 p.sustain    	= 0.10f;
 	  	 	 p.release    	= 0.12f;
 	  	 	 p.choVoices	= 2;
 	  	 	 p.choRate		= 1.0f;
 	  	 	 p.choDepth		= 0.1f;
 	  	 	 p.choDelay		= 5.0f;
 	  	 	 p.choMix		= 0.60f;
 	  	 	 p.lpfCutoff	= 3300.0f;
 	  	 	 p.lpfStages	= 4;
 	  	 	 p.revDecay		= 0.4f;
 	  	 	 p.revDamp		= 16000.0f;
 	  	 	 p.revMix		= 0.58f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 6.0f;
 	  	 	 p.fxMask    	= fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_REVERB) |fxBit(AUDIO_FX_LPF);
 	  	 	 applyPreset(p);
      } break;
      case 11: { // preset 11: Marimba
    	  	 Preset p;
	  	 	 p.synth     	= AUDIO_SYNTH_BASIC;
	  	 	 p.wave			= AUDIO_WAVE_SINE;
	  	 	 p.osc2On		= true;
	  	 	 p.osc2Wave		= AUDIO_WAVE_SINE;
	  	 	 p.osc2Semi		= 24.0f;
	  	 	 p.osc2Detune	= 0.0f;
	  	 	 p.osc2Level    = 0.5f;
	  	 	 p.attack    	= 0.02f;
	  	 	 p.decay    	= 0.30f;
	  	 	 p.sustain    	= 0.00f;
	  	 	 p.release    	= 0.09f;
	  	 	 p.lpfCutoff	= 8700.0f;
	  	 	 p.lpfStages	= 8;
	  	 	 p.revDecay		= 0.8f;
	  	 	 p.revDamp		= 5000.0f;
	  	 	 p.revMix		= 0.5f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 4.0f;
	  	 	 p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
	  	 	 applyPreset(p);
     } break;
     case 12: { // preset 12: Bells
    	  	 Preset p;
	  	 	 p.synth     	= AUDIO_SYNTH_BASIC;
	  	 	 p.wave			= AUDIO_WAVE_SINE;
	  	 	 p.osc2On		= true;
	  	 	 p.osc2Wave		= AUDIO_WAVE_SINE;
	  	 	 p.osc2Semi		= 24.0f;
	  	 	 p.osc2Detune	= -22.0f;
	  	 	 p.osc2Level    = 1.0f;
	  	 	 p.attack    	= 0.02f;
	  	 	 p.decay    	= 0.30f;
	  	 	 p.sustain    	= 0.00f;
	  	 	 p.release    	= 0.09f;
	  	 	 p.hpfCutoff	= 160.0f;
	  	 	 p.hpfStages	= 8;
	  	 	 p.revDecay		= 2.0f;
	  	 	 p.revDamp		= 5000.0f;
	  	 	 p.revMix		= 0.5f;
	  	 	 p.dlyBpm		= 100.0f;
	  	 	 p.dlyNote		= 8;
	  	 	 p.dlyRepeats	= 10;
	  	 	 p.dlyDamping	= 0.3f;
          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = 4.0f;
	  	 	 p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_DELAY) | fxBit(AUDIO_FX_HPF);
	  	 	 applyPreset(p);
      } break;
      case 13: { // preset 13: Church Organs
    	  	 Preset p;
	  	 	 p.synth     	= AUDIO_SYNTH_BASIC;
	  	 	 p.wave			= AUDIO_WAVE_TRAPEZ;
	  	 	 p.osc2On		= true;
	  	 	 p.osc2Wave		= AUDIO_WAVE_TRAPEZ;
	  	 	 p.osc2Semi		= -12.0f;
	  	 	 p.osc2Detune	= 7.0f;
	  	 	 p.osc2Level    = 1.0f;
	  	 	 p.attack    	= 0.02f;
	  	 	 p.decay    	= 0.20f;
	  	 	 p.sustain    	= 0.75f;
	  	 	 p.release    	= 0.21f;
	  	 	 p.lpfCutoff	= 10024.0f;
	  	 	 p.lpfStages	= 7;
	  	 	 p.hpfCutoff	= 20.0f;
	  	 	 p.hpfStages	= 1;
	  	 	 p.revDecay		= 2.1f;
	  	 	 p.revDamp		= 16000.0f;
	  	 	 p.revMix		= 1.0f;
	  	 	 p.flaRate		= 0.05f;
	  	 	 p.flaDepth		= 6.3f;
	  	 	 p.flaDelay 	= 0.5f;
	  	 	 p.flaFeedback  = -90.0f;
	  	 	 p.flaMix		= 0.7f;
	  	 	 p.fxMask    	= fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_FLANGER) | fxBit(AUDIO_FX_HPF) | fxBit(AUDIO_FX_LPF);
	  	 	 applyPreset(p);
      } break;
      case 14: { // Hypno Phaser
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SAW;
          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SQUARE;
          	 p.osc2Level = 0.45f;
          	 p.osc2Detune = 5.0f;

          	 p.attack = 0.15f;
          	 p.decay = 0.4f;
          	 p.sustain = 0.7f;
          	 p.release = 0.5f;

          	 p.lpfCutoff = 4500.0f;
          	 p.lpfStages = 4;

          	 p.phaRate = 0.12f;
          	 p.phaDepth = 0.95f;
          	 p.phaCenter = 0.04f;
          	 p.phaFeedback = 0.55f;
          	 p.phaStages = 8;
          	 p.phaMix = 0.85f;

          	 p.fxMask = fxBit(AUDIO_FX_PHASER) | fxBit(AUDIO_FX_LPF);

          	 applyPreset(p);
      } break;

      case 15: { // Resonant Phaser
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SAW;

          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SAW;
          	 p.osc2Level = 0.4f;
          	 p.osc2Detune = 7.0f;

          	 p.attack = 0.02f;
          	 p.decay = 0.3f;
          	 p.sustain = 0.65f;
          	 p.release = 0.2f;

          	 p.lpfCutoff = 7000.0f;
          	 p.lpfStages = 2;

          	 p.phaRate = 0.75f;
          	 p.phaDepth = 1.0f;
          	 p.phaCenter = 0.015f;
          	 p.phaFeedback = 0.65f;
          	 p.phaStages = 8;
          	 p.phaMix = 0.9f;

          	 p.flaRate = 0.30f;
          	 p.flaDepth = 10.0f;
          	 p.flaDelay = 0.4f;
          	 p.flaFeedback = 0.42f;
          	 p.flaMix = 0.7f;

          	 p.fxMask = fxBit(AUDIO_FX_PHASER) | fxBit(AUDIO_FX_FLANGER) | fxBit(AUDIO_FX_LPF);
          	 applyPreset(p);
      } break;

      case 16: { // Jet Flanger
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SAW;

          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SQUARE;
          	 p.osc2Level = 0.5f;
          	 p.osc2Detune = 4.0f;

          	 p.attack = 0.05f;
          	 p.decay = 0.4f;
          	 p.sustain = 0.8f;
          	 p.release = 0.6f;

          	 p.lpfCutoff = 9000.0f;
          	 p.lpfStages = 2;

          	 p.flaRate = 0.18f;
          	 p.flaDepth = 9.0f;
          	 p.flaDelay = 0.4f;
          	 p.flaFeedback = 0.55f;
          	 p.flaMix = 0.8f;

          	 p.revDecay = 1.0f;
          	 p.revDamp = 5000.0f;
          	 p.revMix = 0.15f;

          	 p.fxMask = fxBit(AUDIO_FX_FLANGER) | fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_LPF);
          	 applyPreset(p);
      } break;

      case 17: { // Metallic Flanger
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SQUARE;

          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SAW;
          	 p.osc2Semi = 12.0f;
          	 p.osc2Level = 0.4f;

          	 p.attack = 0.005f;
          	 p.decay = 0.2f;
          	 p.sustain = 0.35f;
          	 p.release = 0.1f;

          	 p.hpfCutoff = 100.0f;
          	 p.hpfStages = 2;

          	 p.flaRate = 1.1f;
          	 p.flaDepth = 5.0f;
          	 p.flaDelay = 0.2f;
          	 p.flaFeedback = 0.65f;
          	 p.flaMix = 0.85f;

          	 p.fxMask = fxBit(AUDIO_FX_FLANGER) | fxBit(AUDIO_FX_HPF);
          	 applyPreset(p);
      } break;

      case 18: { // Analog Choir
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_ADD;
          	 p.harmonics = 4;
          	 p.osc2On = false;

          	 p.attack = 0.45f;
          	 p.decay = 0.5f;
          	 p.sustain = 0.9f;
          	 p.release = 1.2f;

          	 p.lpfCutoff = 3000.0f;
          	 p.lpfStages = 1;

          	 p.choVoices = 8;
          	 p.choRate = 0.18f;
          	 p.choDepth = 7.0f;
          	 p.choDelay = 32.0f;
          	 p.choMix = 0.9f;


          	 p.revDecay = 1.8f;
          	 p.revDamp = 16000.0f;
          	 p.revMix = 0.25f;

          	 p.fxMask = fxBit(AUDIO_FX_CHORUS) | fxBit(AUDIO_FX_REVERB) | fxBit(AUDIO_FX_LPF);
          	 applyPreset(p);
      } break;

      case 19: { // Sub Octave Metal Bass
    	     Preset p;
    	     p.synth = AUDIO_SYNTH_BASIC;

    	     p.wave = AUDIO_WAVE_SAW;

    	     p.osc2On = true;
    	     p.osc2Wave = AUDIO_WAVE_SQUARE;
    	     p.osc2Semi = -12.0f;
    	     p.osc2Level = 0.45f;
    	     p.osc2Detune = 9.0f;

    	     p.attack = 0.001f;
    	     p.decay = 0.12f;
    	     p.sustain = 0.85f;
    	     p.release = 0.08f;

    	     p.lpfCutoff = 3800.0f;
    	     p.lpfStages = 4;

    	     p.diGain = 42.0f;
    	     p.diThresh = 0.35f;
    	     p.diTone = 2800.0f;
    	     p.diLevel = 0.65f;

    	     p.odGain = 25.0f;
    	     p.odTone = 3500.0f;
    	     p.odLevel = 0.3f;

          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = -18.0f;

          	 p.fxMask = fxBit(AUDIO_FX_DISTORTION) | fxBit(AUDIO_FX_OVERDRIVE) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);
          	 applyPreset(p);
      } break;

      case 20: { // Iron Fuzz
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SAW;

          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SQUARE;
          	 p.osc2Level = 0.65f;
          	 p.osc2Detune = 5.0f;

          	 p.attack = 0.005f;
          	 p.decay = 0.25f;
          	 p.sustain = 0.7f;
          	 p.release = 0.15f;

          	 p.lpfCutoff = 5500.0f;
          	 p.lpfStages = 4;

          	 p.diGain = 35.0f;
          	 p.diThresh = 0.45f;
          	 p.diTone = 4500.0f;
          	 p.diLevel = 0.45f;

          	 p.coThreshold = -20.0f;
          	 p.coRatio = 3.0f;
          	 p.coKnee = 6.0f;
          	 p.coAttack = 8.0f;
          	 p.coRelease = 100.0f;
          	 p.coMakeup = -12.0f;

          	 p.fxMask = fxBit(AUDIO_FX_DISTORTION) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_LPF);

          	 applyPreset(p);
      } break;

      case 21: { // Industrial Reactor
          	 Preset p;

          	 p.synth = AUDIO_SYNTH_BASIC;
          	 p.wave = AUDIO_WAVE_SAW;

          	 p.osc2On = true;
          	 p.osc2Wave = AUDIO_WAVE_SQUARE;
          	 p.osc2Semi = -12.0f;
          	 p.osc2Level = 0.8f;

          	 p.attack = 0.003f;
          	 p.decay = 0.15f;
          	 p.sustain = 0.65f;
          	 p.release = 0.08f;

          	 p.lpfCutoff = 3000.0f;
          	 p.lpfStages = 8;

          	 p.hpfCutoff = 35.0f;
          	 p.hpfStages = 1;

          	 p.diGain = 38.0f;
          	 p.diThresh = 0.4f;
          	 p.diTone = 1800.0f;
          	 p.diLevel = 0.5f;

          	 p.phaRate = 0.4f;
          	 p.phaDepth = 0.8f;
          	 p.phaCenter = 0.025f;
          	 p.phaFeedback = 0.5f;
          	 p.phaStages = 8;
          	 p.phaMix = 0.35f;

          	 p.coThreshold = -12.0f;
	  	 	 p.coRatio     = 1.2f;
	  	 	 p.coKnee      = 6.0f;
	  	 	 p.coAttack    = 20.0f;
	  	 	 p.coRelease   = 153.0f;
	  	 	 p.coMakeup    = -16.0f;

	  	 	 p.fxMask = fxBit(AUDIO_FX_DISTORTION) | fxBit(AUDIO_FX_COMPRESSOR) | fxBit(AUDIO_FX_PHASER) | fxBit(AUDIO_FX_LPF) | fxBit(AUDIO_FX_HPF);
	  	 	 applyPreset(p);
      } break;

      default: break;
        }
    }
}

void Screen2View::handleTickEvent() {
    bool c = midi_is_connected();
    if (c != midiShown) {
        midiShown = c;
        MIDIstatus.setVisible(c);
        MIDIstatus.invalidate();
    }

    if (wrapTarget >= 0 && --wrapDelay == 0) {
        presets.setSelectedPage(wrapTarget);
        presets.invalidate();
        wrapTarget = -1;
    }

    int page = presets.getSelectedPage();
    if (page != lastPage) {
        lastPage = page;
        s_presetPage = page;
        loadPreset(page);
    }
}
