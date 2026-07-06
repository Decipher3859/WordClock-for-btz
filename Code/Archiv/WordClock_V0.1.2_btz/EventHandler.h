#pragma once
#include "Arduino.h"
#include "Words.h"
#include "config.h"
#include "BlinkHandler.h"

enum class EventMode : uint8_t { ON, OFF };

struct Event {
  uint8_t hour;
  uint8_t minute;
  uint8_t durationMinutes; // Anzeigedauer in Minuten
  uint8_t blinkSeconds;    // Blinkdauer zu Eventbeginn in Sekunden
  const Word *words;
  uint8_t word_count;
};

struct EventHandler {

  long *ledcodes = nullptr;
  uint8_t ledcodes_cap = 0;

  void attachBuffer(long *buf, uint8_t cap) {
    ledcodes = buf;
    ledcodes_cap = cap;
  }

  void attachBlinkHandler(BlinkHandler *handler) { blinkHandler = handler; }

  int8_t event_start_idx = -1;
  const Event *currentEvent = nullptr;
  EventMode mode = EventMode::OFF;

  BlinkHandler *blinkHandler = nullptr;

  uint32_t eventStartMs = 0;
  uint32_t durationMs = 0;

  // Header-only: inline verhindert Multiple-Definition (C++17+).
  // Falls dein Build kein C++17 nutzt: siehe Hinweis weiter unten.
  inline static constexpr Event EVENT_TABLE[] = EVENT_TABLE_ENTRIES;

  void clear() {
    currentEvent = nullptr;
    mode = EventMode::OFF;
    eventStartMs = 0;
    durationMs = 0;
    event_start_idx = -1;
    if (blinkHandler)
      blinkHandler->stop();
  }

  void search_list(uint8_t h, uint8_t m) {
    if (mode == EventMode::ON)
      return;

    for (const auto &ev : EVENT_TABLE) {
      if (h == ev.hour && m == ev.minute) {
        currentEvent = &ev;
        mode = EventMode::ON;

        event_start_idx = -1;
        durationMs = (uint32_t)ev.durationMinutes * 60UL * 1000UL;
        eventStartMs = millis();
        if (blinkHandler) {
          if (ev.blinkSeconds > 0) {
            blinkHandler->startFor((uint32_t)ev.blinkSeconds * 1000UL, 500, 50, false);
          } else {
            blinkHandler->stop();
          }
        }
        return;
      }
    }
  }

  // true = Event aktiv, false = kein/abgelaufen
  bool update() {
    if (mode != EventMode::ON || currentEvent == nullptr)
      return false;

    const Event &ev = *currentEvent;

    // millis()-Overflow ist mit unsigned Subtraktion OK
    uint32_t elapsed = (uint32_t)(millis() - eventStartMs);

    if (elapsed >= durationMs) {
      clear();
      return false;
    }

#if LOG_TELNET
    LogTarget.print("Event active: ");
    LogTarget.print(ev.hour);
    LogTarget.print(":");
    LogTarget.print(ev.minute);
    LogTarget.print(" dur(min)=");
    LogTarget.println(ev.durationMinutes);
#endif

    return true;
  }

  uint8_t encode_event(uint8_t ledcodes_idx) {
    if (mode != EventMode::ON || currentEvent == nullptr)
      return ledcodes_idx;
    if (!ledcodes || ledcodes_cap == 0)
      return ledcodes_idx;

    const Event &ev = *currentEvent;

    if (event_start_idx < 0)
      event_start_idx = (int8_t)ledcodes_idx;

    for (uint8_t i = 0; i < ev.word_count && ledcodes_idx < ledcodes_cap; i++) {
      switch (ev.words[i]) {
      case ZEIT:
        ledcodes[ledcodes_idx++] = C_ZEIT;
        break;
      case ZU:
        ledcodes[ledcodes_idx++] = C_ZU;
        break;
      case FUER:
        ledcodes[ledcodes_idx++] = C_FUER;
        break;
      case TRINKEN:
        ledcodes[ledcodes_idx++] = C_TRINKEN;
        break;
      case KAFFEE:
        ledcodes[ledcodes_idx++] = C_KAFFEE;
        break;
      case ESSEN:
        ledcodes[ledcodes_idx++] = C_ESSEN;
        break;
      default:
        break;
      }
    }
    LogTarget.println("---- EVENT CODES ----");

    for (uint8_t i = 0; i < 20; i++) {
      LogTarget.print("idx ");
      LogTarget.print(i);
      LogTarget.print(" = ");
      LogTarget.println(ledcodes[i]);
    }

    LogTarget.println("------------------");
    return ledcodes_idx;
  }
};
