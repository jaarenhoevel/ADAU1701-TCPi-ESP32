// Status LED on a plain GPIO or, on boards that have one, the onboard NeoPixel.
#pragma once
#include <Arduino.h>

class StatusLed {
 public:
  void begin(int pin);
  void set(bool on);
  void blink(int times);  // blocking, restores the previous state

 private:
  void apply();

  int  pin_ = -1;
  bool on_  = false;
};
