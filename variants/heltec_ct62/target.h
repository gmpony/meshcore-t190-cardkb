#pragma once

#define RADIOLIB_STATIC_ONLY 1
#include <RadioLib.h>
#include <helpers/radiolib/RadioLibWrappers.h>
#include "HT-CT62Board.h"
#include <helpers/radiolib/CustomSX1262Wrapper.h>
#include <helpers/AutoDiscoverRTCClock.h>
#include <helpers/SensorManager.h>
#if ENV_INCLUDE_GPS == 1
  #include <helpers/sensors/EnvironmentSensorManager.h>
#endif

extern Heltec_CT62_Board board;
extern WRAPPER_CLASS radio_driver;
extern AutoDiscoverRTCClock rtc_clock;
#if ENV_INCLUDE_GPS == 1
extern EnvironmentSensorManager sensors;
#else
extern SensorManager sensors;
#endif

bool radio_init();
mesh::LocalIdentity radio_new_identity();
#if defined(ESP32_ENABLE_PM)
void esp32_pm_set_gps_active(bool active);
#endif
