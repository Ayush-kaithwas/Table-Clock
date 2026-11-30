# STM32 Direct-Drive 7-Segment Digital Clock

A custom-built, large-format 4-digit (`HH:MM`) digital clock powered by an **STM32F103C8T6 (Blue Pill)** microcontroller. Each 7-segment bar is constructed from 5 red LEDs wired in series and driven directly via **ULN2003A** Darlington transistor arrays—eliminating multiplexing flicker and delivering uniform, high-brightness output. Time is tracked using the STM32's battery-backed internal RTC and configured via a single touch sensor.

---
<img width="3968" height="2976" alt="1" src="https://github.com/user-attachments/assets/252a0061-e396-4480-b7a3-464ffb4218f6" />


## Features

* **Flicker-Free Direct Drive:** Uses 4x ULN2003A drivers to continuously power all 28 segments without multiplexing.
* **Uniform LED Brightness:** 5 red LEDs wired in series per segment ensure equal current distribution and long-term reliability for 24/7 operation.
* **Battery-Backed Internal RTC:** Keeps accurate time during power outages using the Blue Pill's onboard $32.768\text{ kHz}$ crystal and a $3\text{V}$ backup battery on `VBAT`.
* **Blinking Seconds Colon:** Dedicated 2-LED colon driven by a BC547 NPN transistor low-side switch.
* **Single Touch-Sensor Control:** Clean, buttonless interface for setting both hours and minutes.

---

## Hardware & Bill of Materials (BOM)

| Component | Quantity | Description / Role |
| :--- | :---: | :--- |
| **STM32F103C8T6 (Blue Pill)** | 1 | Main microcontroller & internal RTC |
| **ULN2003A** | 4 | 7-channel Darlington sink drivers (1 per digit) |
| **BC547 NPN Transistor** | 1 | Low-side switch for the blinking seconds colon |
| **Red LEDs (Standard 5mm/3mm)** | 142 | 140 for digits ($28 \text{ segments} \times 5 \text{ LEDs}$) + 2 for colon |
| **Segment Resistors** | 28 | Current-limiting resistors ($10\Omega$–$40\Omega$, $1/4\text{W}$) |
| **Colon LED Resistor** | 1 | $330\Omega$, $1/4\text{W}$ current-limiting resistor |
| **Transistor Base Resistor** | 1 | $1\text{k}\Omega$, $1/4\text{W}$ base resistor for BC547 |
| **Touch Sensor Module** | 1 | Capacitive touch sensor (e.g., TTP223) for setting time |
| **12V DC Power Supply** | 1 | Main power rail for the LED segments |
| **DC-DC Buck Converter** | 1 | Steps $12\text{V}$ down to $5\text{V}$ to power the STM32 |
| **3V Backup Battery** | 1 | 2x AA batteries in series or CR2032 coin cell for `VBAT` |

---

## Power Architecture

* **LED Power Rail ($+12\text{V}$):** All 28 segment anodes and the colon anode connect directly to the $+12\text{V}$ rail (Common Anode configuration). All ULN2003A `COM` pins (Pin 9) also tie to $+12\text{V}$.
* **Logic Power Rail ($+5\text{V}$):** The $+12\text{V}$ input is stepped down to a regulated $+5\text{V}$ via a buck converter and fed into the Blue Pill's `5V` pin.
* **Common Ground:** The $12\text{V}$ supply negative, buck converter ground, STM32 `GND`, ULN2003A `GND` (Pin 8), BC547 Emitter, and backup battery negative all share a single Common Ground.
* **RTC Backup ($3\text{V}$):** Connected directly between `VBAT` and `GND` on the Blue Pill.

---

## Pinout & Wiring Map

### 1. 7-Segment Display (Active HIGH)
Driving an STM32 GPIO pin `HIGH` ($3.3\text{V}$) activates the corresponding ULN2003A channel, sinking the segment's cathode to `GND` and turning the LEDs `ON`.

| Segment | Digit 0 (Hours Tens - U4) | Digit 1 (Hours Units - U5) | Digit 2 (Mins Tens - U6) | Digit 3 (Mins Units - U7) |
| :---: | :---: | :---: | :---: | :---: |
| **A** | `PA5` | `PA0` | `PA11` | `PB12` |
| **B** | `PA6` | `PA1` | `PA12` | `PB13` |
| **C** | `PA7` | `PA2` | `PB3`* | `PB14` |
| **D** | `PB0` | `PA3` | `PB4`* | `PB15` |
| **E** | `PB1` | `PA4` | `PB5` | `PA8` |
| **F** | `PB10` | `PB8` | `PB6` | `PA9` |
| **G** | `PB11` | `PB9` | `PB7` | `PA10` |

### 2. Peripherals

| Peripheral | STM32 Pin | Logic / Notes |
| :--- | :---: | :--- |
| **Seconds Colon (BC547 Base)** | `PA15`* | **Active HIGH** via $1\text{k}\Omega$ resistor (toggles every $1\text{s}$) |
| **Touch Sensor (Time Set)** | `PC13` | Single-input control for setting hours and minutes |

*\*Note: `PB3`, `PB4`, and `PA15` are default JTAG pins on the STM32F103. The firmware disables JTAG (keeping SWD enabled for ST-Link programming) via `__HAL_AFIO_REMAP_SWJ_NOJTAG()` so these pins function as standard GPIOs.*

---

<img width="3968" height="2976" alt="2" src="https://github.com/user-attachments/assets/2be99305-5c4c-4d5c-82ea-51e00d123ba9" />


## How to Set the Time

The clock uses a simple, single-sensor workflow to adjust the time without extra buttons:

1. **Enter Time-Set Mode:** **Long press** the touch sensor until the **Hour** digits begin blinking.
2. **Set Hours:** Tap the touch sensor one by one to cycle through the hours (`00` to `23`).
3. **Switch to Minutes:** Stop touching the sensor and wait **3 seconds**. The **Minute** digits will automatically start blinking.
4. **Set Minutes:** Tap the touch sensor one by one to cycle through the minutes (`00` to `59`).
5. **Save & Exit:** Leave the sensor untouched for **3 seconds**. The clock will save the new time to the internal RTC and return to normal operation.

---
<img width="3968" height="2976" alt="3" src="https://github.com/user-attachments/assets/7e7a742f-cd92-41f0-8a50-3bf9aec6d830" />

## Flashing the Firmware

1. Connect an **ST-Link V2** programmer to the Blue Pill's SWD header (`SWDIO`, `SWCLK`, `GND`, and `3.3V` if not powered externally).
2. Ensure the `BOOT0` jumper on the Blue Pill is set to `0`.
3. Build and flash the project using **STM32CubeIDE** (or your preferred ARM toolchain).

---

## License

This project is open-source and available under the [MIT License](LICENSE).
