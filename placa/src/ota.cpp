#include "ota.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <esp_ota_ops.h>
#include <esp_timer.h>

#include <atomic>

#include "secrets.h"

#ifndef OTA_PASSWORD
#error "Falta OTA_PASSWORD en include/secrets.h (ver include/secrets.example.h)"
#endif
static_assert(sizeof(OTA_PASSWORD) > 1, "OTA_PASSWORD no puede estar vacia");

// Arduino da por bueno el programa apenas arranca; con esto lo decidimos nosotros.
extern "C" bool verifyRollbackLater() { return true; }

namespace {

constexpr char HOSTNAME[] = "ups-temp";  // ups-temp.local, igual que en platformio.ini
constexpr uint32_t CONFIRM_AFTER_MS = 60 * 1000;
constexpr uint64_t ROLLBACK_AFTER_US = 5 * 60 * 1000000ULL;
constexpr int RECEIVE_TIMEOUT_MS = 5000;  // adentro de la UPS la señal es floja

std::atomic<int> progress{-1};
std::atomic<bool> onTrial{false};

// Corre en la tarea de esp_timer: funciona aunque el resto este colgado.
void rollback(void*) {
  if (!onTrial.exchange(false)) return;
  Serial.println("OTA: el programa nuevo no anda, vuelvo al anterior");
  esp_ota_mark_app_invalid_rollback_and_reboot();
}

void confirm() {
  if (!onTrial.exchange(false)) return;
  esp_ota_mark_app_valid_cancel_rollback();
  Serial.println("OTA: programa nuevo confirmado");
}

void startServer() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.setTimeout(RECEIVE_TIMEOUT_MS);
  ArduinoOTA.onStart([] {
    confirm();  // si puede recibir otro programa, ya no hace falta volver atras
    progress = 0;
    Serial.println("OTA: recibiendo programa");
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    if (total > 0) progress = static_cast<int>(100ULL * done / total);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    progress = -1;
    Serial.printf("OTA: error %d, sigo con el programa actual\n", error);
  });
  ArduinoOTA.begin();
  Serial.printf("OTA: lista en %s.local\n", HOSTNAME);
}

}  // namespace

void otaBegin() {
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK) return;
  if (state != ESP_OTA_IMG_PENDING_VERIFY) return;

  onTrial = true;
  Serial.println("OTA: programa nuevo a prueba");
  esp_timer_create_args_t args = {};
  args.callback = rollback;
  args.name = "ota_rollback";
  esp_timer_handle_t timer;
  ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
  ESP_ERROR_CHECK(esp_timer_start_once(timer, ROLLBACK_AFTER_US));
}

void otaHandle() {
  static bool started = false;
  if (!started) {
    startServer();
    started = true;
  }
  ArduinoOTA.handle();
  if (millis() >= CONFIRM_AFTER_MS) confirm();
}

int otaProgress() { return progress; }
