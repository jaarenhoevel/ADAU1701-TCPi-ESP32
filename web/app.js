import * as api from './api.js';

const POLL_MS = 3000;
const LATEST = 0;  // preset id of the latest download
const $ = (id) => document.getElementById(id);

let busy = false;       // an action is running
let rebooting = false;  // the device is restarting, so stop polling

// ── Messages ────────────────────────────────────────────────
function show(kind, text, link) {
  const box = $('message');
  box.className = `note ${kind}`;
  box.textContent = text;
  if (link) {
    const a = document.createElement('a');
    a.href = a.textContent = link;
    box.append(' ', a);
  }
  box.hidden = false;
}

function setBusy(value) {
  busy = value;
  document.querySelectorAll('main').forEach((m) => { m.inert = value; });
}

// Runs one action at a time with the page blocked.
async function run(progress, action) {
  if (busy || rebooting) return;
  setBusy(true);
  show('warn', progress);
  try {
    await action();
  } catch (error) {
    show('err', error.message);
  }
  if (rebooting) return;
  setBusy(false);
  await refreshStatus();
}

function reloadSoon(url = '/') {
  rebooting = true;
  setTimeout(() => { location.href = url; }, 6000);
}

// ── Status page ─────────────────────────────────────────────
async function refreshStatus() {
  if (busy || rebooting) return;
  let status;
  try {
    status = await api.getStatus();
    if (status.presetRevision !== shownRevision) await refreshPresets(status);
  } catch {
    if (!busy && !rebooting) $('dsp').textContent = 'Device not reachable';
    return;
  }
  if (busy || rebooting) return;  // an action started in the meantime
  $('ip').textContent = status.ip;
  $('network').textContent = status.apMode ? `${status.ssid} (setup mode)` : status.ssid;
  $('dsp').textContent = status.downloading ? '⏳ Downloading…' : status.dspRunning ? '● Running' : '○ Stopped';
  $('port').textContent = status.tcpPort;
  $('setup-hint').hidden = !status.apMode;
  $('download-error').hidden = !status.downloadError;
  $('download-error').textContent = status.downloadError || '';
}

$('reset-dsp').onclick = () => run('Resetting DSP…', async () => {
  await api.resetDsp();
  show('ok', 'DSP reset OK.');
});

$('save-eeprom').onclick = () => run('Writing to EEPROM, please wait…', async () => {
  await api.saveEeprom();
  show('ok', 'EEPROM written.');
});

// ── Presets ─────────────────────────────────────────────────
let presets = [];
let shownRevision = null;

function button(text, style, onclick) {
  const b = document.createElement('button');
  b.className = `small ${style}`;
  b.textContent = text;
  b.onclick = onclick;
  return b;
}

function span(style, text) {
  const s = document.createElement('span');
  s.className = style;
  s.textContent = text;
  return s;
}

function presetRow(preset, active) {
  const row = document.createElement('li');
  row.classList.toggle('active', active);
  row.append(span('name', preset.name));
  if (active) row.append(span('badge', '● Active'));
  else row.append(button('Load', '', () => run(`Loading ${preset.name}…`, async () => {
    await api.loadPreset(preset.id);
    show('ok', `${preset.name} loaded. It will also be loaded at power-on.`);
  })));
  if (preset.id === LATEST) return row;

  row.append(button('Rename', 'gray', () => {
    const name = prompt('New name', preset.name);
    if (!name || name === preset.name) return;
    run('Renaming…', async () => {
      await api.renamePreset(preset.id, name);
      show('ok', 'Renamed.');
    });
  }));
  if (!active) row.append(button('Delete', 'red', () => {
    if (!confirm(`Delete ${preset.name}?`)) return;
    run('Deleting…', async () => {
      await api.deletePreset(preset.id);
      show('ok', `${preset.name} deleted.`);
    });
  }));
  return row;
}

async function refreshPresets(status) {
  const list = await api.getPresets();
  shownRevision = status.presetRevision;
  presets = list.presets;
  const active = presets.find((p) => p.id === list.active);
  const hasLatest = presets.some((p) => p.id === LATEST);
  $('presets').replaceChildren(...presets.map((p) => presetRow(p, p === active)));
  $('preset').textContent = active ? active.name : 'None';
  $('save-form').hidden = !hasLatest;
  $('save-eeprom').disabled = !active;
  $('presets-hint').textContent = hasLatest ? ''
    : 'Do a Link Compile Download in SigmaStudio. It is stored here automatically.';
}

$('save-form').onsubmit = (event) => {
  event.preventDefault();
  const form = event.target;
  const name = form.elements.name.value.trim();
  if (presets.some((p) => p.name === name) && !confirm(`Replace ${name} with the latest download?`)) return;
  run('Saving…', async () => {
    await api.savePreset(name);
    form.reset();
    show('ok', `Saved as ${name}.`);
  });
};

// ── Configuration page ──────────────────────────────────────
async function loadConfig() {
  try {
    const config = await api.getConfig();
    $('wifi-form').elements.ssid.value = config.ssid;
    for (const [name, pin] of Object.entries(config.pins)) {
      const input = $('pins-form').elements[name];
      input.value = pin;
      input.max = config.maxGpio;
    }
    $('reserved-pins').textContent = `Not available: GPIO ${config.reservedPins.join(', ')}.`;
  } catch (error) {
    show('err', `Could not load the configuration: ${error.message}`);
  }
}

$('wifi-form').onsubmit = (event) => {
  event.preventDefault();
  const { ssid, password } = Object.fromEntries(new FormData(event.target));
  run(`Connecting to ${ssid}…`, async () => {
    let result;
    try {
      result = await api.saveWifi(password ? { ssid, password } : { ssid });
    } catch (error) {
      // Changing networks can cut this connection before the reply arrives.
      if (!(error instanceof TypeError)) throw error;
      rebooting = true;
      show('warn', 'The connection was lost while the device changed networks. ' +
                   'Look up its new IP address in your router, or reconnect to its hotspot.');
      return;
    }
    if (result.connected) {
      const url = `http://${result.ip}/`;
      show('ok', 'Connected! The device is rebooting. Join the same network and bookmark', url);
      reloadSoon(url);
    } else {
      show('err', `Could not connect to ${ssid}. The device is rebooting; check the password and try again.`);
      reloadSoon();
    }
  });
};

$('pins-form').onsubmit = (event) => {
  event.preventDefault();
  const pins = {};
  for (const [name, value] of new FormData(event.target)) pins[name] = value === '' ? null : Number(value);
  run('Saving pins…', async () => {
    await api.savePins(pins);
    show('ok', 'Saved. Rebooting…');
    reloadSoon();
  });
};

$('factory-reset').onclick = () => {
  if (!confirm('Clear WiFi and pin settings? Presets are kept.')) return;
  run('Clearing settings…', async () => {
    await api.factoryReset();
    rebooting = true;
    show('ok', 'Cleared. The device is rebooting into setup mode; connect to its WiFi hotspot.');
  });
};

// ── Navigation ──────────────────────────────────────────────
function route() {
  const page = location.hash.slice(1) || (location.pathname === '/config' ? 'config' : 'status');
  const config = page === 'config';
  $('config').hidden = !config;
  $('status').hidden = config;
  document.querySelectorAll('nav a').forEach((a) => {
    a.classList.toggle('active', a.hash === (config ? '#config' : '#status'));
  });
  if (!busy && !rebooting) $('message').hidden = true;
  if (config) loadConfig();
}

window.onhashchange = route;
route();
refreshStatus();
setInterval(() => { if (!document.hidden) refreshStatus(); }, POLL_MS);
