#include "uplink.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>

#include <atomic>

#include "ota.h"

#if !__has_include("secrets.h")
#error "Falta include/secrets.h: copia include/secrets.example.h y completa tus datos"
#endif
#include "secrets.h"

namespace {

constexpr uint32_t WIFI_RETRY_MS = 20000;
constexpr uint32_t DISCORD_RETRY_MS = 15000;
constexpr uint32_t CRITICAL_REMINDER_MS = 30 * 60 * 1000;
constexpr uint32_t SHEETS_PERIOD_MS = 5 * 60 * 1000;
constexpr uint32_t SHEETS_RETRY_MS = 30 * 1000;

std::atomic<float> latestCelsius{0.0f};
std::atomic<Level> latestLevel{Level::Unknown};

void configure(NetworkClientSecure& client, HTTPClient& http) {
  client.useBuiltinCACertBundle();
  http.setConnectTimeout(10000);
  http.setTimeout(20000);  // Apps Script a veces tarda varios segundos
}

int httpsPost(const char* url, const char* contentType, const String& body,
              String* location = nullptr) {
  NetworkClientSecure client;
  HTTPClient http;
  configure(client, http);
  if (!http.begin(client, url)) return -1;
  http.addHeader("Content-Type", contentType);
  const int status = http.POST(body);
  if (location) *location = http.getLocation();
  http.end();
  return status;
}

String httpsGet(const String& url) {
  NetworkClientSecure client;
  HTTPClient http;
  configure(client, http);
  if (!http.begin(client, url)) return "";
  const int status = http.GET();
  const String response = status == 200 ? http.getString() : "HTTP " + String(status);
  http.end();
  return response;
}

bool sendDiscord(const String& message) {
  const String body = "{\"username\":\"UPS\",\"content\":\"" + message + "\"}";
  const int status = httpsPost(DISCORD_WEBHOOK_URL, "application/json", body);
  Serial.printf("Discord: HTTP %d\n", status);
  return status >= 200 && status < 300;
}

const char* nameOf(Level level) {
  if (level == Level::Critical) return "Critico";
  if (level == Level::Warning) return "Aviso";
  return "Normal";
}

bool sendSheets(float celsius, Level level) {
  const String body = String("{\"key\":\"") + SHEETS_KEY + "\",\"celsius\":" +
                      String(celsius, 2) + ",\"level\":\"" + nameOf(level) + "\"}";
  String location;
  const int status = httpsPost(SHEETS_URL, "application/json", body, &location);
  // Apps Script redirige recien despues de ejecutar el script: con el 302 el
  // dato ya fue procesado y reintentar duplicaria la fila.
  // La redireccion se sigue a mano porque HTTPClient reenvia el Content-Length
  // del POST en el GET y Google lo rechaza con un 400.
  const bool processed = status == HTTP_CODE_FOUND && location.length() > 0;
  Serial.printf("Sheets: HTTP %d %s\n", status,
                processed ? httpsGet(location).substring(0, 80).c_str() : "sin procesar");
  return processed;
}

String messageFor(Level level, float celsius) {
  const String temp = "**" + String(celsius, 1) + " °C**";
  switch (level) {
    case Level::Critical:
      return "🔥 CRÍTICO: la UPS está a " + temp;
    case Level::Warning:
      return "⚠️ La UPS está caliente: " + temp;
    case Level::SensorFail:
      return "❌ No puedo leer el sensor de temperatura de la UPS";
    default:
      return "✅ La UPS volvió a la normalidad: " + temp;
  }
}

void keepWifiAlive() {
  static uint32_t lastAttempt = 0;
  static bool started = false;
  if (started && millis() - lastAttempt < WIFI_RETRY_MS) return;
  started = true;
  lastAttempt = millis();
  Serial.println("WiFi: conectando...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// Si un envio falla, el nivel notificado no cambia y se reintenta solo.
void handleDiscord() {
  static bool announced = false;
  static Level notified = Level::Normal;
  static uint32_t lastSent = 0;
  static uint32_t lastFailure = 0;
  static bool failed = false;

  if (strlen(DISCORD_WEBHOOK_URL) == 0) return;
  if (failed && millis() - lastFailure < DISCORD_RETRY_MS) return;

  const Level level = latestLevel;
  const float celsius = latestCelsius;
  if (level == Level::Unknown) return;

  const bool startup = !announced && level != Level::SensorFail;
  const bool changed = level != notified;
  const bool reminder =
      level == Level::Critical && millis() - lastSent >= CRITICAL_REMINDER_MS;
  if (!startup && !changed && !reminder) return;

  const String message = startup && !changed
      ? "🔌 Monitor de la UPS encendido. Temperatura: **" + String(celsius, 1) + " °C**"
      : messageFor(level, celsius);
  failed = !sendDiscord(message);
  if (failed) {
    lastFailure = millis();
    return;
  }
  announced = true;
  notified = level;
  lastSent = millis();
}

void handleSheets() {
  static uint32_t lastTry = 0;
  static uint32_t wait = 0;
  if (strlen(SHEETS_URL) == 0) return;
  if (millis() - lastTry < wait) return;
  const Level level = latestLevel;
  if (level == Level::Unknown || level == Level::SensorFail) return;
  lastTry = millis();
  wait = sendSheets(latestCelsius, level) ? SHEETS_PERIOD_MS : SHEETS_RETRY_MS;
}

void networkTask(void*) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  bool wasConnected = false;
  while (true) {
    const bool connected = networkConnected();
    if (connected && !wasConnected) {
      Serial.printf("WiFi: conectado, IP %s, %d dBm\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    }
    wasConnected = connected;
    if (connected) {
      otaHandle();
      handleDiscord();
      handleSheets();
    } else {
      keepWifiAlive();
    }
    delay(500);
  }
}

}  // namespace

void networkBegin() {
  xTaskCreatePinnedToCore(networkTask, "network", 12 * 1024, nullptr, 1, nullptr, 0);
}

void networkUpdate(float celsius, Level level) {
  if (level != Level::SensorFail) latestCelsius = celsius;
  latestLevel = level;
}

bool networkConnected() { return WiFi.status() == WL_CONNECTED; }
