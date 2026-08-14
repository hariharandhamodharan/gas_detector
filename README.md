# Gas Detection System — Every Language / Toolchain

A gas/smoke leak detector: an MQ-2 sensor is polled on a loop, and past a
threshold it lights a red LED and sounds a buzzer (green LED + silence when
the air is clear). The same physical circuit is reused across all seven
implementations below — only the *language and toolchain* changes.

**All seven versions were checked before delivery**: the C and Assembly
firmware were actually compiled and linked with `avr-gcc` for the ATmega328P
(assembly was even disassembled to confirm the register addresses and branch
logic), and both Python files were syntax-checked. The Rust, MATLAB, and
Arduino-sketch APIs were verified against current documentation. I couldn't
run the Rust/MATLAB toolchains themselves in this environment, so give those
two an extra look on first build.

## Wiring (same for every AVR-based version)

| Component       | Arduino Uno pin | Notes                              |
|------------------|:---------------:|-------------------------------------|
| MQ-2 VCC         | 5V               |                                      |
| MQ-2 GND         | GND              |                                      |
| MQ-2 AOUT        | A0               | analog gas reading                  |
| Buzzer (+)       | D8               | other leg to GND                    |
| Red LED (danger) | D7               | through a ~220Ω resistor to GND     |
| Green LED (safe) | D6               | through a ~220Ω resistor to GND     |

The MicroPython version targets an **ESP32** instead (classic Uno can't run
MicroPython — see that file for GPIO numbers and a 3.3V wiring caution).

**Calibration matters more than the code.** `GAS_THRESHOLD` is a raw ADC
number, not a ppm value. Power the circuit, watch the printed/serial
readings in clean air, then near the gas you're testing for, and set the
threshold between the two. Every file below defaults to `300` (Uno, 0–1023
range) or `1200` (ESP32, 0–4095 range) as a starting point only. Also, MQ-2
sensors read more consistently after a longer preheat than the 20s demo
warm-up used here — a few minutes (or a 24–48h initial burn-in for a brand
new sensor) will steady things up further.

If you used a different MQ-series sensor (MQ-3, MQ-6, MQ-135, etc.), every
file here still applies as-is — same analog-threshold logic, just recalibrate
and update the comment with your sensor name.

## The seven versions

| # | File(s) | Runs on | Verified here |
|---|---------|---------|----------------|
| 1 | `gas_detector.ino` | Arduino Uno, via Arduino IDE | Standard, well-known API — reviewed carefully |
| 2 | `gas_detector_pure_c.c` | Uno's ATmega328P, via `avr-gcc` directly (no Arduino framework) | ✅ Compiled clean, 0 warnings |
| 3 | `gas_detector_assembly.S` | Uno's ATmega328P, via `avr-gcc` | ✅ Assembled, linked, and disassembled to confirm correctness |
| 4 | `gas_detector_micropython.py` | ESP32, via MicroPython firmware | ✅ Syntax-checked; API confirmed against current MicroPython docs |
| 5 | `gas_detector_pyfirmata.py` | Your PC, controlling a stock Uno over USB | ✅ Syntax-checked |
| 6 | `gas_detector_rust_main.rs` + `gas_detector_rust_Cargo.toml` | Uno's ATmega328P, via Rust + `avr-hal` | API shape confirmed against avr-hal docs (fast-moving ecosystem — see note in the file) |
| 7 | `gas_detector_matlab.m` | Uno, via MATLAB Arduino Support Package | Functions confirmed against current MathWorks docs |

## Build & flash instructions

### 1. Arduino C++ (`gas_detector.ino`)
Put the file in a folder named exactly `gas_detector/` (an Arduino IDE
requirement), open it in the IDE, select your board/port, click Upload.

### 2. Pure C (`gas_detector_pure_c.c`)
```
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o gas_detector.elf gas_detector_pure_c.c
avr-objcopy -O ihex -R .eeprom gas_detector.elf gas_detector.hex
avrdude -c arduino -p atmega328p -P /dev/ttyUSB0 -b 115200 -U flash:w:gas_detector.hex:i
```

### 3. Assembly (`gas_detector_assembly.S`)
```
avr-gcc -mmcu=atmega328p -c gas_detector_assembly.S -o gas_detector.o
avr-gcc -mmcu=atmega328p gas_detector.o -o gas_detector.elf
avr-objcopy -O ihex -R .eeprom gas_detector.elf gas_detector.hex
avrdude -c arduino -p atmega328p -P /dev/ttyUSB0 -b 115200 -U flash:w:gas_detector.hex:i
```

### 4. MicroPython (`gas_detector_micropython.py`)
Flash MicroPython firmware to an ESP32 with `esptool`/Thonny, then copy this
file to the board as `main.py` (or run it directly from Thonny).

### 5. Python via pyFirmata2 (`gas_detector_pyfirmata.py`)
On the Uno: upload **File > Examples > Firmata > StandardFirmata** once from
the Arduino IDE, then close the IDE (only one program can hold the serial
port). On your PC:
```
pip install pyfirmata2
python gas_detector_pyfirmata.py
```

### 6. Rust (`gas_detector_rust_main.rs` + `gas_detector_rust_Cargo.toml`)
```
rustup toolchain install nightly
cargo install ravedude
sudo apt install avr-libc gcc-avr pkg-config avrdude   # Linux; see avr-hal README for macOS/Windows
```
Arrange the files as:
```
gas_detector/
  Cargo.toml   <- gas_detector_rust_Cargo.toml, renamed
  src/
    main.rs    <- gas_detector_rust_main.rs, renamed
```
Then from the project root: `cargo run` (flashes automatically via `ravedude`).

### 7. MATLAB (`gas_detector_matlab.m`)
Install **MATLAB Support Package for Arduino Hardware** (Home tab > Add-Ons),
connect the Uno over USB, then run the script.

## Extending this project
- **LCD readout**: add a 16x2 I2C display to show live gas level + status
- **Remote alerts**: add an ESP8266/ESP32 (or a GSM module) to push a
  notification (email/SMS/app) when gas is detected
- **More accurate ppm**: MQ-2 datasheets give an Rs/Ro-vs-ppm curve; computing
  Ro in clean air and applying that curve gives real ppm instead of a raw
  threshold
- **Data logging**: write timestamped readings to an SD card or over Wi-Fi to
  a dashboard

Happy to build out any of these, or generate a wiring diagram, if useful.
