CPS GAMES IN THIS LAUNCHER
==========================

This folder ("cps") is where the launcher looks for Capcom CPS games.
It is empty on purpose: a CPS game program contains the game's own code,
so nobody may pass one on. Each player builds theirs from their own game.

What goes here
--------------
  cps\<game>.exe        the game program built with cps2recomp, for
                        example cps\dino.exe
  cps\*.dll             the DLL files that program needs beside it
                        (SDL3.dll, zlib1.dll, libstdc++-6.dll,
                        libgcc_s_seh-1.dll, libwinpthread-1.dll)
  cps\roms\<set>.zip    your own game set, for example cps\roms\dino.zip
  cps\titles.tsv        the games' names (already here)

New files show up by themselves after a moment.

You already have a folder with cps2recomp games?
------------------------------------------------
Nothing has to be copied. Press  + Add games  and choose that folder.
The launcher looks in it, in the folders inside it and one folder up, so
it does not matter whether you choose the folder with the game programs
(dino.exe, punisher.exe ...) or the "Games" folder inside it with the
ROM sets.

A game needs BOTH its program and your own ROM set. If one of the two is
missing, the bottom line of the home screen says which file is needed.
The ROM set is not always named like the program: punisher.exe plays
punisheru.zip, sfa3.exe plays sfa3u.zip. The launcher knows which belongs
to which; leave the files named as they are.

How to build a game program
---------------------------
You need the cps2recomp source (https://github.com/tmcleroy/cps2recomp,
version 2.6.0, commit 9b61346), its build tools (see its
docs/BUILDING.md: on Windows MSYS2 UCRT64 with gcc, cmake, ninja, python)
and your own game set.

1. Apply the change in  source\cps2recomp_arcaderecomp.patch  of this
   package. It has: the joining side's network port can be fixed (the
   launcher's direct codes need it); "--net-forward off" is honoured;
   the host's say (asked before a player joins, turn away, remove,
   only friends: port\host_say.cpp); and Cadillacs and Dinosaurs for
   three or four players online (the Board page's "Online players").
2. Put your game set in  rom\<set>\<set>.zip  and run:  make GAME=<set>
   (twice the first time, as its README says).
3. Copy  build\<set>\<set>.exe  and the DLL files into this folder.

Both players need a program built from the same source and the same
game set, or the match is refused.

With the short codes (like K7Q-M2X) a program WITHOUT the change still plays two-player
matches, but without the host's say and without three or four players.
Every player of one match needs the same build.

A game program WITHOUT the change from step 1 (cps2recomp's own builds)
plays online for two too, hosting and joining: this launcher (0.5 and
later) connects it. Keep the launcher open during the match. Such a
program cannot ask the host before a player joins.

HOW MANY PLAYERS ONLINE (the game's options in the launcher say it too):
  every CPS game                               2
  Marvel vs. Capcom, Marvel Super Heroes vs.
  Street Fighter, X-Men vs. Street Fighter     2, or 4 in teams (chosen
                                               in the game's own menu)
Built WITH the change from step 1 (0.6 and later), these take more:
  Cadillacs and Dinosaurs, Captain Commando,
  Alien vs. Predator, Armored Warriors,
  Saturday Night Slam Masters,
  Muscle Bomber Duo (mbombrd)                  2, 3 or 4
  Cadillacs Kyouryuu-Shinseiki (dinoj),
  Final Fight Anniversary Edition              2 or 3
Every player needs that same build. 3 or 4 needs the match service (a
short code); the long direct codes carry one friend. Of these only
Cadillacs and Dinosaurs has been played with 3 and 4 so far.

The CPS game keeps its settings and saves in  user\config\...\cps\<set>.
Its controls and options are set in the game's own menu.
