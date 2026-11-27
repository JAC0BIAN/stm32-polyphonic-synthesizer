#ifndef SCREEN3VIEW_HPP
#define SCREEN3VIEW_HPP

#include <gui_generated/Screen3_screen/Screen3ViewBase.hpp>
#include <gui/Screen3_screen/Screen3Presenter.hpp>
#include "../../../../../Core/Src/audio_params.h"
#include "../../../../../Core/Src/midi_status.h"
#include "../../../../../Core/Inc/main.h"
#include "../../../../../Core/Inc/FreeRTOSConfig.h"
#include "../../../../../Middlewares/Third_Party/FreeRTOS/Source/include/FreeRTOS.h"
#include "../../../../../Middlewares/Third_Party/FreeRTOS/Source/include/task.h"
#include "../../../../../Middlewares/Third_Party/TinyUSB/src/tusb_option.h"

class Screen3View : public Screen3ViewBase
{
public:
    Screen3View();
    virtual ~Screen3View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    virtual void volumeChanged(int value) override;
    virtual void muteToggled() override;
    //virtual void handleGestureEvent(const touchgfx::GestureEvent& evt) override;

    virtual void toggleLanguage();
    virtual void ShowboardInfo();
    virtual void handleTickEvent() override;
protected:
    bool midiShown = false;
    uint8_t envTick = 0;

    struct ValueArea {
        touchgfx::TextArea* area;
        int16_t right;
    };

    static const uint8_t MAX_LABELS = 40;
    static const uint8_t MAX_VALUES = 64;

    touchgfx::TextArea* labels[MAX_LABELS];
    ValueArea values[MAX_VALUES];
    uint8_t labelCount = 0;
    uint8_t valueCount = 0;

    void addLabel(touchgfx::TextArea& t);
    void addValue(touchgfx::TextArea& t);
    void resizeLabels();
    void resizeValues();

    void applyMidiVisibility(bool connected);
    void displayDebugData(void);

    uint8_t uiTick = 0;
    void updateSpectrum();
    void updateScope();
};

#endif // SCREEN3VIEW_HPP
