#include <gui/screen3_screen/Screen3View.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Texts.hpp>
#include <touchgfx/hal/HAL.hpp>
#include <gui/common/FrontendApplication.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdio.h>
#include "cmsis_os.h"

extern "C" char _sdata, _ebss;
extern "C" osThreadId defaultTaskHandle;

void Screen3View::applyMidiVisibility(bool connected)
{
    MIDIstatus.setVisible(connected);   MIDIstatus.invalidate();

    MIDIsn.setVisible(connected);       MIDIsn.invalidate();
    MIDIvid.setVisible(connected);      MIDIvid.invalidate();
    MIDIpid.setVisible(connected);      MIDIpid.invalidate();

    Serialnumber.setVisible(connected); Serialnumber.invalidate();
    vid.setVisible(connected);          vid.invalidate();
    pid.setVisible(connected);          pid.invalidate();
}

Screen3View::Screen3View()
{
	volumeButton.forceState(audio_get_mute());
	volumeButton.invalidate();
}

void Screen3View::setupScreen()
{
    Screen3ViewBase::setupScreen();

    volume.setValue((int)(audio_get_volume() * 100.0f));
    volume.invalidate();

    language.forceState(touchgfx::Texts::getLanguage() == PL);
    language.invalidate();

    midiShown = midi_is_connected();
    applyMidiVisibility(midiShown);

    addLabel(deviceTxt);   addLabel(deviceData);   addLabel(textArea1);   addLabel(boardName);
    addLabel(archtxt);     addLabel(manufacturertxt);
    addLabel(sdramtxt_1);  addLabel(sdramtxt);
    addLabel(ramtxt_1);    addLabel(ramtxt);
    addLabel(cmsistxt);    addLabel(tinyusbtxt);  addLabel(touchgfxtxt);
    addLabel(freertostxt); addLabel(bootloadertxt);
    addLabel(flashtxt_1);  addLabel(flashtxt);
    addLabel(mcutxt);      addLabel(cpuclktxt);
    addLabel(pid);         addLabel(vid);         addLabel(Serialnumber);
    addLabel(MIDIdevicename);
    addLabel(Memory);	   addLabel(Software);	  addLabel(MIDI);
    addLabel(UID);         addLabel(revid);       addLabel(devid);
    addLabel(langText);    addLabel(infoText);    addLabel(aboutTxt);
    addLabel(userGuideTxt); addLabel(diagnosticsTxt); addLabel(mainSettings);
    addLabel(cpu1txt_3);	addLabel(cpu1txt); 	  addLabel(cpu1txt_2);
    addLabel(SDRAMlargetx); addLabel(SDRAMlargetx);
    addLabel(authors); addLabel(authorName1); addLabel(authorName1);
    addLabel(authors_1); addLabel(git);

    addValue(mcuval);
    addValue(MIDIdevice);  addValue(MIDIsn);  addValue(MIDIvid);  addValue(MIDIpid);
    addValue(cmsisval);    addValue(tusbval); addValue(touchval); addValue(rtosval);
    addValue(bootval);
    addValue(sdramval_1);  addValue(sdramval);
    addValue(ramval_1);    addValue(ramval);
    addValue(flashval_1);  addValue(flashval);
    addValue(revIDval);    addValue(uIDval);  addValue(devIDval);
    addValue(cpuClock);    addValue(archval); addValue(manufacturerval);

    unsigned ramUsed  = (unsigned)(&_ebss - &_sdata);		// .data + .bss, in bytes
    unsigned ramTotal = 320u * 1024u; 						// F746: 64 DTCM + 240 SRAM1 + 16 SRAM2

    char s[16];
    snprintf(s, sizeof(s), "%u%%", ramUsed * 100u / ramTotal);
    Unicode::fromUTF8((const uint8_t*)s, RAMlargeValBuffer, RAMLARGEVAL_SIZE);
    RAMlargeVal.invalidate();
	RAMlargeVal.resizeToCurrentText();
	RAMlargeVal.invalidate();

    envTick = 0;
    displayDebugData();
}

void Screen3View::tearDownScreen()
{
    Screen3ViewBase::tearDownScreen();
}

void Screen3View::addLabel(touchgfx::TextArea& t)
{
    if (labelCount < MAX_LABELS) labels[labelCount++] = &t;
}

void Screen3View::resizeLabels()
{
    for (uint8_t i = 0; i < labelCount; i++) {
        labels[i]->invalidate();
        labels[i]->resizeToCurrentText();
        labels[i]->invalidate();
    }
}

void Screen3View::addValue(touchgfx::TextArea& t)
{
    if (valueCount < MAX_VALUES) {
        values[valueCount].area  = &t;
        values[valueCount].right = t.getX() + t.getWidth();
        valueCount++;
    }
}

void Screen3View::resizeValues()
{
    for (uint8_t i = 0; i < valueCount; i++) {
        touchgfx::TextArea* t = values[i].area;
        t->invalidate();
        t->resizeToCurrentText();
        t->setX(values[i].right - t->getWidth());
        t->invalidate();
    }
}

void Screen3View::volumeChanged(int value) {
    audio_set_volume(value / 100.0f);
}

void Screen3View::muteToggled()
{
    audio_set_mute(volumeButton.getState());
}

void Screen3View::toggleLanguage()
{
    touchgfx::Texts::setLanguage(touchgfx::Texts::getLanguage() == GB ? PL : GB);

    resizeLabels();
    resizeValues();

    invalidate();
}

/*void Screen3View::handleGestureEvent(const touchgfx::GestureEvent& evt)
{
    if (evt.getType() == touchgfx::GestureEvent::SWIPE_HORIZONTAL)
    {
        int16_t v = evt.getVelocity();

        if (v > 5)
        {
        	application().gotoScreen2ScreenNoTransition();
        }
    }
    Screen3ViewBase::handleGestureEvent(evt);
}*/

void Screen3View::ShowboardInfo() {
	char devID[8];
	snprintf(devID, sizeof(devID), "0x%03lX", HAL_GetDEVID());
	Unicode::fromUTF8((const uint8_t*)devID, devIDvalBuffer, DEVIDVAL_SIZE);


	char revID[8];
	snprintf(revID, sizeof(revID), "0x%04lX", HAL_GetREVID());
	Unicode::fromUTF8((const uint8_t*)revID, revIDvalBuffer, REVIDVAL_SIZE);


	char uID[25];
	snprintf(uID, sizeof(uID), "%08lX%08lX%08lX", HAL_GetUIDw2(), HAL_GetUIDw1(), HAL_GetUIDw0());
	Unicode::fromUTF8((const uint8_t*)uID, uIDvalBuffer, UIDVAL_SIZE);


	char dateTime[15];
	snprintf(dateTime, sizeof(dateTime), "%s", __DATE__);
	Unicode::fromUTF8((const uint8_t*)dateTime, bootvalBuffer, BOOTVAL_SIZE);


	const char* freertosVersion = tskKERNEL_VERSION_NUMBER;
	Unicode::fromUTF8((const uint8_t*)freertosVersion, rtosvalBuffer, RTOSVAL_SIZE);


	const char* tinyusbVersion = TUSB_VERSION_STRING;
	Unicode::fromUTF8((const uint8_t*)tinyusbVersion, tusbvalBuffer, TUSBVAL_SIZE);


	char cmsisVersion[10];
	snprintf(cmsisVersion, sizeof(cmsisVersion), "%u.%u.%u", __STM32F7_CMSIS_VERSION_MAIN, __STM32F7_CMSIS_VERSION_SUB1, __STM32F7_CMSIS_VERSION_SUB2);
	Unicode::fromUTF8((const uint8_t*)cmsisVersion, cmsisvalBuffer, CMSISVAL_SIZE);
}

void Screen3View::displayDebugData() {
	static uint32_t lastIdle = 0, lastTotal = 0;
    const uint32_t MASK = 0x3FFFFF;

    uint32_t idle  = xTaskGetIdleRunTimeCounter();
    uint32_t total = portGET_RUN_TIME_COUNTER_VALUE();
    uint32_t dIdle  = (idle  - lastIdle)  & MASK;
    uint32_t dTotal = (total - lastTotal) & MASK;
    lastIdle = idle; lastTotal = total;

    if (dIdle > dTotal) dIdle = dTotal;
    unsigned loadPm = dTotal ? (unsigned)(1000 - (uint64_t)dIdle * 1000 / dTotal) : 0;

    AudioDebugData cpu2 = audio_debug_print();

    unsigned A_pm = cpu2.avg_load;
    if (A_pm > 1000) A_pm = 1000;
    unsigned busyPm = loadPm + (A_pm * (1000u - loadPm)) / 1000u;

    char cpu[8];
    snprintf(cpu, sizeof(cpu), "%u.%u%%", busyPm / 10, busyPm % 10);
    Unicode::fromUTF8((const uint8_t*)cpu, CPUloadBuffer, CPULOAD_SIZE);
    CPUload.invalidate();
    CPUload.resizeToCurrentText();
    CPUload.invalidate();

    Unicode::fromUTF8((const uint8_t*)cpu, CPUlargeValBuffer, CPULARGEVAL_SIZE);
    CPUlargeVal.invalidate();
    CPUlargeVal.resizeToCurrentText();
    CPUlargeVal.invalidate();

    char cpu2load  [64];
    char cpu2synth [40];
    char cpu2extra [40];
    char cpu2margin[40];

    snprintf(cpu2load, sizeof(cpu2load), "Audio avg %lu.%lu%% max %lu.%lu%%",
        (unsigned long)(cpu2.avg_load / 10),
        (unsigned long)(cpu2.avg_load % 10),
        (unsigned long)(cpu2.max_load / 10),
        (unsigned long)(cpu2.max_load % 10)
    );
    Unicode::fromUTF8((const uint8_t*)cpu2load,CPU2loadBuffer,CPU2LOAD_SIZE);
    CPU2load.invalidate();
    CPU2load.resizeToCurrentText();
    CPU2load.invalidate();


    snprintf(cpu2synth, sizeof(cpu2synth),"Synth %lu | MIDI %lu cyc",(unsigned long)cpu2.synth_max,(unsigned long)cpu2.midi_max);
    Unicode::fromUTF8((const uint8_t*)cpu2synth,CPU2synthBuffer,CPU2SYNTH_SIZE);
    CPU2synth.invalidate();
    CPU2synth.resizeToCurrentText();
    CPU2synth.invalidate();

    snprintf(cpu2extra, sizeof(cpu2extra),
        "Over %lu | Voices %lu | Gap %lu us",
        (unsigned long)cpu2.overruns,
        (unsigned long)cpu2.voices,
        (unsigned long)cpu2.gap_us
    );
    Unicode::fromUTF8((const uint8_t*)cpu2extra,CPU2extraBuffer,CPU2EXTRA_SIZE);
    CPU2extra.invalidate();
    CPU2extra.resizeToCurrentText();
    CPU2extra.invalidate();

    snprintf(cpu2margin, sizeof(cpu2margin), "Margin %ld%% | Blk %lu", (long)cpu2.margin_pct, (unsigned long)cpu2.blocks);
    Unicode::fromUTF8((const uint8_t*)cpu2margin, CPU2marginBuffer, CPU2MARGIN_SIZE);
    CPU2margin.invalidate();
    CPU2margin.resizeToCurrentText();
    CPU2margin.invalidate();

    uint32_t uptimeTicks = xTaskGetTickCount();
    uint32_t uptimeSeconds = uptimeTicks / configTICK_RATE_HZ;

    char timeBuf[10];

    uint32_t hours   = uptimeSeconds / 3600;
    uint32_t minutes = (uptimeSeconds % 3600) / 60;
    uint32_t seconds = uptimeSeconds % 60;

    snprintf(timeBuf, sizeof(timeBuf), "%02lu:%02lu:%02lu", (unsigned long)hours, (unsigned long)minutes, (unsigned long)seconds);
    Unicode::fromUTF8((const uint8_t*)timeBuf, uptimeValBuffer, UPTIMEVAL_SIZE);
    uptimeVal.invalidate();
    uptimeVal.resizeToCurrentText();
    uptimeVal.invalidate();

    unsigned totalHeap = configTOTAL_HEAP_SIZE;
    unsigned freeNow   = (unsigned)xPortGetFreeHeapSize();
    unsigned usedNow   = totalHeap - freeNow;

    char s[12];

    snprintf(s, sizeof(s), "%u%%", usedNow * 100u / totalHeap);
    Unicode::fromUTF8((const uint8_t*)s, SRAMlargeValBuffer, SRAMLARGEVAL_SIZE);
    SRAMlargeVal.invalidate();
    SRAMlargeVal.resizeToCurrentText();
    SRAMlargeVal.invalidate();

    snprintf(s, sizeof(s), "%u KB", freeNow / 1024u);
    Unicode::fromUTF8((const uint8_t*)s, SRAMlargeVal_1Buffer, SRAMLARGEVAL_1_SIZE);
    SRAMlargeVal_1.invalidate();
    SRAMlargeVal_1.resizeToCurrentText();
    SRAMlargeVal_1.invalidate();

    unsigned stkGui = uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t);   // NULL = bieżący task, czyli GUI
    unsigned stkDef = uxTaskGetStackHighWaterMark((TaskHandle_t)defaultTaskHandle) * sizeof(StackType_t);
    snprintf(s, sizeof(s), "%u kB", stkGui < stkDef ? stkGui/ 1024u : stkDef/ 1024u);
    Unicode::fromUTF8((const uint8_t*)s, SRAMlargeVal_2Buffer, SRAMLARGEVAL_2_SIZE);
    SRAMlargeVal_2.invalidate();
    SRAMlargeVal_2.resizeToCurrentText();
    SRAMlargeVal_2.invalidate();

    resizeValues();
}

void Screen3View::handleTickEvent() {
    bool c = midi_is_connected();
    if (c != midiShown)
    {
        midiShown = c;
        applyMidiVisibility(c);
    }

    if (c == true && midi_get_serial()[0] != 0) {
    	char tmp[50];
    	snprintf(tmp, sizeof(tmp), "%s %s", midi_get_manufacturer(), midi_get_product());
    	Unicode::fromUTF8((const uint8_t*)tmp, MIDIdeviceBuffer, MIDIDEVICE_SIZE);

    	char sn[15];
    	snprintf(sn, sizeof(sn), "%s", midi_get_serial());
    	Unicode::fromUTF8((const uint8_t*)sn, MIDIsnBuffer, MIDISN_SIZE);

    	char vid[10];
    	snprintf(vid, sizeof(vid), "0x%04X", midi_get_vid());
    	Unicode::fromUTF8((const uint8_t*)vid, MIDIvidBuffer, MIDIVID_SIZE);

    	char pid[10];
    	snprintf(pid, sizeof(pid), "0x%04X", midi_get_pid());
    	Unicode::fromUTF8((const uint8_t*)pid, MIDIpidBuffer, MIDIPID_SIZE);
    }
    else {
    	Unicode::fromUTF8((const uint8_t*)"\xE2\x80\x94", MIDIdeviceBuffer, MIDIDEVICE_SIZE);
    }

    if (++envTick >= 60) {
        envTick = 0;
        displayDebugData();
    }
}
