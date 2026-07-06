
#include "config.h"

#define VERSION "0.x"

#if CLOCK

// Netzwerk-Bibliotheken für WLAN Betrieb
#include <ezTime.h>
//#include <WiFi.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>
Timezone myTZ;
#endif

#ifndef LOG_TELNET
#define LOG_TELNET  0
#endif

#if LOG_TELNET
#include <TelnetStream.h>
#define LogTarget TelnetStream
#else
#define LogTarget Serial
#endif

#include <RTClib.h>
#include <Adafruit_NeoPixel.h>

// Echtzeit-Uhr / RTC-Modul
RTC_DS3231 rtc;

char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

/*

  -- GERMAN VERSION --

   Encoding the time:
   25:    Es ist        fünf vor halb %hh
   26:    Es ist        fünf vor halb %hh +1
   27:    Es ist        fünf vor halb %hh +2
   28:    Es ist        fünf vor halb %hh +3
   29:    Es ist        fünf vor halb %hh +4

   30:    Es ist        halb %hh
   31:    Es ist        halb %hh +1
   32:    Es ist        halb %hh +2
   33:    Es ist        halb %hh +3
   34:    Es ist        halb %hh +4

   35:    Es ist        fünf nach halb %hh
   36:    Es ist        fünf nach halb %hh +1
   37:    Es ist        fünf nach halb %hh +2
   38:    Es ist        fünf nach halb %hh +3
   39:    Es ist        fünf nach halb %hh +4

   40:    Es ist        zwanzig vor %hh
   41:    Es ist        zwanzig vor %hh +1
   42:    Es ist        zwanzig vor %hh +2
   43:    Es ist        zwanzig vor %hh +3
   44:    Es ist        zwanzig vor %hh +4

   45:    Es ist        viertel vor %hh
   46:    Es ist        viertel vor %hh +1
   47:    Es ist        viertel vor %hh +2
   48:    Es ist        viertel vor %hh +3
   49:    Es ist        viertel vor %hh +4

   50:    Es ist        zehn vor %hh 
   51:    Es ist        zehn vor %hh +1
   52:    Es ist        zehn vor %hh +2
   53:    Es ist        zehn vor %hh +3
   54:    Es ist        zehn vor %hh +4

   55:    Es ist        fünf vor %hh
   56:    Es ist        fünf vor %hh +1
   57:    Es ist        fünf vor %hh +2
   58:    Es ist        fünf vor %hh Uhr +3
   59:    Es ist        fünf vor %hh Uhr +4

   00:    Es ist        %hh Uhr
   01:    Es ist        %hh Uhr +1
   02:    Es ist        %hh Uhr +2
   03:    Es ist        %hh Uhr +3
   04:    Es ist        %hh Uhr +4

   05:    Es ist        fünf nach %hh
   06:    Es ist        fünf nach %hh +1
   07:    Es ist        fünf nach %hh +2
   08:    Es ist        fünf nach %hh +3
   09:    Es ist        fünf nach %hh +4

   10:    Es ist        zehn nach %hh
   11:    Es ist        zehn nach %hh +1
   12:    Es ist        zehn nach %hh +2
   13:    Es ist        zehn nach %hh +3
   14:    Es ist        zehn nach %hh +4

   15:    Es ist        viertel nach %hh
   16:    Es ist        viertel nach %hh +1
   17:    Es ist        viertel nach %hh +2
   18:    Es ist        viertel nach %hh +3
   19:    Es ist        viertel nach %hh +4

   20:    Es ist        zwanzig nach %hh
   21:    Es ist        zwanzig nach %hh +1
   22:    Es ist        zwanzig nach %hh +2
   23:    Es ist        zwanzig nach %hh +3
   24:    Es ist        zwanzig nach %hh +4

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
  x=  0123456789abc
  y=  1
      2
      3
      4
      5
      6
      7
      8
      9
      a
      b
      c

   Coding:
   x=4, y=7, len=3 -> 0x040703;
*/

const int MAX_X = 13; // number of columns
const int MAX_Y = 13; // number of rows
const char* matrix[] = {  // only used for debugging output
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
  "3KAFFEESSENx4"
};

const long C_PLUS_1   = 0x000001;
const long C_ES       = 0x010002;
const long C_IST      = 0x040003;
const long C_WAR      = 0x080003;
const long C_PLUS_2   = 0x0c0001;
const long C_GERADE   = 0x000106;
const long C_GLEICH   = 0x060106;
const long C_PUNKT    = 0x000205;
const long C_ZWANZIG  = 0x060207;
const long C_FUENF    = 0x010304;
const long C_ZEHN     = 0x070304;
const long C_PAUSE    = 0x000405;
const long C_MINUTEN  = 0x060407;
const long C_VIERTEL  = 0x000507;
const long C_NACH     = 0x080504;
const long C_VOR      = 0x000603;
const long C_HALB     = 0x040604;
const long C_11       = 0x090603;
const long C_12       = 0x000705;
const long C_5        = 0x040704;
const long C_2        = 0x080704;
const long C_10       = 0x000804;
const long C_9        = 0x030804;
const long C_8        = 0x070804;
const long C_UND      = 0x000903;
const long C_3        = 0x020904;
const long C_1        = 0x040904; // EINS
const long C_1x       = 0x040903; // EIN
const long C_4        = 0x090904;
const long C_6        = 0x000a05;
const long C_7        = 0x040a06;
const long C_UHR      = 0x010b03;
const long C_ZEIT     = 0x050b04;
const long C_FUER     = 0x0a0b04;
const long C_PLUS_3   = 0x000c01;
const long C_KAFFEE   = 0x010c06;
const long C_ESSEN    = 0x060c05;
const long C_PLUS_4    = 0x0c0c01;

const int hours[] = { C_12, C_1, C_2, C_3,  C_4,  C_5,  C_6,  C_7,  C_8,  C_9,  C_10,  C_11,  C_12 };

// Reserviert Wortcodes für einen Satz (aktuell max. 15 Wörter)
long ledcodes[20] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
int ledcodes_idx = 0;
String txt;

// final matrix panel
const int panel_x = 13;
const int panel_y = 13;
const int offset_x = 0;
const int offset_y = 0;

const int day_brightness = C_DAY_BRIGHTNESS;
const int night_brightness = C_NIGHT_BRIGHTNESS;
const int day_h = C_DAY_H;
const int day_m = C_DAY_M;
const int night_h = C_NIGHT_H;
const int night_m = C_NIGHT_M;

char hostname[50];

int brightness = day_brightness;
// ===== COLOR CONFIG =====

// Default Monocolor
uint8_t base_r = C_BASE_RED;
uint8_t base_g = C_BASE_GREEN;
uint8_t base_b = C_BASE_BLUE;

// Highlight color (z.B. Blau für einzelne Wörter)
uint8_t highlight_r = C_HIGHLIGHT_RED;
uint8_t highlight_g = C_HIGHLIGHT_GREEN;
uint8_t highlight_b = C_HIGHLIGHT_BLUE;

// display modes
int displaymode = DISPLAY_MODE;


// FUNCTIONS

///////////////////////////////////////////////////////
// pixels & colors
int panel2strip(int x, int y)
{
#if TESTPANEL
  // for 20x15 panel on grey eurobox lid
  return y * panel_x + ( (y & 1) ? (panel_x - x - 1) : x);
#else
  // for 13x13 panel in RIBBA frame
  return (panel_y - y - 1) * panel_x + ( (y & 1) ? (panel_x - x - 1) : x);
#endif
}

Adafruit_NeoPixel strip = Adafruit_NeoPixel(300, LED_PIN, NEO_GRB + NEO_KHZ800);

void clearLEDs()
{
  for (int i = 0; i < 300; i++) strip.setPixelColor(i, 0);
  //strip.show();
}

uint32_t xy2col(int i, int j, int subbrightness = 100)
{
    int bright = brightness * subbrightness / 100;

    return strip.Color(
        base_r * bright / 255,
        base_g * bright / 255,
        base_b * bright / 255
    );
}
void set_matrix(bool show = true)
{
  int pr = 0;
  LogTarget.println("set_matrix");
  for (int i = 0; i < MAX_X; i += 1) {
    if (pr) LogTarget.print(String(" row ") + i + ": ");
    for (int j = 0; j < MAX_Y; j += 1) {
      if (pr) LogTarget.print(String("") + j + " ");
      strip.setPixelColor(panel2strip(i + offset_x, j + offset_y),
                          xy2col(i, j, 20));
      //                    strip.Color(i * brightness / MAX_X, brightness, j * brightness / MAX_X));
    }
    if (pr) LogTarget.println();
  }
  if (show) {
    strip.show();
    if (pr) delay(100);
  }
}

void set_LED(int i, int j, int subbrightness = 100, uint32_t color = 0)
{
  strip.setPixelColor(panel2strip(i + offset_x, (MAX_Y - j - 1) + offset_y), color ? color : xy2col(i, j, subbrightness));
}


///////////////////////////////////////////////////////
// time

bool is_day(int h, int m)
{
  bool ret = false;
  const int day_hm = (day_h % 24) * 60 + day_m;
  const int night_hm = (night_h % 24) * 60 + night_m;
  int now_hm = (h % 24) * 60 + m;
  if (day_hm < night_hm) {
    return (day_hm < now_hm) && (now_hm < night_hm);
  } else if (day_hm > night_hm) {
    return !((night_hm < now_hm) && (now_hm < day_hm));
  } else { // day_hm == night_hm
    return true;  // no night dimming at all
  }
  return ret;
}

void encode_time(int h, int m, int s = 0, bool short_format = false)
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
  if (mm==0) {
    ledcodes[ledcodes_idx++] = C_PUNKT;
  txt = String("Es ist Punkt");
  }
  
  int hrs = (mm > 25) ? hnext : hh;
  int mmpart = ((mm + (short_format ? 0 : 2)) % 60) / 5;
  LogTarget.println((String)"hrs = " + hrs + ", mm = " + mm + ", mmpart = " + mmpart);
  switch (mmpart)
  {
    case 0:
      txt = txt + hrs + " Uhr";
      ledcodes[ledcodes_idx++] = (hrs == 1) ?
                                 C_1x :             // "EIN UHR" instead of "EINS UHR"
                                 hours[hrs];
      ledcodes[ledcodes_idx++] = C_UHR;
      break;
    case 1:
      txt = txt + "fünf " + (!short_format ? "minuten " : "") + "nach " + hh;
      ledcodes[ledcodes_idx++] = C_FUENF;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
      ledcodes[ledcodes_idx++] = C_NACH;
      ledcodes[ledcodes_idx++] = hours[hh];
      break;
    case 2:
      txt = txt + "zehn " + (!short_format ? "minuten " : "") + "nach " + hh;
      ledcodes[ledcodes_idx++] = C_ZEHN;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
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
      txt = txt + "zwanzig " + (!short_format ? "minuten " : "") + "nach " + hh;
      ledcodes[ledcodes_idx++] = C_ZWANZIG;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
      ledcodes[ledcodes_idx++] = C_NACH;
      ledcodes[ledcodes_idx++] = hours[hh];
      break;
    case 5:
      txt = txt + "fünf " + (!short_format ? "minuten " : "") + "vor halb " + hnext;
      ledcodes[ledcodes_idx++] = C_FUENF;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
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
      txt = txt + "fünf " + (!short_format ? "minuten " : "") + "nach halb " + hnext;
      ledcodes[ledcodes_idx++] = C_FUENF;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
      ledcodes[ledcodes_idx++] = C_NACH;
      ledcodes[ledcodes_idx++] = C_HALB;
      ledcodes[ledcodes_idx++] = hours[hnext];
      break;
    case 8:
      txt = txt + "zwanzig " + (!short_format ? "minuten " : "") + "vor " + hnext;
      ledcodes[ledcodes_idx++] = C_ZWANZIG;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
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
      txt = txt + "zehn " + (!short_format ? "minuten " : "") + "vor " + hnext;
      ledcodes[ledcodes_idx++] = C_ZEHN;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
      ledcodes[ledcodes_idx++] = C_VOR;
      ledcodes[ledcodes_idx++] = hours[hnext];
      break;
    case 11:
      txt = txt + "fünf " + (!short_format ? "minuten " : "") + "vor " + hnext;
      ledcodes[ledcodes_idx++] = C_FUENF;
      if (!short_format) ledcodes[ledcodes_idx++] = C_MINUTEN;
      ledcodes[ledcodes_idx++] = C_VOR;
      ledcodes[ledcodes_idx++] = hours[hnext];
      break;
  }

  switch (mm % 5) {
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
  /*LogTarget.println("-> ");
    for(int i = 0; i < ledcodes_idx; i++) {
    LogTarget.print(String(ledcodes[i], HEX) + " ");
    }*/
  LogTarget.println("+-------------+");
  for (int y = 0; y < MAX_Y; y++) {
    //LogTarget.println(String("Reihe ") + y + ": ");
    String row = String("             "); // length = MAX_X
    for (int i = 0; i < ledcodes_idx; i++) {
      long code = ledcodes[i];
      int ypos = (int)(code >> 8) & 0xff;
      //LogTarget.print(String("teste Wort ") + String(code, HEX) + ": ypos " + ypos + " ");
      if (ypos == y) {
        //LogTarget.print(" - passt. Zeichen:");
        int xpos = (int)(code >> 16) & 0xff;
        int len = (int)(code >> 0) & 0xff;
        for (int j = 0; j < len; j++) {
          char ch = matrix[y][xpos + j];
          row.setCharAt(xpos + j, ch);
          uint32_t wordColor = 0;

// PAUSE farblich hervorheben
if (code == C_PAUSE) {
    wordColor = strip.Color(highlight_r, highlight_g, highlight_b);
}


set_LED(xpos + j, ypos, subbrightness, wordColor);

          //LogTarget.print(ch);
        }
        /*LogTarget.println();
          } else {
          LogTarget.println(" - passt nicht.");*/
      }
    }
    LogTarget.println(String("|") + row + "|");
  }
  LogTarget.println("+-------------+");
  /*
    for (int i = 0; i < MAX_X; i++)
      for (int j = 0; j < MAX_Y; j++)
        setLED(i, j);
  */
  strip.show();
}

int h0 = 0, m0 = 0;

void show_time(int h, int m, int s = 0, bool use_short = false)
{
  if (h != h0 || m != m0)   // minute has changed since last call -> generate new color scheme
  {
    h0 = h; 
    m0 = m;
  }
  clearLEDs();
  encode_time(h, m, s, use_short);
  LogTarget.println(String() + (h < 10 ? "0" : "") + h + ":" + (m < 10 ? "0" : "") + m + ":" + (s < 10 ? "0" : "") + s + " -> " + txt + "  (" + ledcodes_idx + " Wörter)");
  show_ledcodes();
}

int h = 0, m = 0, s = 0, s0 = 0;
void action()
{
// Muss eventuell in String umgewandelt werden (Test)
DateTime setTime = rtc.now();

#if CLOCK
  // regular operation, not test
  switch (displaymode) {
    case DM_NTP_CLOCK: {
        s = myTZ.second();
        m = myTZ.minute();
        h = myTZ.hour();
        break;
      }
    case DM_SET_CLOCK:{
        s = setTime.second();
        m = setTime.minute();
        h = setTime.hour();
        break;
    }

    default:
      LogTarget.println((String)"unknown display mode " + displaymode);
      displaymode = DM_SET_CLOCK;
      break;
  }
  
  if (s == s0) return;
  s0 = s;
  bool daytime = is_day(h, m);
  brightness = daytime ? day_brightness : night_brightness;
  bool use_short = C_SHORT ? (C_SHORT == 1 ? true : !daytime) : false;
  show_time(h, m, s, use_short);

#else
  // test mode
#if 0
  showtime(h, m, s);
  s++;
  if (s == 60) {
    s = 0;
    m++;
    if (m == 60) {
      m = 0;
      h = (h + 1) % 24;
    }
  }
#else
  set_matrix();
  change_colorscheme();
#endif
#endif
}

void setup()
{
  Serial.begin(115200);
  delay(200);
  LogTarget.print("\n\n\n\n\n");
  delay(200);
  while (!Serial) {
    ;  // wait for LogTarget port to connect. Needed for native USB port only
  }
  LogTarget.println("WordClock " VERSION);
  WiFiManager wifiManager;

#if CLOCK
  // Use btz-WordClock-[MAC] as Name for (a) WifiManager AP, (b) OTA hostname, (c) MQTT client name
  switch (displaymode){
    case DM_SET_CLOCK:
      if (! rtc.begin()){
        Serial.println("Couldn't find RTC");
        Serial.flush();
        while (1) delay(10);
      }
      if (rtc.lostPower()) {
        Serial.println("RTC lost power, let's set the time!");
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      }
      break;
    case DM_NTP_CLOCK:
      uint8_t mac[6];
      WiFi.macAddress(mac);
      sprintf(hostname, "btz-WordClock-%02x%02x%02x", mac[3], mac[4], mac[5]);
      LogTarget.println(String("hostname = ") + hostname);

      break;
     } 
#endif

  strip.begin();
  strip.show();

  uint32_t seed;

  // This is pretty deterministic, so the color scheme will usually be the same.
  // Change to another seed value for a different color scheme after your fancy.
  //seed = analogRead(0) + millis() + 2;

  // you can use this to test several seed values:
  for (seed = 505; seed <= 505; seed++) {   // 505 is quite nice, 507 also (and many more, YMMV)
    LogTarget.println((String)"random seed 1 = " + seed);
    randomSeed(seed);
    set_matrix();
    //delay(5000);
  }

  ledcodes_idx = 0;
  show_ledcodes(250);
  delay(1000);

#if CLOCK
  ledcodes_idx = 0;
  show_ledcodes(250);
  delay(1000);

  wifiManager.autoConnect(hostname);

  //// OTA FUNCTIONS

  ArduinoOTA.setHostname(hostname);

  // No authentication by default
  //ArduinoOTA.setPassword("WC");

  // Password can be set with it's md5 value as well
  // MD5(admin) = 21232f297a57a5a743894a0e4a801fc3
  // ArduinoOTA.setPasswordHash("21232f297a57a5a743894a0e4a801fc3");

  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH)
      type = "sketch";
    else // U_SPIFFS
      type = "filesystem";

    // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
    LogTarget.println("Start updating " + type);
  });
  ArduinoOTA.onEnd([]() {
    LogTarget.println("\nEnd");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    LogTarget.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    LogTarget.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) LogTarget.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) LogTarget.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) LogTarget.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) LogTarget.println("Receive Failed");
    else if (error == OTA_END_ERROR) LogTarget.println("End Failed");
  });
  ArduinoOTA.begin();
  //
  //
  //// END OF OTA FUNCTIONS

  ledcodes_idx = 0;
  ledcodes[ledcodes_idx++] = C_ZEIT;
  show_ledcodes(250);

  setDebug(DEBUG);
  waitForSync();

  LogTarget.println();
  LogTarget.println("UTC:             " + UTC.dateTime());
  delay(5000);

  // See if local time can be obtained (does not work in countries that span multiple timezones)
  LogTarget.print(F("Local (GeoIP):   "));
  if (myTZ.setLocation()) {
    LogTarget.println(myTZ.dateTime());
  } else {
    LogTarget.println(String("Error: ") + errorString());
  }

  seed = analogRead(0) + millis();
  LogTarget.println((String)"random seed 2 = " + seed);
  randomSeed(seed); // This will be definitely non-deterministic as it includes network timing.
#endif

}

void loop()
{
  action();

#if CLOCK
  events();
  delay(100);
  ArduinoOTA.handle();
  delay(10);
#endif

}
