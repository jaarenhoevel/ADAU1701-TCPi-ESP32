# ADAU1701-TCPi-ESP32

WiFi bridge between **SigmaStudio** and the **ADAU1701 DSP** using a ~$3 ESP32.  
Replaces ICP1 / ICP3 / ICP5 USB dongles. No pops or clicks thanks to hardware safeload.

Stores your DSP programs as presets on the ESP32 and loads the active one at every power-on.

Based on [rarranzb/ADAU1701-TCPi-ESP32](https://github.com/rarranzb/ADAU1701-TCPi-ESP32). This version adds
presets, a JSON API, support for the Adafruit QT Py ESP32-S3 and a modular PlatformIO project.

![Hardware](docs/hardware.jpg)
<!-- Photo: ESP32 connected to JAB4/ADAU1701 board. Save as docs/hardware.jpg -->

---

## Supported boards

| Board | PlatformIO environment |
|-------|------------------------|
| Generic ESP32 DevKit | `esp32dev` (default) |
| Adafruit QT Py ESP32-S3, 8MB flash / no PSRAM (5426) | `qtpy_esp32s3` |
| Adafruit QT Py ESP32-S3, 4MB flash / 2MB PSRAM (5700) | `qtpy_esp32s3_n4r2` |

---

## Build and flash

You need [PlatformIO](https://platformio.org), either as the VS Code extension or as the `pio` command line tool.
Download or clone this repository, connect the board over USB and run this in the project folder:

```bash
# Generic ESP32
pio run -e esp32dev -t upload

# Adafruit QT Py ESP32-S3, 8MB flash / no PSRAM
pio run -e qtpy_esp32s3 -t upload

# Adafruit QT Py ESP32-S3, 4MB flash / 2MB PSRAM
pio run -e qtpy_esp32s3_n4r2 -t upload
```

The first build downloads the toolchain and takes a few minutes. `pio device monitor` shows the serial log.

If the QT Py is not detected, hold **BOOT**, tap **RESET**, release **BOOT**, and upload again.

> The first start formats the data partition used for presets. On a QT Py this erases files left there by
> other firmware, such as CircuitPython.

---

## First-time setup

1. The ESP32 creates a WiFi hotspot: **`ADAU1701-ESP32`** · password: `adau1701`
2. Connect to it and open **`http://192.168.4.1`**
3. Go to **Configuration** → enter your WiFi SSID and password → **Save**
4. The ESP32 connects to your network and shows the assigned IP address
5. Your browser redirects automatically — bookmark that IP
6. In SigmaStudio: `USBi → TCP/IP → <ESP32 IP> : 8086`

All settings (WiFi credentials, GPIO pins) are configured from the web interface — no code changes needed.

---

## Wiring

| ADAU1701 / JAB4 (J4) | ESP32 DevKit | QT Py ESP32-S3 |
|----------------------|--------------|----------------|
| SCL      | GPIO 17 | SCL (GPIO 6) |
| SDA      | GPIO 16 | SDA (GPIO 7) |
| RESET    | GPIO 21 | A0 (GPIO 18) |
| SELFBOOT (optional) | GPIO 19 | A1 (GPIO 17) |
| 3.3V     | 3.3V    | 3V |
| GND      | GND     | GND |

The QT Py uses its onboard NeoPixel as the status LED. Its STEMMA QT connector
is a separate I2C bus (SDA 41, SCL 40); to use it, set those pins in the web configuration.

Pins are reconfigurable from `http://ESP32-IP/config`.

---

## Features

- ✅ Full SigmaStudio TCPi protocol over WiFi (TCP port 8086)
- ✅ **Hardware safeload** — no pops or clicks when changing parameters in real time
- ✅ **Presets** stored on the ESP32, selected in the web interface and loaded at power-on
- ✅ **Save to EEPROM** from the web interface (selfboot, optional)
- ✅ Web interface for WiFi and GPIO configuration
- ✅ **JSON API** for scripts and other apps
- ✅ Shows assigned IP address before rebooting after WiFi setup
- ✅ AP mode for first-time setup from any phone or PC
- ✅ BOOT button resets the DSP and reloads the active preset

---

## Web interface

| URL | Description |
|-----|-------------|
| `http://IP/` | Status, presets, DSP reset, Save to EEPROM |
| `http://IP/config` | WiFi credentials, GPIO pins, factory reset |
| `http://IP/api/...` | [JSON API](docs/API.md) for scripts and other apps |

### Presets

The ESP32 stores DSP programs in its own flash and loads the active one into the DSP at every power-on,
before it connects to WiFi. No EEPROM or SELFBOOT wiring is needed.

1. Do a **Link Compile Download** in SigmaStudio. It is stored as **Latest download** and becomes active.
2. To keep it, open `http://ESP32-IP/`, enter a name and click **Save preset**.
3. Click **Load** to switch. The selected preset is also loaded at the next power-on.

Changes made with SigmaStudio's live controls are not stored on their own. Do another Link Compile Download
when you are finished.

**SELFBOOT:** set it low if your board has a switch or jumper. If it is high, the DSP first boots from its EEPROM.
The ESP32 detects this, waits until it has finished and then loads the preset, so you may briefly hear the
EEPROM program. To avoid that, save an empty program to the EEPROM.

### Save to EEPROM (optional)

Only needed if the DSP should start without the ESP32.

1. Load the preset you want, then open **Boot without the ESP32** and click **Save active preset to EEPROM**
2. Set SELFBOOT high on your DSP board and power cycle it

---

## ICP vs ESP32

| | ICP1/ICP3/ICP5 | This project |
|-|---------------|-------------|
| Connection | USB | WiFi |
| Cost | $30–40 | ~$3 |
| No pops on parameter change | ✗ | ✅ |
| Save to EEPROM | ✅ | ✅ |
| Presets, selectable without a PC running SigmaStudio | ✗ | ✅ |
| Web configuration | ✗ | ✅ |
| Open source | ✗ | ✅ |

---

## Project structure

| Path | Contents |
|------|----------|
| `src/main.cpp` | Creates the modules and connects them |
| `src/Board.h` | Default and reserved pins for each board |
| `src/Settings` | Settings stored in flash |
| `src/DspBridge` | Passes SigmaStudio packets to the DSP, captures downloads |
| `src/Presets` | Stores downloads, loads presets at power-on and on request |
| `src/WebApi` | JSON API and web app hosting |
| `web/` | Web app: plain HTML, CSS and JavaScript, no build step |
| `lib/I2cBus` | I2C access for devices with 16-bit register addresses |
| `lib/Adau1701` | DSP driver, register map, selfboot image builder |
| `lib/I2cEeprom` | EEPROM page writer |
| `lib/PresetStore` | Named data blobs in flash (LittleFS) |
| `lib/Tcpi` | SigmaStudio TCPi protocol and TCP server |
| `lib/WifiLink` | WiFi connection with hotspot fallback |
| `lib/StatusLed` | Status LED (GPIO or NeoPixel) |

The modules in `lib/` do not depend on `src/`, so they can be copied into other projects.

- **New board:** add its pins and data partition to `src/Board.h` and an environment to `platformio.ini`.
- **New API endpoint:** add a route in `src/WebApi.cpp`, a function in `web/api.js` and a line in `docs/API.md`.
- **Another device for SigmaStudio:** implement `TcpiDevice` from `lib/Tcpi`.

---

## How it works

The TCPi protocol used by SigmaStudio includes a `safeload` flag per write packet.
When `safeload=1` (real-time parameter update), this firmware uses the ADAU1701
hardware safeload registers (0x0810–0x081C) to transfer coefficients atomically
at the start of the next audio frame. The DSP never processes half-updated filters.

Large writes are split into 5-word chunks — one IST trigger per chunk.
No muting needed.

A Link Compile Download is recorded as a list of register writes and stored in flash. To load a preset,
the ESP32 mutes the DSP, replays that list and starts the DSP again.

---

## License

MIT — see [LICENSE](LICENSE.txt)
