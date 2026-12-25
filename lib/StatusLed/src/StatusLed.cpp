#include "StatusLed.h"

void StatusLed::begin(int pin) {
  pin_ = pin;
  on_  = false;
#ifdef PIN_NEOPIXEL
  if (pin_ == PIN_NEOPIXEL) {
  #ifdef NEOPIXEL_POWER
    pinMode(NEOPIXEL_POWER, OUTPUT);
    digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
  #endif
    apply();
    return;
  }
#endif
  pinMode(pin_, OUTPUT);
  apply();
}

void StatusLed::set(bool on) {
  if (on == on_) return;
  on_ = on;
  apply();
}

void StatusLed::blink(int times) {
  bool before = on_;
  for (int i = 0; i < times; i++) {
    set(true);
    delay(100);
    set(false);
    delay(100);
  }
  set(before);
}

void StatusLed::apply() {
#ifdef PIN_NEOPIXEL
  if (pin_ == PIN_NEOPIXEL) {
    rgbLedWrite(PIN_NEOPIXEL, 0, 0, on_ ? 32 : 0);  // dim blue
    return;
  }
#endif
  digitalWrite(pin_, on_ ? HIGH : LOW);
}
