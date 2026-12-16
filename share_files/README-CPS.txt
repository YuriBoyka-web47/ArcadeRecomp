CPS GAMES IN THIS LAUNCHER
==========================

This folder ("cps") is where the launcher looks for Capcom CPS games.
It is empty on purpose: a CPS game program contains the game's own code,
so nobody may pass one on. Each player builds theirs from their own game.

What goes here
--------------
  cps\<set>.exe         the game program built with cps2recomp, for
                        example cps\dino.exe
  cps\*.dll             the DLL files that program needs beside it
                        (SDL3.dll, zlib1.dll, libstdc++-6.dll,
                        libgcc_s_seh-1.dll, libwinpthread-1.dll)
  cps\roms\<set>.zip    your own game set, for example cps\roms\dino.zip
  cps\titles.tsv        the games' names (already here)

A program without its game set is not listed. After adding files:
MAIN MENU > RESCAN FOLDERS.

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

With a match service set up (online_service.txt beside the launcher, short
codes like K7Q-M2X) a program WITHOUT the change still plays two-player
matches, but without the host's say and without three or four players.
Every player of one match needs the same build.

Without the change from step 1, a game program still plays alone and can
HOST; joining with a code then only works when the host's port is open
(same network, or UDP 7845 forwarded in the host's router).

The CPS game keeps its settings and saves in  user\config\...\cps\<set>.
Its controls and options are set in the game's own menu.
