# Alien vs. Predator: progress

## How it is made (2026-10-18)

- **The ROM set** `avspu` (USA 940520), as MAME's current sets have it (with `avspu.key`). Older collections have
  four graphics ROMs (`avp.14m`, `16m`, `18m`, `20m`) from an earlier dump, and no key file; the CRCs in `game.cfg`
  are the redumped ones. The program is the one revision; the other regions differ only in their words.
- **Translated code**: the toolkit as for any CPS-2 game. `make explore` found the code (82,889 instructions; none
  left to the interpreter but 25 a guess took for code); the sound program, Capcom's QSound driver of November 1993,
  is translated too (2,153 instructions). `make check` passes.
- **Three players**: the toolkit's CPS-2 machine reads players 3 and 4 where the board has them (their sticks and
  buttons at 804010, Start and Coin on the system port), game.cfg says `players = 3`. The test menu's input test
  shows the third player's every line.

## What is known of the game (avsp.h has the names)

- A5 is FF8000. Credits: A5+18C (byte, at most 9).
- **Settings**: the settings memory's record at FF0EF0; 003C5E copies it into variables at the board's start
  (called at 000D1A) and when the test menu is left (0B3C64): coin 1CD (0-7, 8 two to start and one to continue,
  9 free play), continue 1BE, flip 1B2, demo sound 1AD, sound 1D2, player mode 1CE (0 three players with a chute
  each, 1 three on one chute, 2 two: the factory's), difficulty 1CF (0-7 for 1-8; 3), extend 1D0 (0 none, 1-3 only
  at 100,000/400,000/1,000,000, 4-7 first and every; 1), lives 1D1 (0-3 start and continue 1/2/3/5, 4-7 start
  1/2/3/5 and continue one more; 4). From the player mode it works out one chute for all (1C5: modes 1 and 2) and two
  players only (1C6: mode 2), which the game reads (003D3C-003D5A). The Board page hooks the two returns (000D20,
  0B3C6A).
- **The show** (A5+00, word; not A5+02, a countdown, which "Straight to the title" read at first): 2-C as the board
  starts, then 0, then the attract's parts, one every four steps from 4 to 68 (the step between is the next part's
  setting up; the table at 004706 has their routines): 4 and 38 the notices (486A), 8 and 3C QSound's (4C14), C and
  40 the story (48DE), 10 24 44 58 the title (4938), 14 28 48 5C a character's file (4C1A) and 18 2C 4C 60 how to
  play them (4C98), 1C 30 50 64 a demonstration (4CF6), 20 34 54 68 the best scores (48E4); 6C begins it again. The
  title is drawn at its own step (A5+04) 8. 2 for good while a game is played. The character the next file shows is
  A5-6FF6 (word, 0-3), moved on by each demonstration's end (004E9A). The choice of characters is on while A5+238 is 1.
- **Score**: a player's record +E0 (long, BCD).
- **Sound**: the sound program's table of songs is at 9006 after a word of their number (0x38D); music.cpp names the
  26 pieces of music found by playing (the 03 and 1B fanfares not placed yet).
- **Players**: three records of 0x100 from FF8380: +00 in play (1), +41 health (0x65 full; FF down), +45 the full
  health, +F1 lives after this one.
- **Rounds**: the scene, A5+1E8 (word, two a scene), cleared before a game and set to 2 by 0082DC as the players
  start after round 1's story (its rts, 008352, is hooked for "Start at round"); the round shown, A5+222, from the
  table at 00CCA0 (scenes 0-2 round 1, 3-4 round 2, 5 round 3, 6-7 round 4, 8 round 5, 9-13 round 6, 14 on round 7).
- **The clock**: minutes A5+224, BCD seconds A5+225, counted down at 0085A4 each time the frame count A5+221 (from
  0x3C) runs out.
- **The camera** (viewer.cpp): a record at FF8268, its place across at +20 (and +10, +28), up and down at +24; the
  scene's limits at +30/+32 (up and down) and +34/+36 (across), from the table at 0B0550 at the scene's start and
  moved on by each scene's own code as its waves are beaten (for scene 1, 0288xx). 0AF858 runs it each frame: the
  scene's camera routine (0AF8B4, from the table at 0AF8D4 by scene) calls 0B0680, which follows the players
  (0B0C22 finds them) and from 0B06B6 draws the scroll screens' new columns as it crosses each 16 pixels; 0B0786 does
  up and down. The maps come in pages (the table at A5-6142, by the camera's +03: 4 to 32 pages across); a scene has
  only its own, and past them the picture wraps or is black. How far each scene's camera goes was found by playing
  each to its end with a bot (viewer.cpp has them).
- **Objects**: the enemies' pool, 24 records of 0xC0 from FF9280 (01769E takes one: Z set when there is none, which
  not all the scenes' code looks at); 01B922 runs the first four, 01B980 the other twenty, each by its kind (+02). An
  object's frame is at +1C (16 bytes: a word of its time, 0FFF for good, a word whose top bit says the next long is
  where it goes on, the picture's address; 016518 starts an animation from a list and its number, 016536 steps it),
  its time left +0A, +24 the frame's second word. A hit that takes the last of an enemy's health writes 04000000 to
  +04 (going down), FFFF to +40 and +42, 0C to +49 (0229xx). 0A9B48 draws each object of the list A3 is at, with what
  goes with it (0A9B62 after it), its entries going out through A1 to the object list.
- **Characters**: a player's +D2 (0 Predator Warrior, 1 Maj. Schaefer, 2 Predator Hunter, 3 Lt. Kurosawa), which
  can be put in as a game begins. Each character's animations are four lists, one after another (15E240, 162F90,
  168564, 16D122 and on): three from the tables at 01B0E0, 01B104 and 021FFA by the character, the fourth in the
  character's own code (021E10). A list's last offsets are not always animations (Kurosawa's crash the game when
  forced on him): one is if its frames are (a time, and a picture in 100000-1FFFFF).

## Four players (2026-12-07)

The port's own fourth player, all in src/four.cpp (nothing of it runs with three or two, but the test menu's two more
modes). The player mode (A5+1CE) takes 3 (four, a chute each) and 4 (four on one chute): game.cpp works out one chute
(1C5) and two players (1C6) from it; the test menu goes round five (0B51C0, 0B51CA; its words, 0B51F0), and the
settings memory keeps them (00405C would put back the factory's past 2).
- Records: the object pool after the third record (FF8680, 24 of 0x80) moves to FFF400-FFFFFF, unused, and FF8680 is
  the fourth record. The rest of the old pool's place (FF8780-FF927F) is spare RAM for what the fourth needs of its own.
- 128 loops over the records count four. The places that do something for each of three in turn (the coins, the
  controls, being drawn, joining, the sounds by place, enemies choosing whom to go for, the grab, the hits' memory,
  tables in work RAM of one entry per place, skipping a scene) do it for the fourth: found by the listing's direct
  names of the third's record (0x5xx, 0x6xx of A5) and its reads of +D1 (the place). The count of players (A5+20E)
  is taken as three at most: it picks tables of three all over (how hard the enemies are).
- The screen: the game draws the fourth's panel in the text screen's columns 48-63, past the picture; each frame
  (000E2C) the screen is copied to 928000 (video memory the game never uses) with four panels of 12 columns where it
  has three of 16, and the board shown the copy. The same for the results at a round's end, the continue's
  countdown, joining in play, a new high score's name, and the title's credits with a chute each.
- Tiles of the port's own after the graphics' end (runtime/game.h, AdjustGraphics): the cursor's "4P" (and in play,
  its arrow and flash, in the reds of colour 0C), the players' and enemies' names 2 pixels to the right (those longer
  than 9 letters shortened), "CONTINUE" in 12 columns; drawn from the object list as the board takes it
  (Video::objectsTaken) or from the copy's map.
- A chute each: the chutes' records (A5+186, 18E, 196; after them A5+19E on are other things) get a fourth in spare
  RAM, counted by the game's own 00163A from coin bit 7 (0015E4); its credits in the joining states and the title's
  checks (the "lea 0x186(a5),a4" by place of 00E6DC-00EEF8, 00478C, 001762). On one chute the fourth's coin is the
  first's.
- Choosing a character: the game lets a cursor stand only where no other is (A5+1CC), and four players fill the four
  characters, so none could move. With four, a cursor goes to any character no one has chosen (079892), the first to
  choose one has it (0798B0; the others on it go to the next one free, 0798C4; the time running out settles them in
  player order), the cursors on one character side by side, and A5+1CC is made again from the cursors after each
  move (0798A4). Choosing when joining in play (in the panel) the same: the others joining are not passed over
  (00E994, 00EA2A, 00EA5A), and one chosen moves the others on it to the next one free (00EAB2).
- High scores: the fourth's name entry is ranked against all three others (00F29A, 00F342), and its line is marked in
  the table as the others' are (010060).
- The scenes' walk-ins: each player walks a script of its own (+C4; commands at 0214DC). 021F28 gives them out from
  the scene's table (three by A5+237, the scene's entry by A5+22C): the four characters, then three slots' scripts,
  in the characters' order. With four in, whoever plays the last character has a fourth slot that is no script (the
  first script's own first word), which would leave the scene waiting for it: that player walks the third slot's
  script, 0x18 nearer in its places (0215E8), beside the one who walks it too. Scenes 0E and 24 give a script by character.
- Save states: four players or not is the state's player mode (A5+1CE), as the board's start has it, so a state of
  four loads where three were played.
- Checked: made-up play to round 3 (several seeds) and scripted play of each of the above, in both modes; the
  translated code against the interpreter, and online play's frames run again (tools/check_rollback.sh). Played by
  hand with four on one keyboard.

## Not done yet

- Two pieces of music not placed (03 and 1B, played once: an ending?), and the endings not reached.
- The stage viewer shows only what a scene has loaded when it starts: round 7's first scene stops before its last
  part, and round 4's second has a few black patches where its background loads later.
- Weapon cheats (the guns' heat, the Predators' cannon): not found yet.
