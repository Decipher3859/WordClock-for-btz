#pragma once
#include "Arduino.h"
#include "config.h"

// Erstellt verschiedenen Zustände für die Uhr:
// RUN für den Normalbetrieb
// SET um die Uhrzeit einzustellen
enum class ClockUiMode : uint8_t { RUN, SET };

struct TimeSetter {
  ClockUiMode mode = ClockUiMode::RUN;

  bool hourIsSet = false;
  bool minuteIsSet = false;

  int setH = 0;
  int setM = 0;
  int setS = 0;

  uint32_t lastInputMs = 0;

  bool blinkHour = false;
  bool blinkMinute = false;
  bool waitForRelease = false;

  // Startet die Zeiteinstellung
  void begin() {
    btnA.begin(BTN_A_PIN);
    btnB.begin(BTN_B_PIN);
  }

  // Wechselt zum Modus SET
  void enterSetModeFromRtc() {
    if (rtc.lostPower()) {
      setH = 8;
      setM = 0;
      setS = 0;
    } else { // Speichert die aktuelle Zeit zwischen
      DateTime now = rtc.now();
      setH = now.hour();
      setM = now.minute();
      setS = now.second();
    }

    // Wechselt den Modus
    mode = ClockUiMode::SET;

    hourIsSet = false;
    minuteIsSet = false;

    lastInputMs = millis();

    blinkHour = true;
    blinkMinute = false;

    waitForRelease = true;
  }

  // Startet den Normalbetrieb
  void cancel() {
    mode = ClockUiMode::RUN;

    hourIsSet = false;
    minuteIsSet = false;

    blinkHour = false;
    blinkMinute = false;
  }

  // Überträgt die eingestellte Uhrzeit auf das Echtzeit-Modul und startet
  // Normalbetrieb
  void commitToRtc() {
    DateTime now = rtc.now();
    rtc.adjust(DateTime(now.year(), now.month(), now.day(), setH, setM, 0));
    cancel();
  }

  // Erhöht die Stundenanzeige um 1
  void incHour() {
    setH = (setH + 1) % 24;
    lastInputMs = millis();
  }

  // Erhöht die Minutenanzeige um 1
  void incMinute() {
    setM++;
    if (setM >= 60) {
      setM = 0;
      incHour();
    } else {
      lastInputMs = millis();
    }
  }

  void update() {
    btnA.update();
    btnB.update();

    // ---------- RUN: Debug-Inkrement + Wechsel in SET ----------
    if (mode == ClockUiMode::RUN) {

      // Beide 2s gedrückt -> SET
      if (btnA.longPressed(2000) && btnB.longPressed(2000)) {
        enterSetModeFromRtc();
        return;
      }

      // Debug: Stunde +1 (wrap 24)
      if (btnA.fell()) {
        DateTime now = rtc.now();
        uint8_t h = (now.hour() + 1) % 24;
        rtc.adjust(
            DateTime(now.year(), now.month(), now.day(), h, now.minute(), 0));
        return;
      }

      // Debug: Minute +1 (wrap 60, carry hour)
      if (btnB.fell()) {
        DateTime now = rtc.now();
        uint8_t h = now.hour();
        uint8_t m = now.minute() + 1;

        if (m >= 60) {
          m = 0;
          h = (h + 1) % 24;
        }

        rtc.adjust(DateTime(now.year(), now.month(), now.day(), h, m, 0));
        return;
      }

      return;
    }

    // ---------- SET: dein bisheriger SET-Ablauf ----------
    if (waitForRelease) {
      if (!btnA.isPressed() && !btnB.isPressed()) {
        waitForRelease = false;
        btnA.cancelHold();
        btnB.cancelHold();
      }
      return;
    }

    if (millis() - lastInputMs > 30000) {
      cancel();
      return;
    }

    if (!hourIsSet) {
      blinkHour = true;
      blinkMinute = false;

      if (btnA.fell() || btnA.repeatTick(500, 250))
        incHour();

      if (btnB.fell()) {
        hourIsSet = true;
        lastInputMs = millis();
        blinkHour = false;
        blinkMinute = true;
      }
      return;
    }

    if (!minuteIsSet) {
      blinkHour = false;
      blinkMinute = true;

      if (btnA.fell() || btnA.repeatTick(500, 250))
        incMinute();

      if (btnB.fell()) {
        minuteIsSet = true;
        commitToRtc();
      }
      return;
    }
  }

  void getDisplayTime(int &h, int &m, int &s) const {
    if (mode == ClockUiMode::SET) {
      h = setH;
      m = setM;
      s = setS;
    } else {
      DateTime now = rtc.now();
      h = now.hour();
      m = now.minute();
      s = now.second();
    }
  }
};
