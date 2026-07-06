#pragma once
#include "Arduino.h"

enum Word {
  PLUS_1,
  ES,
  IST,
  ZEIT,
  PLUS_2,
  ZU,
  TRINKEN,
  PUNKT,
  ZWANZIG,
  FUENF,
  ZEHN,
  MINUTEN,
  VIERTEL,
  NACH,
  VOR,
  HALB,
  H_11,
  H_12,
  H_5,
  H_10,
  H_9,
  H_8,
  UND,
  H_3,
  H_1,
  H_1x,
  H_4,
  H_6,
  H_7,
  UHR,
  FUER,
  PLUS_3,
  KAFFEE,
  ESSEN,
  PLUS_4
};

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
// Matrix für Log-Einträge
const char *matrix[] = {"1ESxISTxZEIT2", "ZUxxTRINKENxx", "PUNKTxZWANZIG",
                        "xFÜNFxxZEHNxx", "xxxxxxMINUTEN", "VIERTELxNACHx",
                        "VORxHALBxELFx", "ZWÖLFÜNFZWEIx", "ZEHNEUNACHTxx",
                        "UNDREINSxVIER", "SECHSIEBENxxx", "xxxxUHRxxxFÜR",
                        "3KAFFEESSENx4"};

const long C_PLUS_1 = 0x000001;
const long C_ES = 0x010002;
const long C_IST = 0x040003;
const long C_ZEIT = 0x080004;
const long C_PLUS_2 = 0x0c0001;
const long C_ZU = 0x000102;
const long C_TRINKEN = 0x040107;
const long C_PUNKT = 0x000205;
const long C_ZWANZIG = 0x060207;
const long C_FUENF = 0x010304;
const long C_ZEHN = 0x070304;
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
const long C_FUER = 0x0a0b04;
const long C_PLUS_3 = 0x000c01;
const long C_KAFFEE = 0x010c06;
const long C_ESSEN = 0x060c05;
const long C_PLUS_4 = 0x0c0c01;

const int hours[] = {C_12, C_1, C_2, C_3,  C_4,  C_5, C_6,
                     C_7,  C_8, C_9, C_10, C_11, C_12};

char daysOfTheWeek[7][12] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                             "Thursday", "Friday", "Saturday"};
