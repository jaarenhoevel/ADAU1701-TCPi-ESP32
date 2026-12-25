// =============================================================
// ADAU1701-TCPi-ESP32  v1.0
// WiFi bridge between SigmaStudio and ADAU1701 DSP
//
// This file only wires the modules together:
//   lib/      reusable modules (I2C, DSP, EEPROM, presets, TCPi, WiFi, LED)
//   src/      this application (board pins, settings, bridge, presets, web API)
//   web/      web app, talks to the firmware through the JSON API
//
// https://github.com/rarranzb/ADAU1701-TCPi-ESP32
// License: MIT
// =============================================================
#include <Arduino.h>
#include <Adau1701.h>
#include <I2cBus.h>
#include <I2cEeprom.h>
#include <StatusLed.h>
#include <TcpiServer.h>
#include <WifiLink.h>
#include "Board.h"
#include "DspBridge.h"
#include "Presets.h"
#include "Settings.h"
#include "WebApi.h"

Settings   settings;
StatusLed  led;
WifiLink   wifi("ADAU1701-ESP32", "adau1701");
I2cBus     i2c(Wire);
Adau1701   dsp(i2c);
I2cEeprom  eeprom(i2c);
DspBridge  bridge(i2c, dsp, led, eeprom.device());
Presets    presets(settings, dsp, bridge, eeprom);
TcpiServer sigmaStudio(bridge);
WebApi     web(settings, wifi, dsp, bridge, presets, sigmaStudio.port());

void setup() {
  Serial.begin(115200);
  Serial.println("\n[BOOT] ADAU1701-TCPi-ESP32 v1.0");

  settings.load();
  led.begin(settings.pins.led);
  dsp.begin(settings.pins.reset, settings.pins.selfboot);
  pinMode(board::BOOT_BUTTON, INPUT_PULLUP);
  i2c.begin(settings.pins.sda, settings.pins.scl);
  presets.begin(board::STORAGE_PARTITION);  // audio first, WiFi can take a while
  i2c.scan(Serial);

  if (!wifi.connect(settings.ssid, settings.password)) wifi.startAccessPoint();
  web.begin();
  if (!wifi.accessPoint()) {
    sigmaStudio.begin();
    Serial.printf("[BOOT] Ready  TCP:%d  HTTP:80\n", sigmaStudio.port());
  }
  led.blink(wifi.accessPoint() ? 10 : 2);
}

// BOOT button: reset the DSP and load the active preset again
void checkButton() {
  if (digitalRead(board::BOOT_BUTTON) != LOW) return;
  delay(50);
  if (digitalRead(board::BOOT_BUTTON) != LOW) return;
  Serial.println("[BTN] DSP reset");
  led.blink(3);
  presets.resetDsp();
  while (digitalRead(board::BOOT_BUTTON) == LOW) delay(10);
}

void loop() {
  web.poll();
  if (wifi.accessPoint()) return;  // setup mode

  checkButton();

  if (!wifi.connected()) {
    Serial.println("[WiFi] Lost -> reconnecting...");
    if (!wifi.connect(settings.ssid, settings.password)) {
      wifi.startAccessPoint();
      web.restart();
      return;
    }
  }

  sigmaStudio.poll();
  led.set(sigmaStudio.connected());
}
