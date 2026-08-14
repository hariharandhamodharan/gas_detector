"""
Gas Detection System - MicroPython
Target: ESP32 dev board (classic Arduino Uno/Nano CANNOT run MicroPython --
        it needs far more flash/RAM than the ATmega328P has. ESP32 is the
        common substitute when people want to write this project in Python.)

Flash MicroPython firmware once with esptool/Thonny, then copy this file to
the board as main.py (or run it from Thonny).

CAUTION: many MQ-2 breakout modules run their sensor/output at 5V. The
ESP32's ADC pins are only rated to ~3.3V. Either use an MQ-2 module with
onboard 3.3V regulation, or add a simple resistor voltage divider between
AOUT and the ESP32 pin -- feeding 5V in directly can damage the pin.

Wiring (ESP32):
  MQ-2 VCC  -> 5V (module regulator) or 3.3V (3.3V-native module)
  MQ-2 GND  -> GND
  MQ-2 AOUT -> GPIO34   (ADC1, input-only pin)
  Buzzer    -> GPIO25
  Red LED   -> GPIO26
  Green LED -> GPIO27
"""

from machine import Pin, ADC
import time

GAS_THRESHOLD   = 1200          # ESP32 ADC is 12-bit (0-4095); calibrate for your sensor
WARMUP_SECONDS  = 20

gas_sensor = ADC(Pin(34))
gas_sensor.atten(ADC.ATTN_11DB)   # use the full 0-3.3V input range
# Current MicroPython defaults to 12-bit resolution (0-4095) automatically;
# older versions may need: gas_sensor.width(ADC.WIDTH_12BIT)

buzzer    = Pin(25, Pin.OUT)
red_led   = Pin(26, Pin.OUT)
green_led = Pin(27, Pin.OUT)


def warmup():
    print("Warming up sensor...")
    end_time = time.time() + WARMUP_SECONDS
    while time.time() < end_time:
        green_led.value(1)
        time.sleep_ms(200)
        green_led.value(0)
        time.sleep_ms(200)
    print("Sensor ready.")


def main():
    buzzer.value(0)
    red_led.value(0)
    green_led.value(0)

    warmup()

    while True:
        gas_value = gas_sensor.read()
        print("Gas Level:", gas_value)

        if gas_value > GAS_THRESHOLD:
            red_led.value(1)
            green_led.value(0)
            buzzer.value(1)
            print("*** GAS LEAK DETECTED ***")
        else:
            red_led.value(0)
            green_led.value(1)
            buzzer.value(0)

        time.sleep_ms(500)


if __name__ == "__main__":
    main()
