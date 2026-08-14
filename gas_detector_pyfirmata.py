"""
Gas Detection System - Python (host-side control via pyFirmata2)

This script runs ON YOUR COMPUTER and controls the Arduino over USB serial.
Unlike the MicroPython version, this works with a completely stock, unmodified
Arduino Uno/Nano -- you don't rewrite the board's firmware for your project,
you just upload a small generic listener sketch to it once:

  1. Open Arduino IDE -> File > Examples > Firmata > StandardFirmata
  2. Upload that sketch to your board (one-time step)
  3. Close the Arduino IDE / Serial Monitor (only one program can hold the
     serial port at a time)
  4. Install the library:  pip install pyfirmata2
  5. Run this script

Wiring (same as the other Arduino Uno versions):
  MQ-2 AOUT -> A0
  Buzzer    -> D8
  Red LED   -> D7
  Green LED -> D6
"""

from pyfirmata2 import Arduino
import time

PORT = 'COM3'   # Windows, e.g. 'COM3'. On Linux/Mac try '/dev/ttyUSB0' or
                # '/dev/ttyACM0'. Arduino(Arduino.AUTODETECT) also works
                # on most systems if you don't want to hardcode a port.

GAS_THRESHOLD  = 300 / 1023   # pyfirmata reports analog pins as a 0.0-1.0
                               # fraction of Vref, so scale the same way
                               # you would a raw 0-1023 analogRead() value
WARMUP_SECONDS = 20

board = Arduino(PORT)
board.samplingOn(100)   # start analog sampling every 100ms

gas_pin   = board.get_pin('a:0:i')   # analog pin A0, input
buzzer    = board.get_pin('d:8:o')   # digital pin D8, output
red_led   = board.get_pin('d:7:o')
green_led = board.get_pin('d:6:o')

print("Warming up sensor...")
end_time = time.time() + WARMUP_SECONDS
while time.time() < end_time:
    green_led.write(1)
    time.sleep(0.2)
    green_led.write(0)
    time.sleep(0.2)
print("Sensor ready.")

try:
    while True:
        gas_value = gas_pin.read()   # None until the first sample arrives
        if gas_value is not None:
            print(f"Gas Level: {gas_value:.3f}  (raw-equivalent: {gas_value * 1023:.0f})")

            if gas_value > GAS_THRESHOLD:
                red_led.write(1)
                green_led.write(0)
                buzzer.write(1)
                print("*** GAS LEAK DETECTED ***")
            else:
                red_led.write(0)
                green_led.write(1)
                buzzer.write(0)

        time.sleep(0.5)
except KeyboardInterrupt:
    board.exit()
    print("\nStopped.")
