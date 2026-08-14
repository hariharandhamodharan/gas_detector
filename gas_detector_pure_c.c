/* ============================================================
 * Gas Detection System - Pure C (bare-metal, no Arduino framework)
 * Target : ATmega328P @ 16 MHz (i.e. Arduino Uno / Nano hardware,
 *          programmed directly with avr-gcc instead of the Arduino IDE)
 *
 * Build  : avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os \
 *              -o gas_detector.elf gas_detector_pure_c.c
 *          avr-objcopy -O ihex -R .eeprom gas_detector.elf gas_detector.hex
 * Flash  : avrdude -c arduino -p atmega328p -P /dev/ttyUSB0 -b 115200 \
 *              -U flash:w:gas_detector.hex:i
 *          (swap /dev/ttyUSB0 for your port, e.g. COM3 on Windows)
 *
 * Pin map (Arduino label -> AVR register/bit):
 *   A0  (ADC0)   -> MQ-2 sensor analog output
 *   D8  (PB0)    -> Buzzer
 *   D7  (PD7)    -> Red LED   (danger)
 *   D6  (PD6)    -> Green LED (safe)
 *
 * GAS_THRESHOLD is a raw 10-bit ADC value (0-1023), not ppm. It is a
 * starting point only -- expose the sensor to clean air and to the
 * gas you care about, watch the printed values, and adjust.
 * ============================================================ */

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdlib.h>

#define GAS_THRESHOLD   300u
#define WARMUP_CYCLES   50u      /* 50 x 400ms  = ~20s warm-up   */

static void adc_init(void) {
    ADMUX  = (1 << REFS0);                                   /* AVCC reference, channel 0        */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); /* enable, /128 prescaler */
}

static uint16_t adc_read(uint8_t channel) {
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);
    ADCSRA |= (1 << ADSC);          /* start conversion   */
    while (ADCSRA & (1 << ADSC));   /* wait for completion */
    return ADC;
}

static void uart_init(void) {
    uint16_t ubrr = (F_CPU / 16 / 9600UL) - 1;
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);   /* 8N1 */
}

static void uart_putchar(char c) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

static void uart_print(const char *s) {
    while (*s) uart_putchar(*s++);
}

static void uart_print_uint(uint16_t v) {
    char buf[6];
    utoa(v, buf, 10);
    uart_print(buf);
}

int main(void) {
    DDRB |= (1 << PB0);              /* buzzer  -> output */
    DDRD |= (1 << PD7) | (1 << PD6); /* LEDs    -> output */

    adc_init();
    uart_init();

    uart_print("Gas Detection System booting...\r\n");
    uart_print("Warming up sensor...\r\n");

    for (uint16_t i = 0; i < WARMUP_CYCLES; i++) {
        PORTD ^= (1 << PD6);
        _delay_ms(400);
    }
    PORTD &= ~(1 << PD6);
    uart_print("Sensor ready.\r\n");

    while (1) {
        uint16_t gasValue = adc_read(0);   /* ADC0 = A0 */

        uart_print("Gas Level: ");
        uart_print_uint(gasValue);
        uart_print("\r\n");

        if (gasValue > GAS_THRESHOLD) {
            PORTD |= (1 << PD7);    /* red LED ON   */
            PORTD &= ~(1 << PD6);   /* green LED OFF */
            PORTB |= (1 << PB0);    /* buzzer ON    */
            uart_print("*** GAS LEAK DETECTED ***\r\n");
        } else {
            PORTD &= ~(1 << PD7);
            PORTD |= (1 << PD6);
            PORTB &= ~(1 << PB0);
        }

        _delay_ms(500);
    }

    return 0;
}
