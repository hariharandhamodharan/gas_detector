/* ============================================================
 * Gas Detection System - Arduino (C++ sketch)
 * Board  : Arduino Uno / Nano / Mega (or any board with an analog pin)
 * Sensor : MQ-2 (analog output) -- swap the name in comments below if
 *          you used a different MQ-series sensor; the wiring/code is
 *          the same, only the threshold and target gas differ.
 *
 * IMPORTANT: this file must sit inside a folder of the SAME name
 * ("gas_detector") for the Arduino IDE to open it -- that's an IDE
 * requirement, not something wrong with the file.
 *
 * Wiring:
 *   MQ-2  VCC  -> 5V
 *   MQ-2  GND  -> GND
 *   MQ-2  AOUT -> A0
 *   Buzzer (+) -> D8   (other leg -> GND)
 *   Red LED    -> D7   (through a ~220ohm resistor -> GND)
 *   Green LED  -> D6   (through a ~220ohm resistor -> GND)
 *
 * GAS_THRESHOLD is a raw analogRead() value (0-1023), not ppm. Watch
 * the Serial Monitor in clean air vs. near the gas source and adjust.
 * ============================================================ */

const int MQ2_PIN       = A0;
const int BUZZER_PIN    = 8;
const int RED_LED_PIN   = 7;
const int GREEN_LED_PIN = 6;

const int GAS_THRESHOLD        = 300;    // calibrate for your sensor
const unsigned long WARMUP_MS  = 20000;  // MQ-2 needs a moment to stabilize;
                                          // a few minutes gives steadier readings

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(MQ2_PIN, INPUT);

  Serial.begin(9600);
  Serial.println(F("Gas Detection System booting..."));
  Serial.println(F("Warming up sensor..."));

  unsigned long start = millis();
  while (millis() - start < WARMUP_MS) {
    digitalWrite(GREEN_LED_PIN, HIGH);
    delay(200);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(200);
  }
  Serial.println(F("Sensor ready."));
}

void loop() {
  int gasValue = analogRead(MQ2_PIN);

  Serial.print(F("Gas Level: "));
  Serial.println(gasValue);

  if (gasValue > GAS_THRESHOLD) {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println(F("*** GAS LEAK DETECTED ***"));
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, LOW);
  }

  delay(500);
}
