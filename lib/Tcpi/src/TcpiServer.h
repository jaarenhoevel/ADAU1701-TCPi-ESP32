// TCP server for SigmaStudio (one client at a time).
#pragma once
#include <WiFi.h>
#include "TcpiProtocol.h"

// What the server controls. Implement this to bridge TCPi to a device.
class TcpiDevice {
 public:
  virtual ~TcpiDevice() = default;
  virtual void onConnect() {}
  virtual void onWrite(const TcpiWrite& packet) = 0;
  // Fill `out` with up to `capacity` bytes and return the number of bytes read.
  virtual size_t onRead(const TcpiRead& packet, uint8_t* out, size_t capacity) = 0;
};

class TcpiServer : private TcpiPacketHandler {
 public:
  explicit TcpiServer(TcpiDevice& device, uint16_t port = 8086) : device_(device), port_(port), server_(port) {}

  void begin() { server_.begin(); }
  void poll();  // call from loop()

  bool     connected() { return client_ && client_.connected(); }
  uint16_t port() const { return port_; }

 private:
  static constexpr size_t RX_SIZE  = 16 * 1024;
  static constexpr size_t MAX_READ = 256;

  void onWrite(const TcpiWrite& packet) override { device_.onWrite(packet); }
  void onRead(const TcpiRead& packet) override;

  TcpiDevice& device_;
  uint16_t    port_;
  WiFiServer  server_;
  WiFiClient  client_;
  uint8_t     rx_[RX_SIZE];
  size_t      rxLen_ = 0;
};
