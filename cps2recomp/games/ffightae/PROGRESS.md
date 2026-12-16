# Final Fight Anniversary Edition: progress

## The set (2026-12-09)

- Not an arcade set: AE's installer (https://github.com/originalgrego/FinalFightAE-CPS2-Installer) makes it from
  `ffight` (World) and `sfa3`, applying three IPS patches to Final Fight's program and its graphics put into a CPS-2's
  layout, and to Alpha 3's sound program; `results/mame/ffightae_cps2.zip` is read here. MAME's driver for it
  (grego2d's fork, commit 63f8d71c) is `dead_cps2` with `cps2_3p3b`: a CPS-2 with three players of three buttons, a
  "phoenix" key, the program in two 512 KB ROMs of words (`ff-23m.8h`, `ff-22m.7h`), four 4 MB graphics ROMs, the
  sound program `sz3.01`/`sz3.02` and one sample ROM, `sz3.11m` (the installer's own, not Alpha 3's).
- The phoenix key (every bit set): MAME takes the enciphered range as FF0000-FFFFFF, past the ROM, so nothing is
  enciphered. `DecodeKey` (machine/romset.cpp) worked out 0-3FFF from it and deciphered that with the key; it now
  leaves the program as it is.
- `make GAME=ffightae` twice and `make GAME=ffightae explore` (twice; the second, with three players and the cheats,
  stopped part way, the entries its runs had found kept): 927 entries in the program and 229 in the sound program.

## Final Fight's program, in place (2026-12-09)

AE patches Final Fight's World program where it stands: 167 KB of 256-byte blocks differ, in 179 runs, many of them
jumps out to new code from 0x0D0000 up (0DAA68, 0DFFE4, 0E0000, 0E5328 among those seen). So the places games/ffight
hooks are the same instructions (checked byte for byte: 000E64, 004C54, 0057B4, 0059DC, 000D46, 000E42), the attract
show's table (0170CC) is the same, and the work RAM is Final Fight's (A5 = FF8000): the step, stage, area, progression,
clock, credits, camera and the two players' records at FF8568 and FF8628, checked in memory dumps as it plays. The
sources are games/ffight's, with the differences below.

- **The third player** has a record of its own at FFE6E8, laid out as the other two's (found by its score in memory
  dumps of three players). Characters: 0 Guy, 1 Cody, 2 Haggar.
- **The settings**: a CPS-2 has no DIP switches. AE's settings screen keeps Final Fight's in its EEPROM's record (FF2C74
  on), and 0E0000 (once, from the first vertical blank: 0DFFE4, flag A5-5FB0) puts them into the three bytes Final Fight
  read its switches into: A5+65 (A), +64 (B), +67 (C), each bit set when its switch is on (the inverse of the switches'
  values). A new EEPROM's are Final Fight's factory switches (FF F4 9F: the bytes 00 0B 60). The Board page's choices go
  into those bytes at 000D46, where the game works its settings out of them (at the board's start, 000C2A, and after the
  test menu, 05EFE2); the demonstrations' sound is read from C every frame (000E42), so it is put there every frame too.
  Free play is the game's own (A5+7E), put in every frame as Final Fight's port does.
- **The controls**: player 3 is on the kicks' lines (MAME's cps2_3p3b), so the kicks of players 1 and 2 are taken away,
  as Armored Warriors does.
- **The music**: AE's sound program is Alpha 3's (driver 1.71), its table of songs at 0x9006. The game asks for Final
  Fight's pieces as 0x100 plus Final Fight's own numbers (0x0150 Stage 1, 0x0155 player select, 0x0145 Stage 5, 0x014C
  the bonus stage: logged at 618001/618003 with each stage started), its effects from 0x200 and its title as 0x005F.
  Nothing else below 0x160 was asked for, so `musicBelow` is 0x160.

## The modes (2026-12-10)

- **AE's own demonstration**: the rankings show (0170CC's 0x12) starts it, some 30 frames in: a game of three from the
  player select (step 2, then 6), with Final Fight's demonstration flag (A5+56AC) not set. What does tell it from a
  game is A5+82, set at 001182 as a credit is taken and cleared by the attract show (0170FC): a game paid for. The
  modes' "in a game" asks for it too (`kPaid`), and the attract mode's choices count the rankings show as a
  demonstration: "The demonstrations only" has AE's, "The title & profiles" (Final Fight's third choice was the title
  and rankings) leaves it out, which is what keeps that game from starting.
- **The stage viewer's ways**: Final Fight's (games/ffight/src/viewer.cpp) run each area's camera from 0, but the camera
  is the stage map's: the areas after a stage's first begin far along it (6-3 at 9984), and the viewer slid through
  other parts of the map to its way and showed them. The game's own tables give each area's: 062872 the camera's start
  (X, Y), 06278E its limits (8 bytes an area: the least X, A5+438, the most, A5+436, the least and most Y, A5+43C and
  A5+43A), read by stage then area at 0625F2 and 06262C. 1-1's 96-1008 is what made-up play saw. The ways are those
  now; 4-2 goes up (Y 0-2816, X 3328), 6-2 and 6-3 are at Y 2048, 3-2 and Bonus 1 a screen each.
- **What the viewer cannot show**: the camera put where the way says, the scroll screens are the map as the game has
  filled them in, and it fills them in as a game goes on. Away from an area's first screen some of the floor and the
  far layer are another part of the map or blank (1-1 from x 550 on: black and brown blocks under the city), and
  going back shows what was last put there. Final Fight's own viewer shows the same, place for place (its 1-1 swept
  alike). To show every area whole, the viewer would have to have the game fill in its maps as the camera moves.
- Score attack as Final Fight's: player 1 alone, one credit, no continue; at the game over "Score attack over" and the
  best kept.

## The board: object registers at FFFFF0 (2026-12-09)

The title's wall was drawn over the logo and 64 pixels to the right. A CPS-2's object registers (the list's base, its
priority, its offsets: 400000-40000B) are at FFFFF0-FFFFFB too, at the top of work RAM (MAME's cps2 shares one memory
between the two). Capcom's games write 400000; AE writes FFFFF0 (its vertical blank, 0E00CC: base 7000, priority 2354
or 4345, offsets 0040 and 0010), so the port's board never saw them and drew with its own. `board = cps2
output_mirror` (machine/romset.h, `Board::outputMirror`) has the machine take them from FFFFF0 each line and put a
write to 400000 there too; no other game has it, so none of theirs changes.

## What was checked

- `tools/check_rollback.sh` (what `make GAME=ffightae check-rollback` runs): the same over 12,000 frames (2,718
  rollbacks), three ways.
- `tools/check_online.sh`: host and join the same over 2,996 frames, and the match replayed without the network the
  same (compared by hand: the script's `diff <(...)` cannot read its pipes under MSYS2's sh started from PowerShell).
- Both on this branch's build, with the third player's record (FFE6E8) in the cheats.
- Made-up play with three players from each stage (Start at stage), the Board page's Lives and Continue, straight to
  the title, the title against Final Fight's.
- The modes, started as the menu does (`--keys 60:cscore_start`, `cviewer_start`, `cattract_start`): score attack to
  its game over; the stage viewer on each of the 18 areas (the stage and area the game is in, and the pictures along
  each way); each attract mode choice's shows, logged every 100 frames over 15,000.
- `dat/cps2recomp.dat`: the set's entry (`tools/romdat.py --roms`, the sizes and SHA-1s from the installer's zip), so
  `tools/romdat.py --check` passes; the audit, `tools/versions.py --check`.
- `--video check`: nothing to compare. AE's picture is the board model's, as Armored Warriors' and the other games'
  with no `video_writes`: its code hands the port no records. Its per-frame writes to CPS-A and CPS-B are plain moves
  (000554-00058C, 0E00F6, 0E00FE), but the scroll registers are written only as it starts (0E0172-0E01AA), so how it
  moves the scroll screens each frame is still to find before the list can be made.
- A playthrough from the start to the ending, by hand (three players).
- **Not checked**: the side art's pictures as the launcher makes them.
