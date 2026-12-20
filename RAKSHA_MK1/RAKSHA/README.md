# RAKSHA — Rover Awareness & Knowledge System for Hazard Assessment

A fresh dashboard and telemetry backend inspired by the visible TRINETRA MK-1 interface. It intentionally does **not** display fabricated GPS coordinates as live data.

## Included
- Dark tactical-style responsive dashboard
- Live GPS marker, coordinate readout, breadcrumb trail and map layers (OpenStreetMap, CARTO dark, Esri satellite)
- HTTP telemetry ingest endpoint and WebSocket live updates
- Stale-data detection and clear LIVE / OFFLINE state
- Explicitly labelled demo simulation
- ESP32 + TinyGPSPlus HTTPS sender template

## Run locally
1. Install Node.js 18 or newer.
2. Copy `.env.example` to `.env` and set a long random `DEVICE_TOKEN`.
3. Run `npm install` then `npm start`.
4. Open `http://localhost:3000`.

## Device telemetry contract
POST JSON to `/api/telemetry` with header `X-Device-Token: <DEVICE_TOKEN>`.

Required:
```json
{"latitude":32.7,"longitude":74.8}
```
Optional fields: `altitude_m`, `speed_mps`, `satellites`, `hdop`, `battery_v`, `battery_pct`, `temperature_c`, `metal_signal_pct`, `propulsion`, `camera`.

The server validates coordinate ranges. The browser subscribes to `/live` and updates only from received telemetry. Data becomes stale after `STALE_AFTER_MS` (default 15 seconds).

## ESP32 setup — do not upload the template unchanged
Edit `firmware/esp32_gps_sender.ino`:
- Wi-Fi SSID and password
- deployed server URL
- same device token as server
- GPS UART RX/TX pins and baud rate to match the actual board/wiring/module

The sample uses UART2 pins 16/17 as common ESP32 defaults, not a claim about your current wiring. Verify your exact ESP32 board and GPS connections first. For Render or another public HTTPS host, ESP32 TLS certificate validation should be configured for production; the simple `HTTPClient` example may require a secure client and root CA depending on the deployment.

## Deployment
Deploy this folder as a Node web service on Render (or any Node host): build command `npm install`, start command `npm start`. Add environment variables `DEVICE_TOKEN` and optionally `STALE_AFTER_MS`. Set the ESP32 `SERVER_URL` to the deployed `/api/telemetry` URL.

## Important current limitations
This is a working software starter, not yet connected to your physical rover. Battery, induction, temperature, camera and propulsion fields remain unavailable until the relevant sensors/controllers send them. The 3D rover illustration is a schematic CSS visualization, not a measured CAD model. The dashboard map uses public tile providers; their availability and usage policies apply.
