#include "PresetStore.h"
#include <LittleFS.h>
#include <algorithm>
#include <new>

namespace {

const char* const DIRECTORY = "/presets";
const char* const TEMP_FILE = "/presets/new.tmp";
const char        MAGIC[4]  = {'D', 'S', 'P', '1'};

struct Header {
  char     magic[4];
  uint32_t size;
  uint32_t crc;
  char     name[PresetStore::MAX_NAME + 1];
};

String pathOf(int id) { return String(DIRECTORY) + "/" + String(id) + ".bin"; }

uint32_t crc32(const uint8_t* data, size_t len) {
  uint32_t crc = 0xFFFFFFFF;
  while (len--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
  }
  return ~crc;
}

bool readHeader(File& file, Header& h) {
  if (file.read((uint8_t*)&h, sizeof(h)) != sizeof(h)) return false;
  if (memcmp(h.magic, MAGIC, sizeof(MAGIC)) != 0) return false;
  h.name[PresetStore::MAX_NAME] = '\0';
  return file.size() == sizeof(h) + h.size;
}

}  // namespace

bool PresetStore::begin(const char* partition) {
  mounted_ = LittleFS.begin(true, "/littlefs", 5, partition);
  if (mounted_ && !LittleFS.exists(DIRECTORY)) mounted_ = LittleFS.mkdir(DIRECTORY);
  if (!mounted_) Serial.println("[PRESET] Storage not available");
  return mounted_;
}

std::vector<PresetStore::Info> PresetStore::list() {
  std::vector<Info> presets;
  if (!mounted_) return presets;
  File dir = LittleFS.open(DIRECTORY);
  while (File file = dir.openNextFile()) {
    Header h;
    int    id = -1;
    if (sscanf(file.name(), "%d.bin", &id) == 1 && id >= 0 && readHeader(file, h))
      presets.push_back({id, String(h.name), h.size});
  }
  std::sort(presets.begin(), presets.end(), [](const Info& a, const Info& b) { return a.id < b.id; });
  return presets;
}

bool PresetStore::exists(int id) { return mounted_ && id >= 0 && LittleFS.exists(pathOf(id).c_str()); }

bool PresetStore::read(int id, Data& out, size_t padding) {
  if (!exists(id)) return false;
  File   file = LittleFS.open(pathOf(id).c_str(), "r");
  Header h;
  if (!file || !readHeader(file, h)) return false;
  out.bytes.reset(new (std::nothrow) uint8_t[h.size + padding]());
  if (!out.bytes || file.read(out.bytes.get(), h.size) != h.size) return false;
  out.size = h.size;
  out.name = String(h.name);
  if (crc32(out.bytes.get(), out.size) == h.crc) return true;
  Serial.printf("[PRESET] %d is damaged\n", id);
  return false;
}

bool PresetStore::write(int id, const String& name, const uint8_t* data, size_t len) {
  if (!mounted_ || id < 0 || name.length() > MAX_NAME) return false;
  {
    Data old;
    if (read(id, old) && old.name == name && old.size == len && memcmp(old.bytes.get(), data, len) == 0) return true;
  }
  Header h = {};
  memcpy(h.magic, MAGIC, sizeof(MAGIC));
  h.size = len;
  h.crc  = crc32(data, len);
  memcpy(h.name, name.c_str(), name.length());

  File file = LittleFS.open(TEMP_FILE, "w");
  bool ok   = file && file.write((const uint8_t*)&h, sizeof(h)) == sizeof(h) && file.write(data, len) == len;
  file.close();
  // Closing flushes the data, so check the size before replacing the old file.
  if (ok) {
    File check = LittleFS.open(TEMP_FILE, "r");
    ok = check && check.size() == sizeof(h) + len;
  }
  ok = ok && LittleFS.rename(TEMP_FILE, pathOf(id).c_str());
  if (!ok) LittleFS.remove(TEMP_FILE);
  return ok;
}

bool PresetStore::rename(int id, const String& name) {
  Data data;
  return read(id, data) && write(id, name, data.bytes.get(), data.size);
}

bool PresetStore::remove(int id) { return exists(id) && LittleFS.remove(pathOf(id).c_str()); }
