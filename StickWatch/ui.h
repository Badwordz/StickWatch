// Tekenwerk. Bevat geen hardware-aanroepen, zodat het ook op een pc te testen is.
#pragma once
#include <stdint.h>
#include <time.h>
#ifdef HOST_TEST
  #include "host_gfx.h"
#else
  #include <M5Unified.h>
#endif

extern uint8_t gLang;                     // 0 = English, 1 = Nederlands
#define TR(nl,en) (gLang?nl:en)
#define SW_VERSION "1.1.0"

enum Screen : uint8_t { S_FACE, S_MENU, S_WIFI, S_WDETAIL, S_GUARD, S_CHAN, S_BLE, S_TRACK, S_REMOTE, S_LEARN,
                        S_SOUND, S_MEMO, S_STEPS, S_STOPW, S_TIMER, S_BATT, S_SETTINGS, S_PAIR, S_MSG, S_ALARM, S_GTV };
enum { FACE_TOEREN, FACE_BLOK, FACE_ANALOOG, FACE_NIXIE, FACE_HORIZON, FACE_DIGI, FACE_RINGEN, FACE_RETRO, FACE_WOORD, FACE_COUNT };
enum { MENU_COUNT = 14, SET_NEW = 5, SET_COUNT = 13 + SET_NEW };

struct Net  { char ssid[33]; uint8_t bssid[6]; int8_t rssi; uint8_t ch; uint8_t auth; }; // auth: 0 open 1 WEP 2 WPA 3 WPA2 4 WPA2/3 5 WPA3 6 bedrijf 7 onbekend
struct Dev  { char name[24]; char kind[26]; int8_t rssi; bool warn; };

struct Ui {
  tm now; bool timeOk, h12, trackOn;
  uint8_t bat; bool charging; float daysLeft; float mAhScreen, mAhRadio, mAhSleep;
  uint32_t steps, goal; uint16_t hist[24];
  uint8_t face, menu, theme, font, bg; uint32_t ms;   // ms: tijd voor de animaties, 0 = stilstaand
  // wifi
  Net nets[24]; uint8_t netCount, sel; bool busy; int8_t pmf;      // pmf: -1 onbekend, 0 uit, 1 optioneel, 2 verplicht
  uint8_t chanLoad[13], chanAps[13]; int8_t myChan; uint8_t chanNow, chanBest;
  // wacht
  uint16_t guardHist[13]; uint16_t guardRate; bool guardAlert; uint8_t guardCh; char guardTarget[33]; uint32_t guardSecs; uint32_t guardTotal;
  // ble
  Dev devs[24]; uint8_t devCount;
  bool trackFound; uint16_t trackMin; int8_t trackRssi; char trackKind[26];
  // ir
  uint8_t fn; uint8_t irFlash; const char* tvName; uint16_t learned; uint8_t learnState; uint8_t learnFn; const uint16_t* raw; uint16_t rawLen;
  uint8_t gfn, gtvState, gtvFlash;                               // google tv: 0 koppelen 1 verbinden 2 verbonden
  // geluid
  uint8_t db, dbPeak, dbHist[20];
  uint8_t memoState; uint32_t memoSecs, memoMax; uint8_t memoHist[24]; bool memoHas; // 0 klaar 1 opnemen 2 afspelen 3 opslaan
  // klok
  uint32_t swMs; bool swRun; uint32_t laps[3]; uint8_t lapCount;
  uint32_t timerLeft, timerTotal; bool timerRun; bool alarmOn; uint8_t alarmH, alarmM, alarmDays; // dagen: bit0 = zondag
  const char* alarmText;
  // instellingen
  uint8_t setSel; const char* setVal[SET_COUNT];
  // koppelen
  char apSsid[24], apPass[16], qr[80]; uint8_t pairState; char pairNet[33]; uint16_t pairLeft; // 0 qr 1 telefoon verbonden 2 testen 3 gelukt 4 mislukt
  char msg1[40], msg2[48];
  int sunsetMin, sunriseMin;
};
typedef lgfx::LGFX_Sprite Cv;
enum { THEME_COUNT = 8, THEME_RED = 6 }; enum { BG_UIT, BG_STERREN, BG_GOLVEN, BG_SNEEUW, BG_CODE, BG_LICHT, BG_COUNT }; const char* bgName(int i);
const char* themeName(int i); const char* fontName(int i); int fontCount(); const char* faceName(int i);
bool uiAnimated(const Ui& u); void uiInit();
void uiDraw(Cv& c, Screen s, const Ui& u);
