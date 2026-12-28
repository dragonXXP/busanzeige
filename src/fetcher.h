#pragma once
#include "board.h"
#include "settings.h"

// Loads departures in a task of its own, so clock, touch and web page never wait for a slow server.
void fetcherBegin();
void fetcherConfigure(const Settings& s);  // after every change; loads again if stops or lines changed
void fetcherPause(bool on);                // while something moves on the screen
void fetcherNow();                         // load right away
bool fetcherLoading();                     // at this moment
void fetcherScreen(bool off);              // screen off = ask rarely; on again = ask now
// One buffer for everything that runs in the main loop (board, preview, line list); each of them needs it only briefly.
constexpr int SCRATCH = 100;
extern Departure scratch[SCRATCH];
bool fetcherEver();                        // at least one answer since the start
// Merged, sorted departures for the stops in s (matched by id, so a draft from the web page works too).
int fetcherBoard(const Settings& s, Secs now, Departure* out, int max, BoardStatus& status);
