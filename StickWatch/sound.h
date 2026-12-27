// Klanken worden op het horloge zelf berekend: geen geluidsbestanden nodig.
#pragma once
#include <stdint.h>
enum { SND_BEL, SND_MARIMBA, SND_ZON, SND_DIGI, SND_ALARMS, SND_DEAUTH=SND_ALARMS, SND_TAG, SND_OK, SND_FOUT, SND_TIK, SND_BLUB, SND_KLIK, SND_COUNT };
#define SND_RATE 24000
#define SND_MAX  (SND_RATE*4)              // langste klank: 4 seconden
float* sndWork(int n);                     // werkgeheugen, door het hoofdprogramma gegeven
int sndRender(uint8_t id, int16_t* out);   // geeft het aantal samples terug
