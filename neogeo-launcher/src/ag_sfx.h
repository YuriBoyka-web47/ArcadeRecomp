// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// The launcher's own sound (ArcadeRecomp): one soft, short click when the player moves, chooses, goes back or changes
// something in its pages. The same one for everything.
//
// It is made here in a few lines: there is no sound file, and nothing of anybody else's.
// The loudspeaker is only held while the launcher is used. It is let go of after a few seconds, and when a game starts, so a
// launcher that nobody touches does no work for it and does not keep the PC awake.
// All of it is done on a thread of its own: click() comes back at once, also while Windows is still getting the
// loudspeaker ready, and without one (or without sound in the package) the launcher works as before, in silence.
#include <vector>

namespace ag::sfx {
void on(bool yes);               // Settings, Audio, Menu sounds. Off: click() does nothing
void click(bool leave = false);  // leave: a game starts now, and gets the loudspeaker for itself
void end();                      // before SDL_Quit
std::vector<float> made();       // the click itself, one channel, 48000 values a second (for tests)
}
