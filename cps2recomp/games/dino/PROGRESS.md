# Cadillacs and Dinosaurs: progress

## How it is made (2026-10-18)

- **The ROM set** `dino` (World 930201, the parent set). No key file; the PAL dumps in the set are not read.
- **The board**: a CPS-1 with QSound (`board = cps1` in game.cfg; the toolkit's machine, video and ROM set have it:
  [docs/TOOLKIT.md](../../docs/TOOLKIT.md)). Its CPS-B-21 is set up as MAME's table of the chips has it for this game
  (QS2): layer control at 0A, priority masks 0C 0E 00 02, palette control 04, layer enable bits 16 (the game never
  uses them); its graphics PAL (CD63B) maps tiles to the ROMs in order.
- **The sound program** (`cd_q.5k`): its first 32 KB are enciphered (Kabuki). `machine/kabuki.cpp` works the key out
  from the program's first instructions (it is Capcom's QSound driver, "version 1.00 1992 / JUNE", which starts
  with a clear of its memory before the CPS-2's start) and its interrupt routine, and checks the candidates by
  following their code. The Z80 reads opcodes and other bytes from the two deciphered images.
- **Translated code**: `make explore` found the code (90,535 instructions; 170 left to the interpreter, 17 of them
  data); the sound program is all translated (2,210 instructions). `make check` passes.

## What is known of the game (dino.h has the names)

- A5 is FF8000. Coin chutes: three records of 16 bytes from A5+47A, credits at +3.
- **Settings**: the game reads three bytes laid out as the older CPS-1 boards' DIP switches (A5+777A-777C), packed by
  0AC86E from the settings the test menu shows (A5+775A on, kept at 776D-776F) as the board starts, and copied again
  by 0A86D8 when the test menu is left. B bits 0-2 difficulty (0-7, 3), B 3-4 difficulty 2 (0-3, 1), B 5-6 extend
  (0-3, 2), C 0-1 lives (0-3 for 1-4, 1), C bit 5 demo sound, C bit 6 continue.
- **The game's step** A5+4D0 (4 a game beginning, 0C playing, 08 between stages, 1C a stage's end) and the **stage**
  A5+4D9 (0-7): 00ABE8 steps it on at a stage's end; 00004CEE clears it with the game's other variables as a game
  begins (called at 00A9EC; 00A9F2 is hooked for "Start at stage").
- **The clock**: minutes A5+4E8, BCD seconds A5+4E9, counted down at 0103C0 each time the frame count A5+4EA (from
  0x32) runs out.
- **Players**: three records of 0x180 from FFB274 (3274(a5), 33F4(a5), 3574(a5)): +00 in play (1), +6D health (0x64
  full), +A3 lives after this one.
- **The show**: A5+35 goes 10, 30, 40, 50 as the board starts, 50 as the title is drawn (about frame 312). The show
  is a task that goes through four lists of parts (by the byte at FF0FD0, the table at 097C88), each part a routine
  it calls: the title (09A3CE, and 098330 its second screen), the characters' files (09A7E6), a demonstration
  (099E88, from 097D6C and 097D78, which count them: the count picks the stage; the step is 0C in them too), the
  story (0988C0), the best scores (0983D8), the opening (09BF50). A game over is the step 10, 14, 18, held until the
  show's next demonstration.
- **Score**: a player's record +100 (long, BCD; a copy at +110).
- **Sound**: the sound program's table of songs is at 8006 after a word of their number (0x106); music.cpp names the
  pieces found by playing. The game asks for music as the CPS-2 games do (the shared memory's first sixteen bytes).
- **The camera** (viewer.cpp): a record at FF873C, its place across at +08 and up and down at +0C. Each episode is
  a list of segments (16 bytes, from the table at 021B2A by episode): where each begins (+0, or +2 up and down when
  +F is set), the camera's way of moving in it (+B; 04 holds it until the wave is beaten and +6D is set, 06 the
  episode's end, 01 on to the next part), and its part (+A, kept at +4A = FF8786). A part a game can be continued
  from has a place to start at (021580: ten bytes a part by episode; a part with none goes on from the one before).
  The camera's set-up (0206EA) starts at segment 0 unless its way is 0E or 0F, loads it (02099A) and takes the part's
  start; its routine works out its place (the ways' routines, from the table at 02092E) and from 02126E draws the new
  columns and rows.
- **Objects**: two pools of 24 records of 0xC0 (FF8874, run by 0233E2; FFB6F4, after the players', by 023620). A
  record's frame is at +28: 12 bytes, two words of its picture, a long whose last byte is its time (its top bit: the
  next word says how far on the frame after it is), two words more (00143E for the players: +2C the long, +48 and
  +60 the words, +4C the picture from the table at 11D220). The object list (CPS-1: in video RAM, at the CPS-A's
  first register's place) is written by 0143xx-0145xx with `movem`; an object's colours may be its record's +23.
- **Characters**: a player's +03 (0 Jack, 1 Mustapha, 2 Hannah, 3 Mess), which can be put in as a game begins; their
  objects are in colours 0, 2, 1 and 3. Six lists of animations each, from the tables at 00163E, 00164E ... 00168E;
  a list ends at a 0 offset (as many as its first offset is twice, that 0 among them). A frame whose time byte's top
  bit is set is followed by a word, always negative, that says how far back the next is; Jack's A29 says forward and
  is not an animation (forced on him, the game crashes).

## Four players (2026-12-08)

The port's own fourth player, as Alien vs. Predator's (src/four.cpp and four_*.cpp have it all, and do nothing with
three or two).

The record and the controls:
- The record after the third (FFB6F4) is a pool of objects; the fourth's is at FFF800, past everything the game uses
  (dumps of the attract mode and of play, and no code names A5+7800 on), and FFF980-FFFFFF is spare RAM for what it
  needs of its own (its controls, coin chute, best scores' entry, and so on).
- The board reads its controls at F1C002 (000812: kept in the spare RAM, its Start bit 3 of A5+1A); its coin chute is
  counted by the game's own 09D50A and 09D3DA, and it starts at the title (09D2A2, 09D2EC), joins and continues
  (each player's task, 006D60) as the others do.
- Nearly everything the game does for each player is written out once for each, by name (0x3274, 0x33F4, 0x3574(a5)),
  or picks a table of three by the record's place (+02): each such place does it for the fourth too, or gives the
  fourth's entry (a place in the text screen 16 columns on, its record, its controls). Found from the listing: every
  routine naming the third's record (A5+3574-36F3, FFB574-FFB6F3) or reading a table holding its address, each
  looked at.
- Points given by place (010036, 00FFC8: the record's or an object's +02, a weapon of the fourth's thrown, an enemy
  it hit) go to the fourth's score for place 3.
- The players' list for hits (A5+6718, three at most, A5+6726 after it) is in the spare RAM, for four.
- A stage's start place (004E0A, a table of three by place): the fourth's is the second's 18 further on, or, out of
  the picture, further out (the second stage's -30, where the car brings them); put right after the x is written
  (004E4C), as a start places each more than once.

The enemies (four_enemies.cpp):
- The choice of a player (032032, points for each) is written again for four, and the count of who goes for whom
  (03242E). The kinds' own looks at the three by name look at the fourth too: the nearest, the furthest across, the
  weakest, one in front or in a box by the enemy, one near enough to grab, one within reach (03555A, 03AEE4, 044DEC,
  044E52, 04716C: the fourth when none of the three is), the first in play, a held one's button that frees it, a
  ride that carries everyone. Five kinds keep a list of three of the players to go for in turn (+A2-A7 or +BC-C1):
  the fourth goes in where there is room, and with four the one furthest from the enemy is left out.
- Left as they are: 035152 (it takes a player's first long for its address, as the game does, so its choice is no
  one's), 036926 (no code goes there).

The panels (four_panels.cpp, four_tag.cpp):
- The game draws the fourth's in the text screen's columns 48-63, past the picture; each frame (000572, when the board
  is given the text screen's place) the screen is copied to video memory the game never uses (928000), the panels'
  rows made four panels of 12 columns there, and the board shown the copy. Only the panels' rows: the map's 34-38
  and 60-61 (56-59 above the weapon's are the game's band for words across the screen, a stage's story; 38 on are the
  stage's end tally's portraits while it is on, A5+4E2), in play and as a game ends; not on the stage's map (step 08:
  its picture and words are in those rows) nor the best scores' table (18), nor in step 0C while no panel is up (no
  portrait, choosing portrait or big letters, 0480-04BF, 0500-067F, 0800-08FF, in rows 34-37): the story's screens
  ("Science had progressed...", the scenes between stages) have their words in those rows.
- A row of 16 made 12 loses blanks at its end, the middle of a bar (the health, a weapon's count; a run of one
  picture's tile, never of letters or digits: a score's 0000 or 9999 stays whole), all but one of a run of blanks, then blanks not between two words; two words that still do not fit are shown in turn, two seconds
  each (a name and its place among the best scores, the lives and a long score, a weapon's count of two digits and
  its name). The big letters of two rows (JOIN-IN, PUSH START, INSERT COIN) go as near the panel's middle as their
  tiles' evenness lets, from its row 34 where 34-35 have nothing (36 else); those wider than 12 (PUSH START and
  INSERT COIN, pictures of 14) one word under the other, both at once. (Tile 0000 is the small digit 0, not a blank.)
  Every name the game has fits: the enemies' are 9 letters at most (017D78's), beside a portrait of 3; the weapons'
  8; the players' 8.
- A player choosing a character in play has a portrait of 4 columns and 12 of its name, time left, a band and the
  character's words (or a picture): the portrait is left out. The character's words (row 37, two words of twelve
  letters: GOOD ABILITY, ITEM SKILLED, FLYING KICKS, HIGH POWERED) one over the other (rows 36-37), from the panel's
  left as the game has them, so that panels side by side keep apart (PutSkill).
- The best scores' entry (its player's +A2 0A; rows 36-37: the place in columns 0-5, the letters in 8-13, both
  blinking) is put by where the game has it, not by what is shown, so nothing moves as they blink: the place over the
  letters, both in the middle, where the panel's rows 34-35 are blank (the game over's screen); else side by side,
  the two blank columns between left out. The fourth's is drawn where its panel is (015CEA's table of three by place).
- An empty place's words: 01664E blanks a place not playing by a table of three; the fourth's (01662C) is blanked
  from its own (columns 48-63; 12 would read the two players' table). The attract's demonstrations (A5+602, 09A0BC)
  have three playing and never run the task that writes where one could join (006C4A): as they draw the panels
  (0162AE) the fourth's place says INSERT COIN (008050), or FREE PLAY (0081DE) on free play (A5+46B).
- The enemy last hit, under the panel (four_tag.cpp): the fourth has its own queue, record and times in the spare RAM
  (the game's by place, 016948 on), shown before the third's (016BEA), its health bar in a palette of its own (the
  text screen's 1D, palette D with the fourth's bar, each frame the panels are made); and its weapon at the bottom
  (02389C). Its "player in play and up" checks (017198, 0172A0: the three by name) look at the fourth's record.

Starting and choosing (four.cpp, four_label.cpp, four_panels.cpp):
- The title, one coin chute: "UP TO THREE PLAYERS" and its three tokens (the text screen's rows 53-54) shown as "UP TO
  FOUR PLAYERS" and four, in the copy of the text screen, from the font's own letters, when the credits start four
  (09D7DA picks one, two or three by them: A5+46A, half with two coins a start), in the attract (step 00) and after a
  game (18).
- The title, a coin chute for each (09D8AE): each one's words (PUSH START BUTTON or INSERT COIN, rows 52-55, on their
  band) in 15 columns from column 0, 16 and 33, and its credits (09D66A, row 60). The fourth's are drawn by the game
  from its own chute (kChute4) from column 49, past the screen's 48 (09D8EA, 09D6B4); in the copy the four are put in
  12 columns each, a word that makes more than 10 (START BUTTON, INSERT COIN) as two, the second in rows 56-57, which
  have nothing, so that they have a column between: each one's lines from one column, the widest in the middle (the
  words' letters are the same from either column of a pair: the game draws the third's from an odd one, the others'
  from an even), the credits in the middle keeping their columns' evenness.
- The opening's character select: the fourth's cursor is the first's, its object marked (+23, colour 1F); in the
  object list the board has taken its banner shows a "4" in the labels' style, put where the graphics are made to
  have after their 0x8000 tiles (8000-8002: an object's tile number reaches them), and colour 1F is made the first's
  in a deeper green each frame of the screen. With four the labels stand 16 higher (+C), so the fourth's is not down
  by the boxes. The cursor objects (0888C6) find their player's record by +26: the fourth's object is kept (kSelObj4)
  and given the fourth's record. When the select's time is out the game presses button 10 for each of the three
  (00AF94); the fourth's too.
- The select's boxes under the screen (one of 16 columns each in the text screen; the fourth's drawn by the game 16
  columns on, but for its frame and header) are made four of 12 in the copy: the frame, the header, the name and the
  skills (the portrait left out), the words on two rows, PUSH START on two, INSERT over COIN (a picture of 13, 04C0
  on) and the JOIN-IN it blinks with (10 from column 3, 0620 on: on one line, a row up); the fourth's frame and
  header the third's in a green palette (the text screen's 1E), its digit a "4" made in blank tile 5694 (AD28 over
  AD29: a text tile's number reaches only the board's 0x8000 tiles, so it is one of them; drawn in no layer or object
  of 560 RAM dumps of attract mode and play, and in none of the program's tables). Not 7000-7003: blank, but one
  32-pixel scroll tile (1C00), the one the game fills its empty scroll screens with. Every tile keeps its column's
  evenness: a tile of the text screen is drawn from one half of its 16 pixels or the other by it.
- Choosing a character (as AvsP's): a cursor moves past only the characters another has chosen (the select record's
  +1 4; the game's own rule, 00B234, passes any with a cursor on it, so four could not move), and the first to choose
  a character has it: a button on one taken does nothing (00B186), the time running out gives the first free in
  player order, and the others on one chosen go to the next free (00B204); A5+62F is made again from the cursors
  after each one's frame (00B248), as the game wants it at the end. The cursors' labels stand each at its place's
  height, so two on one character are both seen. Joining in play (00723E) the same: those choosing are not passed
  over (00727A, 0072A6, 0072D2, the fourth's in 0072EC), only those playing, and one chosen (0071EE) moves the others
  choosing on it to the next free. The choosing over, the characters chosen are lit (00B824: a byte by character
  from A5+65E, from the three's choices; 00B94C fades them up): the fourth's too (00B85A).
- The marker over a player coming back in (an object of kind 38, made at 018C1E, run by 093B44: an arrow first, then
  "1P", "2P" or "3P" over an arrow, animation 2-4 by the place, three frames each of the sign two tiles across and its
  arrow, in palette 0, 7, 9): the fourth's is a green "4P" (four_label.cpp). Three tiles of a "4" in the "1"'s hand
  (fill 8, 7, 5, one for each frame) are put after the graphics (8004, 8006, 8008, each with the "P" of the first's
  beside it); as each object is put in the object list (0141F8, from 01405A) the fourth's marker's sign is made those
  and its sign and arrow given palette 12 while it is shown: the first's with blue and green the other way round, its
  fills (pens 8, 7, 5) the 2P's (palette 7's 7, 6, 5) with red and green the other way round, a touch darker (eleven
  twelfths of each part; the darkest, pen 5, five sixths of that). Palette 12 is in no sprite of the game's in a
  sample of every stage; what it had is kept in the spare RAM (kOwn+40, as a save state keeps it) and put back when
  the marker is gone. The marker's first animation (the same for every player) keeps its own colours.

The stages (four_script.cpp, four_play.cpp, four_tally.cpp):
- The stages' scripted walks (A5+4DD, each player's script from 01DB5E): the fourth's bit is there with the others',
  so its script is let go when all are where they walk to (01DF9A), given the place to walk to, waited for, and
  cleared with the others'. Its walkers' count (01DB40, A5+4EF) counts the fourth, and the fourth walks to a place of
  its own (01E516: the game's table has three). The waits for the walkers to land (01DDEC, 01DE26, 01E236: each
  walker's +51, set by a jump till it lands) look at the fourth's too.
- The walk before a stage's boss (01E13A) gives three places from a table by stage (01F10A) to those in play sorted by
  x (01E170, the three by name): with four the four sorted, and a fourth place between the second's and the third's
  (01E14E). None goes further back than the third's: the boss's arrival waits for the camera to reach its place
  (stage 1: 0426C0, A5+744 1D0, which clears A5+4FC, the walk's last wait), and the camera stays 10 behind the one
  furthest back.
- The stages' scenes run faster while one in play holds attack or jump (09E38C, the scene's own frame: each task
  waiting on its count of frames counted down once more): the fourth's controls looked at as well (09E3D8). So do an
  object let go by any player's attack (08A3BA) and a count hurried by any new press (00F4F6).
- The car that brings the players in at the second stage (042100): each frame its riders are put in its seats
  (042308: three records in an order by A5+504, a place on the car each from 042374); the fourth, riding as the
  others (018ACA), in a seat of its own between the driver and the two behind, or the driver's alone (042328).
- The Cadillac of 08BE-08C8 (the second stage's ride) does the same by name in several places: hidden in it (+11A,
  08BEEE; let out 08C014), each made to walk out (08C6DE, from the car's middle: no seat) and back (08C738), put
  where it is (08C640), who rides and their middle (08C2A0, 08C2DA), +C0 cleared (08C178, 08C1DC): the fourth's too.
  Each jumps in toward the car (08C6E2, A1 the car: for the fourth taken from the stack, 08C6C2 kept it, as the
  third's jump leaves A1 changed). The riders are shown by an object for each seat (096FD4, made at 08BEF8: +26 the
  seat, its place on the car from 0970F6, the character from the car's +A2-A4 by 08C642); a fourth seat for the one
  rider none of the three shows, on the back behind the third (08BF18, 09703A, 097054, 097072, 0970E0, 09712C). Its driver as it comes is the first
  character no one plays (08C784, 08C7B0), the fourth's counted; with all four played no one: the seat empty, and the
  driver's getting out and words left out (08BF76, 08BFAE).
- The team attack (006728, four_play.cpp): the fourth with each of the three, and each of them with the fourth, each
  way with a time of its own in the spare RAM, looked at before the game's own (00670C).
- How hard the game is made as it goes (01843C, A5+5F0: the lives of those in play from a table of 15): the fourth's
  lives counted, with four three quarters of them, 14 at most.
- The stage's end tally (four_tally.cpp): the fourth's column (kPanel4, as A5+737E's), done after the third's in each
  step; with four in the stage the columns are four, 12 of the text screen apart; the bests (health, +10B, +C0,
  +10C, the bonus) found among the four, each as good given it.
- The ending: its scenes ended early by attack from one in play (00DCEA, 00E02C), the character no one plays
  (00E07A) and the first's (00E0E2, the fourth's when alone), +B0/+B1 as its last screen is made (00EAF4), and the
  waits while one chooses (00EE1C) or enters a name (00EFDA, also after a game over: 0A6AE8).
- Left as they are: 018EEA (a test screen's numbers), 0A9E2C-0ABF10 (a test mode with the first alone), the
  per-place flags of 023F24/024312 (written, never read), 04A2A6 and 08B5B0 (tables of the three no code reaches).

Scores: each is four bytes of BCD capped at 99999999 by the game (010036 and the others), the fourth's the same
(AddPoints). Shown whole in a panel of 12, taking turns with the lives.

Checked: made-up play of four through every stage (start at stage 1-8), stage 1 to its end and its tally, from the
eighth stage to the ending's end, game overs, the best scores of all four and new games, both coin modes; input
movies of the select (all four on one character, the time out), joins in play (two and three at once), the title's
coin chutes; the translated code against the interpreter with four and with three; online play's frames run again
(tools/check_rollback.sh, players = 4, and over stage 1 and the second stage's car). Played by hand with four.

## Not done yet

- Five pieces of music not placed (fanfares played once).
- Weapon cheats (the guns' ammunition): not found yet.
