#pragma once
#include <cstdint>
#include "clock.h"

// Things that happen now and then. If you'd rather be surprised, read no further.

enum class Show : uint8_t { NONE, SLEIGH, NEW_YEAR };
Show showAt(const LocalTime& t);    // starts at this moment
Show showFor(const LocalTime& t);   // fits the season best, for the secret sign
int secondsToMidnight(const LocalTime& t);  // of New Year's Eve, only in its last ten seconds; else 0
int newYear(const LocalTime& t);    // the year to greet from Dec 31 to Jan 6, else 0

bool isSnowy(const LocalTime& t);   // Dec 23 to Jan 11: snow in the title bar

// Who catches the vehicle. Usually somebody ordinary.
enum Guest : uint8_t { PERSON, CAT, DUCK, PENGUIN, ALIEN, GHOST, BUNNY, SANTA, GUESTS };
Guest guestFor(uint32_t seed, const LocalTime& t);
bool isEaster(const LocalTime& t);  // Sunday and Monday
const char* const* guestRows(Guest g, int frame);  // MAN_H rows of MAN_W letters, see manRow()
uint32_t guestColor(Guest g, char part);           // part = 'h', 's', 'c' or 'p'
