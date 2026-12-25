// Client for the device's JSON API (see docs/API.md).

async function request(method, path, body) {
  const options = { method };
  if (body) {
    options.headers = { 'Content-Type': 'application/json' };
    options.body = JSON.stringify(body);
  }
  const response = await fetch('/api' + path, options);
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || `HTTP ${response.status}`);
  return data;
}

export const getStatus    = ()     => request('GET', '/status');
export const getConfig    = ()     => request('GET', '/config');
export const saveWifi     = (wifi) => request('POST', '/wifi', wifi);
export const savePins     = (pins) => request('POST', '/pins', pins);
export const getPresets   = ()         => request('GET', '/presets');
export const savePreset   = (name)     => request('POST', '/presets', { name });
export const loadPreset   = (id)       => request('POST', '/presets/load', { id });
export const renamePreset = (id, name) => request('POST', '/presets/rename', { id, name });
export const deletePreset = (id)       => request('POST', '/presets/delete', { id });
export const resetDsp     = ()     => request('POST', '/dsp/reset');
export const saveEeprom   = ()     => request('POST', '/eeprom/save');
export const factoryReset = ()     => request('POST', '/factory-reset');
