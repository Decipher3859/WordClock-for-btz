#pragma once
#include "Arduino.h"

// Definiert die Funktionsweise der Seitentasten
struct Button {
  uint8_t pin;
  bool stable = true;
  bool lastStable = true;
  uint32_t lastChangeMs = 0;
  uint32_t pressStartMs = 0;
  uint32_t lastRepeatMs = 0;
  bool repeating = false;
  bool fellEvent = false;
  bool roseEvent = false;

  // Initialisiert Button
  void begin(uint8_t p) {
    pin = p;
    pinMode(pin, INPUT_PULLUP);
    stable = digitalRead(pin);
    lastStable = stable;
    lastChangeMs = millis();
    fellEvent = false;
    roseEvent = false;
  }

  // Gibt an, ob der Button gerade gedrückt wird.
  bool isPressed() const { return stable == false; }

  // Aktualisiert den Status des Buttons
  void update() {
    fellEvent = false;
    roseEvent = false;

    bool raw = digitalRead(pin);
    uint32_t now = millis();

    if (raw != stable && (now - lastChangeMs) > 25) {
      lastStable = stable;
      stable = raw;
      lastChangeMs = now;

      if (lastStable == true && stable == false) { // fell
        fellEvent = true;
        pressStartMs = now;
        lastRepeatMs = now;
        repeating = false;
      }

      if (lastStable == false && stable == true) { // rose
        roseEvent = true;
        repeating = false;
      }
    }
  }

  bool fell() const { return fellEvent; }

  bool rose() const { return roseEvent; }

  bool repeatTick(uint32_t startDelayMs = 500, uint32_t intervalMs = 150) {
    if (!isPressed())
      return false;

    uint32_t now = millis();

    if (!repeating) {
      if (now - pressStartMs >= startDelayMs) {
        repeating = true;
        lastRepeatMs = now;
        return true;
      }
      return false;
    }

    if (now - lastRepeatMs >= intervalMs) {
      lastRepeatMs = now;
      return true;
    }

    return false;
  }

  void cancelHold() {
    pressStartMs = millis();
    lastRepeatMs = pressStartMs;
    repeating = false;
  }

  bool longPressed(uint32_t ms) const {
    if (!isPressed())
      return false;
    return (millis() - pressStartMs) >= ms;
  }
};
