# Monitor de temperatura para UPS

Un termómetro que vive adentro de la UPS: muestra la temperatura y un gráfico en una
pantallita, avisa por Discord cuando se calienta y guarda todo en una planilla de Google
que se ve desde una app de Android con widget.

<p align="center">
  <img src="docs/ups.jpg" height="520" alt="UPS APC con la pantallita en el frente, mostrando 27,3 °C y el gráfico">
  &nbsp;
  <img src="docs/inicio-android.jpg" height="520" alt="Pantalla de inicio de Android con el widget de temperatura de la UPS">
</p>

## La historia

Una **UPS** es esa caja que se enchufa entre la pared y la computadora o el router, y que mantiene
todo prendido cuando se corta la luz. Adentro tiene una batería, parecida a la de un auto pero más
chica.

La mía estuvo a punto de explotar. Es esta:

<p align="center">
  <img src="docs/bateria.gif" width="270" alt="Batería de UPS hinchada y con la caja rajada">
</p>
<p align="center"><em>Hinchada y con la caja rajada.</em></p>

Con los años o con el calor, estas baterías se hinchan, se rajan y pueden largar ácido y gases que
se prenden fuego. La etiqueta lo dice: riesgo de incendio y explosión, no calentar a más de 40 °C.
El problema es que están encerradas adentro de la caja, así que **nadie se entera hasta que es tarde**.

Por eso le puse un termómetro adentro:

- Una pantallita en el frente muestra a cuántos grados está.
- Si se calienta de más, me llega un mensaje al celular.
- La puedo mirar desde el teléfono cuando quiera, aunque no esté en casa.

Es como tomarle la fiebre a alguien: no cura nada, pero avisa a tiempo para hacer algo. Y no
reemplaza mirarla, porque una batería también se puede hinchar sin calentarse mucho. Si la tuya
tiene más de tres o cuatro años, hacela revisar.

**De acá para abajo es para quien quiera armarse uno.**

## Cómo funciona

```mermaid
flowchart LR
  S[Sensor DS18B20] --> P[Placa ESP32-S3<br>con pantalla]
  P -- alertas --> D[Discord]
  P -- cada 5 min --> G[Google Sheets]
  G --> A[App de Android]
  G --> W[Widget]
```

## Qué hace

- **Pantalla:** temperatura actual, mínima, máxima, estado del WiFi y gráfico de las últimas 6 horas.
- **Alertas en Discord:** al calentarse, al volver a la normalidad, si falla el sensor y al encender.
- **Historial:** una fila cada 5 minutos en una planilla tuya, sin servicios pagos.
- **App y widget:** último dato y gráfico de 6 horas. Si dejan de llegar datos, se ponen en gris y dicen desde cuándo.
- **Carga por WiFi (OTA):** se reprograma sin abrir la UPS. Si el programa nuevo falla, la placa vuelve sola al anterior.

## ⚠️ Seguridad

Adentro de una UPS hay 220 V, y sigue habiendo tensión con el equipo desenchufado.

- Antes de abrirla: apagarla, desenchufarla, desconectar la batería y esperar unos minutos.
- **No dar por seguros los 5 V internos de la UPS.** Pueden no estar aislados de la red aunque el
  tester marque 5 V. Ver [Alimentación](#alimentación).
- Nunca alimentar la placa directo de la batería de la UPS.
- El sensor va aislado, contra el costado de la batería y lejos de los bornes y de los 220 V.
- No conectar el USB y el pin `VBUS` de la placa a la vez.

Esto es un proyecto casero: no reemplaza las protecciones de la UPS.

## Materiales

- [Waveshare ESP32-S3-LCD-1.47B](https://www.waveshare.com/esp32-s3-lcd-1.47b.htm) (la de USB-C)
- Sensor DS18B20, mejor si es el encapsulado con cable
- Resistencia de 4,7 kΩ (con 2,7 kΩ también anda)
- Cable USB-C de datos, para la primera carga
- 5 V para alimentarla (ver [Alimentación](#alimentación))

> La 1.47 sin B es otra placa: ahí la luz de la pantalla está en el GPIO 48 y no en el 46.
> Se cambia en `placa/include/display.h`.

## Conexión

| DS18B20 | Placa |
|---|---|
| GND (negro) | `GND` |
| VDD (rojo) | `3V3` |
| DATA (amarillo) | `IO2` |

La resistencia va entre `IO2` y `3V3`. Los colores pueden variar según el sensor. Si algo está
mal conectado, la pantalla dice qué revisar.

<p align="center">
  <img src="docs/sensor.jpg" width="480" alt="La placa con el sensor DS18B20 conectado, antes de cerrar el frente de la UPS">
</p>

## Alimentación

Lo más simple y seguro es un cargador USB común, enchufado a una salida con respaldo.

En la UPS de las fotos, una APC BX1600MI-AR, la placa toma los 5 V de la plaquita de los LED del
frente, por los pines `VBUS` y `GND`. Antes se comprobó con el tester que ese GND no está unido a
los 220 V.

<p align="center">
  <img src="docs/frente-abierto.jpg" height="330" alt="Frente de la UPS abierto, con la placa y el sensor conectados a la plaquita de los LED">
  &nbsp;
  <img src="docs/pines-5v.jpg" height="330" alt="Detalle de los pines de la plaquita de los LED con los cables soldados">
</p>
<p align="center"><em>Los cables soldados a la plaquita de los LED: negro a GND y rojo a 5 V.</em></p>

Si querés hacerlo así:

- **Medilo en la tuya**, aunque sea el mismo modelo, con la UPS desenchufada y la batería
  desconectada. Que no haya continuidad es buena señal, pero no garantiza que esté aislado.
- **No conectes la placa a una computadora** mientras esté alimentada de ahí. Para eso está la
  carga por WiFi.
- Esos 5 V están pensados para unos LED. Si la placa se reinicia sola o la UPS hace algo raro,
  pasala a un cargador.

## Instalación

Hace falta [PlatformIO](https://platformio.org/install) para la placa y Node.js para la app.

### 1. Claves

```sh
cd placa
cp include/secrets.example.h include/secrets.h
```

Completar `include/secrets.h`:

| Dato | Qué es |
|---|---|
| `WIFI_SSID`, `WIFI_PASSWORD` | Tu red, que tiene que ser de 2,4 GHz |
| `DISCORD_WEBHOOK_URL` | En Discord: ajustes del canal → Integraciones → Webhooks. Vacío = sin alertas |
| `SHEETS_KEY` | Una clave larga inventada, para que nadie más use la planilla |
| `SHEETS_URL` | Sale del paso 2. Vacío = no guarda historial |
| `OTA_PASSWORD` | Otra clave larga inventada, para cargar programas por WiFi |

`openssl rand -hex 16` genera una clave que sirve. `secrets.h` está en `.gitignore` y no se sube.

### 2. Planilla

1. Crear una planilla en Google Sheets y abrir **Extensiones → Apps Script**.
2. Correr `sh apps-script/copiar.sh` (macOS), que copia el script con la clave puesta, y pegarlo
   en el editor. En otro sistema, copiar `apps-script/Code.gs` y reemplazar `PEGAR_CLAVE` a mano.
3. **Implementar → Nueva implementación → Aplicación web**, con *Ejecutar como: yo* y
   *Acceso: cualquier persona*. El acceso queda protegido por la clave.
4. Pegar la dirección que termina en `/exec` en `SHEETS_URL`.

### 3. Placa

En VS Code hay que abrir la carpeta `placa`, no la raíz del repo.

```sh
# la primera vez, por USB
pio run -e waveshare_esp32_s3_lcd_147 -t upload

# las siguientes, por WiFi
pio run -e ota -t upload
```

### 4. App de Android

El APK se compila en la nube con una cuenta gratuita de [Expo](https://expo.dev), sin Android Studio.
Si no sos el dueño de este repo, borrá primero `extra.eas.projectId` de `app/app.json`.

```sh
cd app
npm install
npx eas-cli login
npx eas-cli init      # solo si borraste el projectId
npx eas-cli build -p android --profile preview
```

Al abrir la app hay que pegar el enlace de la planilla con la clave al final:
`https://script.google.com/…/exec?key=TU_CLAVE`. En macOS, `sh placa/apps-script/enlace.sh`
lo copia al portapapeles. **Quien tenga ese enlace puede leer y escribir en la planilla.**

El widget se agrega desde la pantalla de inicio del teléfono y se actualiza al tocarlo.

## Umbrales

Se cambian en [`placa/include/alerts.h`](placa/include/alerts.h):

| Nivel | Desde | Aviso |
|---|---|---|
| Aviso | 40 °C | Una vez |
| Crítico | 50 °C | Se repite cada 30 minutos |

Para bajar de nivel tiene que enfriarse 2 °C por debajo del límite, así no manda un aviso atrás
de otro. Conviene mirar unos días la temperatura normal de tu UPS y ajustarlos.

## Carga por WiFi

La computadora tiene que estar en la misma red. La placa responde en `ups-temp.local`; si la red
no resuelve ese nombre, agregar `--upload-port` con su IP.

Cada programa nuevo queda a prueba. Se descarta y vuelve el anterior si:

- se cuelga y se reinicia durante el primer minuto, o
- pasan 5 minutos sin conectarse al WiFi.

No conviene sacar esa parte del código: sin ella hay que volver al cable. Y `firmware.bin` lleva
las claves adentro, así que no hay que compartirlo.

## Problemas comunes

| Síntoma | Qué mirar |
|---|---|
| Pantalla negra | Que la placa sea la 1.47**B**, o cambiar el pin de la luz |
| Imagen de cabeza | `setRotation(3)` por `setRotation(1)` en `placa/src/main.cpp` |
| "DATA en bajo" | La resistencia entre `IO2` y `3V3` |
| "Sin sensor" | GND, 3V3 y DATA |
| No llegan filas | Que la aplicación web sea para *cualquier persona* y que la clave coincida |

## Limitaciones

- Si la placa se apaga o pierde el WiFi, Discord no avisa, porque los avisos los manda ella. Se
  nota en la app y el widget. Conviene que el router también esté en la UPS.
- El gráfico de la pantalla arranca de cero en cada reinicio. El de la app no, sale de la planilla.
- Android actualiza el widget solo cada 30 minutos como mínimo. Tocándolo se actualiza al instante.

## Estructura

```
placa/               programa de la placa (PlatformIO, Arduino)
  include/alerts.h     umbrales
  src/main.cpp         sensor y pantalla
  src/uplink.cpp       WiFi, Discord y planilla
  src/ota.cpp          carga por WiFi y vuelta atrás
  apps-script/         script de Google Sheets
app/                 app y widget de Android (Expo, React Native)
```
