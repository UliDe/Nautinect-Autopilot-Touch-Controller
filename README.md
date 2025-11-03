# 🧭 Nautinect Controller with ESP32

ESP32-based touchscreen-interface for Pieter Oskam's [Nautinect Autopiloten](https://github.com/pieteroskam/autopilot). 

---

## 🚀 Overview

This project realises a compact, wireless controller for the Nautinect Autopilot by Pieter Oskam.
Communication is done via Bluetooth Low Energy (BLE), thus enabling to control the AP via touchscreen-display.
This project is made using PlatformIO in VSCode.
> ⚠️ n.b. Alltough working, this is still work in progress and intended as a proof-of-concept. Ideas and enhancements therefore very welcome - this is propably just the first (small) step.

---

## 🖥️ Hardware-Requirements

- [x] **ESP32 Dev Board** (e.g. ESP32 DevKitC)
- [x] **Touchscreen-Display** (e.g. DST7796, ILI9341 or compatible)
- [x] **Breadboard** (optional, for prototyping)
- [x] **Jumper-Wires** (for connecting ESP32 and display)
- [x] **Power Supply**
- [x] **Nautinect AP** (at least the ESP32-part)

---

## 🔧 Software-Requirements

- [x] [PlatformIO](https://platformio.org/)
- [x] ESP32 Board Support Package
- [x] Libraries:
  - `NimBLE-Arduino` (for BLE-Communication)
	- `TFT_eSPI` (for Touch Display)
  - `PaulStoffregen/XPT2046_Touchscreen` or compatible Touch-Library

---

## ⚙️ Installation

1. Set up VSCode and PlatformIO
2. install the appropriate ESP32-Board
3. clone repo in your project-folder
4. install necessary Libraries (i.e. in platformio.ini:
lib_deps =
  h2zero/NimBLE-Arduino@^2.3.6
  Bodmer/TFT_eSPI
  PaulStoffregen/XPT2046_Touchscreen
)
5. Connect your touch-display (view example in platformio.ini)
6. compile code and upload to your board 

---

## 📱 Using

- After Powerup, the ESP is scanning for an active Autopilot within the range of BLE. (if necessary you can adapt TX-Power in the setup-routine)
- After successful connection the touchinterface is activated
- via touch-interface it's possible to (de-)active the Autopilot; if active (i.e. button reads "STBY", upper value is target heading) course can be inc- or decremented via the round buttons.

---

## 🧪 Touchscreen-Pinout (adapt as necessary)
I used [this](https://www.amazon.de/LAFVIN-4-0-inch-TFT-Compatible/dp/B0CQ87KN3Q/ref=sr_1_6?th=1) one.
> ⚠️ Depending on the display-resolution, the button sizes and positions may have to be changed (in the setup() of the ESP32-code)

| ESP32 Pin | Display-Funktion |
|-----------|------------------|
| GPIO 23   | MOSI             |
| GPIO 18   | SCK              |
| GPIO 19   | MISO             |
| GPIO 15   | CS               |
| GPIO 2    | DC               |
| GPIO 4    | RESET            |
| GPIO 33   | Touch CS         |

> ⚠️ Of course - real pinout depends on the display being used ;-)

---

## 📚 Sources

- [Nautinect Autopilot on GitHub](https://github.com/pieteroskam/autopilot)
- [Nautinect Autopilot](https://www.nautinect.com)

