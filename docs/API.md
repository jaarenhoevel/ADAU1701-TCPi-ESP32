# JSON API

The web app in `web/` uses only this API, so scripts and other apps can do everything it does.
Requests and responses are JSON. Errors have a 4xx or 5xx status and this body:

```json
{ "ok": false, "error": "Missing ssid" }
```

| Method | Path | Request body | Response |
|--------|------|--------------|----------|
| GET  | `/api/status` | – | see below |
| GET  | `/api/config` | – | see below |
| POST | `/api/wifi` | `{"ssid": "...", "password": "..."}` | `{"ok": true, "connected": true, "ip": "192.168.1.50"}`, then reboots |
| POST | `/api/pins` | `{"scl": 17, "sda": 16, "reset": 21, "selfboot": 19, "led": 2}` | `{"ok": true}`, then reboots |
| POST | `/api/dsp/reset` | – | `{"ok": true}` |
| GET  | `/api/presets` | – | see below |
| POST | `/api/presets` | `{"name": "Movie"}` | `{"ok": true, "id": 1}` |
| POST | `/api/presets/load` | `{"id": 1}` | `{"ok": true}` once the DSP runs it |
| POST | `/api/presets/rename` | `{"id": 1, "name": "Cinema"}` | `{"ok": true}` |
| POST | `/api/presets/delete` | `{"id": 1}` | `{"ok": true}` |
| POST | `/api/eeprom/save` | – | `{"ok": true}` once writing has finished (a few seconds) |
| POST | `/api/factory-reset` | – | `{"ok": true}`, then reboots |

- `/api/wifi`: leave out `password` to keep the current one. The reply can take 10 seconds. The settings are
  saved even if `connected` is `false`. The reply can be lost if the device changes networks.
- `/api/pins`: use `null` for `selfboot` if it is not connected. The other pins are required.
- `/api/presets` (POST): saves a copy of the latest download. A preset with the same name is replaced.
- `/api/presets/load`: the preset also becomes the one loaded at power-on.
- `/api/presets/delete`: the active preset cannot be deleted.
- `/api/dsp/reset`: resets the DSP and loads the active preset again.
- `/api/eeprom/save`: writes the active preset to the EEPROM on the DSP board.
- `/api/factory-reset`: clears WiFi, pins and the active selection. Presets are kept.

There is no authentication: anyone on the same network can use the API.

## GET /api/status

```json
{
  "ip": "192.168.1.50",
  "apMode": false,
  "ssid": "MyNetwork",
  "tcpPort": 8086,
  "dspRunning": true,
  "selfBoots": false,
  "activePreset": 0,
  "presetRevision": 3,
  "downloading": false,
  "downloadError": null,
  "captureReady": true,
  "captureLen": 9312
}
```

- `selfBoots`: the DSP read its EEPROM after the last reset, so its SELFBOOT pin is high.
- `presetRevision`: changes whenever the preset list or the active preset changes.
- `downloadError`: a message if the last SigmaStudio download could not be stored.
- `captureReady`, `captureLen`: state of the current SigmaStudio session, kept from earlier versions.

Also available at `/status`, the URL used by earlier versions.

## GET /api/config

```json
{
  "ssid": "MyNetwork",
  "pins": { "scl": 17, "sda": 16, "reset": 21, "selfboot": 19, "led": 2 },
  "maxGpio": 39,
  "reservedPins": [6, 7, 8, 9, 10, 11]
}
```

The WiFi password is never returned.

## GET /api/presets

```json
{
  "active": 1,
  "presets": [
    { "id": 0, "name": "Latest download", "size": 9312 },
    { "id": 1, "name": "Movie", "size": 9312 }
  ]
}
```

Preset 0 is always the latest SigmaStudio download. It does not exist until the first download.

## Example

```bash
curl http://192.168.1.50/api/status
curl -X POST http://192.168.1.50/api/dsp/reset
curl -X POST http://192.168.1.50/api/presets/load -H 'Content-Type: application/json' -d '{"id": 1}'
curl -X POST http://192.168.1.50/api/pins -H 'Content-Type: application/json' \
  -d '{"scl": 17, "sda": 16, "reset": 21, "selfboot": 19, "led": 2}'
```
