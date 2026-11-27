#ifndef SCREEN2VIEW_HPP
#define SCREEN2VIEW_HPP

#include <gui_generated/Screen2_screen/Screen2ViewBase.hpp>
#include <gui/Screen2_screen/Screen2Presenter.hpp>
#include "../../../../../Core/Src/audio_params.h"
#include "../../../../../Core/Src/midi_status.h"
#include "../../../../../Core/Src/midi_handling.h"

class Screen2View : public Screen2ViewBase
{
public:
    Screen2View();
    virtual ~Screen2View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    virtual void volumeChanged(int value) override;
    virtual void muteToggled() override;

    virtual void toggleLanguage();
    virtual void handleTickEvent() override;
protected:
    bool midiShown = false;
    int lastPage = 0;
    int wrapTarget = -1;
    uint8_t wrapDelay = 0;
    static constexpr uint8_t WRAP_DELAY_TICKS = 15;

    void startWrap(int target);
    virtual void handleGestureEvent(const touchgfx::GestureEvent& evt);
};

#endif // SCREEN2VIEW_HPP
