#include <Arduino.h>
#include "target.h"
#if ENV_INCLUDE_GPS == 1
  #include <helpers/sensors/MicroNMEALocationProvider.h>
#endif
#if defined(ESP32_ENABLE_PM)
  #include "esp_pm.h"
  #include "esp_sleep.h"
  #include "driver/gpio.h"
#endif

#if defined(ESP32_ENABLE_PM)
static esp_pm_lock_handle_t pmNoLightSleepLock = nullptr;
static bool pmGpsLocked = false;
#endif

Heltec_CT62_Board board;

RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY);
WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);
#if ENV_INCLUDE_GPS == 1
  NmeaGpsDriver gps_driver(Serial1);
  MicroNMEALocationProvider nmea(gps_driver, &rtc_clock);
  EnvironmentSensorManager sensors = EnvironmentSensorManager(nmea);
#else
  SensorManager sensors;
#endif

#if defined(ESP32_ENABLE_PM)
static void esp32_pm_init() {
  esp_err_t err = esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, "pet_gps", &pmNoLightSleepLock);
  Serial.printf("PM: lock create err=%d\n", (int)err);
  if (err != ESP_OK) pmNoLightSleepLock = nullptr;

  esp_pm_config_esp32c3_t cfg = {};
  cfg.max_freq_mhz = 80;
  cfg.min_freq_mhz = 40;
  cfg.light_sleep_enable = true;
  err = esp_pm_configure(&cfg);
  Serial.printf("PM: configure max=%d min=%d light_sleep=%d err=%d\n",
                cfg.max_freq_mhz, cfg.min_freq_mhz, (int)cfg.light_sleep_enable, (int)err);

  // Wake from auto light sleep as soon as SX1262 raises DIO1 on RX/TX events.
  gpio_wakeup_enable((gpio_num_t)P_LORA_DIO_1, GPIO_INTR_HIGH_LEVEL);
  esp_sleep_enable_gpio_wakeup();
}

void esp32_pm_set_gps_active(bool active) {
  if (pmNoLightSleepLock == nullptr) return;
  if (active == pmGpsLocked) return;
  if (active) {
    esp_pm_lock_acquire(pmNoLightSleepLock);
  } else {
    esp_pm_lock_release(pmNoLightSleepLock);
  }
  pmGpsLocked = active;
}
#endif

bool radio_init() {
  fallback_clock.begin();
#ifndef DISABLE_RTC_I2C_PROBE
  rtc_clock.begin(Wire);
#endif
  bool ok = radio.std_init(&SPI);
#if defined(ESP32_ENABLE_PM)
  if (ok) esp32_pm_init();
#endif
  return ok;
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}
