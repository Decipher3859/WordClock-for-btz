//
//  WordClock configuration
//

#pragma once

// you may set LOG_TELNET here to 1 if you want logging via telnet (Port 23):
// #define LOG_TELNET  1

// Set this to 1 to enable regular clock mode. Setting to 0 means test mode.
#define CLOCK 1

// === PIN DEFINITIONS ===
// Über diese Namen werden die Hardware-Teile im Code angesteuert.

// LED Strip
constexpr uint8_t LED_PIN = D4;

// RTC (I2C)
constexpr uint8_t I2C_SDA_PIN = D2;
constexpr uint8_t I2C_SCL_PIN = D1;

// Buttons
constexpr uint8_t BTN_A_PIN = D5;
constexpr uint8_t BTN_B_PIN = D6;

// === GET TIME MODES ===

#define RTC_MODE                                                               \
  0 // Nutzt das Echtzeit-RTC-Modul. Zeit wird über Tasten eingestellt.
#define NTP_MODE 1 // Nutzt WiFi (Wlan), um über NTP-Server Zeit einzustellen.
#define GET_TIME_MODE RTC_MODE

// === DISPLAY OPTIONS ===

// Passe die Helligkeit der LEDs an
constexpr int C_DAY_BRIGHTNESS = 100; // tagsüber
constexpr int C_NIGHT_BRIGHTNESS = 5; // nachts

// Stelle ein, ab wieviel Uhr der Tagmodus beginnt
constexpr int C_DAY_H = 6; // Stunden
constexpr int C_DAY_M = 0; // Minuten

// Stelle ein, ab wieviel Uhr der Nachtmodus beginnt
constexpr int C_NIGHT_H = 0; // Stunden
constexpr int C_NIGHT_M = 0; // Minuten

// Wähle die Farbe der LEDs
constexpr uint8_t C_BASE_RED = 255;   // Rotanteil
constexpr uint8_t C_BASE_GREEN = 128; // Grünanteil
constexpr uint8_t C_BASE_BLUE = 0;    // Blauanteil

// Wähle, in welcher Farbe Wörter hervorgebohebn werden sollen.
constexpr uint8_t C_HIGHLIGHT_RED = 0;     // Rotanteil
constexpr uint8_t C_HIGHLIGHT_GREEN = 255; // Grünanteil
constexpr uint8_t C_HIGHLIGHT_BLUE = 100;  // Blauanteil

// === EVENTS ===

// Eintrag-Format:
//      {Uhrzeit(Stunde), Uhrzeit(Minute), Anzeigedauer in Minuten,
//      LISTE_MIT_WÖRTERN(siehe unten), Anzahl der Wörter}
#define EVENT_TABLE_ENTRIES                                                    \
  {{9, 0, 1, TRINKEN_ZEIT, 3},  {9, 45, 3, KAFFEE_ZEIT, 3},                    \
   {10, 5, 1, TRINKEN_ZEIT, 3}, {11, 5, 1, TRINKEN_ZEIT, 3},                   \
   {12, 5, 1, TRINKEN_ZEIT, 3}, {12, 15, 3, ESSEN_ZEIT, 3},                    \
   {13, 5, 1, TRINKEN_ZEIT, 3}, {14, 5, 1, TRINKEN_ZEIT, 3},                   \
   {15, 5, 1, TRINKEN_ZEIT, 3}, {15, 0, 2, KAFFEE_ZEIT, 3},                    \
   {16, 5, 1, TRINKEN_ZEIT, 3}}

enum Word { ZEIT, ZU, FUER, TRINKEN, KAFFEE, ESSEN };

constexpr Word KAFFEE_ZEIT[] = {
    ZEIT,
    FUER,
    KAFFEE,
};

constexpr Word ESSEN_ZEIT[] = {
    ZEIT,
    FUER,
    ESSEN,
};

constexpr Word TRINKEN_ZEIT[] = {
    ZEIT,
    ZU,
    TRINKEN,
};
