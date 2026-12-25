// Connects SigmaStudio (TCPi) to the DSP and captures every completed download.
#pragma once
#include <Adau1701.h>
#include <SelfbootImage.h>
#include <StatusLed.h>
#include <TcpiServer.h>
#include <functional>

class DspBridge : public TcpiDevice {
 public:
  DspBridge(I2cBus& bus, Adau1701& dsp, StatusLed& led, uint8_t eepromAddress)
    : bus_(bus), dsp_(dsp), led_(led), eepromAddress_(eepromAddress) {}

  void onConnect() override;
  void onWrite(const TcpiWrite& packet) override;
  size_t onRead(const TcpiRead& packet, uint8_t* out, size_t capacity) override;

  // Called as soon as a download is complete. `truncated` is set if it did not fit.
  using DownloadHandler = std::function<void(const SelfbootImage& image, bool truncated)>;
  void onDownload(DownloadHandler handler) { downloadHandler_ = handler; }

  const SelfbootImage& image() const { return image_; }

  bool downloading() const;
  bool captureReady() const { return complete_; }

 private:
  uint8_t i2cAddress(uint8_t chip) const;
  void capture(const TcpiWrite& packet);
  void startCapture();

  I2cBus&       bus_;
  Adau1701&     dsp_;
  StatusLed&    led_;
  uint8_t       eepromAddress_;
  DownloadHandler downloadHandler_;

  SelfbootImage image_;
  bool          hasProgram_  = false;
  bool          hasParams_   = false;
  bool          truncated_   = false;
  bool          complete_    = false;  // image_ holds a finished download
  uint32_t      lastWriteMs_ = 0;
};
