# ESP32-Sonar

A pocket sonar display with a sweeping beam, fading contacts, a return trace and a depth history. All readings are simulated. No external sensor is needed.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="Sonar on a simulated M5StickC Plus"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Gesture | Action |
|---|---|
| Tap A | Cycle the three modes shown below |
| Hold A | Pause or resume |
| Tap B | Change palette |
| Hold B | Mute or unmute the ping |

| 250 m | 500 m | 1000 m |
|---|---|---|
| ![250 m](docs/images/scene.png) | ![500 m](docs/images/peak.png) | ![1000 m](docs/images/third.png) |

## How it works

The sweep rotates once every four seconds. The distance between each contact and the centre changes with the selected range. A contact brightens as the beam passes, then decays. A separate expanding ring marks each ping. The buzzer plays a short tone every 1.875 seconds.

The ESP32 generates every frame in C++. The RGB565 canvas uses 64,800 bytes. Two eight-row DMA strips let the sketch prepare one strip while the display receives the other.

![Green, cyan and amber](docs/images/themes.png)

## Hardware and setup

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [Sonar.ino](Sonar/Sonar.ino), select your serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

With Git, Arduino CLI and m5stack:esp32 2.0.8 installed, these commands compile a fresh checkout with local library copies.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified Sonar
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified Sonar
~~~

Physical display timing and button behaviour still need testing on a device.

## Configuration

Edit [Config.h](Sonar/Config.h) and rebuild. InitialMode and InitialTheme select the starting mode and palette. Each accepts 0, 1 or 2. Brightness controls the backlight. MinFrameMs defaults to 25, which caps refresh at 40 FPS.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
Sonar/
├── Sonar.ino    Display, DMA, buttons and serial output
├── Config.h          Shared settings
└── Scene.h / .cpp    Animation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) and the bitmap lettering from [ESP32-EnterpriseD](https://github.com/luisllamasbinaburo/ESP32-EnterpriseD) by [Luis Llamas](https://www.luisllamas.es).
