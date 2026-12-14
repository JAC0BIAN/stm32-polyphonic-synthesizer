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
| `CAD/`                           | [3D-printable enclosure](CAD/README.md)         |

## Requirements

The project is developed and tested on the **STM32F746G-DISCO Discovery Kit** by **STMicroelectronics**.

### Required software:

- **STM32CubeIDE** 1.18.1 or newer (newer versions may require project metadata updates),
- **STM32CubeMX** (required separately in newer STM32CubeIDE versions for editing `.ioc` configuration files),
- **TouchGFX Designer & environment** preferably version 4.26.1 (needed for GUI code generation and GUI modifications).

### Required hardware

- **STM32F746G-DISCO** Discovery Kit.
- USB-MIDI controller.
- USB Mini-B cable for the ST-LINK interface (programming, debugging and optionally powering the board),
- Micro-USB cable for the USB FS OTG connector (connecting the MIDI controller),
- Micro-USB cable with an external 5 V USB power supply for the USB HS connector (when using an external power source).

## Hardware connections

The system uses three USB connections:

| Connection | Purpose |
|---|---|
| PC ↔ USB ST-LINK | Programming, debugging and communication with the development environment. |
| External 5 V supply ↔ USB HS | Alternative power source for the STM32F746G-DISCO board. |
| USB FS OTG ↔ USB-MIDI controller | USB host communication and MIDI message transfer. |


The STM32F746G-DISCO board supports two power configurations. Set the **JP1 jumper** according to the selected power source.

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

**Important:** Make sure JP1 is set to the correct position before powering the board. Refer to the official [STM32F746G-DISCO user manual](https://www.st.com/resource/en/user_manual/um1907-discovery-kit-with-stm32f746ng-mcu-stmicroelectronics.pdf#page=17) for the exact jumper configuration.

## Setup

The project is prepared for the STM32F746G-DISCO board. After cloning the repository and installing the required software, no manual firmware configuration should be necessary.
1. **Clone the repository**,
2. **Open TouchGFX/SynthTouchGFX.touchgfx** file in TouchGFX Designer (just double click it in project view),
3. In TouchGFX Designer, click the **Generate Code** button (marked with `</>`),
4. **Run the project** Click the Run button in CubeIDE.

If the LCD screen appears empty after running the project on board, restart STM32 board using the **Reset button B2** (black button).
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
The source code, 3D models and audio samples in this repository are
provided for viewing only. Any use, copying, modification or distribution
requires prior written permission from the authors.