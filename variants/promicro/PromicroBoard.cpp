#include <Arduino.h>
#include <Wire.h>

#include "PromicroBoard.h"

void PromicroBoard::begin() {    
    NRF52Board::begin();
  
    pinMode(PIN_VBAT_READ, INPUT);

    #ifdef BUTTON_PIN
      pinMode(BUTTON_PIN, INPUT_PULLUP);
    #endif

    #ifdef PIN_POWER_OFF
      #if POWER_OFF_ACTIVE == LOW
        pinMode(PIN_POWER_OFF, INPUT_PULLUP);
      #else
        pinMode(PIN_POWER_OFF, INPUT_PULLDOWN);
      #endif
    #endif

    #if defined(PIN_BOARD_SDA) && defined(PIN_BOARD_SCL)
      Wire.setPins(PIN_BOARD_SDA, PIN_BOARD_SCL);
    #endif
    
    Wire.begin();

    pinMode(SX126X_POWER_EN, OUTPUT);
    digitalWrite(SX126X_POWER_EN, HIGH);
    delay(10);   // give sx1262 some time to power up
}

void PromicroBoard::loop() {
#ifdef PIN_POWER_OFF
  if (digitalRead(PIN_POWER_OFF) == POWER_OFF_ACTIVE) {
    if (!_power_off_pending) {
      _power_off_pending = true;
      _power_off_since = millis();
    } else if ((unsigned long)(millis() - _power_off_since) >= POWER_OFF_DEBOUNCE_MS) {
      // Enter nRF52 SYSTEMOFF (deep sleep). Wake requires reset or power cycle.
      powerOff();
    }
  } else {
    _power_off_pending = false;
  }
#endif
}

void PromicroBoard::shutdownPeripherals() {
  NRF52Board::shutdownPeripherals();
#ifdef SX126X_POWER_EN
  // Cut power to the SX1262 module as well, not just put it in sleep mode.
  digitalWrite(SX126X_POWER_EN, LOW);
  pinMode(SX126X_POWER_EN, OUTPUT);
#endif
}