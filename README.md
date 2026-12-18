# STM32-based polyphonic digital sound synthesizer

[![Platform](https://img.shields.io/badge/platform-STM32F746G--DISCO-03234B.svg)](https://www.st.com/en/evaluation-tools/32f746gdiscovery.html)
[![CAD](https://img.shields.io/badge/CAD-CASING-green.svg)](https://JAC0BIAN.github.io/stm32-polyphonic-synthesizer/Viewer/viewer.html)
[![SAMPLES](https://img.shields.io/badge/AUDIO-SAMPLES-blue.svg)](https://JAC0BIAN.github.io/stm32-polyphonic-synthesizer/Viewer/audio.html)

This project is a real-time polyphonic digital synthesizer developed as part of an engineering thesis. It is designed for an embedded STM32 platform and features polyphonic audio synthesis, multiple oscillator types, digital filters, ADSR envelopes, time-based audio effects, USB-MIDI support, and a touchscreen user interface. The project focuses on efficient DSP implementation to achieve low-latency, high-quality audio performance.

## Repository structure

| Path                             | Content                                         |
|----------------------------------|-------------------------------------------------|
| `Core/`, `Drivers/`, `TouchGFX/` | Firmware and GUI                                |
| `Audio samples/`                 | [Audio demos of all presets](https://github.com/JAC0BIAN/stm32-polyphonic-synthesizer/tree/main/Audio%20samples#readme) |
| `CAD/`                           | [3D-printable enclosure](CAD/)         |

## Requirements

The project is developed and tested on the **STM32F746G-DISCO Discovery Kit** by **STMicroelectronics**. 

### Required software:
To build and run the project you need a **Windows 10 or 11** PC (TouchGFX Designer is Windows-only).
 
- **[STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)** 1.18.1 or newer (newer versions may require project metadata updates). On Windows, its installer also installs the ST-LINK USB driver.
- **TouchGFX Designer 4.26.1**. It is distributed as part of [X-CUBE-TOUCHGFX](https://www.st.com/en/development-tools/touchgfxdesigner.html): download version 4.26.1, unzip it and run the `.msi` installer from `Utilities/PC_Software/TouchGFXDesigner`.

Optional software:
- **Git** (optional, you can also download the repository as a ZIP file).
- **STM32CubeMX** (optional, required separately in newer STM32CubeIDE versions for editing `.ioc` configuration files, only if you want to modify the hardware configuration).
---
Downloading software from ST **requires a free STMicroelectronics account**.

### Required hardware
 
- **STM32F746G-DISCO** Discovery Kit.
- USB-MIDI controller. It should be **class compliant** (work without a dedicated driver) and be connected directly, without a USB hub.
- USB Type-A to **Mini-B** data cable for the ST-LINK interface (programming, debugging and optionally powering the board).
- **Micro-USB OTG adapter** (Micro-B plug to USB-A socket) and the controller's own USB cable.
- Headphones or powered speakers with a **3.5 mm jack**.
- Optional: a 5 V USB power supply and a Micro-USB cable (see [Power supply](#power-supply)).

| Board connector | Connect to | Purpose |
|---|---|---|
| USB ST-LINK (**CN14**, Mini-B) | PC | Programming, debugging and power. |
| USB FS OTG (**CN13**, Micro-USB) | USB-MIDI controller, through the OTG adapter | USB host communication and MIDI message transfer. |
| Green audio jack (**CN10**) | Headphones or powered speakers | Sound output. |
| USB HS (**CN12**, Micro-USB) | 5 V USB power supply | Alternative power source. |
 
The board has two Micro-USB connectors. Check the label next to the connector: the MIDI controller goes to **USB FS**, not USB HS.

---

### Power supply

The STM32F746G-DISCO board supports two power configurations. Set the **JP1 jumper** according to the selected power source. Make sure JP1 is set to the correct position **before** powering the board. Refer to the official [STM32F746G-DISCO user manual](https://www.st.com/resource/en/user_manual/um1907-discovery-kit-with-stm32f746ng-mcu-stmicroelectronics.pdf#page=17) for the exact jumper configuration (Figures 9 & 11 in 6.4 "Power Supply", 6.5 "Programming/debugging when the power supply is not from
ST-LINK (5V link)").

**Option 1: Power through ST-LINK**

- Connect the ST-LINK USB connector to the PC,
- Set JP1 to the **USB ST-LINK** position,
- The board is powered directly through the ST-LINK USB connection.

**Option 2: External power supply**

- Connect the ST-LINK USB connector to the PC for programming and debugging,
- Connect an external 5 V USB power supply to the **USB HS** connector,
- Set JP1 to the **USB HS** position,
- The board is powered through the external supply, while ST-LINK is used only for programming and debugging.

In both configurations, connect the USB-MIDI controller to the **USB FS OTG** connector.

The USB FS OTG port is used for USB host communication with the MIDI controller. The USB HS port is used as an external power input in the second configuration.

## Setup

The project is prepared for the STM32F746G-DISCO board. After cloning the repository and installing the required software, no manual firmware configuration should be necessary.
1. **Clone this repository**: ```git clone https://github.com/JAC0BIAN/stm32-polyphonic-synthesizer.git```
2. **Import the project to IDE.** Start STM32CubeIDE and accept the proposed workspace folder (keep it outside the project folder). Select **File → Import… → General → Existing Projects into Workspace**, choose the project folder and click **Finish**.
3. **Generate the GUI code.** In Project Explorer or in file explorer, double-click `TouchGFX/SynthTouchGFX.touchgfx`. In TouchGFX Designer, click **Generate Code** (the `</>` button) and wait until it finishes. This step is **required**: the project will not build without it.
4. Build. Select the project in Project Explorer, then select Project → Build Project (F11). The console should report 0 errors (warnings may appear, as long as there are no errors the build is succesfull).
5. **Connect the board** to the PC via USB-STLink.
6. **Run project.** In *Project Explorer*, right-click `stm32-polyphonic-synthesizer Debug.launch` and select **Run As → stm32-polyphonic-synthesizer Debug**. Use this file, because it already contains the external loader settings. Wait until the console reports that the download has been verified.

If the LCD screen appears empty after running the project on board, restart STM32 board using the **Reset button B2** (black button).

## First sound

1. Power the board, [build and run](#setup) the code.
2. Connect headphones or powered speakers to the green jack (**CN10**). Set the speaker volume low at first.
3. Connect the MIDI controller to **USB FS** (CN13) through the OTG adapter.
4. The green user LED **LD1** turns on when the controller is detected and a USB icon appears in GUI.
5. Press a key on the controller. You should hear sound.

## Troubleshooting
 
| Problem | What to do |
|---|---|
| Build errors about missing TouchGFX files | Repeat step 3 (**Generate Code**), then build again. |
| ST-LINK is not detected | Check that the cable supports data (not charging only) and is connected to CN14. |
| Programming fails, for example at an address starting with `0x90` | Check the [external loader](#changing-the-external-loader). |
| The screen is empty after programming | Press the **Reset button B2** (black button). |
| Graphics or text are missing or distorted | Check the external loader, then run the project again. |
| LD1 stays off | Check that the controller is in the **USB FS** port and the adapter is an OTG adapter. Try [option 2](#power-supply) or another controller. |
| LD1 is on, but there is no sound | Check that the output is plugged into the **green** jack and the speakers are powered and turned up. |
 
### Changing the external loader
 
1. Select **Run → Run Configurations…**
2. Under **STM32 C/C++ Application**, select **stm32-polyphonic-synthesizer Debug**.
3. Open the **Debugger** tab and find **External loaders**.
4. Click **Add** and select the loader for your board revision. Make sure it is enabled.
5. Disable or remove the other external loader.
6. Click **Apply**, then **Run**.


## Authors

- Jakub Łukaszewski ([@JAC0BIAN](https://github.com/JAC0BIAN))
- Artur Michna ([@Artur-Michna](https://github.com/Artur-Michna))

## Licenses

This project uses external software components licensed as follows:

| Component               | License                                                                                                               |
|-------------------------|-----------------------------------------------------------------------------------------------------------------------|
| github/gitignore        | [Creative Commons Zero v1.0 Universal (CC0)](https://github.com/github/gitignore/blob/main/LICENSE)                   |
| TinyUSB                 | [MIT License](https://github.com/hathach/tinyusb/blob/master/LICENSE)                                                 |
| STM32F7 HAL             | [BSD 3-Clause](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md)                              |
| BSP STM32746G-Discovery | [BSD 3-Clause](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md)                              |
| CMSIS                   | [Apache License 2.0](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md)                        |
| CMSIS Device            | [Apache License 2.0](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md)                        |
| STM32Utilities          | [BSD 3-Clause](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md)                              |
| STM32 Projects          | [SLA0044 (BSD-3-Clause for basic Examples)](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md) |
| TouchGFX				  | [SLA0044](https://github.com/STMicroelectronics/STM32CubeF7/blob/master/LICENSE.md) |

---

Copyright © 2026 Jakub Łukaszewski, Artur Michna. All rights reserved.
The original source code, 3D models and audio samples in this repository are
provided for viewing only. Any use, copying, modification or distribution
requires prior written permission from the authors. Third-party components remain under their own licenses.