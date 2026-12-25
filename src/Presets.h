// DSP programs stored on the ESP32. The latest SigmaStudio download is always
// kept as preset 0; the active preset is loaded into the DSP at power-on.
#pragma once
#include <Adau1701.h>
#include <I2cEeprom.h>
#include <PresetStore.h>
#include "DspBridge.h"
#include "Settings.h"

class Presets {
 public:
  static constexpr int LATEST = 0;

  Presets(Settings& settings, Adau1701& dsp, DspBridge& bridge, I2cEeprom& eeprom)
    : settings_(settings), dsp_(dsp), bridge_(bridge), eeprom_(eeprom) {}

  void begin(const char* partition);  // mount the storage and load the active preset

  int  active() const { return settings_.activePreset; }
  std::vector<PresetStore::Info> list() { return store_.list(); }
  uint32_t revision() const { return revision_; }  // changes with the list or the active preset
  // Set if the last download could not be stored.
  const char* downloadError() const { return downloadError_; }

  // These return nullptr on success, otherwise an error message.
  const char* load(int id);
  const char* saveLatestAs(String name, int& id);  // replaces a preset with the same name
  const char* rename(int id, String name);
  const char* remove(int id);
  const char* saveActiveToEeprom();  // blocking, a few seconds
  const char* resetDsp();            // reset and load the active preset again

 private:
  void storeDownload(const SelfbootImage& image, bool truncated);
  const char* sendToDsp(int id);
  const char* checkName(String& name);
  int  findByName(const String& name);
  void setActive(int id);

  Settings&   settings_;
  Adau1701&   dsp_;
  DspBridge&  bridge_;
  I2cEeprom&  eeprom_;
  PresetStore store_;
  uint32_t    revision_      = 0;
  const char* downloadError_ = nullptr;
};
