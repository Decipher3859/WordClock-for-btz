#include "config.h"

#define VERSION "0.x.8"

// Netzwerk-Bibliotheken für WLAN Betrieb
#if GET_TIME_MODE == NTP_MODE
#include <ezTime.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>

WiFiManager wifiManager;
Timezone myTZ;
#endif

// RTC-Bibliotheken für Echtzeitmodul
#if GET_TIME_MODE == RTC_MODE
#include <Wire.h>
#include <RTClib.h>
RTC_DS3231 rtc;
#endif

#ifndef LOG_TELNET
#define LOG_TELNET 0
#endif

#if LOG_TELNET
#include <TelnetStream.h>
#define LogTarget TelnetStream
#else
#define LogTarget Serial
#endif

#include <Adafruit_NeoPixel.h>

char daysOfTheWeek[7][12] = {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"};

/*
  -- GERMAN VERSION --

  Encoding the time:

  25: Es ist fünf vor halb %hh
  26: Es ist fünf vor halb %hh +1
  27: Es ist fünf vor halb %hh +2
  28: Es ist fünf vor halb %hh +3
  29: Es ist fünf vor halb %hh +4

  30: Es ist halb %hh
  31: Es ist halb %hh +1
  32: Es ist halb %hh +2
  33: Es ist halb %hh +3
  34: Es ist halb %hh +4

  35: Es ist fünf nach halb %hh
  36: Es ist fünf nach halb %hh +1
  37: Es ist fünf nach halb %hh +2
  38: Es ist fünf nach halb %hh +3
  39: Es ist fünf nach halb %hh +4

  40: Es ist zwanzig vor %hh
  41: Es ist zwanzig vor %hh +1
  42: Es ist zwanzig vor %hh +2
  43: Es ist zwanzig vor %hh +3
  44: Es ist zwanzig vor %hh +4

  45: Es ist viertel vor %hh
  46: Es ist viertel vor %hh +1
  47: Es ist viertel vor %hh +2
  48: Es ist viertel vor %hh +3
  49: Es ist viertel vor %hh +4

  50: Es ist zehn vor %hh
  51: Es ist zehn vor %hh +1
  52: Es ist zehn vor %hh +2
  53: Es ist zehn vor %hh +3
  54: Es ist zehn vor %hh +4

  55: Es ist fünf vor %hh
  56: Es ist fünf vor %hh +1
  57: Es ist fünf vor %hh +2
  58: Es ist fünf vor %hh Uhr +3
  59: Es ist fünf vor %hh Uhr +4

  00: Es ist %hh Uhr
  01: Es ist %hh Uhr +1
  02: Es ist %hh Uhr +2
  03: Es ist %hh Uhr +3
  04: Es ist %hh Uhr +4

  05: Es ist fünf nach %hh
  06: Es ist fünf nach %hh +1
  07: Es ist fünf nach %hh +2
  08: Es ist fünf nach %hh +3
  09: Es ist fünf nach %hh +4

  10: Es ist zehn nach %hh
  11: Es ist zehn nach %hh +1
  12: Es ist zehn nach %hh +2
  13: Es ist zehn nach %hh +3
  14: Es ist zehn nach %hh +4

  15: Es ist viertel nach %hh
  16: Es ist viertel nach %hh +1
  17: Es ist viertel nach %hh +2
  18: Es ist viertel nach %hh +3
  19: Es ist viertel nach %hh +4

  20: Es ist zwanzig nach %hh
  21: Es ist zwanzig nach %hh +1
  22: Es ist zwanzig nach %hh +2
  23: Es ist zwanzig nach %hh +3
  24: Es ist zwanzig nach %hh +4

  Short version:

  00-04: %hh Uhr
  05-09: fünf nach %hh
  10-14: zehn nach %hh
  15-19: viertel nach %hh
  20-24: zwanzig nach %hh
  25-29: fünf for halb %hh+1
  30-34: halb %hh+1
  35-39: fünf nach halb %hh+1
  40-44: zwanzig vor %hh+1
  45-49: viertel vor %hh+1
  50-54: zehn vor %hh+1
  55-59: fünf vor %hh+1

  Matrix:
  **wird gerade überarbeitet**

  x= 0123456789abc
  y= 1 2 3 4 5 6 7 8 9 a b c

  Coding:
  x=4, y=7, len=3 -> 0x040703;
*/

const int MAX_X = 13; // number of columns
const int MAX_Y = 13; // number of rows

const char *matrix[] = {
    "1ESxISTxWARx2",
    "GERADEGLEICHx",
    "PUNKTxZWANZIG",
    "xFÜNFxxZEHNxx",
    "PAUSExMINUTEN",
    "VIERTELxNACHx",
    "VORxHALBxELFx",
    "ZWÖLFÜNFZWEIx",
    "ZEHNEUNACHTAN",
    "UNDREINSxVIER",
    "SECHSIEBENxxx",
    "xUHRxZEITxFÜR",
    "3KAFFEESSENx4"};

const long C_PLUS_1 = 0x000001;
const long C_ES = 0x010002;
const long C_IST = 0x040003;
const long C_PLUS_2 = 0x0c0001;
const long C_ZU = 0x000102;
const long C_TRINKEN = 0x040107;
const long C_PUNKT = 0x000205;
const long C_ZWANZIG = 0x060207;
const long C_FUENF = 0x010304;
const long C_ZEHN = 0x070304;
const long C_PAUSE = 0x000405;
const long C_MINUTEN = 0x060407;
const long C_VIERTEL = 0x000507;
const long C_NACH = 0x080504;
const long C_VOR = 0x000603;
const long C_HALB = 0x040604;
const long C_11 = 0x090603;
const long C_12 = 0x000705;
const long C_5 = 0x040704;
const long C_2 = 0x080704;
const long C_10 = 0x000804;
const long C_9 = 0x030804;
const long C_8 = 0x070804;
const long C_UND = 0x000903;
const long C_3 = 0x020904;
const long C_1 = 0x040904;  // EINS
const long C_1x = 0x040903; // EIN
const long C_4 = 0x090904;
const long C_6 = 0x000a05;
const long C_7 = 0x040a06;
const long C_UHR = 0x010b03;
const long C_ZEIT = 0x050b04;
const long C_FUER = 0x0a0b04;
const long C_PLUS_3 = 0x000c01;
const long C_KAFFEE = 0x010c06;
const long C_ESSEN = 0x060c05;
const long C_PLUS_4 = 0x0c0c01;

const int hours[] = {
    C_12, C_1, C_2, C_3, C_4, C_5,
    C_6, C_7, C_8, C_9, C_10, C_11, C_12};

// Reserviert Wortcodes für einen Satz (aktuell max. 15 Wörter)
long ledcodes[20] = {0};
int ledcodes_idx = 0;
int event_start_idx = -1;

String txt;


// final matrix panel
const int panel_x = 13;
const int panel_y = 13;
const int offset_x = 0;
const int offset_y = 0;

#if GET_TIME_MODE == NTP_MODE
char hostname[50];
#endif

// === EINSTELLUNGEN ===

// Helligkeit
const int day_brightness = C_DAY_BRIGHTNESS;
const int night_brightness = C_NIGHT_BRIGHTNESS;

const int day_h = C_DAY_H;
const int day_m = C_DAY_M;
const int night_h = C_NIGHT_H;
const int night_m = C_NIGHT_M;

int brightness = day_brightness;

// Farbe
uint8_t base_r = C_BASE_RED;
uint8_t base_g = C_BASE_GREEN;
uint8_t base_b = C_BASE_BLUE;

// Highlight Farbe
uint8_t highlight_r = C_HIGHLIGHT_RED;
uint8_t highlight_g = C_HIGHLIGHT_GREEN;
uint8_t highlight_b = C_HIGHLIGHT_BLUE;

// =====================================================
// FUNCTIONS
// =====================================================

// Pixel und Farben

int panel2strip(int x, int y)
{
  return (panel_y - y - 1) * panel_x +
         ((y & 1) ? (panel_x - x - 1) : x);
}

Adafruit_NeoPixel strip =
    Adafruit_NeoPixel(200, LED_PIN, NEO_GRB + NEO_KHZ800);

// Setzt alle LEDs zurück
void clearLEDs()
{
  for (int i = 0; i < 300; i++)
    strip.setPixelColor(i, 0);
}

// Setzt Helligkeit und Farbe
uint32_t xy2col(int i, int j, int subbrightness = 100)
{
  int bright = brightness * subbrightness / 100;
  return strip.Color(
      base_r * bright / 255,
      base_g * bright / 255,
      base_b * bright / 255);
}

void set_matrix(bool show = true)
{
  int pr = 0;

  LogTarget.println("set_matrix");

  for (int i = 0; i < MAX_X; i += 1)
  {
    if (pr)
      LogTarget.print(String(" row ") + i + ": ");

    for (int j = 0; j < MAX_Y; j += 1)
    {
      if (pr)
        LogTarget.print(String("") + j + " ");

      strip.setPixelColor(
          panel2strip(i + offset_x, j + offset_y),
          xy2col(i, j, 20)); // strip.Color(i * brightness / MAX_X, brightness, j * brightness / MAX_X));
    }

    if (pr)
      LogTarget.println();
  }

  if (show)
  {
    strip.show();
    if (pr)
      delay(100);
  }
}

void set_LED(int i, int j, int subbrightness = 100, uint32_t color = 0)
{
  strip.setPixelColor(
      panel2strip(i + offset_x, (MAX_Y - j - 1) + offset_y),
      color ? color : xy2col(i, j, subbrightness));
}

///////////////////////////////////////////////////////
// time

bool is_day(int h, int m)
{
  bool ret = false;

  const int day_hm = (day_h % 24) * 60 + day_m;
  const int night_hm = (night_h % 24) * 60 + night_m;

  int now_hm = (h % 24) * 60 + m;

  if (day_hm < night_hm)
  {
    return (day_hm < now_hm) && (now_hm < night_hm);
  }
  else if (day_hm > night_hm)
  {
    return !((night_hm < now_hm) && (now_hm < day_hm));
  }
  else
  {              // day_hm == night_hm
    return true; // no night dimming at all
  }

  return ret;
}

void encode_time(int h, int m, int s = 0)
{
  int hh = h % 12;
  hh += (hh ? 0 : 12);

  int hnext = (hh + 1) % 12;
  hnext += (hnext ? 0 : 12);

  int mm = m;

  ledcodes_idx = 0;
  event_start_idx = -1;
  ledcodes[ledcodes_idx++] = C_ES;
  ledcodes[ledcodes_idx++] = C_IST;

  txt = String("Es ist");

  if (mm == 0)
  {
    ledcodes[ledcodes_idx++] = C_PUNKT;
    txt = String("Es ist Punkt");
  }

  int hrs = (mm > 25) ? hnext : hh;
  int mmpart = (mm % 60) / 5;

  LogTarget.println((String) "hrs = " + hrs + ", mm = " + mm + ", mmpart = " + mmpart);

  switch (mmpart)
  {
  case 0:
    txt = txt + hrs + " Uhr";
    ledcodes[ledcodes_idx++] =
        (hrs == 1) ? C_1x : // "EIN UHR" instead of "EINS UHR"
            hours[hrs];
    ledcodes[ledcodes_idx++] = C_UHR;
    break;

  case 1:
    txt = txt + "fünf " + "minuten " + "nach " + hh;
    ledcodes[ledcodes_idx++] = C_FUENF;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_NACH;
    ledcodes[ledcodes_idx++] = hours[hh];
    break;

  case 2:
    txt = txt + "zehn " + "minuten " + "nach " + hh;
    ledcodes[ledcodes_idx++] = C_ZEHN;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_NACH;
    ledcodes[ledcodes_idx++] = hours[hh];
    break;

  case 3:
    txt = txt + "viertel nach " + hh;
    ledcodes[ledcodes_idx++] = C_VIERTEL;
    ledcodes[ledcodes_idx++] = C_NACH;
    ledcodes[ledcodes_idx++] = hours[hh];
    break;

  case 4:
    txt = txt + "zwanzig " + "minuten " + "nach " + hh;
    ledcodes[ledcodes_idx++] = C_ZWANZIG;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_NACH;
    ledcodes[ledcodes_idx++] = hours[hh];
    break;

  case 5:
    txt = txt + "fünf " + "minuten " + "vor halb " + hnext;
    ledcodes[ledcodes_idx++] = C_FUENF;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_VOR;
    ledcodes[ledcodes_idx++] = C_HALB;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 6:
    txt = txt + "halb " + hnext;
    ledcodes[ledcodes_idx++] = C_HALB;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 7:
    txt = txt + "fünf " + "minuten " + "nach halb " + hnext;
    ledcodes[ledcodes_idx++] = C_FUENF;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_NACH;
    ledcodes[ledcodes_idx++] = C_HALB;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 8:
    txt = txt + "zwanzig "
                "minuten " +
          "vor " + hnext;
    ledcodes[ledcodes_idx++] = C_ZWANZIG;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_VOR;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 9:
    txt = txt + "viertel vor " + hnext;
    ledcodes[ledcodes_idx++] = C_VIERTEL;
    ledcodes[ledcodes_idx++] = C_VOR;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 10:
    txt = txt + "zehn " + "minuten " + "vor " + hnext;
    ledcodes[ledcodes_idx++] = C_ZEHN;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_VOR;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;

  case 11:
    txt = txt + "fünf " + "minuten " + "vor " + hnext;
    ledcodes[ledcodes_idx++] = C_FUENF;
    ledcodes[ledcodes_idx++] = C_MINUTEN;
    ledcodes[ledcodes_idx++] = C_VOR;
    ledcodes[ledcodes_idx++] = hours[hnext];
    break;
  }

  switch (mm % 5)
  {
  case 0:
    break;

  case 1:
    ledcodes[ledcodes_idx++] = C_PLUS_1;
    txt = txt + "+1";
    break;

  case 2:
    ledcodes[ledcodes_idx++] = C_PLUS_1;
    ledcodes[ledcodes_idx++] = C_PLUS_2;
    txt = txt + "+2";
    break;

  case 3:
    ledcodes[ledcodes_idx++] = C_PLUS_1;
    ledcodes[ledcodes_idx++] = C_PLUS_2;
    ledcodes[ledcodes_idx++] = C_PLUS_3;
    txt = txt + "+3";
    break;

  case 4:
    ledcodes[ledcodes_idx++] = C_PLUS_1;
    ledcodes[ledcodes_idx++] = C_PLUS_2;
    ledcodes[ledcodes_idx++] = C_PLUS_3;
    ledcodes[ledcodes_idx++] = C_PLUS_4;
    txt = txt + "+4";
    break;
  }
}

void show_ledcodes(int subbrightness = 100)
{
  /* LogTarget.println("-> ");
  for (int i = 0; i < ledcodes_idx; i++) {
    LogTarget.print(String(ledcodes[i], HEX) + " ");
  } */

  LogTarget.println("+-------------+");

  for (int y = 0; y < MAX_Y; y++)
  {
    // Textzeile vorbereiten (MAX_X Leerzeichen)
    String row = String("             ");

    for (int i = 0; i < ledcodes_idx; i++)
    {
      long code = ledcodes[i];
      int ypos = (int)(code >> 8) & 0xff;

      if (ypos == y)
      {
        int xpos = (int)(code >> 16) & 0xff;
        int len = (int)(code >> 0) & 0xff;

        for (int j = 0; j < len; j++)
        {
          char ch = matrix[y][xpos + j];
          row.setCharAt(xpos + j, ch);

          uint32_t wordColor = 0;

bool isEventWord = (event_start_idx >= 0) && (i >= event_start_idx);
if (isEventWord)
{
  int bright = brightness * subbrightness / 100;
  wordColor = strip.Color(
      highlight_r * bright / 255,
      highlight_g * bright / 255,
      highlight_b * bright / 255);
}

          set_LED(xpos + j, ypos, subbrightness, wordColor);
        }
      }
    }

    LogTarget.println(String("|") + row + "|");
  }

  LogTarget.println("+-------------+");

  /* for (int i = 0; i < MAX_X; i++)
    for (int j = 0; j < MAX_Y; j++)
      setLED(i, j); */

  strip.show();
}
#if GET_TIME_MODE == RTC_MODE

// === ZEITEINSTELLUNG ===

struct Button
{
  uint8_t pin;
  bool stable = true;
  bool lastStable = true;
  uint32_t lastChangeMs = 0;
  uint32_t pressStartMs = 0;
  uint32_t lastRepeatMs = 0;
  bool repeating = false;
  bool fellEvent = false;
  bool roseEvent = false;

  void begin(uint8_t p)
  {
    pin = p;
    pinMode(pin, INPUT_PULLUP);
    stable = digitalRead(pin);
    lastStable = stable;
    lastChangeMs = millis();
    fellEvent = false;
    roseEvent = false;
  }

  bool isPressed() const
  {
    return stable == false;
  }

  void update()
  {
    fellEvent = false;
    roseEvent = false;

    bool raw = digitalRead(pin);
    uint32_t now = millis();

    if (raw != stable && (now - lastChangeMs) > 25)
    {
      lastStable = stable;
      stable = raw;
      lastChangeMs = now;

      if (lastStable == true && stable == false)
      { // fell
        fellEvent = true;
        pressStartMs = now;
        lastRepeatMs = now;
        repeating = false;
      }

      if (lastStable == false && stable == true)
      { // rose
        roseEvent = true;
        repeating = false;
      }
    }
  }

  bool fell() const
  {
    return fellEvent;
  }

  bool rose() const
  {
    return roseEvent;
  }

  bool repeatTick(uint32_t startDelayMs = 500, uint32_t intervalMs = 150)
  {
    if (!isPressed())
      return false;

    uint32_t now = millis();

    if (!repeating)
    {
      if (now - pressStartMs >= startDelayMs)
      {
        repeating = true;
        lastRepeatMs = now;
        return true;
      }
      return false;
    }

    if (now - lastRepeatMs >= intervalMs)
    {
      lastRepeatMs = now;
      return true;
    }

    return false;
  }

  void cancelHold()
  {
    pressStartMs = millis();
    lastRepeatMs = pressStartMs;
    repeating = false;
  }

  bool longPressed(uint32_t ms) const
  {
    if (!isPressed())
      return false;
    return (millis() - pressStartMs) >= ms;
  }
};

// Erstellt Uhren-Klasse mit verschiedenen Zuständen:
// RUN für den Normalbetrieb
// SET um die Uhrzeit einzustellen
enum class ClockUiMode : uint8_t
{
  RUN,
  SET
};

struct TimeSetter
{
  ClockUiMode mode = ClockUiMode::RUN;

  bool hourIsSet = false;
  bool minuteIsSet = false;

  int setH = 0;
  int setM = 0;
  int setS = 0;

  uint32_t lastInputMs = 0;
  uint32_t lastBlinkToggleMs = 0;

  bool blinkOn = true;
  static constexpr uint32_t BLINK_MS = 500;

  bool blinkHour = false;
  bool blinkMinute = false;

  Button btnA;
  Button btnB;

  bool waitForRelease = false;

  // Startet die Zeiteinstellung
  void begin()
  {
    btnA.begin(BTN_A_PIN);
    btnB.begin(BTN_B_PIN);
  }

  // Wechselt zum Modus SET
  void enterSetModeFromRtc()
  {
    if (rtc.lostPower())
    {
      setH = 8;
      setM = 0;
      setS = 0;
    }
    else
    { // Speichert die aktuelle Zeit zwischen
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
    lastBlinkToggleMs = millis();

    blinkOn = true;
    blinkHour = true;
    blinkMinute = false;

    waitForRelease = true;
  }

  // Startet den Normalbetrieb
  void cancel()
  {
    mode = ClockUiMode::RUN;

    hourIsSet = false;
    minuteIsSet = false;

    blinkHour = false;
    blinkMinute = false;

    blinkOn = true;
  }

  // Überträgt die eingestellte Uhrzeit auf das Echtzeit-Modul und startet Normalbetrieb
  void commitToRtc()
  {
    DateTime now = rtc.now();
    rtc.adjust(DateTime(now.year(), now.month(), now.day(), setH, setM, 0));
    cancel();
  }

  // Erhöht die Stundenanzeige um 1
  void incHour()
  {
    setH = (setH + 1) % 24;
    lastInputMs = millis();
  }

  // Erhöht die Minutenanzeige um 1
  void incMinute()
  {
    setM++;
    if (setM >= 60)
    {
      setM = 0;
      incHour();
    }
    else
    {
      lastInputMs = millis();
    }
  }

  void updateBlink()
  {
    if (millis() - lastBlinkToggleMs >= BLINK_MS)
    {
      lastBlinkToggleMs = millis();
      blinkOn = !blinkOn;
    }
  }

  void update()
  {
    btnA.update();
    btnB.update();

    if (mode == ClockUiMode::SET)
    {
      updateBlink();
    }

    if (mode == ClockUiMode::RUN)
    {
      if (btnA.longPressed(2000) && btnB.longPressed(2000))
      {
        enterSetModeFromRtc();
      }
      return;
    }

    if (waitForRelease)
    {
      if (!btnA.isPressed() && !btnB.isPressed())
      {
        waitForRelease = false;

        btnA.cancelHold();
        btnB.cancelHold();
      }
      return;
    }

    // Wenn 30 Sekunden keine Eingabe: Wechselt zu Normalebetrieb
    if (millis() - lastInputMs > 30000)
    {
      cancel();
      return;
    }

    if (!hourIsSet)
    {
      blinkHour = true;
      blinkMinute = false;

      if (btnA.fell() || btnA.repeatTick(500, 250))
        incHour();

      if (btnB.fell())
      {
        hourIsSet = true;
        lastInputMs = millis();

        blinkHour = false;
        blinkMinute = true;
      }
      return;
    }

    if (!minuteIsSet)
    {
      blinkHour = false;
      blinkMinute = true;

      if (btnA.fell() || btnA.repeatTick(500, 250))
        incMinute();

      if (btnB.fell())
      {
        minuteIsSet = true;
        commitToRtc();
      }
      return;
    }
  }

  void getDisplayTime(int &h, int &m, int &s) const
  {
    if (mode == ClockUiMode::SET)
    {
      h = setH;
      m = setM;
      s = setS;
    }
    else
    {
      DateTime now = rtc.now();
      h = now.hour();
      m = now.minute();
      s = now.second();
    }
  }
};

TimeSetter timeSetter;

int get_display_hour_word(int h, int m)
{
  int hh = h % 12;
  hh += (hh ? 0 : 12);

  int hnext = (hh + 1) % 12;
  hnext += (hnext ? 0 : 12);

  return (m > 25) ? hnext : hh;
}

void remove_code(long code)
{
  for (int i = 0; i < ledcodes_idx;)
  {
    if (ledcodes[i] == code)
    {
      for (int j = i; j < ledcodes_idx - 1; j++)
        ledcodes[j] = ledcodes[j + 1];
      ledcodes_idx--;
      continue;
    }
    i++;
  }
}

void apply_setmode_blink_filter(int h, int m)
{

  if (timeSetter.blinkHour)
  {
    int hrs = get_display_hour_word(h, m);
    remove_code(hours[hrs]);
    remove_code(C_1);
    remove_code(C_1x);
    remove_code(C_UHR);
  }

  if (timeSetter.blinkMinute)
  {
    remove_code(C_FUENF);
    remove_code(C_ZEHN);
    remove_code(C_VIERTEL);
    remove_code(C_ZWANZIG);
    remove_code(C_MINUTEN);
    remove_code(C_VOR);
    remove_code(C_NACH);
  }
}
#endif
enum class EventMode : uint8_t
{
  ON,
  OFF,
};


struct Event
{
  uint8_t hour;
  uint8_t minute;
  uint8_t duration;
  const Word* words;
  uint8_t word_count;

};

const Event* currentEvent = nullptr;

struct EventHandler
{
  EventMode mode = EventMode::OFF;
  
  static constexpr Event EVENT_TABLE[] = 
      EVENT_TABLE_ENTRIES;

  void search_list(uint32_t h, uint32_t m)
  {
    for (const auto& event : EVENT_TABLE)
    {
      if (h == event.hour && m == event.minute)
      {
        currentEvent = &event;
        mode = EventMode::ON;
        return;
      }
    }
  };

void check_event_duration(uint8_t h0, uint8_t m0)
{
    // Sicherheitscheck
    if (mode != EventMode::ON || currentEvent == nullptr)
        return;

    const Event& event = *currentEvent;
    // ---- Zeit in Minuten seit Mitternacht umrechnen ----
    uint16_t nowMinutes   = h0 * 60 + m0;
    uint16_t startMinutes = event.hour * 60 + event.minute;

    // inklusive Endminute (deine Definition)
    uint16_t endMinutes   = startMinutes + event.duration;

    // ---- Range Check ----
    if (nowMinutes < startMinutes || nowMinutes > endMinutes)
    {
        // Event beendet
        currentEvent = nullptr;
        mode = EventMode::OFF;
        event_start_idx = -1;
        return;
    }

    encode_event(event);
}

void encode_event(const Event& event)
{  if (event_start_idx < 0) event_start_idx = ledcodes_idx;
  for (uint8_t i = 0; i < event.word_count && ledcodes_idx < 20; i++)
  {
    switch (event.words[i])
    {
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
    };
  };
}
};

EventHandler eventHandler;

int h0 = 0, m0 = 0;

//
void show_time(int h, int m, int s = 0)
{
  if (h != h0 || m != m0)
  // minute has changed since last call -> generate new color scheme
  {
    h0 = h;
    m0 = m;

    if (eventHandler.mode == EventMode::OFF){
      eventHandler.search_list(h, m);
    }

  }

  clearLEDs();
  encode_time(h, m, s);
  if (eventHandler.mode == EventMode::ON) {
    eventHandler.check_event_duration(h, m);
  }

#if GET_TIME_MODE == RTC_MODE
  if (timeSetter.mode == ClockUiMode::SET && !timeSetter.blinkOn)
  {
    apply_setmode_blink_filter(h, m);
  }
#endif
  LogTarget.println(
      String() +
      (h < 10 ? "0" : "") + h + ":" +
      (m < 10 ? "0" : "") + m + ":" +
      (s < 10 ? "0" : "") + s +
      " -> " + txt + " (" + ledcodes_idx + " Wörter)");

  show_ledcodes();
}

int h = 0, m = 0, s = 0, s0 = 0;

void action()
{
  bool force = false;

  // Speichert die Uhrzeit intern,
  // wenn der Controller die Uhrzeit über das Echtzeitmodul erhält:
#if GET_TIME_MODE == RTC_MODE
  timeSetter.update();
  timeSetter.getDisplayTime(h, m, s);
  force = (timeSetter.mode == ClockUiMode::SET);
#endif

  // wenn der Controller die Uhrzeit über Wlan erhält:
#if GET_TIME_MODE == NTP_MODE
  s = myTZ.second();
  m = myTZ.minute();
  h = myTZ.hour();
#endif


  if (!force && s == s0)
    return;
  s0 = s;

  bool daytime = is_day(h, m);
  brightness = daytime ? day_brightness : night_brightness;

  show_time(h, m, s);
}

void setup()
{
  Serial.begin(115200);
  delay(200);

  LogTarget.print("\n\n\n\n\n");
  delay(200);

  while (!Serial)
  {
    ; // wait for LogTarget port to connect. Needed for native USB port only
  }

  LogTarget.println("WordClock " VERSION);

  // Use btz-WordClock-[MAC] as Name for
  // (a) WifiManager AP, (b) OTA hostname, (c) MQTT client name

  // Echtzeit-Uhr / RTC-Modul
#if GET_TIME_MODE == RTC_MODE
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (!rtc.begin())
  {
    Serial.println("Couldn't find RTC");
    Serial.flush();
    while (1)
      delay(10);
  }

  timeSetter.begin();

  if (rtc.lostPower())
  {
    Serial.println("RTC lost power, let's set the time!");
    timeSetter.enterSetModeFromRtc();
  }
#endif
  // Uhrzeit Über Wlan
#if GET_TIME_MODE == NTP_MODE
  uint8_t mac[6];
  WiFi.macAddress(mac);
  sprintf(hostname, "btz-WordClock-%02x%02x%02x", mac[3], mac[4], mac[5]);
  LogTarget.println(String("hostname = ") + hostname);
#endif

  strip.begin();
  strip.show();

  uint32_t seed;

  // This is pretty deterministic, so the color scheme will usually be the same.
  // Change to another seed value for a different color scheme after your fancy.
  // seed = analogRead(0) + millis() + 2;

  // you can use this to test several seed values:
  for (seed = 505; seed <= 505; seed++)
  {
    // 505 is quite nice, 507 also (and many more, YMMV)
    LogTarget.println((String) "random seed 1 = " + seed);
    randomSeed(seed);
    set_matrix();
    // delay(5000);
  }

  ledcodes_idx = 0;
  event_start_idx = -1;
  show_ledcodes(250);
  delay(1000);

  ledcodes_idx = 0;
  show_ledcodes(250);
  delay(1000);

#if GET_TIME_MODE == NTP_MODE
  wifiManager.autoConnect(hostname);

  //// OTA FUNCTIONS

  ArduinoOTA.setHostname(hostname);

  // No authentication by default
  // ArduinoOTA.setPassword("WC");

  // Password can be set with it's md5 value as well
  // MD5(admin) = 21232f297a57a5a743894a0e4a801fc3
  // ArduinoOTA.setPasswordHash("21232f297a57a5a743894a0e4a801fc3");

  ArduinoOTA.onStart([]()
                     {
    String type;

    if (ArduinoOTA.getCommand() == U_FLASH)
      type = "sketch";
    else // U_SPIFFS
      type = "filesystem";

    // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
    LogTarget.println("Start updating " + type); });

  ArduinoOTA.onEnd([]()
                   { LogTarget.println("\nEnd"); });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                        { LogTarget.printf("Progress: %u%%\r", (progress / (total / 100))); });

  ArduinoOTA.onError([](ota_error_t error)
                     {
    LogTarget.printf("Error[%u]: ", error);

    if (error == OTA_AUTH_ERROR) LogTarget.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) LogTarget.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) LogTarget.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) LogTarget.println("Receive Failed");
    else if (error == OTA_END_ERROR) LogTarget.println("End Failed"); });

  ArduinoOTA.begin();

  ledcodes_idx = 0;
  ledcodes[ledcodes_idx++] = C_ZEIT;
  show_ledcodes(250);

  setDebug(DEBUG);
  waitForSync();

  LogTarget.println();
  LogTarget.println("UTC: " + UTC.dateTime());
  delay(5000);

  // See if local time can be obtained (does not work in countries that span multiple timezones)
  LogTarget.print(F("Local (GeoIP): "));
  if (myTZ.setLocation())
  {
    LogTarget.println(myTZ.dateTime());
  }
  else
  {
    LogTarget.println(String("Error: ") + errorString());
  }

  seed = analogRead(0) + millis();
  LogTarget.println((String) "random seed 2 = " + seed);
  randomSeed(seed);

  // This will be definitely non-deterministic as it includes network timing.
#endif
}

void loop()
{
  action();

#if GET_TIME_MODE == NTP_MODE
  events();
  ArduinoOTA.handle();
#endif

  delay(10);
}
