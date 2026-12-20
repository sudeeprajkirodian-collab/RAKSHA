require('dotenv').config();
const express = require('express');
const http = require('http');
const cors = require('cors');
const { WebSocketServer } = require('ws');
const path = require('path');

const app = express();
const server = http.createServer(app);
const wss = new WebSocketServer({ server, path: '/live' });
const PORT = Number(process.env.PORT || 3000);
const TOKEN = process.env.DEVICE_TOKEN || '';
const STALE_AFTER_MS = Number(process.env.STALE_AFTER_MS || 15000);
let latest = null;
let history = [];

app.use(cors());
app.use(express.json({ limit: '32kb' }));
app.use(express.static(path.join(__dirname, 'public')));

function validNumber(v) { return typeof v === 'number' && Number.isFinite(v); }
function cleanTelemetry(body) {
  const lat = Number(body.latitude ?? body.lat);
  const lon = Number(body.longitude ?? body.lon ?? body.lng);
  if (!Number.isFinite(lat) || !Number.isFinite(lon) || Math.abs(lat) > 90 || Math.abs(lon) > 180) return null;
  const num = (v) => v === undefined || v === null || v === '' || !Number.isFinite(Number(v)) ? null : Number(v);
  return {
    latitude: lat, longitude: lon,
    altitude_m: num(body.altitude_m ?? body.altitude),
    speed_mps: num(body.speed_mps ?? body.speed),
    satellites: num(body.satellites ?? body.sats),
    hdop: num(body.hdop),
    battery_v: num(body.battery_v ?? body.voltage),
    battery_pct: num(body.battery_pct),
    temperature_c: num(body.temperature_c ?? body.temperature),
    metal_signal_pct: num(body.metal_signal_pct ?? body.induction),
    propulsion: typeof body.propulsion === 'string' ? body.propulsion.slice(0, 32) : null,
    camera: typeof body.camera === 'string' ? body.camera.slice(0, 32) : null,
    source: 'LIVE', received_at: new Date().toISOString()
  };
}
function snapshot() {
  if (!latest) return { connected: false, mode: 'NO DATA', telemetry: null, stale_after_ms: STALE_AFTER_MS };
  const age = Date.now() - Date.parse(latest.received_at);
  return { connected: age <= STALE_AFTER_MS, mode: age <= STALE_AFTER_MS ? 'LIVE' : 'STALE', age_ms: age, telemetry: latest, stale_after_ms: STALE_AFTER_MS };
}
function broadcast(data) {
  const msg = JSON.stringify(data);
  for (const client of wss.clients) if (client.readyState === 1) client.send(msg);
}

app.get('/api/health', (_req, res) => res.json({ ok: true, service: 'RAKSHA', time: new Date().toISOString() }));
app.get('/api/telemetry/latest', (_req, res) => res.json(snapshot()));
app.get('/api/telemetry/history', (_req, res) => res.json(history.slice(-500)));
app.post('/api/telemetry', (req, res) => {
  if (TOKEN && req.get('X-Device-Token') !== TOKEN) return res.status(401).json({ ok: false, error: 'Invalid device token' });
  const data = cleanTelemetry(req.body || {});
  if (!data) return res.status(400).json({ ok: false, error: 'Valid latitude and longitude are required' });
  latest = data;
  history.push(data);
  if (history.length > 2000) history = history.slice(-1500);
  const state = snapshot();
  broadcast({ type: 'telemetry', ...state });
  res.status(202).json({ ok: true, received_at: data.received_at });
});

wss.on('connection', (ws) => {
  ws.send(JSON.stringify({ type: 'telemetry', ...snapshot() }));
});
setInterval(() => broadcast({ type: 'status', ...snapshot() }), 3000).unref();

server.listen(PORT, () => console.log(`RAKSHA listening on :${PORT}`));
