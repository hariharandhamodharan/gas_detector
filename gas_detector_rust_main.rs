// ============================================================
// Gas Detection System - Rust (arduino-hal / avr-hal)
// Target: Arduino Uno (ATmega328P)
//
// This file is `src/main.rs` of a Cargo project. Save the accompanying
// gas_detector_rust_Cargo.toml as `Cargo.toml` at the project root --
// see the setup notes at the bottom of this file (or the README) for
// the full folder layout and build/flash commands.
//
// The Rust/AVR ecosystem moves faster than C/C++'s, so if the exact
// method names below have drifted, check the current examples at
// https://github.com/Rahix/avr-hal/tree/main/examples
//
// Wiring:
//   A0 (ADC0)  -> MQ-2 sensor analog output
//   D8         -> Buzzer
//   D7         -> Red LED   (danger)
//   D6         -> Green LED (safe)
// ============================================================
#![no_std]
#![no_main]

use arduino_hal::prelude::*;
use panic_halt as _;

const GAS_THRESHOLD: u16 = 300; // raw 10-bit ADC value (0-1023); calibrate for your sensor

#[arduino_hal::entry]
fn main() -> ! {
    let dp = arduino_hal::Peripherals::take().unwrap();
    let pins = arduino_hal::pins!(dp);
    let mut serial = arduino_hal::default_serial!(dp, pins, 9600);

    let mut buzzer = pins.d8.into_output();
    let mut red_led = pins.d7.into_output();
    let mut green_led = pins.d6.into_output();

    let mut adc = arduino_hal::Adc::new(dp.ADC, Default::default());
    let mut gas_pin = pins.a0.into_analog_input(&mut adc);

    ufmt::uwriteln!(&mut serial, "Gas Detection System booting...\r").unwrap_infallible();
    ufmt::uwriteln!(&mut serial, "Warming up sensor...\r").unwrap_infallible();

    for _ in 0..50 {
        green_led.set_high();
        arduino_hal::delay_ms(200);
        green_led.set_low();
        arduino_hal::delay_ms(200);
    }
    ufmt::uwriteln!(&mut serial, "Sensor ready.\r").unwrap_infallible();

    loop {
        let gas_value: u16 = gas_pin.analog_read(&mut adc);

        ufmt::uwriteln!(&mut serial, "Gas Level: {}\r", gas_value).unwrap_infallible();

        if gas_value > GAS_THRESHOLD {
            red_led.set_high();
            green_led.set_low();
            buzzer.set_high();
            ufmt::uwriteln!(&mut serial, "*** GAS LEAK DETECTED ***\r").unwrap_infallible();
        } else {
            red_led.set_low();
            green_led.set_high();
            buzzer.set_low();
        }

        arduino_hal::delay_ms(500);
    }
}

// ------------------------------------------------------------
// Setup notes (see README.md for the full walkthrough):
//   1. rustup toolchain install nightly
//   2. cargo install ravedude
//   3. sudo apt install avr-libc gcc-avr pkg-config avrdude   (Linux)
//   4. Project layout:
//        gas_detector/
//          Cargo.toml   <- gas_detector_rust_Cargo.toml, renamed
//          src/
//            main.rs    <- this file, renamed
//   5. From the project root: cargo run
//      (ravedude flashes the board automatically over USB)
// ------------------------------------------------------------
