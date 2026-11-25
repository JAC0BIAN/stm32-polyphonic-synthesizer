#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include "../../../../../Core/Src/audio_params.h"
#include "../../../../../Core/Src/midi_status.h"

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void reverbToggled() override;
    virtual void delayToggled() override;
    virtual void chorusToggled() override;
    virtual void flangerToggled() override;
    virtual void phaserToggled() override;
    virtual void overdriveToggled() override;
    virtual void distortionToggled() override;
    virtual void compressorToggled() override;

    virtual void volumeChanged(int value) override;
    virtual void muteToggled() override;
    //virtual void handleGestureEvent(const touchgfx::GestureEvent& evt) override;

    virtual void toggleLanguage();
    virtual void handleTickEvent() override;

    virtual void editReverbClicked() override;
    virtual void editDelayClicked() override;
    virtual void editChorusClicked() override;
    virtual void editFlangerClicked() override;
    virtual void editPhaserClicked() override;
    virtual void editOverdriveClicked() override;
    virtual void editDistortionClicked() override;
    virtual void editCompressorClicked() override;
    virtual void effectsBack() override;

    virtual void reverbDecayChanged(int value) override;
    virtual void reverbDampingChanged(int value) override;
    virtual void reverbMixChanged(int value) override;

    virtual void delayBPMChanged(int value) override;
    virtual void delayNoteChanged(int value) override;
    virtual void delayRepeatsChanged(int value) override;
    virtual void delayDampingChanged(int value) override;

    virtual void chorusVoicesChanged(int value) override;
    virtual void chorusRateChanged(int value) override;
    virtual void chorusDepthChanged(int value) override;
    virtual void chorusDelayChanged(int value) override;
    virtual void chorusMixChanged(int value) override;

    virtual void flangerRateChanged(int value) override;
    virtual void flangerDepthChanged(int value) override;
    virtual void flangerDelayChanged(int value) override;
    virtual void flangerFeedbackChanged(int value) override;
    virtual void flangerMixChanged(int value) override;

    virtual void phaserRateChanged(int value) override;
    virtual void phaserDepthChanged(int value) override;
    virtual void phaserCenterChanged(int value) override;
    virtual void phaserFeedbackChanged(int value) override;
    virtual void phaserStagesChanged(int value) override;
    virtual void phaserMixChanged(int value) override;

    virtual void distortionGainChanged(int value) override;
    virtual void distortionThreshChanged(int value) override;
    virtual void distortionToneChanged(int value) override;
    virtual void distortionLevelChanged(int value) override;

    virtual void overdriveGainChanged(int value) override;
    virtual void overdriveToneChanged(int value) override;
    virtual void overdriveLevelChanged(int value) override;

    virtual void compressorThresholdChanged(int value) override;
    virtual void compressorRatioChanged(int value) override;
    virtual void compressorKneeChanged(int value) override;
    virtual void compressorAttackChanged(int value) override;
    virtual void compressorReleaseChanged(int value) override;
    virtual void compressorMakeupChanged(int value) override;
protected:
    bool midiShown = false;

    enum EffectPanel { PANEL_NONE, PANEL_REVERB, PANEL_DELAY, PANEL_CHORUS, PANEL_FLANGER,
                       PANEL_PHASER, PANEL_OVERDRIVE, PANEL_DISTORTION, PANEL_COMPRESSOR };
    EffectPanel activePanel = PANEL_NONE;

    void showPanel(EffectPanel p);
    void updateReverbLabels();
    void updateDelayLabels();
    void updateChorusLabels();
    void updateFlangerLabels();
    void updatePhaserLabels();
    void updateDistortionLabels();
    void updateOverdriveLabels();
    void updateCompressorLabels();
};

#endif // SCREEN1VIEW_HPP
