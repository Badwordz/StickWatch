// Verbinding met de app Gadgetbridge op een Android-telefoon.
#pragma once
#include "ui.h"
struct Np { char title[80], artist[64]; uint32_t pos, dur, at; bool play; };   // het laatste nummer; blijft tijdens de slaap bewaard
void ownAddr(uint8_t which);              // eigen bluetooth-adres per functie: 1 telefoonknoppen, 2 Gadgetbridge. Na NimBLEDevice::init
void gbStart(Np* store);
void gbStop();
bool gbOn();
bool gbLinked();                          // is er ooit een telefoon met Gadgetbridge verbonden geweest?
bool gbTick(Ui& u);                       // true als er iets veranderd is
bool gbMusic(const char* what);           // playpause, next, previous
bool gbFind(bool ring);
