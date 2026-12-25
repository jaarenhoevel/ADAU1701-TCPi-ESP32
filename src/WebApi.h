// HTTP server: JSON API under /api plus the embedded web app from web/.
// The API is documented in docs/API.md.
#pragma once
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WifiLink.h>
#include "Presets.h"
#include "Settings.h"

class WebApi {
 public:
  WebApi(Settings& settings, WifiLink& wifi, Adau1701& dsp, DspBridge& bridge, Presets& presets, uint16_t tcpPort)
    : settings_(settings), wifi_(wifi), dsp_(dsp), bridge_(bridge), presets_(presets), tcpPort_(tcpPort) {}

  void begin();    // register routes and start listening
  void restart();  // listen again after a network change
  void poll() { server_.handleClient(); }

 private:
  void addWebApp();
  void addApi();

  void getStatus();
  void getConfig();
  void postWifi();
  void postPins();
  void getPresets();
  void postPresetSave();
  void postPresetLoad();
  void postPresetRename();
  void postPresetDelete();

  bool readBody(JsonDocument& doc);  // sends the error response itself
  void send(int code, const JsonDocument& doc);
  void sendOk();
  void sendResult(const char* error);  // OK if nullptr
  void sendError(int code, const char* message);
  void reboot();

  Settings&  settings_;
  WifiLink&  wifi_;
  Adau1701&  dsp_;
  DspBridge& bridge_;
  Presets&   presets_;
  uint16_t   tcpPort_;
  WebServer  server_{80};
};
