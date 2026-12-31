#pragma once

// Programar la placa por WiFi, sin cable (pio run -e ota -t upload).
//
// Un programa recien cargado por WiFi queda a prueba: si no logra conectarse al
// WiFi o se cuelga, la placa vuelve sola al anterior. Asi un error no obliga a
// abrir la UPS.

// Llamar primero en setup(): arma la vuelta atras antes de que algo pueda fallar.
void otaBegin();

// Llamar seguido, solo con WiFi conectado. Bloquea mientras recibe un programa.
void otaHandle();

// Porcentaje recibido, o -1 si no se esta actualizando.
int otaProgress();
