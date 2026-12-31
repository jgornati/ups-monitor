#pragma once

#include "alerts.h"

// Arranca la tarea que maneja WiFi, Discord y Google Sheets en el otro nucleo,
// para que un corte de red no congele la pantalla ni las mediciones.
void networkBegin();

// Informa la ultima medicion. Con SensorFail la temperatura se ignora.
void networkUpdate(float celsius, Level level);

bool networkConnected();
