#include "TcpiServer.h"

void TcpiServer::poll() {
  if (!connected()) {
    client_ = server_.accept();
    if (!client_) return;
    Serial.printf("[TCP] Connection from %s\n", client_.remoteIP().toString().c_str());
    rxLen_ = 0;
    device_.onConnect();
  }

  if (!client_.available()) return;

  // read() returns what has arrived; readBytes() would wait for a full buffer.
  int n = client_.read(rx_ + rxLen_, RX_SIZE - rxLen_);
  if (n <= 0) return;
  rxLen_ += n;

  size_t consumed = tcpi::parse(rx_, rxLen_, *this);
  rxLen_ -= consumed;
  if (consumed > 0 && rxLen_ > 0) memmove(rx_, rx_ + consumed, rxLen_);

  if (rxLen_ == RX_SIZE) {
    Serial.println("[TCP] Packet too large, buffer dropped");
    rxLen_ = 0;
  }
}

void TcpiServer::onRead(const TcpiRead& packet) {
  uint8_t response[tcpi::RESPONSE_HEADER_SIZE + MAX_READ];
  size_t  count = device_.onRead(packet, response + tcpi::RESPONSE_HEADER_SIZE, MAX_READ);
  tcpi::writeResponseHeader(response, packet, count);
  if (connected()) client_.write(response, tcpi::RESPONSE_HEADER_SIZE + count);
}
