#include "Presets.h"

static const char* const LATEST_NAME   = "Latest download";
static const char* const ERR_BUSY      = "A SigmaStudio download is in progress";
static const char* const ERR_NOT_FOUND = "Preset not found";
static const char* const ERR_WRITE     = "Could not write to flash. The storage may be full.";

void Presets::begin(const char* partition) {
  store_.begin(partition);
  bridge_.onDownload([this](const SelfbootImage& image, bool truncated) { storeDownload(image, truncated); });
  if (!store_.exists(active())) setActive(LATEST);
  if (!store_.exists(active())) {
    Serial.println("[PRESET] Nothing stored yet");
    return;  // leave the DSP alone, it may run from its EEPROM
  }
  if (const char* error = resetDsp()) Serial.printf("[PRESET] %s\n", error);
}

void Presets::storeDownload(const SelfbootImage& image, bool truncated) {
  downloadError_ = nullptr;
  if (truncated)
    downloadError_ = "The last download is too large to store";
  else if (!store_.write(LATEST, LATEST_NAME, image.data(), image.length()))
    downloadError_ = "The last download could not be stored. The storage may be full.";
  else
    setActive(LATEST);
  revision_++;
  Serial.printf("[PRESET] %s\n", downloadError_ ? downloadError_ : "Latest download stored");
}

void Presets::setActive(int id) {
  settings_.saveActivePreset(id);
  revision_++;
}

const char* Presets::sendToDsp(int id) {
  PresetStore::Data preset;
  if (!store_.exists(id)) return ERR_NOT_FOUND;
  if (!store_.read(id, preset)) return "The preset could not be read";
  for (int attempt = 0; attempt < 3; attempt++) {
    if (dsp_.load(preset.bytes.get(), preset.size)) {
      Serial.printf("[PRESET] Loaded '%s'\n", preset.name.c_str());
      return nullptr;
    }
    delay(20);
  }
  return "The DSP did not accept the program. Check the I2C wiring.";
}

const char* Presets::load(int id) {
  if (bridge_.downloading()) return ERR_BUSY;
  if (const char* error = sendToDsp(id)) return error;
  setActive(id);
  return nullptr;
}

const char* Presets::resetDsp() {
  if (bridge_.downloading()) return ERR_BUSY;
  dsp_.reset();
  return store_.exists(active()) ? sendToDsp(active()) : nullptr;
}

const char* Presets::checkName(String& name) {
  name.trim();
  if (name.isEmpty()) return "Missing name";
  if (name.length() > PresetStore::MAX_NAME) return "The name is too long";
  if (name == LATEST_NAME) return "This name is reserved";
  return nullptr;
}

int Presets::findByName(const String& name) {
  for (const auto& preset : store_.list())
    if (preset.name == name) return preset.id;
  return -1;
}

const char* Presets::saveLatestAs(String name, int& id) {
  if (const char* error = checkName(name)) return error;
  PresetStore::Data latest;
  if (!store_.read(LATEST, latest)) return "Nothing downloaded yet. Do a Link Compile Download first.";
  id = findByName(name);
  if (id < 0) {
    id = 1;
    while (store_.exists(id)) id++;
    if (id > PresetStore::MAX_PRESETS) return "Too many presets";
  }
  if (!store_.write(id, name, latest.bytes.get(), latest.size)) return ERR_WRITE;
  revision_++;
  return nullptr;
}

const char* Presets::rename(int id, String name) {
  if (const char* error = checkName(name)) return error;
  if (id == LATEST) return "The latest download cannot be renamed";
  if (!store_.exists(id)) return ERR_NOT_FOUND;
  const int existing = findByName(name);
  if (existing >= 0 && existing != id) return "Another preset has this name";
  if (!store_.rename(id, name)) return ERR_WRITE;
  revision_++;
  return nullptr;
}

const char* Presets::remove(int id) {
  if (id == LATEST) return "The latest download cannot be deleted";
  if (id == active()) return "The active preset cannot be deleted. Load another one first.";
  if (!store_.remove(id)) return ERR_NOT_FOUND;
  revision_++;
  return nullptr;
}

const char* Presets::saveActiveToEeprom() {
  if (bridge_.downloading()) return ERR_BUSY;
  PresetStore::Data preset;
  if (!store_.read(active(), preset, SelfbootImage::END_MARKER_SIZE))
    return "Nothing downloaded yet. Do a Link Compile Download first.";
  const size_t size = preset.size + SelfbootImage::END_MARKER_SIZE;
  Serial.printf("[EEPROM] Writing %u bytes to 0x%02X...\n", (unsigned)size, eeprom_.device());
  if (!eeprom_.write(0, preset.bytes.get(), size))
    return "EEPROM write failed. Check the I2C wiring and that the board has a writable EEPROM at 0x50.";
  Serial.println("[EEPROM] Done!");
  return nullptr;
}
