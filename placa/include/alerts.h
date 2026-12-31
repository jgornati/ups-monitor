#pragma once

// Umbrales en grados centigrados.
constexpr float WARNING_C = 40.0f;
constexpr float CRITICAL_C = 50.0f;
// Tiene que bajar esto por debajo del umbral para volver al nivel anterior;
// evita una catarata de avisos cuando la temperatura oscila sobre el limite.
constexpr float HYSTERESIS_C = 2.0f;

enum class Level { Unknown, Normal, Warning, Critical, SensorFail };

inline Level levelFor(float celsius, Level current) {
  const bool wasCritical = current == Level::Critical;
  const bool wasWarning = current == Level::Warning || wasCritical;
  if (celsius >= CRITICAL_C || (wasCritical && celsius > CRITICAL_C - HYSTERESIS_C)) {
    return Level::Critical;
  }
  if (celsius >= WARNING_C || (wasWarning && celsius > WARNING_C - HYSTERESIS_C)) {
    return Level::Warning;
  }
  return Level::Normal;
}
