# RAKSHA MK-II

A dark, typewriter-inspired rover command and monitoring interface for the RAKSHA six-wheel rocker-bogie platform.

## Included interface features
- Black command-console theme with cyan and electric-blue accents.
- Interactive map layers: light OpenStreetMap, dark CARTO, Esri satellite and cyan/night CARTO.
- Click-to-pin field observations; persistent browser-side register; latitude/longitude, MGRS, distance from home and bearing from home; CSV export.
- Procedural 3D six-wheel rocker-bogie rover visualization with drag-to-rotate 360-degree viewing, zoom and auto-rotation.
- GPS, camera, electronics, motors, metal-detector and radio module status panels.
- Camera stream URL input for browser-compatible video or MJPEG sources.
- Telemetry API for an ESP32 or other device, with optional device-token authentication.
- Clearly labelled UI demo mode; simulated values are never presented as real device telemetry.

## Deploy on Render
Create a **Web Service** from this repository and set:

- Root Directory: `RAKSHA_MK2/RAKSHA`
- Runtime: Node
- Build Command: `npm install`
- Start Command: `npm start`
- Instance: Free (or another plan you choose)

Optional environment variable:

- `DEVICE_TOKEN`: a long random secret shared with the device firmware. If omitted, telemetry POST requests are not token-protected; set it before connecting a real device.

## Telemetry API

`POST /api/telemetry` with JSON body:

```json
{
  "lat": 33.609284,
  "lon": 74.137932,
  "altitude_m": 972.2,
  "satellites": 8,
  "battery_v": 12.4,
  "temperature_c": 31.8,
  "propulsion": "STANDBY",
  "metal_detector": "SIGNAL READY",
  "heading_deg": 42,
  "camera_url": "",
  "modules": {
    "gps": "ONLINE",
    "camera": "STANDBY",
    "electronics": "ONLINE",
    "motors": "STANDBY",
    "metal_detector": "ONLINE",
    "radio": "CONNECTED"
  }
}
```

When `DEVICE_TOKEN` is configured, include it in the `X-Device-Token` HTTP header. The dashboard polls `GET /api/telemetry` every three seconds. `GET /api/health` reports service status. `GET /api/history` returns recent in-memory packets (history resets when the service restarts).

## Important integration notes
- The interface does not claim hardware is healthy unless telemetry reports it.
- Camera embedding depends on the camera's actual stream protocol, browser compatibility, network reachability and CORS policy. A proprietary H16 receiver display feed may require a separate capture/stream bridge; entering an arbitrary URL cannot create that feed.
- Map tiles and the Three.js / Leaflet / MGRS libraries load from third-party CDNs and map providers, so the browser needs internet access. Provider usage terms and limits apply.
- Observation marks and home position are currently stored in the browser's local storage, not a central database. They remain on that browser but are not shared across devices.
- The 3D rover is a stylized procedural visualization based on the supplied six-wheel rocker-bogie photographs, not a dimensionally exact CAD model. Replace it with a measured GLB model when one is available.
- MGRS output is calculated from the entered coordinates; confirm the required grid precision and datum for formal field records.

## Local run

```bash
npm install
npm start
```

Then open `http://localhost:10000`.
