#include <Arduino.h>
#include "target.h"
#if ENV_INCLUDE_GPS == 1
  #include <helpers/sensors/MicroNMEALocationProvider.h>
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

bool radio_init() {
  fallback_clock.begin();
#ifndef DISABLE_RTC_I2C_PROBE
  rtc_clock.begin(Wire);
#endif
  return radio.std_init(&SPI);
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}
