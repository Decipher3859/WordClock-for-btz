//
//  WordClock configuration
//

#pragma once

// you may set LOG_TELNET here to 1 if you want logging via telnet (Port 23):
//#define LOG_TELNET  1

// Set this to 1 to enable regular clock mode. Setting to 0 means test mode.
#define CLOCK 1

// Set the Pin you connected your light strip's Data-in to.
#define LED_PIN D2

// Display modes:
// DM_NTP_CLOCK = internes WiFi + NTP nutzen
// DM_SET_CLOCK = RTC-Echtzeitmodul nutzen
const int DM_INIT = 0;
const int DM_NTP_CLOCK = 1;
const int DM_SET_CLOCK = 2;
#define DISPLAY_MODE DM_NTP_CLOCK


 // Adjust your brightness preferences here:
const int C_DAY_BRIGHTNESS = 100;
const int C_NIGHT_BRIGHTNESS = 5;
const int C_DAY_H = 6;
const int C_DAY_M = 0;
const int C_NIGHT_H = 0;
const int C_NIGHT_M = 0;
const int C_SHORT = 2;      //  0 = off, 1 = on, 2 = @night

// Define colors
uint8_t C_BASE_RED = 255;
uint8_t C_BASE_GREEN = 128;
uint8_t C_BASE_BLUE = 0;

uint8_t C_HIGHLIGHT_RED = 0;
uint8_t C_HIGHLIGHT_GREEN = 100;
uint8_t C_HIGHLIGHT_BLUE = 255;
