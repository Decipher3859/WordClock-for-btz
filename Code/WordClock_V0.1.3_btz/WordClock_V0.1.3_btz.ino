#define VERSION "0.1.3"

// Netzwerk-Bibliotheken für WLAN Betrieb
#if GET_TIME_MODE == NTP_MODE
#include <ezTime.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>

WiFiManager wifiManager;
Timezone myTZ;

char hostname[50];
#endif

// RTC-Bibliotheken für Echtzeitmodul
#if GET_TIME_MODE == RTC_MODE
#include <Wire.h>
#include <RTClib.h>

RTC_DS3231 rtc;
#endif

// === DEBUGGING ===
// Konsolenausgabe für die Entwicklung
// Zeigt Informaionen über den Status des Programms zur Laufzeit
#ifndef LOG_TELNET
#define LOG_TELNET 0
#endif

#if LOG_TELNET
#include <TelnetStream.h>
#define LogTarget TelnetStream
#else
#define LogTarget Serial
#endif

String txt;

// =======================
// === INITIALISIERUNG ===
// =======================

// Konfigurationsdateien für manuelle Einstellungen
#include "config.h"     // Optionen für den Betrieb der Uhr
#include "Words.h"      // Katalog der im Display abgebildeten Wörter
                        //
// Hier werden die Angaben in der config.h in den Sourcecode übertragen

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

// === HARDWARE ===
// Bibliothek für den LED-Streifen
#include <Adafruit_NeoPixel.h>
Adafruit_NeoPixel strip =
    Adafruit_NeoPixel(200, LED_PIN, NEO_GRB + NEO_KHZ800);

// Menütasten
#include "Button.h"
Button btnA;
Button btnB;

// === HELFERKLASSEN ===
#include "BlinkHandler.h"
BlinkHandler setBlink;
BlinkHandler eventBlink;

#include "EventHandler.h"
EventHandler eventHandler;

#include "TimeSetter.h"
TimeSetter timeSetter;

// === MATRIX ===
const int MAX_X = 13; // number of columns
const int MAX_Y = 13; // number of rows
// Reserviert Wortcodes für einen Satz (aktuell max. 20 Wörter)
long ledcodes[20] = {0};
int ledcodes_idx = 0;
const int panel_x = 13;
const int panel_y = 13;
const int offset_x = 0;
const int offset_y = 0;

#if GET_TIME_MODE == NTP_MODE
#endif

// =================
// === FUNCTIONS ===
// =================

// Wandelt den 2D LED-Streifen in eine 3D-Matrix um
int panel2strip(int x, int y)
{
  return (panel_y - y - 1) * panel_x +
         ((y & 1) ? (panel_x - x - 1) : x);
}

// Setzt alle LEDs zurück
void clearLEDs()
{
  for (int i = 0; i < strip.numPixels(); i++)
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

// Zeichnet Matrix neu (und überträgt sie optional auf den Led-Strip)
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

// Setzt einzelne LED in der Matrix
void set_LED(int i, int j, int subbrightness = 100, uint32_t color = 0)
{
  strip.setPixelColor(
      panel2strip(i + offset_x, (MAX_Y - j - 1) + offset_y),
      color ? color : xy2col(i, j, subbrightness));
}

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

// Befüllt die Liste ledcodes[] mit den Koordinaten der Worte, die zur Uhrzeit gehören
void encode_time(int h, int m, int s = 0)
{
  int hh = h % 12;
  hh += (hh ? 0 : 12);

  int hnext = (hh + 1) % 12;
  hnext += (hnext ? 0 : 12);

  int mm = m;

  ledcodes_idx = 0;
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

// Zeigt die Wörter auf der LED Matrix an 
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

          bool isEventWord = (eventHandler.event_start_idx >= 0) && (i >= eventHandler.event_start_idx);
          if (isEventWord)
          {
            if (!eventBlink.isOn())
              continue;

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
  remove_code(C_PLUS_1);
  remove_code(C_PLUS_2);
  remove_code(C_PLUS_3);
  remove_code(C_PLUS_4);
}
}
#endif

int h0 = 0, m0 = 0;

//
void show_content(int h, int m, int s = 0)
{
#if GET_TIME_MODE == RTC_MODE
  const bool inSetMode = (timeSetter.mode == ClockUiMode::SET);
#else
  const bool inSetMode = false;
#endif
  static bool lastInSetMode = false;

  if (inSetMode) {
    if (eventHandler.mode == EventMode::ON) {
      eventHandler.clear();
    }
    eventBlink.stop();
  }

  if (h != h0 || m != m0)
  // minute has changed since last call -> generate new color scheme
  {
    h0 = h;
    m0 = m;

    if (!inSetMode && eventHandler.mode == EventMode::OFF) {
      LogTarget.println("show_content EventMode::OFF");
      eventHandler.search_list(h, m);
    }
  }

  // Direkt nach Verlassen des SET-Modus erneut für die aktuelle Minute suchen.
  if (!inSetMode && lastInSetMode && eventHandler.mode == EventMode::OFF) {
    LogTarget.println("show_content resume RUN -> search current minute");
    eventHandler.search_list(h, m);
  }
  lastInSetMode = inSetMode;

  clearLEDs();
  encode_time(h, m, s);
  eventHandler.event_start_idx = -1;

#if GET_TIME_MODE == RTC_MODE
  if (timeSetter.mode == ClockUiMode::SET && !setBlink.isOn()) {
    apply_setmode_blink_filter(h, m);
  }
#endif

  if (!inSetMode && eventHandler.mode == EventMode::ON) {
    LogTarget.println("encode_time EventMode::ON ");
    if (eventHandler.update()) {
      LogTarget.println("eventHandler.update EventMode::ON");
      ledcodes_idx = eventHandler.encode_event(ledcodes_idx);
    }
  }

  LogTarget.println(
      String() +
      (h < 10 ? "0" : "") + h + ":" +
      (m < 10 ? "0" : "") + m + ":" +
      (s < 10 ? "0" : "") + s +
      " -> " + txt + " (" + ledcodes_idx + " Wörter)");

  LogTarget.println("---- LEDCODES ----");

  for (uint8_t i = 0; i < 20; i++) {
    LogTarget.print("idx ");
    LogTarget.print(i);
    LogTarget.print(" = ");
    LogTarget.println(ledcodes[i]);
  }

  LogTarget.println("------------------");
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

#if GET_TIME_MODE == RTC_MODE
  static bool lastBlinkHour = false;
  static bool lastBlinkMinute = false;

  if (timeSetter.mode == ClockUiMode::SET) {
    bool blinkStateChanged = (timeSetter.blinkHour != lastBlinkHour) ||
                             (timeSetter.blinkMinute != lastBlinkMinute);

    if (!setBlink.active() || blinkStateChanged) {
      setBlink.start(500, 50, false);
    }
  } else if (setBlink.active()) {
    setBlink.stop();
  }

  lastBlinkHour = timeSetter.blinkHour;
  lastBlinkMinute = timeSetter.blinkMinute;
#endif

  setBlink.update();
  eventBlink.update();

  if (!force && s == s0)
    return;
  s0 = s;

  bool daytime = is_day(h, m);
  brightness = daytime ? day_brightness : night_brightness;

  show_content(h, m, s);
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
  eventHandler.attachBuffer(ledcodes, 20);
  eventHandler.attachBlinkHandler(&eventBlink);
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
