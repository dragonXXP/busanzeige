#pragma once
#include "board.h"
#include "settings.h"

// Brings the screen from one board to the next: rows, minutes and pages glide, a vehicle takes each departure away that is over.
// repaint = something else was on the screen; still = nobody is watching, so no animation
void stageShow(const Board& next, const Settings& s, const Upcoming& up, bool repaint, bool still = false);
bool stageBusy();                      // something moves: hand in the next board when it is through
bool stageLoop(const Settings& s);     // paints the next frame; true = just finished, show the current state now
void stageStop();                      // something else takes the screen
void stagePlay();                      // lets the vehicle come right away, to try it out
void stageSurprise();                  // somebody found the secret sign
int stageFrameMs();                    // how long a frame of the last animation took on average, 0 = none yet
