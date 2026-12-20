/*
  RAKSHA ESP32 GPS telemetry sender TEMPLATE
  Libraries: TinyGPSPlus (Mikal Hart)
  Board: ESP32 Dev Module (adjust for your exact board)

  IMPORTANT: Set WIFI_SSID, WIFI_PASSWORD, SERVER_URL, DEVICE_TOKEN,
  GPS_RX_PIN and GPS_TX_PIN to match your hardware before uploading.
  GPS_TX_PIN is the ESP32 UART RX pin (connect GPS TX -> this pin).
  GPS_RX_PIN is the ESP32 UART TX pin (connect GPS RX <- this pin) and
  may be left unused if your GPS only transmits NMEA.
*/
#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "https://YOUR-RAKSHA-SERVER.onrender.com/api/telemetry";
const char* DEVICE_TOKEN = "REPLACE_WITH_DEVICE_TOKEN";

static const int GPS_RX_PIN = 16; // ESP32 RX2: connect GPS TX here
static const int GPS_TX_PIN = 17; // ESP32 TX2: connect GPS RX here, if needed
static const uint32_t GPS_BAUD = 9600; // Set to your GPS module's actual baud rate
static const uint32_t SEND_INTERVAL_MS = 1000;

HardwareSerial GPSSerial(2);
TinyGPSPlus gps;
unsigned long lastSend = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(400); Serial.print('.');
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected" : " failed");
}

void setup() {
  Serial.begin(115200);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  connectWiFi();
}

void loop() {
  while (GPSSerial.available()) gps.encode(GPSSerial.read());
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (millis() - lastSend < SEND_INTERVAL_MS) return;
  lastSend = millis();

  if (!gps.location.isValid() || gps.location.age() > 5000) {
    Serial.println("GPS fix unavailable or stale; packet not sent");
    return;
  }

  Serial.printf("GPS %.6f, %.6f altitude %.1fm\n", gps.location.lat(), gps.location.lng(), gps.altitude.isValid() ? gps.altitude.meters() : 0.0);
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Token", DEVICE_TOKEN);
  String payload = "{";
  payload += "\"latitude\":" + String(gps.location.lat(), 6) + ",";
  payload += "\"longitude\":" + String(gps.location.lng(), 6) + ",";
  payload += "\"altitude_m\":" + String(gps.altitude.isValid() ? gps.altitude.meters() : 0.0, 1) + ",";
  payload += "\"speed_mps\":" + String(gps.speed.isValid() ? gps.speed.mps() : 0.0, 2) + ",";
  payload += "\"satellites\":" + String(gps.satellites.isValid() ? gps.satellites.value() : 0) + ",";
  payload += "\"hdop\":" + String(gps.hdop.isValid() ? gps.hdop.hdop() : 99.0, 1);
  payload += "}";
  int code = http.POST(payload);
  Serial.printf("RAKSHA server HTTP status: %d\n", code);
  if (code > 0) Serial.println(http.getString());
  http.end();
}
