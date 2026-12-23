'use strict';
const express = require('express');
const path = require('path');
const app = express();
const PORT = process.env.PORT || 10000;
const DEVICE_TOKEN = process.env.DEVICE_TOKEN || '';
let latestTelemetry = null;
let lastPacketAt = null;
const history = [];
app.use(express.json({ limit: '64kb' }));
app.use(express.static(path.join(__dirname, 'public')));
app.get('/api/health', (_req, res) => res.json({ ok: true, service: 'RAKSHA MK-II', version: '2.0.0', deviceConnected: !!lastPacketAt && Date.now() - lastPacketAt < 15000 }));
app.get('/api/telemetry', (_req, res) => res.json({ telemetry: latestTelemetry, receivedAt: lastPacketAt, connected: !!lastPacketAt && Date.now() - lastPacketAt < 15000 }));
app.post('/api/telemetry', (req, res) => {
  const supplied = req.get('x-device-token') || req.body?.device_token || '';
  if (DEVICE_TOKEN && supplied !== DEVICE_TOKEN) return res.status(401).json({ ok: false, error: 'Invalid device token' });
  const b = req.body || {};
  const lat = Number(b.lat ?? b.latitude), lon = Number(b.lon ?? b.lng ?? b.longitude);
  if (!Number.isFinite(lat) || !Number.isFinite(lon) || Math.abs(lat) > 90 || Math.abs(lon) > 180) return res.status(400).json({ ok: false, error: 'Valid lat and lon are required' });
  latestTelemetry = {
    lat, lon,
    altitude_m: finiteOrNull(b.altitude_m ?? b.alt),
    satellites: finiteOrNull(b.satellites ?? b.sats),
    battery_v: finiteOrNull(b.battery_v ?? b.voltage),
    temperature_c: finiteOrNull(b.temperature_c ?? b.temp),
    propulsion: safeText(b.propulsion, 32),
    metal_detector: finiteOrNull(b.metal_detector ?? b.detector),
    camera_url: safeText(b.camera_url, 500),
    modules: cleanModules(b.modules),
    heading_deg: finiteOrNull(b.heading_deg ?? b.heading),
    received_at: new Date().toISOString()
  };
  lastPacketAt = Date.now(); history.push(latestTelemetry); if (history.length > 300) history.shift();
  res.json({ ok: true, received_at: latestTelemetry.received_at });
});
app.get('/api/history', (_req, res) => res.json({ items: history }));
app.get('*', (_req, res) => res.sendFile(path.join(__dirname, 'public', 'index.html')));
function finiteOrNull(v) { if (v === undefined || v === null || v === '') return null; const n = Number(v); return Number.isFinite(n) ? n : null; }
function safeText(v, max) { return typeof v === 'string' ? v.slice(0, max) : null; }
function cleanModules(v) { if (!v || typeof v !== 'object') return null; const out = {}; for (const k of ['gps','camera','electronics','motors','metal_detector','radio']) if (typeof v[k] === 'string') out[k] = v[k].slice(0, 24); return out; }
app.listen(PORT, () => console.log(`RAKSHA MK-II listening on ${PORT}`));
