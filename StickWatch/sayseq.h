// De tijd uitspreken: losse woorden uit voice.h achter elkaar zetten.
#pragma once
#include <stdint.h>
int sayRate();
int saySeq(bool nl, int h, int m, uint8_t* o);                    // woordnummers, hooguit 5
int sayRender(bool nl, int h, int m, int16_t* out, int max);      // geeft het aantal samples terug, 0 als het niet past
