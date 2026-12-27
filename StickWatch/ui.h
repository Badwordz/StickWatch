// Tekenwerk. Bevat geen hardware-aanroepen, zodat het ook op een pc te testen is.
#pragma once
#include <stdint.h>
#include <time.h>
#ifdef HOST_TEST
  #include "host_gfx.h"
#else
  #include <M5Unified.h>
#endif

// Talen: Engels en Nederlands staan in de code, de rest in lang.h (gemaakt met tools/lang.py).
enum { L_EN, L_NL, L_DE, L_FR, L_PL, L_NO, L_DA, L_SV, L_ZH, L_JA, L_KO, LANG_COUNT };
extern uint8_t gLang; extern const char* const LANG_NAME[LANG_COUNT];
const char* trx(const char* en);          // zoekt de vertaling bij de Engelse tekst; ontbreekt die, dan blijft het Engels
#define TR(nl,en) (gLang==L_NL?nl:gLang==L_EN?en:trx(en))
struct Pick { const char* const* e; const char* const* n; const char* operator[](int i) const { return TR(n[i],e[i]); } };   // tabel met een Engelse en een Nederlandse rij
#define CJK (gLang>=L_ZH)
#define SW_VERSION "1.2.0"

enum Screen : uint8_t { S_FACE, S_MENU, S_WIFI, S_WDETAIL, S_GUARD, S_CHAN, S_BLE, S_TRACK, S_REMOTE, S_LEARN,
                        S_SOUND, S_MEMO, S_STEPS, S_STOPW, S_TIMER, S_BATT, S_SETTINGS, S_PAIR, S_MSG, S_ALARM, S_GTV,
                        S_WEER, S_SPOT, S_TEL, S_ZOEK, S_LAMP, S_MENUSET };
enum { FACE_TOEREN, FACE_BLOK, FACE_ANALOOG, FACE_NIXIE, FACE_HORIZON, FACE_DIGI, FACE_RINGEN, FACE_RETRO, FACE_WOORD, FACE_COUNT };
enum { MENU_COUNT = 19, SET_NEW = 5, SET_COUNT = 16 + SET_NEW };

struct Net  { char ssid[33]; uint8_t bssid[6]; int8_t rssi; uint8_t ch; uint8_t auth; }; // auth: 0 open 1 WEP 2 WPA 3 WPA2 4 WPA2/3 5 WPA3 6 bedrijf 7 onbekend
struct Dev  { char name[24]; char kind[52]; int8_t rssi; bool warn; };

// Weer van Open-Meteo. Temperaturen in tienden van graden, regen in tienden van mm per uur.
struct Weer { uint32_t at; int16_t t, feel; uint8_t code, day, hum, bft, dirN; uint16_t rainT0; uint8_t rain[9]; uint8_t h0; int16_t hT[24]; uint8_t hP[24], hC[24]; int16_t dMax[5], dMin[5]; uint8_t dC[5], dP[5], dW[5]; };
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
  bool trackFound; uint16_t trackMin; int8_t trackRssi; char trackKind[52];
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
  bool alarmSnooze; uint8_t lamp;                                // lamp: 0 wit 1 warm 2 rood
  uint8_t tfn, telState, telFlash;                               // telefoon: 0 koppelen 1 verbinden 2 verbonden
  uint32_t menuOff; uint8_t msSel;                               // verborgen onderdelen van het menu, bit per onderdeel
  // instellingen
  uint8_t setSel; const char* setVal[SET_COUNT];
  // koppelen
  char apSsid[24], apPass[16], qr[80]; uint8_t pairState; char pairNet[33]; uint16_t pairLeft; // 0 qr 1 telefoon verbonden 2 testen 3 gelukt 4 mislukt
  char msg1[64], msg2[96];
  int sunsetMin, sunriseMin;
  Weer wx; bool wxFresh; uint8_t wxPage, wxState;                // 0 geen gegevens 1 ophalen 2 goed 3 mislukt
  uint8_t spState; bool spPlay; char spTitle[80], spArtist[64]; uint32_t spPos, spDur, spCol; uint8_t spFlash;  // 0 koppelen 1 verbinden 2 niets te horen 3 speelt 4 geen verbinding
  bool zoek;                                                     // de telefoon klinkt nu
};
typedef lgfx::LGFX_Sprite Cv;
enum { THEME_COUNT = 8, THEME_RED = 6 }; enum { BG_UIT, BG_STERREN, BG_GOLVEN, BG_SNEEUW, BG_CODE, BG_LICHT, BG_COUNT }; const char* bgName(int i);
const char* themeName(int i); const char* fontName(int i); int fontCount(); const char* faceName(int i);
void uiClean(char* s);                    // haalt tekens weg die het horloge niet kan tekenen
const char* wxText(uint8_t code); int menuStep(uint32_t off,int i,int d);   // volgende zichtbare onderdeel van het menu
bool uiAnimated(const Ui& u); void uiInit(); void uiLang();   // uiLang: na het wijzigen van gLang de letters voor die taal laden
void uiDraw(Cv& c, Screen s, const Ui& u);
