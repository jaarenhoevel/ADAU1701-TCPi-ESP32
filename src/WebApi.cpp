#include "WebApi.h"

// Files from web/, embedded by board_build.embed_txtfiles in platformio.ini.
extern const char INDEX_HTML[] asm("_binary_web_index_html_start");
extern const char STYLE_CSS[]  asm("_binary_web_style_css_start");
extern const char API_JS[]     asm("_binary_web_api_js_start");
extern const char APP_JS[]     asm("_binary_web_app_js_start");

void WebApi::begin() {
  addWebApp();
  addApi();
  server_.onNotFound([this]() { sendError(404, "Not found"); });
  server_.begin();
}

void WebApi::restart() {
  server_.close();
  server_.begin();
}

void WebApi::addWebApp() {
  auto serve = [this](const char* path, const char* type, const char* content) {
    server_.on(path, HTTP_GET, [this, type, content]() {
      server_.sendHeader("Cache-Control", "no-cache");
      server_.send_P(200, type, content);
    });
  };
  serve("/",          "text/html",       INDEX_HTML);
  serve("/config",    "text/html",       INDEX_HTML);
  serve("/style.css", "text/css",        STYLE_CSS);
  serve("/api.js",    "text/javascript", API_JS);
  serve("/app.js",    "text/javascript", APP_JS);
}

void WebApi::addApi() {
  server_.on("/api/status",      HTTP_GET,  [this]() { getStatus(); });
  server_.on("/status",          HTTP_GET,  [this]() { getStatus(); });  // v1.0 URL
  server_.on("/api/config",      HTTP_GET,  [this]() { getConfig(); });
  server_.on("/api/wifi",        HTTP_POST, [this]() { postWifi(); });
  server_.on("/api/pins",        HTTP_POST, [this]() { postPins(); });
  server_.on("/api/eeprom/save", HTTP_POST, [this]() { sendResult(presets_.saveActiveToEeprom()); });
  server_.on("/api/dsp/reset",   HTTP_POST, [this]() { sendResult(presets_.resetDsp()); });
  server_.on("/api/presets",     HTTP_GET,  [this]() { getPresets(); });
  server_.on("/api/presets",     HTTP_POST, [this]() { postPresetSave(); });
  server_.on("/api/presets/load",   HTTP_POST, [this]() { postPresetLoad(); });
  server_.on("/api/presets/rename", HTTP_POST, [this]() { postPresetRename(); });
  server_.on("/api/presets/delete", HTTP_POST, [this]() { postPresetDelete(); });
  server_.on("/api/factory-reset", HTTP_POST, [this]() {
    settings_.clear();
    sendOk();
    reboot();
  });
}

void WebApi::getStatus() {
  JsonDocument doc;
  doc["ip"]           = wifi_.ip();
  doc["apMode"]       = wifi_.accessPoint();
  doc["ssid"]         = wifi_.accessPoint() ? String(wifi_.apSsid()) : settings_.ssid;
  doc["tcpPort"]      = tcpPort_;
  doc["dspRunning"]   = dsp_.running();
  doc["selfBoots"]    = dsp_.selfBoots();
  doc["activePreset"] = presets_.active();
  doc["presetRevision"] = presets_.revision();
  doc["downloading"]   = bridge_.downloading();
  doc["downloadError"] = presets_.downloadError();
  doc["captureReady"] = bridge_.captureReady();
  doc["captureLen"]   = bridge_.image().length();
  send(200, doc);
}

void WebApi::getConfig() {
  JsonDocument doc;
  doc["ssid"] = settings_.ssid;
  JsonObject pins = doc["pins"].to<JsonObject>();
  pins["scl"]      = settings_.pins.scl;
  pins["sda"]      = settings_.pins.sda;
  pins["reset"]    = settings_.pins.reset;
  if (settings_.pins.selfboot >= 0) pins["selfboot"] = settings_.pins.selfboot;
  else pins["selfboot"] = nullptr;  // not connected
  pins["led"]      = settings_.pins.led;
  doc["maxGpio"] = board::MAX_GPIO;
  JsonArray reserved = doc["reservedPins"].to<JsonArray>();
  for (int pin : board::RESERVED_PINS) reserved.add(pin);
  send(200, doc);
}

void WebApi::postWifi() {
  JsonDocument body;
  if (!readBody(body)) return;
  const String ssid = body["ssid"] | "";
  if (ssid.isEmpty()) return sendError(400, "Missing ssid");
  // Without a password, keep the current one.
  const String password = body["password"].is<const char*>() ? body["password"].as<String>() : settings_.password;
  settings_.saveWifi(ssid, password);

  JsonDocument reply;
  const bool connected = wifi_.tryNetwork(ssid, password);
  reply["ok"]        = true;
  reply["connected"] = connected;
  if (connected) reply["ip"] = wifi_.stationIp();
  send(200, reply);
  reboot();
}

void WebApi::postPins() {
  JsonDocument body;
  if (!readBody(body)) return;
  const PinConfig pins = {
    body["scl"]      | -1,
    body["sda"]      | -1,
    body["reset"]    | -1,
    body["selfboot"] | -1,
    body["led"]      | -1,
  };
  if (const char* error = board::checkPins(pins)) return sendError(400, error);
  settings_.savePins(pins);
  sendOk();
  reboot();
}

void WebApi::getPresets() {
  JsonDocument doc;
  doc["active"] = presets_.active();
  JsonArray list = doc["presets"].to<JsonArray>();
  for (const auto& preset : presets_.list()) {
    JsonObject item = list.add<JsonObject>();
    item["id"]   = preset.id;
    item["name"] = preset.name;
    item["size"] = preset.size;
  }
  send(200, doc);
}

void WebApi::postPresetSave() {
  JsonDocument body;
  if (!readBody(body)) return;
  int id;
  if (const char* error = presets_.saveLatestAs(body["name"] | "", id)) return sendError(409, error);
  JsonDocument reply;
  reply["ok"] = true;
  reply["id"] = id;
  send(200, reply);
}

void WebApi::postPresetLoad() {
  JsonDocument body;
  if (readBody(body)) sendResult(presets_.load(body["id"] | -1));
}

void WebApi::postPresetRename() {
  JsonDocument body;
  if (readBody(body)) sendResult(presets_.rename(body["id"] | -1, body["name"] | ""));
}

void WebApi::postPresetDelete() {
  JsonDocument body;
  if (readBody(body)) sendResult(presets_.remove(body["id"] | -1));
}

bool WebApi::readBody(JsonDocument& doc) {
  if (!deserializeJson(doc, server_.arg("plain")) && doc.is<JsonObject>()) return true;
  sendError(400, "Invalid JSON");
  return false;
}

void WebApi::send(int code, const JsonDocument& doc) {
  String text;
  serializeJson(doc, text);
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(code, "application/json", text);
}

void WebApi::sendOk() {
  JsonDocument doc;
  doc["ok"] = true;
  send(200, doc);
}

void WebApi::sendResult(const char* error) {
  if (error) return sendError(409, error);
  sendOk();
}

void WebApi::sendError(int code, const char* message) {
  JsonDocument doc;
  doc["ok"]    = false;
  doc["error"] = message;
  send(code, doc);
}

void WebApi::reboot() {
  delay(1500);  // let the response reach the browser
  ESP.restart();
}
