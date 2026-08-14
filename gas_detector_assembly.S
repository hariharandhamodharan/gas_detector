; ============================================================
; Gas Detection System - AVR Assembly (GNU avr-as syntax)
; Target : ATmega328P @ 16 MHz (Arduino Uno / Nano hardware)
;
; Build : avr-gcc -mmcu=atmega328p -c gas_detector_assembly.S -o gas_detector.o
;         avr-gcc -mmcu=atmega328p gas_detector.o -o gas_detector.elf
;         avr-objcopy -O ihex -R .eeprom gas_detector.elf gas_detector.hex
; Flash : avrdude -c arduino -p atmega328p -P /dev/ttyUSB0 -b 115200 \
;             -U flash:w:gas_detector.hex:i
;
; Pin map:
;   ADC0 (A0) -> MQ-2 sensor analog output
;   PB0  (D8) -> Buzzer
;   PD7  (D7) -> Red LED   (danger)
;   PD6  (D6) -> Green LED (safe)
;
; Threshold: raw 10-bit ADC value, 0-1023 range. Calibrate for your
; own sensor/environment -- this is only a starting point.
;
; NOTE: the delay routines below are simple busy-wait loops, not
; cycle-exact. They're close enough to see the system work, but if
; you need precise timing, use Timer1 with an interrupt instead.
; ============================================================

#include <avr/io.h>

.equ GAS_THRESHOLD, 300

.section .text
.global main

main:
    ; ---- Configure outputs ----
    sbi   _SFR_IO_ADDR(DDRB), DDB0        ; PB0 (D8, buzzer)    -> output
    sbi   _SFR_IO_ADDR(DDRD), DDD7        ; PD7 (D7, red LED)   -> output
    sbi   _SFR_IO_ADDR(DDRD), DDD6        ; PD6 (D6, green LED) -> output

    ; ---- Configure ADC: AVCC reference, channel 0, /128 prescaler ----
    ldi   r16, (1 << REFS0)
    sts   ADMUX, r16
    ldi   r16, (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0)
    sts   ADCSRA, r16

    ; ---- Warm-up: blink green LED for ~20s (50 x 400ms) ----
    ldi   r18, 50
warmup_loop:
    sbi   _SFR_IO_ADDR(PORTD), PD6
    rcall delay_400ms
    cbi   _SFR_IO_ADDR(PORTD), PD6
    rcall delay_400ms
    dec   r18
    brne  warmup_loop

main_loop:
    ; ---- Start conversion on ADC0 ----
    lds   r16, ADCSRA
    ori   r16, (1 << ADSC)
    sts   ADCSRA, r16
wait_adc:
    lds   r16, ADCSRA
    sbrc  r16, ADSC          ; skip next instruction once ADSC clears
    rjmp  wait_adc

    ; ---- Read result (ADCL MUST be read before ADCH) ----
    lds   r16, ADCL          ; low byte
    lds   r17, ADCH          ; high byte -> r17:r16 = 10-bit result

    ; ---- Compare 16-bit result against GAS_THRESHOLD (unsigned) ----
    ldi   r19, lo8(GAS_THRESHOLD)
    ldi   r20, hi8(GAS_THRESHOLD)
    cp    r16, r19
    cpc   r17, r20
    brlo  safe_state          ; branch if result < threshold

danger_state:
    sbi   _SFR_IO_ADDR(PORTD), PD7        ; red LED ON
    cbi   _SFR_IO_ADDR(PORTD), PD6        ; green LED OFF
    sbi   _SFR_IO_ADDR(PORTB), PB0        ; buzzer ON
    rjmp  loop_delay

safe_state:
    cbi   _SFR_IO_ADDR(PORTD), PD7        ; red LED OFF
    sbi   _SFR_IO_ADDR(PORTD), PD6        ; green LED ON
    cbi   _SFR_IO_ADDR(PORTB), PB0        ; buzzer OFF

loop_delay:
    rcall delay_400ms
    rcall delay_100ms
    rjmp  main_loop

; ============================================================
; Approximate busy-wait delays (uncalibrated, good enough for a demo)
; ============================================================
delay_400ms:
    ldi   r24, 40
d400_outer:
    rcall delay_10ms
    dec   r24
    brne  d400_outer
    ret

delay_100ms:
    ldi   r24, 10
d100_outer:
    rcall delay_10ms
    dec   r24
    brne  d100_outer
    ret

delay_10ms:
    ldi   r25, 250
d10_l1:
    ldi   r23, 16
d10_l2:
    dec   r23
    brne  d10_l2
    dec   r25
    brne  d10_l1
    ret
