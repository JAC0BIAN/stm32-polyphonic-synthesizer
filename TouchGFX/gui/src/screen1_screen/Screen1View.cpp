#include <gui/screen1_screen/Screen1View.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Texts.hpp>
#include <gui/common/FrontendApplication.hpp>
#include <touchgfx/Unicode.hpp>
#include <cmath>

static void setVis(touchgfx::Drawable& d, bool v)
{
    d.invalidate();
    d.setVisible(v);
    d.invalidate();
}

static void relayout(touchgfx::TextArea& t)
{
    t.invalidate();
    t.resizeToCurrentText();
    t.invalidate();
}

static float sliderToDecay(int v)   { return 0.2f * powf(100.0f, v / 100.0f); }
static int   decayToSlider(float t) { return (int)lroundf(100.0f * logf(t / 0.2f) / logf(100.0f)); }
static float sliderToDamp(int v)    { return 1000.0f * powf(16.0f, v / 100.0f); }
static int   dampToSlider(float f)  { return (int)lroundf(100.0f * logf(f / 1000.0f) / logf(16.0f)); }

static const char* const DELAY_NOTE_NAMES[11] = { "1/1", "1/2", "1/4 D", "1/4", "1/4 T", "1/8 D", "1/8", "1/8 T", "1/16 D", "1/16", "1/16 T"};

static float sliderToTone(int v)   { return 500.0f * powf(40.0f, v / 100.0f); }
static int   toneToSlider(float f) { return (int)lroundf(100.0f * logf(f / 500.0f) / logf(40.0f)); }

static float sliderToRatio(int v)     { return powf(20.0f, v / 100.0f); }                 // 1 .. 20
static int   ratioToSlider(float r)   { return (int)lroundf(100.0f * logf(r) / logf(20.0f)); }
static float sliderToAttack(int v)    { return powf(200.0f, v / 100.0f); }                // 1 .. 200 ms
static int   attackToSlider(float t)  { return (int)lroundf(100.0f * logf(t) / logf(200.0f)); }
static float sliderToRelease(int v)   { return 20.0f * powf(50.0f, v / 100.0f); }         // 20 .. 1000 ms
static int   releaseToSlider(float t) { return (int)lroundf(100.0f * logf(t / 20.0f) / logf(50.0f)); }

Screen1View::Screen1View()
{
	reverbButton.forceState(audio_get_effect(AUDIO_FX_REVERB));
    reverbButton.invalidate();

    delayButton.forceState(audio_get_effect(AUDIO_FX_DELAY));
    delayButton.invalidate();

    chorusButton.forceState(audio_get_effect(AUDIO_FX_CHORUS));
    chorusButton.invalidate();

    flangerButton.forceState(audio_get_effect(AUDIO_FX_FLANGER));
    flangerButton.invalidate();

    phaserButton.forceState(audio_get_effect(AUDIO_FX_PHASER));
    phaserButton.invalidate();

    overdriveButton.forceState(audio_get_effect(AUDIO_FX_OVERDRIVE));
    overdriveButton.invalidate();

    distortionButton.forceState(audio_get_effect(AUDIO_FX_DISTORTION));
    distortionButton.invalidate();

    compressorButton.forceState(audio_get_effect(AUDIO_FX_COMPRESSOR));
    compressorButton.invalidate();

    volumeButton.forceState(audio_get_mute());
    volumeButton.invalidate();
}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();

    volume.setValue((int)(audio_get_volume() * 100.0f + 0.5f));
    volume.invalidate();

    language.forceState(touchgfx::Texts::getLanguage() == PL);
    language.invalidate();

    midiShown = midi_is_connected();
    MIDIstatus.setVisible(midiShown);
    MIDIstatus.invalidate();

    reverbDecaySlider.setValue(decayToSlider(audio_get_reverb_decay()));
    reverbDampingSlider.setValue(dampToSlider(audio_get_reverb_damping()));
    reverbMixSlider.setValue((int)lroundf(audio_get_reverb_mix() * 100.0f));
    updateReverbLabels();

    delayBPMSlider.setValue((int)lroundf(audio_get_delay_bpm()));
    delayNoteSlider.setValue((int)audio_get_delay_note());
    delayRepeatsSlider.setValue((int)audio_get_delay_repeats());
    delayDampingSlider.setValue((int)lroundf((1.0f - audio_get_delay_damping()) * 100.0f));
    updateDelayLabels();

    chorusVoicesSlider.setValue((int)audio_get_chorus_voices());
    chorusRateSlider.setValue((int)lroundf(audio_get_chorus_rate() * 10.0f));
    chorusDepthSlider.setValue((int)lroundf(audio_get_chorus_depth() * 10.0f));
    chorusDelaySlider.setValue((int)lroundf(audio_get_chorus_delay()));
    chorusMixSlider.setValue((int)lroundf(audio_get_chorus_mix() * 100.0f));
    updateChorusLabels();

    flangerRateSlider.setValue((int)lroundf(audio_get_flanger_rate() * 20.0f));
    flangerDepthSlider.setValue((int)lroundf(audio_get_flanger_depth() * 10.0f));
    flangerDelaySlider.setValue((int)lroundf(audio_get_flanger_delay() * 10.0f));
    flangerFeedbackSlider.setValue((int)lroundf(audio_get_flanger_feedback() * 100.0f));
    flangerMixSlider.setValue((int)lroundf(audio_get_flanger_mix() * 100.0f));
    updateFlangerLabels();

    phaserRateSlider.setValue((int)lroundf(audio_get_phaser_rate() * 20.0f));
    phaserDepthSlider.setValue((int)lroundf(audio_get_phaser_depth() * 100.0f));
    phaserCenterSlider.setValue((int)lroundf(audio_get_phaser_center() * 100.0f));
    phaserFeedbackSlider.setValue((int)lroundf(audio_get_phaser_feedback() * 100.0f));
    phaserStagesSlider.setValue((int)audio_get_phaser_stages());
    phaserMixSlider.setValue((int)lroundf(audio_get_phaser_mix() * 100.0f));
    updatePhaserLabels();

    distortionGainSlider.setValue((int)lroundf(audio_get_distortion_gain()));
    distortionThreshSlider.setValue((int)lroundf(audio_get_distortion_thresh() * 100.0f));
    distortionToneSlider.setValue(toneToSlider(audio_get_distortion_tone()));
    distortionLevelSlider.setValue((int)lroundf(audio_get_distortion_level() * 100.0f));
    updateDistortionLabels();

    overdriveGainSlider.setValue((int)lroundf(audio_get_overdrive_gain()));
    overdriveToneSlider.setValue(toneToSlider(audio_get_overdrive_tone()));
    overdriveLevelSlider.setValue((int)lroundf(audio_get_overdrive_level() * 100.0f));
    updateOverdriveLabels();

    compressorThresholdSlider.setValue((int)lroundf(-audio_get_compressor_threshold()));
    compressorRatioSlider.setValue(ratioToSlider(audio_get_compressor_ratio()));
    compressorKneeSlider.setValue((int)lroundf(audio_get_compressor_knee()));
    compressorAttackSlider.setValue(attackToSlider(audio_get_compressor_attack()));
    compressorReleaseSlider.setValue(releaseToSlider(audio_get_compressor_release()));
    compressorMakeupSlider.setValue((int)lroundf(audio_get_compressor_makeup()));
    updateCompressorLabels();

    showPanel(PANEL_NONE);
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::showPanel(EffectPanel p)
{
    activePanel = p;
    setVis(effectsContainer,   p == PANEL_NONE);
    setVis(reverbSliders,      p == PANEL_REVERB);
    setVis(delaySliders,       p == PANEL_DELAY);
    setVis(chorusSliders,      p == PANEL_CHORUS);
    setVis(flangerSliders,     p == PANEL_FLANGER);
    setVis(phaserSliders,      p == PANEL_PHASER);
    setVis(overdriveSliders,   p == PANEL_OVERDRIVE);
    setVis(distortionSliders,  p == PANEL_DISTORTION);
    setVis(compressorSliders,  p == PANEL_COMPRESSOR);
    setVis(effectsBackButton,  p != PANEL_NONE);
}

void Screen1View::editReverbClicked()     { showPanel(PANEL_REVERB); }
void Screen1View::editDelayClicked()      { showPanel(PANEL_DELAY); }
void Screen1View::editChorusClicked()     { showPanel(PANEL_CHORUS); }
void Screen1View::editFlangerClicked()    { showPanel(PANEL_FLANGER); }
void Screen1View::editPhaserClicked()     { showPanel(PANEL_PHASER); }
void Screen1View::editOverdriveClicked()  { showPanel(PANEL_OVERDRIVE); }
void Screen1View::editDistortionClicked() { showPanel(PANEL_DISTORTION); }
void Screen1View::editCompressorClicked() { showPanel(PANEL_COMPRESSOR); }
void Screen1View::effectsBack()           { showPanel(PANEL_NONE); }

void Screen1View::updateReverbLabels()
{
    int dt = (int)lroundf(audio_get_reverb_decay() * 10.0f);
    Unicode::snprintf(reverbDecayValueBuffer, REVERBDECAYVALUE_SIZE, "%d.%d", dt / 10, dt % 10);
    relayout(reverbDecayValue);

    int kt = (int)lroundf(audio_get_reverb_damping() / 100.0f);
    Unicode::snprintf(reverbDampingValueBuffer, REVERBDAMPINGVALUE_SIZE, "%d.%d", kt / 10, kt % 10);
    relayout(reverbDampingValue);

    Unicode::snprintf(reverbMixValueBuffer, REVERBMIXVALUE_SIZE, "%d", (int)lroundf(audio_get_reverb_mix() * 100.0f));
    relayout(reverbMixValue);
}

void Screen1View::reverbDecayChanged(int v)   { audio_set_reverb_decay(sliderToDecay(v));  updateReverbLabels(); }
void Screen1View::reverbDampingChanged(int v) { audio_set_reverb_damping(sliderToDamp(v)); updateReverbLabels(); }
void Screen1View::reverbMixChanged(int v)     { audio_set_reverb_mix(v / 100.0f);          updateReverbLabels(); }

void Screen1View::updateDelayLabels()
{
    Unicode::snprintf(delayBPMValueBuffer, DELAYBPMVALUE_SIZE, "%d", (int)lroundf(audio_get_delay_bpm()));
    relayout(delayBPMValue);

    uint8_t n = audio_get_delay_note();
    if (n > 10) n = 10;
    Unicode::fromUTF8((const uint8_t*)DELAY_NOTE_NAMES[n], delayNoteValueBuffer, DELAYNOTEVALUE_SIZE);
    relayout(delayNoteValue);

    Unicode::snprintf(delayRepeatValueBuffer, DELAYREPEATVALUE_SIZE, "%d", (int)audio_get_delay_repeats());
    relayout(delayRepeatValue);

    Unicode::snprintf(delayDampingValueBuffer, DELAYDAMPINGVALUE_SIZE, "%d", (int)lroundf((1.0f - audio_get_delay_damping()) * 100.0f));
    relayout(delayDampingValue);
}

void Screen1View::delayBPMChanged(int v)      { audio_set_delay_bpm((float)v);         			updateDelayLabels(); }
void Screen1View::delayNoteChanged(int v)     { audio_set_delay_note((uint8_t)v);      			updateDelayLabels(); }
void Screen1View::delayRepeatsChanged(int v)  { audio_set_delay_repeats((uint8_t)v);   			updateDelayLabels(); }
void Screen1View::delayDampingChanged(int v)  { audio_set_delay_damping(1.0f - v / 100.0f);   	updateDelayLabels(); }

void Screen1View::updateChorusLabels()
{
    Unicode::snprintf(chorusVoicesValueBuffer, CHORUSVOICESVALUE_SIZE, "%d", (int)audio_get_chorus_voices());
    relayout(chorusVoicesValue);

    int r = (int)lroundf(audio_get_chorus_rate() * 10.0f);
    Unicode::snprintf(chorusRateValueBuffer, CHORUSRATEVALUE_SIZE, "%d.%d", r / 10, r % 10);
    relayout(chorusRateValue);

    int d = (int)lroundf(audio_get_chorus_depth() * 10.0f);
    Unicode::snprintf(chorusDepthValueBuffer, CHORUSDEPTHVALUE_SIZE, "%d.%d", d / 10, d % 10);
    relayout(chorusDepthValue);

    Unicode::snprintf(chorusDelayValueBuffer, CHORUSDELAYVALUE_SIZE, "%d", (int)lroundf(audio_get_chorus_delay()));
    relayout(chorusDelayValue);

    Unicode::snprintf(chorusMixValueBuffer, CHORUSMIXVALUE_SIZE, "%d", (int)lroundf(audio_get_chorus_mix() * 100.0f));
    relayout(chorusMixValue);
}

void Screen1View::chorusVoicesChanged(int v) { audio_set_chorus_voices((uint8_t)v);  updateChorusLabels(); }
void Screen1View::chorusRateChanged(int v)   { audio_set_chorus_rate(v / 10.0f);     updateChorusLabels(); }
void Screen1View::chorusDepthChanged(int v)  { audio_set_chorus_depth(v / 10.0f);    updateChorusLabels(); }
void Screen1View::chorusDelayChanged(int v)  { audio_set_chorus_delay((float)v);     updateChorusLabels(); }
void Screen1View::chorusMixChanged(int v)    { audio_set_chorus_mix(v / 100.0f);     updateChorusLabels(); }

void Screen1View::updateFlangerLabels()
{
    int r = (int)lroundf(audio_get_flanger_rate() * 100.0f);
    Unicode::snprintf(flangerRateValueBuffer, FLANGERRATEVALUE_SIZE, "%d.%d%d", r / 100, (r / 10) % 10, r % 10);
    relayout(flangerRateValue);

    int d = (int)lroundf(audio_get_flanger_depth() * 10.0f);
    Unicode::snprintf(flangerDepthValueBuffer, FLANGERDEPTHVALUE_SIZE, "%d.%d", d / 10, d % 10);
    relayout(flangerDepthValue);

    int m = (int)lroundf(audio_get_flanger_delay() * 10.0f);
    Unicode::snprintf(flangerDelayValueBuffer, FLANGERDELAYVALUE_SIZE, "%d.%d", m / 10, m % 10);
    relayout(flangerDelayValue);

    Unicode::snprintf(flangerFeedbackValueBuffer, FLANGERFEEDBACKVALUE_SIZE, "%d", (int)lroundf(audio_get_flanger_feedback() * 100.0f));
    relayout(flangerFeedbackValue);

    Unicode::snprintf(flangerMixValueBuffer, FLANGERMIXVALUE_SIZE, "%d", (int)lroundf(audio_get_flanger_mix() * 100.0f));
    relayout(flangerMixValue);
}

void Screen1View::flangerRateChanged(int v)     { audio_set_flanger_rate(v / 20.0f);      updateFlangerLabels(); }
void Screen1View::flangerDepthChanged(int v)    { audio_set_flanger_depth(v / 10.0f);     updateFlangerLabels(); }
void Screen1View::flangerDelayChanged(int v)    { audio_set_flanger_delay(v / 10.0f);     updateFlangerLabels(); }
void Screen1View::flangerFeedbackChanged(int v) { audio_set_flanger_feedback(v / 100.0f); updateFlangerLabels(); }
void Screen1View::flangerMixChanged(int v)      { audio_set_flanger_mix(v / 100.0f);      updateFlangerLabels(); }

void Screen1View::updatePhaserLabels()
{
    int r = (int)lroundf(audio_get_phaser_rate() * 100.0f);
    Unicode::snprintf(phaserRateValueBuffer, PHASERRATEVALUE_SIZE, "%d.%d%d", r / 100, (r / 10) % 10, r % 10);
    relayout(phaserRateValue);

    Unicode::snprintf(phaserDepthValueBuffer, PHASERDEPTHVALUE_SIZE, "%d", (int)lroundf(audio_get_phaser_depth() * 100.0f));
    relayout(phaserDepthValue);

    Unicode::snprintf(phaserCenterValueBuffer, PHASERCENTERVALUE_SIZE, "%d", (int)lroundf(audio_get_phaser_center() * 100.0f));
    relayout(phaserCenterValue);

    Unicode::snprintf(phaserFeedbackValueBuffer, PHASERFEEDBACKVALUE_SIZE, "%d", (int)lroundf(audio_get_phaser_feedback() * 100.0f));
    relayout(phaserFeedbackValue);

    Unicode::snprintf(phaserStagesValueBuffer, PHASERSTAGESVALUE_SIZE, "%d", (int)audio_get_phaser_stages());
    relayout(phaserStagesValue);

    Unicode::snprintf(phaserMixValueBuffer, PHASERMIXVALUE_SIZE, "%d", (int)lroundf(audio_get_phaser_mix() * 50.0f));
    relayout(phaserMixValue);
}

void Screen1View::phaserRateChanged(int v)     { audio_set_phaser_rate(v / 20.0f);      updatePhaserLabels(); }
void Screen1View::phaserDepthChanged(int v)    { audio_set_phaser_depth(v / 100.0f);    updatePhaserLabels(); }
void Screen1View::phaserCenterChanged(int v)   { audio_set_phaser_center(v / 100.0f);   updatePhaserLabels(); }
void Screen1View::phaserFeedbackChanged(int v) { audio_set_phaser_feedback(v / 100.0f); updatePhaserLabels(); }
void Screen1View::phaserStagesChanged(int v)   { audio_set_phaser_stages((uint8_t)v);   updatePhaserLabels(); }
void Screen1View::phaserMixChanged(int v)      { audio_set_phaser_mix(v / 100.0f);      updatePhaserLabels(); }

void Screen1View::updateDistortionLabels()
{
    Unicode::snprintf(distortionGainValueBuffer, DISTORTIONGAINVALUE_SIZE, "%d", (int)lroundf(audio_get_distortion_gain()));
    relayout(distortionGainValue);

    Unicode::snprintf(distortionThreshValueBuffer, DISTORTIONTHRESHVALUE_SIZE, "%d", (int)lroundf(audio_get_distortion_thresh() * 100.0f));
    relayout(distortionThreshValue);

    int kt = (int)lroundf(audio_get_distortion_tone() / 100.0f);
    Unicode::snprintf(distortionToneValueBuffer, DISTORTIONTONEVALUE_SIZE, "%d.%d", kt / 10, kt % 10);
    relayout(distortionToneValue);

    Unicode::snprintf(distortionLevelValueBuffer, DISTORTIONLEVELVALUE_SIZE, "%d", (int)lroundf(audio_get_distortion_level() * 100.0f));
    relayout(distortionLevelValue);
}

void Screen1View::distortionGainChanged(int v)   { audio_set_distortion_gain((float)v);        updateDistortionLabels(); }
void Screen1View::distortionThreshChanged(int v) { audio_set_distortion_thresh(v / 100.0f);    updateDistortionLabels(); }
void Screen1View::distortionToneChanged(int v)   { audio_set_distortion_tone(sliderToTone(v)); updateDistortionLabels(); }
void Screen1View::distortionLevelChanged(int v)  { audio_set_distortion_level(v / 100.0f);     updateDistortionLabels(); }

void Screen1View::updateOverdriveLabels()
{
    Unicode::snprintf(overdriveGainValueBuffer, OVERDRIVEGAINVALUE_SIZE, "%d", (int)lroundf(audio_get_overdrive_gain()));
    relayout(overdriveGainValue);

    int kt = (int)lroundf(audio_get_overdrive_tone() / 100.0f);
    Unicode::snprintf(overdriveToneValueBuffer, OVERDRIVETONEVALUE_SIZE, "%d.%d", kt / 10, kt % 10);
    relayout(overdriveToneValue);

    Unicode::snprintf(overdriveLevelValueBuffer, OVERDRIVELEVELVALUE_SIZE, "%d", (int)lroundf(audio_get_overdrive_level() * 100.0f));
    relayout(overdriveLevelValue);
}

void Screen1View::overdriveGainChanged(int v)  { audio_set_overdrive_gain((float)v);        updateOverdriveLabels(); }
void Screen1View::overdriveToneChanged(int v)  { audio_set_overdrive_tone(sliderToTone(v)); updateOverdriveLabels(); }
void Screen1View::overdriveLevelChanged(int v) { audio_set_overdrive_level(v / 100.0f);     updateOverdriveLabels(); }

void Screen1View::updateCompressorLabels()
{
    Unicode::snprintf(compressorThresholdValueBuffer, COMPRESSORTHRESHOLDVALUE_SIZE, "%d", (int)lroundf(audio_get_compressor_threshold()));
    relayout(compressorThresholdValue);

    int r = (int)lroundf(audio_get_compressor_ratio() * 10.0f);
    Unicode::snprintf(compressorRatioValueBuffer, COMPRESSORRATIOVALUE_SIZE, "%d.%d", r / 10, r % 10);
    relayout(compressorRatioValue);

    Unicode::snprintf(compressorKneeValueBuffer, COMPRESSORKNEEVALUE_SIZE, "%d", (int)lroundf(audio_get_compressor_knee()));
    relayout(compressorKneeValue);

    Unicode::snprintf(compressorAttackValueBuffer, COMPRESSORATTACKVALUE_SIZE, "%d", (int)lroundf(audio_get_compressor_attack()));
    relayout(compressorAttackValue);

    Unicode::snprintf(compressorReleaseValueBuffer, COMPRESSORRELEASEVALUE_SIZE, "%d", (int)lroundf(audio_get_compressor_release()));
    relayout(compressorReleaseValue);

    Unicode::snprintf(compressorMakeupValueBuffer, COMPRESSORMAKEUPVALUE_SIZE, "%d", (int)lroundf(audio_get_compressor_makeup()));
    relayout(compressorMakeupValue);
}

void Screen1View::compressorThresholdChanged(int v) { audio_set_compressor_threshold(-(float)v);     updateCompressorLabels(); }
void Screen1View::compressorRatioChanged(int v)     { audio_set_compressor_ratio(sliderToRatio(v));  updateCompressorLabels(); }
void Screen1View::compressorKneeChanged(int v)      { audio_set_compressor_knee((float)v);           updateCompressorLabels(); }
void Screen1View::compressorAttackChanged(int v)    { audio_set_compressor_attack(sliderToAttack(v));   updateCompressorLabels(); }
void Screen1View::compressorReleaseChanged(int v)   { audio_set_compressor_release(sliderToRelease(v)); updateCompressorLabels(); }
void Screen1View::compressorMakeupChanged(int v)    { audio_set_compressor_makeup((float)v);         updateCompressorLabels(); }

void Screen1View::reverbToggled()
{
    audio_set_effect(AUDIO_FX_REVERB, reverbButton.getState());
}

void Screen1View::delayToggled()
{
    audio_set_effect(AUDIO_FX_DELAY, delayButton.getState());
}

void Screen1View::chorusToggled()
{
    audio_set_effect(AUDIO_FX_CHORUS, chorusButton.getState());
}

void Screen1View::flangerToggled()
{
    audio_set_effect(AUDIO_FX_FLANGER, flangerButton.getState());
}

void Screen1View::phaserToggled()
{
    audio_set_effect(AUDIO_FX_PHASER, phaserButton.getState());
}

void Screen1View::overdriveToggled()
{
    audio_set_effect(AUDIO_FX_OVERDRIVE, overdriveButton.getState());
}

void Screen1View::distortionToggled()
{
    audio_set_effect(AUDIO_FX_DISTORTION, distortionButton.getState());
}

void Screen1View::compressorToggled()
{
    audio_set_effect(AUDIO_FX_COMPRESSOR, compressorButton.getState());
}

void Screen1View::volumeChanged(int value) {
    audio_set_volume(value / 100.0f);
}

void Screen1View::muteToggled()
{
    audio_set_mute(volumeButton.getState());
}

void Screen1View::toggleLanguage()
{
    touchgfx::Texts::setLanguage(touchgfx::Texts::getLanguage() == GB ? PL : GB);

    reverbText.resizeToCurrentText();
    delayText.resizeToCurrentText();
    chorusText.resizeToCurrentText();
    flangerText.resizeToCurrentText();
    phaserText.resizeToCurrentText();
    overdriveText.resizeToCurrentText();
    distortionText.resizeToCurrentText();
    compressorText.resizeToCurrentText();

    langText.resizeToCurrentText();
    infoText.resizeToCurrentText();

    reverbMixValue.resizeToCurrentText();
	reverbDecayValue.resizeToCurrentText();
	reverbDampingValue.resizeToCurrentText();

	delayBPMValue.resizeToCurrentText();
	delayNoteValue.resizeToCurrentText();
	delayRepeatValue.resizeToCurrentText();
	delayDampingValue.resizeToCurrentText();

	chorusVoicesValue.resizeToCurrentText();
	chorusRateValue.resizeToCurrentText();
	chorusDepthValue.resizeToCurrentText();
	chorusDelayValue.resizeToCurrentText();
	chorusMixValue.resizeToCurrentText();

	flangerFeedbackValue.resizeToCurrentText();
	flangerRateValue.resizeToCurrentText();
	flangerDepthValue.resizeToCurrentText();
	flangerDelayValue.resizeToCurrentText();
	flangerMixValue.resizeToCurrentText();

	phaserFeedbackValue.resizeToCurrentText();
	phaserDepthValue.resizeToCurrentText();
	phaserRateValue.resizeToCurrentText();
	phaserCenterValue.resizeToCurrentText();
	phaserStagesValue.resizeToCurrentText();
	phaserMixValue.resizeToCurrentText();

	distortionGainValue.resizeToCurrentText();
	distortionThreshValue.resizeToCurrentText();
	distortionToneValue.resizeToCurrentText();
	distortionLevelValue.resizeToCurrentText();

	overdriveGainValue.resizeToCurrentText();
	overdriveToneValue.resizeToCurrentText();
	overdriveLevelValue.resizeToCurrentText();

	compressorThresholdValue.resizeToCurrentText();
	compressorRatioValue.resizeToCurrentText();
	compressorKneeValue.resizeToCurrentText();
	compressorAttackValue.resizeToCurrentText();
	compressorReleaseValue.resizeToCurrentText();
	compressorMakeupValue.resizeToCurrentText();
    invalidate();
}

/*void Screen1View::handleGestureEvent(const touchgfx::GestureEvent& evt)
{
    if (evt.getType() == touchgfx::GestureEvent::SWIPE_HORIZONTAL)
    {
        int16_t v = evt.getVelocity();

        if (v < -5)
        {
        	application().gotoScreen2ScreenNoTransition();
        }
        else if (v > 5)
        {
        	application().gotoScreen0ScreenNoTransition();
        }
    }
    Screen1ViewBase::handleGestureEvent(evt);
}*/

void Screen1View::handleTickEvent()
{
    bool c = midi_is_connected();
    if (c != midiShown)
    {
        midiShown = c;
        MIDIstatus.setVisible(c);
        MIDIstatus.invalidate();
    }
}
