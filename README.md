# MD Switchless MOD ATtiny

> **⚠️ UNTESTED**
> Both the firmware and the PCB design are currently untested on real hardware. Proceed at your own risk.

Sega Mega Drive / Genesis switchless region mod built around an **ATtiny25 / ATtiny45 / ATtiny85**.

Inspired by the [Sega Saturn Switchless Mod](https://github.com/sebknzl/saturnmod), this firmware is written from scratch in the Arduino IDE and implements the classic switchless mod behavior.

---

## Features & Operation

* **3 Regions Supported:**
  * **1 — EU:** 50Hz / English (`LED1`) *(default on first boot)*
  * **2 — USA:** 60Hz / English (`LED1 + LED2`)
  * **3 — JAPAN:** 60Hz / Japanese (`LED2`)
* **Short press (< 600 ms):** Triggers a standard console reset (200 ms open-drain pulse to GND; the LED briefly turns off to confirm).
* **Long press (≥ 600 ms):** Enters region selection mode. Keep holding the button to cycle through regions every 1 second (`EU → USA → JAPAN → EU...`), previewing each region on the bi-color LED. Releasing the button applies the selected region **on the fly** (without resetting the console).
* **EEPROM Persistence:** The active region is automatically saved to the internal EEPROM for the next boot (writes only occur when the region actually changes to minimize EEPROM wear).
* **3-Pin Bi-Color LED Support:** Configurable in code for either **Common Cathode** or **Common Anode** LEDs.

---

## Pinout (ATtiny25 / 45 / 85)

```text
                 __  __
RST      5/A0 -| 1  8 |- VCC (+5V)
BTN      3/A3 -| 2  7 |- 2/A1    LANGUAGE (JP1/JP2)
HERZ     4/A2 -| 3  6 |- 1       LED1
          GND -|_4__5_|- 0       LED2

```

| Physical Pin | AVR / Arduino Pin | Signal | Notes |
| --- | --- | --- | --- |
| 1 | `PB5` / `5` | `RST` | Open-drain reset output to the console (**requires `RSTDISBL` fuse**) |
| 2 | `PB3` / `3` | `BTN` | Reset button to GND (uses internal `INPUT_PULLUP`) |
| 3 | `PB4` / `4` | `HERZ` | Direct to JP3/JP4 (`LOW` = 50Hz, `HIGH` = 60Hz) |
| 4 | `GND` | `GND` | Ground |
| 5 | `PB0` / `0` | `LED2` | Bi-color LED color 2 |
| 6 | `PB1` / `1` | `LED1` | Bi-color LED color 1 |
| 7 | `PB2` / `2` | `LANGUAGE` | Direct to JP1/JP2 (`HIGH` = English, `LOW` = Japanese) |
| 8 | `VCC` | `VCC` | +5V |

### Hardware Notes

* **Direct Connection:** `LANGUAGE` and `HERZ` logic levels assume direct wiring to the Mega Drive region jumpers (`JP1–JP4`) with no inverting transistors.
* **Reset Trace:** Isolate the original reset switch from the console's reset line so the switch connects only to `BTN` (`PB3`) and the console's reset circuit connects only to `RST` (`PB5`).
* **LED Resistors:** Using one current-limiting resistor per color pin is recommended so both LEDs illuminate evenly in USA mode (orange/yellow).

---

## Configuration

Before compiling in the Arduino IDE, set your 3-pin bi-color LED type at the top of `MD_switchless_ATtiny.ino`:

```cpp
// 0 = Common Cathode (common pin to GND)
// 1 = Common Anode   (common pin to VCC)
#define LED_COMMON_ANODE 0

```

---

## Flashing & Fuse Settings (`RSTDISBL`)

> **⚠️ Important:** Because physical pin 1 (`PB5` / `RESET`) is used as the `RST` output pin, you must program the `RSTDISBL` fuse. Once enabled, **standard ISP programmers can no longer reprogram the chip**—you will need a **High Voltage Serial Programmer (HVSP)** to reset the fuses if you ever want to reflash it. See [Wayne Holder's ATtiny Fuse Reset guide](https://sites.google.com/site/wayneholder/attiny-fuse-reset).

**Recommended workflow:** Flash the firmware via ISP first, verify button/LED operation, and burn `HFUSE` as the final step.

Enabling **Brown-Out Detection (BOD)** is strongly recommended to prevent EEPROM corruption when powering off the console:

| Fuse Configuration | `HFUSE` | Notes |
| --- | --- | --- |
| `RSTDISBL` + BOD 2.7V *(recommended)* | `0x5D` | Protects EEPROM on power-off |
| `RSTDISBL` + BOD 4.3V | `0x5C` | Maximum protection for steady 5V rails |
| `RSTDISBL` + No BOD | `0x5F` | Default `0xDF` with only `PB5` enabled as GPIO |

---

## PCB

An untested PCB design is included in the repository for easier installation. Due to layout differences across Mega Drive / Genesis motherboard revisions, fitment is not guaranteed on all boards.

```

```
