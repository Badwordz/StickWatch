// Wifi, bluetooth, koppelen en tijd. De scanners luisteren alleen; er wordt niets verstoord.
#pragma once
#include "ui.h"
struct Known { char ssid[33]; char pass[65]; };
#define MAX_KNOWN 5
extern Known known[MAX_KNOWN]; extern uint8_t knownCount;

void radioOff();
void knownLoad();
// scan
void wifiScanStart();
bool wifiScanPoll(Ui& u);                 // true zodra de uitslag klaar is
int8_t pmfMeasure(const Net& n);          // luistert maximaal 0,6 s naar het baken van dit netwerk
// wacht
void guardStart();
bool guardTick(Ui& u);                    // elke lus aanroepen; true als er een seconde voorbij is
// kanaalmeter: meet live hoeveel zendtijd er op elk kanaal gebruikt wordt
void chanStart();
bool chanTick(Ui& u);
// Google TV: het horloge is een gewone bluetooth-afstandsbediening
void gtvStart(Ui& u);
bool gtvTick(Ui& u);                      // true als de toestand verandert
bool gtvKey(uint8_t fn);
void gtvForget();
// telefoon: mediaknoppen, camera en presentaties; heeft een eigen koppeling naast die van de tv
void telStart(Ui& u);
bool telTick(Ui& u);
bool telKey(uint8_t fn);
void telForget();
void gtvStop();                           // stopt tv en telefoon
// bluetooth
enum { TAG_NONE, TAG_FINDMY, TAG_SMART, TAG_TILE, TAG_GOOGLE, TAG_OTHER };
struct Seen { uint8_t addr[6]; uint8_t tag; int8_t rssi; };
extern Seen seen[12]; extern volatile uint8_t seenCount;
const char* tagName(uint8_t tag);
void bleStart(uint32_t ms, bool active);
bool bleBusy();
void bleFill(Ui& u);
void bleFollow(const uint8_t* addr);      // volg een adres; bleFollowRssi geeft de laatste sterkte
int  bleFollowRssi(uint32_t maxAgeMs);
void bleStop();
// tijd
extern char gTz[48]; extern uint8_t gRegion;   // tijdzone (POSIX) en wifi-regio: 0 onbekend, 1 kanaal 1-13, 2 Noord-Amerika
bool wifiConnectKnown(uint32_t ms, char* name);
bool timeSync(uint32_t ms);
// koppelen
struct PairCfg { bool alarmOn; uint8_t h, m, days; uint32_t goal; uint8_t lang, h12, region, locSet; float lat, lon; char tz[48]; };
void pairStart(Ui& u, const PairCfg& c);
bool pairTick(Ui& u, PairCfg& c, bool& cfgChanged);   // false als het koppelen klaar of verlopen is
void pairStop();
