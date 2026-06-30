#pragma once
#include <Arduino.h>

struct BlinkHandler {
  // Konfiguration / Status
  bool enabled = false;
  // Dauer einer Blinkperiode in Millisekunden. 500 = an und aus innerhalb einer
  // halben Sekunde.
  uint32_t periodMs = 500;
  // Gibt an, wie zu wieviel der Zeit die LED an ist. 50 = Hälfte der
  // Blinkperiode ist die LED an.
  uint32_t ledOnPercentage = 50;

  uint32_t startMs = 0;    // wann gestartet
  uint32_t durationMs = 0; // 0 = unendlich
  bool invert = false;     // wenn true: ON/OFF invertieren

  // Startet den Blinkvorgang. Wenn nicht gestoppt, blinkt es dauerhaft
  void start(uint32_t period = 500, uint8_t onPercentage = 50,
             bool inv = false) {
    enabled = true;
    periodMs = (period == 0) ? 1 : period;
    ledOnPercentage = constrain(onPercentage, 0, 100);
    invert = inv;

    startMs = millis();
    durationMs = 0;
  }

  // Startet für bestimmte Dauer duration (in Millisekunden angegeben)
  void startFor(uint32_t duration, uint32_t period = 500,
                uint8_t onPercentage = 50, bool inv = false) {
    enabled = true;
    periodMs = (period == 0) ? 1 : period;
    ledOnPercentage = constrain(onPercentage, 0, 100);
    invert = inv;

    startMs = millis();
    durationMs = duration; // 0 wäre unendlich; hier bewusst "dauer"
  }

  void stop() {
    enabled = false;
    durationMs = 0;
  }

  // true wenn gerade aktiv und (bei duration) noch nicht abgelaufen
  bool active() {
    if (!enabled)
      return false;
    if (durationMs == 0)
      return true;

    uint32_t now = millis();
    // millis overflow-safe: unsigned subtraction
    return (uint32_t)(now - startMs) <= durationMs;
  }

  // Optional: call in loop, um bei Ablauf automatisch zu deaktivieren
  void update() {
    if (!enabled)
      return;
    if (durationMs == 0)
      return;

    uint32_t now = millis();
    if ((uint32_t)(now - startMs) > durationMs) {
      enabled = false;
      durationMs = 0;
    }
  }

  // Zustand: soll Inhalt angezeigt werden?
  // Wenn nicht aktiv -> immer true (kein Blinken = sichtbar)
  bool isOn() {
    if (!active())
      return true;

    uint32_t now = millis();
    uint32_t t = (uint32_t)(now - startMs);

    uint32_t phase = t % periodMs;

    // ON-Dauer innerhalb der Periode
    uint32_t onMs = (uint32_t)((uint64_t)periodMs * ledOnPercentage / 100ULL);

    bool on = (phase < onMs);
    return invert ? !on : on;
  }
};
