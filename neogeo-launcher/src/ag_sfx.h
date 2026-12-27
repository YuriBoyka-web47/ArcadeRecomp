// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// The launcher's own sounds (ArcadeRecomp): short ones for moving, choosing and going back in its pages.
//
// They are made here from a few notes when they are first needed: there is no sound file, and nothing of anybody else's.
// The loudspeaker is only held while the launcher is used. It is let go of after a few seconds, and when a game starts, so a
// launcher that nobody touches does no work for it and does not keep the PC awake.
// All of it is done on a thread of its own: play() comes back at once, also while Windows is still getting the
// loudspeaker ready, and without one (or without sound in the package) the launcher works as before, in silence.
#include <string>
#include <vector>

namespace ag::sfx {
enum Sound {
    MOVE,      // the frame went to another game, row or tab
    CHOOSE,    // a page was opened, a button pressed
    BACK,      // a page was closed
    CHANGE,    // a setting got another value
    START,     // a game starts
    DONE,      // something the player waited for is there: a game was added
    PROBLEM,   // something did not work, and a message says what
    SOUNDS
};
const char *name(Sound s);                 // "move": for tests
void on(bool yes);                         // Settings, Audio, Menu sounds. Off: play() does nothing
void play(Sound s);
void end();                                // before SDL_Quit
std::vector<float> made(Sound s);          // the sound itself, one channel, 48000 values a second (for tests)
}
