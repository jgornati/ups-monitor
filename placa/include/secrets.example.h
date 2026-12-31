#pragma once
// Copia este archivo como include/secrets.h y completa tus datos ahi.
// secrets.h esta en .gitignore: no se sube a git.

// La placa solo soporta WiFi de 2,4 GHz.
#define WIFI_SSID "nombre-de-tu-wifi"
#define WIFI_PASSWORD "clave-de-tu-wifi"

// Discord: ajustes del canal > Integraciones > Webhooks > Copiar URL.
#define DISCORD_WEBHOOK_URL ""

// Google Sheets: direccion de la aplicacion web de Apps Script (termina en /exec).
// Vacio = no sube nada.
#define SHEETS_URL ""
// Clave para que nadie mas lea ni escriba en la planilla.
#define SHEETS_KEY "una-clave-larga-al-azar"

// Clave para programar la placa por WiFi. Sin ella, cualquiera en tu red podria
// cargarle otro programa.
#define OTA_PASSWORD "otra-clave-larga-al-azar"
