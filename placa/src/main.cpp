// Monitor de temperatura de la UPS: lee un DS18B20, lo grafica en la pantalla
// y avisa por Discord. Los umbrales estan en alerts.h y las claves en secrets.h.

#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>

#include <algorithm>
#include <cmath>

#include "alerts.h"
#include "display.h"
#include "ota.h"
#include "uplink.h"

constexpr uint8_t PIN_SENSOR = 2;        // IO2
constexpr uint32_t CONVERSION_MS = 800;  // a 12 bits tarda hasta 750 ms
constexpr float POWER_ON_VALUE = 85.0f;  // valor del sensor antes de medir
constexpr int MAX_FAILED_READS = 3;      // tolera algun error suelto de lectura

// Un punto por pixel: 288 puntos de 75 s son 6 horas.
constexpr int HISTORY_SIZE = 288;
constexpr uint32_t HISTORY_STEP_MS = 75 * 1000;
constexpr int GRAPH_X = 30;
constexpr int GRAPH_Y = 72;
constexpr int GRAPH_H = 92;

Display lcd;
LGFX_Sprite canvas(&lcd);
OneWire oneWire(PIN_SENSOR);
DallasTemperature sensors(&oneWire);

float history[HISTORY_SIZE];  // NAN = sin dato; el mas nuevo va al final
float stepSum = 0;
int stepCount = 0;

void showMessage(const char* title, const char* line1, const char* line2) {
  canvas.fillScreen(TFT_BLACK);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(TFT_ORANGE);
  canvas.setFont(&fonts::FreeSansBold18pt7b);
  canvas.drawString(title, canvas.width() / 2, 45);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::FreeSans12pt7b);
  canvas.drawString(line1, canvas.width() / 2, 95);
  canvas.drawString(line2, canvas.width() / 2, 128);
  canvas.pushSprite(0, 0);
  Serial.printf("%s | %s | %s\n", title, line1, line2);
}

void recordHistory(float celsius) {
  static uint32_t stepStart = millis();
  if (!std::isnan(celsius)) {
    stepSum += celsius;
    stepCount++;
  }
  if (millis() - stepStart < HISTORY_STEP_MS) return;
  stepStart += HISTORY_STEP_MS;
  std::copy(history + 1, history + HISTORY_SIZE, history);
  history[HISTORY_SIZE - 1] = stepCount ? stepSum / stepCount : NAN;
  stepSum = 0;
  stepCount = 0;
}

uint16_t colorFor(Level level) {
  if (level == Level::Critical) return TFT_RED;
  if (level == Level::Warning) return TFT_ORANGE;
  return TFT_GREEN;
}

void drawGraph(float low, float high, uint16_t color) {
  // Escala con margen y de al menos 2 grados, para no agrandar el ruido.
  const float middle = (low + high) / 2;
  const float half = std::max((high - low) / 2 + 0.3f, 1.0f);
  const float bottom = middle - half;
  const float top = middle + half;
  const auto toY = [&](float celsius) {
    return GRAPH_Y + GRAPH_H - 1 -
           (int)lroundf((celsius - bottom) / (top - bottom) * (GRAPH_H - 1));
  };

  canvas.drawRect(GRAPH_X - 1, GRAPH_Y - 1, HISTORY_SIZE + 2, GRAPH_H + 2, TFT_DARKGREY);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setTextDatum(textdatum_t::top_right);
  canvas.drawString(String(top, 1), GRAPH_X - 3, GRAPH_Y);
  canvas.setTextDatum(textdatum_t::bottom_right);
  canvas.drawString(String(bottom, 1), GRAPH_X - 3, GRAPH_Y + GRAPH_H);
  canvas.setTextDatum(textdatum_t::bottom_left);
  canvas.setTextColor(TFT_DARKGREY);
  canvas.drawString("6 h", GRAPH_X + 3, GRAPH_Y + GRAPH_H - 1);

  for (const float limit : {WARNING_C, CRITICAL_C}) {
    if (limit <= bottom || limit >= top) continue;
    const uint16_t limitColor = limit == CRITICAL_C ? TFT_RED : TFT_ORANGE;
    for (int x = 0; x < HISTORY_SIZE; x += 8) {
      canvas.drawFastHLine(GRAPH_X + x, toY(limit), 4, limitColor);
    }
  }

  for (int i = 0; i < HISTORY_SIZE; i++) {
    if (std::isnan(history[i])) continue;
    const int y = toY(history[i]);
    const int previousY = i > 0 && !std::isnan(history[i - 1]) ? toY(history[i - 1]) : y;
    canvas.drawLine(GRAPH_X + std::max(i - 1, 0), previousY, GRAPH_X + i, y, color);
    canvas.drawPixel(GRAPH_X + i, std::min(y + 1, GRAPH_Y + GRAPH_H - 1), color);
  }
}

void showDashboard(float celsius, Level level) {
  float low = celsius;
  float high = celsius;
  for (const float value : history) {
    if (std::isnan(value)) continue;
    low = std::min(low, value);
    high = std::max(high, value);
  }
  const uint16_t color = colorFor(level);
  const String text(celsius, 1);

  canvas.fillScreen(TFT_BLACK);
  canvas.setTextColor(color);
  canvas.setTextDatum(textdatum_t::top_left);
  canvas.setFont(&fonts::Font7);
  canvas.drawString(text, 8, 10);
  // Las fuentes no traen el simbolo de grado: lo dibujo.
  const int right = 8 + canvas.textWidth(text);
  canvas.fillArc(right + 10, 16, 3, 5, 0, 360, color);
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.drawString("C", right + 18, 11);

  const int edge = canvas.width() - 4;
  canvas.setTextDatum(textdatum_t::top_right);
  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString("max " + String(high, 1), edge, 6);
  canvas.drawString("min " + String(low, 1), edge, 26);
  const bool online = networkConnected();
  canvas.setTextColor(online ? TFT_GREEN : TFT_RED);
  canvas.drawString(online ? "WiFi" : "sin WiFi", edge, 46);

  drawGraph(low, high, color);
  canvas.pushSprite(0, 0);
}

// El pull-down interno (~45k) pierde contra la resistencia externa, asi que
// si el pin queda en bajo falta la resistencia o DATA esta en corto con GND.
bool hasPullUp() {
  pinMode(PIN_SENSOR, INPUT_PULLDOWN);
  delay(5);
  const bool high = digitalRead(PIN_SENSOR) == HIGH;
  pinMode(PIN_SENSOR, INPUT);
  return high;
}

bool findSensor() {
  if (!hasPullUp()) {
    showMessage("DATA en bajo", "Revisa la resistencia", "entre IO2 y 3V3");
    return false;
  }
  sensors.begin();
  if (sensors.getDeviceCount() == 0) {
    showMessage("Sin sensor", "Revisa GND, 3V3", "y DATA en IO2");
    return false;
  }
  if (sensors.isParasitePowerMode()) {
    showMessage("Falta VDD", "Revisa el cable", "del sensor a 3V3");
    return false;
  }
  sensors.setResolution(12);
  sensors.setWaitForConversion(false);
  return true;
}

// Devuelve NAN si no hay una medicion valida.
float readSensor() {
  static float previous = 0;
  sensors.requestTemperatures();
  delay(CONVERSION_MS);
  const float celsius = sensors.getTempCByIndex(0);
  if (celsius == DEVICE_DISCONNECTED_C) return NAN;
  // 85 exactos sin venir de una temperatura cercana: el sensor se reinicio.
  if (celsius == POWER_ON_VALUE && previous < 80.0f) return NAN;
  previous = celsius;
  return celsius;
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // no trabarse si no hay nadie leyendo el USB
  otaBegin();
  std::fill(history, history + HISTORY_SIZE, NAN);

  lcd.init();
  lcd.setRotation(3);  // apaisada; si se ve de cabeza, usar 1
  lcd.setBrightness(160);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(lcd.width(), lcd.height())) {
    lcd.fillScreen(TFT_RED);
    Serial.println("No hay memoria para la pantalla");
    while (true) delay(1000);
  }
  networkBegin();
}

void loop() {
  static bool sensorReady = false;
  static int failedReads = 0;
  static Level level = Level::Unknown;

  if (otaProgress() >= 0) {
    showMessage("Actualizando", (String(otaProgress()) + " %").c_str(), "No la desenchufes");
    delay(200);
    return;
  }

  if (!sensorReady) sensorReady = findSensor();
  const float celsius = sensorReady ? readSensor() : NAN;
  recordHistory(celsius);

  if (std::isnan(celsius)) {
    if (!sensorReady) delay(1000);
    if (++failedReads < MAX_FAILED_READS) return;
    if (sensorReady) showMessage("Sin lectura", "Se corto la conexion", "con el sensor");
    sensorReady = false;
    level = Level::SensorFail;
    networkUpdate(0, level);
    return;
  }

  failedReads = 0;
  level = levelFor(celsius, level);
  networkUpdate(celsius, level);
  showDashboard(celsius, level);
  Serial.printf("%.2f C\n", celsius);
}
