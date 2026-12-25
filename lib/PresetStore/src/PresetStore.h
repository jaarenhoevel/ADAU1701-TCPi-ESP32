// Named binary blobs in flash (LittleFS), one file per preset.
// Files are replaced atomically and checked with a CRC.
#pragma once
#include <Arduino.h>
#include <memory>
#include <vector>

class PresetStore {
 public:
  static constexpr int    MAX_PRESETS = 50;
  static constexpr size_t MAX_NAME    = 63;  // bytes, UTF-8

  struct Info {
    int    id;
    String name;
    size_t size;
  };

  struct Data {
    std::unique_ptr<uint8_t[]> bytes;
    size_t size = 0;
    String name;
  };

  // Mounts the data partition with this label, formatting it on first use.
  bool begin(const char* partition);

  std::vector<Info> list();  // sorted by id
  bool exists(int id);
  // `padding` zero bytes are allocated after the data.
  bool read(int id, Data& out, size_t padding = 0);
  // Creates or replaces a preset. Identical content is not written again.
  bool write(int id, const String& name, const uint8_t* data, size_t len);
  bool rename(int id, const String& name);
  bool remove(int id);

 private:
  bool mounted_ = false;
};
