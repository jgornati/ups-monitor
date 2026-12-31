# Monitor de la UPS

Mide la temperatura adentro de una UPS, la muestra en una pantallita, avisa por
Discord y la guarda en Google Sheets. Una app de Android con widget lee la planilla.

- `placa/`: programa para la Waveshare ESP32-S3-LCD-1.47B con un DS18B20 (PlatformIO).
- `placa/apps-script/`: script de Google Sheets que recibe y devuelve los datos.
- `app/`: app y widget de Android (Expo).

## Placa

En VS Code abrir la carpeta `placa`, no la raíz: PlatformIO busca ahí su `platformio.ini`.

1. Copiar `include/secrets.example.h` como `include/secrets.h` y completar los datos.
   Ese archivo no se sube a git.
2. Primera carga, por USB: `pio run -e waveshare_esp32_s3_lcd_147 -t upload`
3. Las siguientes, por WiFi: `pio run -e ota -t upload`

`firmware.bin` lleva las claves adentro: no compartirlo.

## Planilla

`apps-script/copiar.sh` copia el script al portapapeles con la clave puesta, para
pegarlo en Apps Script y publicarlo como aplicación web. `apps-script/enlace.sh`
copia el enlace que se pega en la app.

## App

```sh
cd app
npm install
npx eas-cli build -p android --profile preview
```
