/*
  RAKSHA - ESP32 + NEO-6M combined Wi-Fi/GPS firmware
  Board: ESP32 Dev Module
  GPS: GY-NEO6MV2 / u-blox NEO-6M
  Wiring (as confirmed by user):
    GPS TX  -> ESP32 GPIO16 (RX2)
    GPS RX  -> ESP32 GPIO17 (TX2)
    GPS GND -> ESP32 GND
    GPS VCC -> ESP32 3V3

  GPS baud: starts at the common NEO-6M default of 9600.
  If no valid NMEA data is detected, it tries 38400 and reports the result.
  IMPORTANT: Set Wi-Fi SSID/password and, after deploying RAKSHA, the
  SERVER_URL and DEVICE_TOKEN below. Do not share your hotspot password.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>

const char* WIFI_SSID     = "YOUR_HOTSPOT_NAME";
const char* WIFI_PASSWORD = "YOUR_HOTSPOT_PASSWORD";

// Fill these AFTER RAKSHA is deployed on Render:
const char* SERVER_URL   = "https://YOUR-RAKSHA-SERVICE.onrender.com/api/telemetry";
const char* DEVICE_TOKEN = "YOUR_DEVICE_TOKEN";

static const int GPS_RX_PIN = 16;  // GPS TX -> ESP32 RX2
static const int GPS_TX_PIN = 17;  // GPS RX <- ESP32 TX2
static const uint32_t SEND_INTERVAL_MS = 2000;
static const uint32_t WIFI_RETRY_MS = 10000;

HardwareSerial GPSSerial(2);
TinyGPSPlus gps;

uint32_t gpsBaud = 9600;
uint32_t lastSend = 0;
uint32_t lastWiFiAttempt = 0;
uint32_t lastGpsByte = 0;
uint32_t lastValidSentence = 0;
uint32_t gpsBytes = 0;
bool triedAlternateBaud = false;

bool configIsPlaceholder(const char* s) {
  return String(s).indexOf("YOUR_") >= 0 || String(s).indexOf("YOUR-") >= 0;
}

void startGps(uint32_t baud) {
  GPSSerial.end();
  delay(100);
  gpsBaud = baud;
  GPSSerial.begin(gpsBaud, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.printf("GPS UART started at %lu baud (RX=%d, TX=%d)\n",
                (unsigned long)gpsBaud, GPS_RX_PIN, GPS_TX_PIN);
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Connecting to hotspot '%s'", WIFI_SSID);

  uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(400);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi connected.");
    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());
    Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
  } else {
    Serial.println("\nWi-Fi connection failed; will retry.");
  }
}

void readGps() {
  while (GPSSerial.available()) {
    char c = (char)GPSSerial.read();
    gps.encode(c);
    gpsBytes++;
    lastGpsByte = millis();
    if (gps.location.isUpdated() || gps.date.isUpdated() || gps.time.isUpdated()) {
      lastValidSentence = millis();
    }
  }
}

void postTelemetry() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No Wi-Fi; telemetry not sent.");
    return;
  }

  if (!gps.location.isValid() || gps.location.age() > 5000) {
    Serial.printf("Waiting for valid GPS fix. Bytes received: %lu\n",
                  (unsigned long)gpsBytes);
    return;
  }

  if (configIsPlaceholder(SERVER_URL) || configIsPlaceholder(DEVICE_TOKEN)) {
    Serial.println("GPS FIX OK, but SERVER_URL/DEVICE_TOKEN are placeholders.");
    Serial.printf("LAT=%.6f LON=%.6f ALT=%.1fm SAT=%lu\n",
                  gps.location.lat(), gps.location.lng(),
                  gps.altitude.isValid() ? gps.altitude.meters() : 0.0,
                  gps.satellites.isValid() ? gps.satellites.value() : 0);
    return;
  }

  String payload = "{";
  payload += "\"latitude\":" + String(gps.location.lat(), 6) + ",";
  payload += "\"longitude\":" + String(gps.location.lng(), 6) + ",";
  payload += "\"altitude_m\":" + String(gps.altitude.isValid() ? gps.altitude.meters() : 0.0, 1) + ",";
  payload += "\"speed_mps\":" + String(gps.speed.isValid() ? gps.speed.mps() : 0.0, 2) + ",";
  payload += "\"satellites\":" + String(gps.satellites.isValid() ? gps.satellites.value() : 0) + ",";
  payload += "\"hdop\":" + String(gps.hdop.isValid() ? gps.hdop.hdop() : 99.0, 1);
  payload += "}";

  WiFiClientSecure client;
  // Prototype convenience only. For production, replace with CA certificate validation.
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, SERVER_URL)) {
    Serial.println("Could not start HTTPS request.");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Token", DEVICE_TOKEN);
  int status = http.POST(payload);
  Serial.printf("RAKSHA HTTP status: %d\n", status);
  if (status > 0) Serial.println(http.getString());
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== RAKSHA GPS + Wi-Fi ===");
  Serial.println("GPS wiring: TX->GPIO16, RX->GPIO17, VCC->3V3, GND->GND");

  if (configIsPlaceholder(WIFI_SSID) || configIsPlaceholder(WIFI_PASSWORD)) {
    Serial.println("WARNING: Enter your hotspot SSID and password in the sketch.");
  }

  startGps(9600);
  connectWiFi();
}

void loop() {
  readGps();

  // If no valid GPS fields appear after 12 seconds, try the alternate common rate once.
  if (!triedAlternateBaud && millis() > 12000 && lastValidSentence == 0) {
    triedAlternateBaud = true;
    Serial.println("No valid GPS data at 9600; trying 38400 baud once.");
    startGps(38400);
    gpsBytes = 0;
  }

  if (WiFi.status() != WL_CONNECTED && millis() - lastWiFiAttempt >= WIFI_RETRY_MS) {
    lastWiFiAttempt = millis();
    connectWiFi();
  }

  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    if (gps.location.isValid()) {
      Serial.printf("GPS: %.6f, %.6f | Alt: %.1fm | Sats: %lu | Baud: %lu\n",
                    gps.location.lat(), gps.location.lng(),
                    gps.altitude.isValid() ? gps.altitude.meters() : 0.0,
                    gps.satellites.isValid() ? gps.satellites.value() : 0,
                    (unsigned long)gpsBaud);
    } else {
      Serial.printf("Waiting for GPS fix/data | UART bytes: %lu | baud: %lu\n",
                    (unsigned long)gpsBytes, (unsigned long)gpsBaud);
    }
    postTelemetry();
  }
}
