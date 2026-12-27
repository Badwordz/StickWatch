#pragma once
#include "ui.h"
bool wxParse(const char* json, Weer& w);          // vult w alleen als het antwoord volledig is
bool wxFetch(Weer& w, float lat, float lon);      // wifi moet al verbonden zijn
