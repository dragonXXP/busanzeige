#pragma once
#include "settings.h"
extern const char HOSTNAME[];  // http://busanzeige.local/
void webBegin(Settings& live, void (*saved)());  // saved() runs after every change of the settings
void webLoop();
