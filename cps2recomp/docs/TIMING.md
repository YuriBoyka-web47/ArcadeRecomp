# The board's timing

A CPS-2 or CPS-1 board does not give its 68000 every clock. The port's board timing (the `slowdown` feature on the
Game page: **Arcade perfect**, the default, or **None**; `machine/machine.h`, `SetBoardTiming`) takes from it what
the board takes, so a game runs short of time in a frame, and slows down, where and as much as it does on the board.
With **None** the 68000 has every clock: the games then do about a third more work in a frame than the board lets
them and seldom slow down, and a game that fits in more of its own work when a frame has time to spare runs faster
than on the board (Street Fighter II's turbo speeds: Hyper Fighting's and Super Turbo's round clock ticks about 13%
sooner). The shoot-'em-ups have their own Slowdown row, the same choice with None overclocked.

## What the board takes

- **The acknowledge.** The board answers the 68000 a clock late for every bus access outside 500000-7FFFFF: the
  ROM (instruction fetches too), work RAM, video RAM and the I/O ports; the QSound's shared memory, the extra RAM
  and the object RAM are not waited for (`M68K::busWait`, `WaitedFor`), but the first and the last answer in their own
  time (below). A classic CPS-1 does the same outside
  400000-7FFFFF (its PAL PRG1's /ONE WAIT: everything the game uses), and a CPS-1 with QSound outside F00000-FEFFFF
  (PRG2's: its QSound board answers in its own time, below). The port counts a clock for each word of an
  instruction (as the 68000 fetches them), each byte or word of data it reads or writes, a word more where a one-word
  instruction goes elsewhere (a taken short branch, `rts`, `jmp (an)`, `rte`, `trap`: the 68000 fetches two words
  there in place of the one it had fetched ahead; all but the branch always do, even to the next word, as a jump
  table's first entry is), and three for an interrupt (its acknowledge and the handler's
  first two words). The interpreter counts them as it goes; translated code adds them up over each run of
  instructions and charges them before one that may go elsewhere (`tools/recomp.py`), so the two stay alike cycle
  for cycle (`make check-blocks`).
- **The 68000's own clocks.** Each instruction takes what the 68000's manual gives it, and the rules that are easy to
  get wrong are kept (both the interpreter, `machine/m68k.cpp`, and the translator, `tools/m68k.py`; found against
  jtcps2's bus trace, 2026-11-20): a long ADD, SUB, AND, OR, ADDA or SUBA from a register or an immediate takes 8 and
  not 6 before its operand; EOR into a data register 4 (8 long), not the memory form's 8 (12); a MOVE's `-(An)`
  destination what `(An)` does (its 2 is a source's only); and the bus accesses the timings hide: the 68000 fetches
  its next word again after a change of SR or CCR (`move` to SR, `andi`/`ori`/`eori` to SR or CCR), and reads what
  CLR and Scc write to memory before it writes it, each a wait more on the board; and a DBcc whose count runs out
  reads a word more (14 clocks and 3 reads, against 12 and 2 when its condition ends it): a wait more.
- **The video DMA** (`Machine::LineDma`). The CPS-A takes the bus to copy what it draws from into its own memory. It is
  the same chip on both boards, and these are its own rules, by the chip itself and real boards rather than by a core
  (a CPS-1's since 2026-12-02, a CPS-2's since 2026-12-07; a CPS-2's were jtcps2's before, which leave out the objects'
  fetch and fetch the layers on other lines). A word is a strobe of 250 ns: four clocks of a CPS-2's 16 MHz 68000, three
  of a 12 MHz CPS-1's, two and a half of a 10 MHz one. By the board's line count (the picture is 16-239, vertical
  blanking from 240), wherever the layers are scrolled to:

  | What | Words | On lines | A frame |
  | --- | ---: | --- | ---: |
  | Objects, whether or not the game has set their base | 5 | all but 239-244 | 1,280 |
  | Row scroll, if on | 1 | 15-239 | 225 |
  | Scroll 1, if on | 98 | 9, 17, ... 241 | 2,940 |
  | Scroll 2, if on | 96 | 0, 16, ... 224 | 1,440 |
  | Scroll 3, if on | 26 | 0, 32, ... 224, and 260 | 234 |
  | Palette, when its base is set | 3,072 (512 if the base's bit 0 is set) | in vertical blanking; set outside it, at 240 | |

  Each time the DMA takes the bus, the 68000 also loses the time to give it up and get it back: 6 clocks at 12 MHz, 7 on a
  CPS-2, once a line however much the line fetches, and not again while the bus is still held from the line before.
  Of a 12 MHz board's 201,216 clocks a frame, the objects take 5,376 (21 a line) and a palette about 9,200 more; of a
  CPS-2's 268,288, the objects 6,912 (27 a line) and a palette 12,288. On a CPS-2 the CPS-A's own objects are not drawn
  (the board has its own sprite chips), but it fetches them all the same: a board's 68000 gets no more done with its
  object table's base never set.
  A write to its video RAM or work RAM takes what a read does (the port charged a clock more until 2026-12-02, as
  jtcps1 does: a board doesn't).

  Where it's from: the fetches, lines and counts are Loic Petit's, from the die-traced CPS-A
  ([cps2-reverse](https://gitlab.com/loic.petit/cps2-reverse), CC-BY 4.0: `DLs/DL-0311`, its `doc/` and the scroll
  counter's schematic). The 6 clocks are the one number fitted to the CPS-1 board's, and the 7 to the CPS-2 board's: a CPS-2's
  68000 and video run from one crystal, so where in the 68000's 5-clock bus cycle the request lands repeats, and 7 is the
  mean (loops that read data lose about a clock less a line than loops that only fetch: 0.1% of a frame). That they are half a microsecond on a 10 MHz
  board too (5 clocks) is an assumption: nobody has published a 10 MHz board's numbers.

- **The QSound board** of a CPS-1 (Cadillacs and Dinosaurs, The Punisher; `M68K::SoundBusWait`). Two things answer the
  68000 there, at F00000-FEFFFF:
  - **The memory its Z80 shares** (F18000, F1E000, and the sound ROM at F00000). The 68000 asks the Z80 for its bus, gets
    it when the Z80's machine cycle ends, and gives it back after the access. So the wait depends on where the Z80 is in
    what it's doing: 5 to 9 clocks on average, by how far apart the accesses are. The Z80 waits a clock at every opcode
    fetch (`Z80::opcodeWait`; its translated code the same).
  - **The players' controls and the settings memory** (F1C000): the access ends at an edge of 4 MHz, 3 clocks late when
    one follows another.

  The port does not ask its Z80 where it is (the two run a line at a time, and with the sound program as ordinary code
  there is none). It keeps the place in the sound program's idle loop, 44 clocks of 8 MHz round, as if the Z80 were always
  there. While it works on the music (about two thirds of the time in a Cadillacs fight) its machine cycles are others of the same
  3 to 5 clocks, and one access can be a few clocks off. The time the 68000 takes from the Z80 is not taken from the port's.

  Where it's from: the board's numbers for ten loops, the loop from the sound program itself, the opcode fetch's wait from Coin-Op
  Collection's finding (and from the fit: without it nothing comes nearer than 1.5% on average over the eight reads of
  the shared memory; with the idle loop the program has before the game greets it, 1.1%; with both as they are, 0.3%). How
  long the request, the answer and the Z80's return take is fitted.
- **A CPS-2's QSound** (`M68K::SoundBusWait`): the same as the CPS-1's QSound board above, at 618000-619FFF. Every
  access to the memory the Z80 shares asks for the Z80's bus (the A-board's PAL BGSA1), and gets it as the Z80's
  machine cycle ends. The Z80 has its own 8 MHz crystal and the same idle loop (Super Turbo's at 00E6) with a clock's wait
  at each opcode fetch; only the answer is fitted (3.75 clocks of 16 MHz, against 2.5 of 12 MHz). 2.0.0 had no wait
  there at all: a loop of reads of it ran 90% faster than on the board.
- **A CPS-2's object RAM** (`M68K::ObjectWait`). It answers at once, but for the sprite chip (DL-1525) reading the list it
  shows: from the start of vertical blanking, an entry every 18.5 microseconds (296 clocks) to the list's end, each
  holding the RAM for about 33 clocks; a 68000 access that comes while one holds it waits for it to end. A list that
  never ends holds it up the whole frame (a loop of reads 9% slower than with an empty one); a game's list of 100 to 300
  objects for 2 to 6 milliseconds after the vertical blank. The rate and the hold are Coin-Op Collection's figures,
  measured on a board; with nothing fitted, a full list's loop comes out 0.17% from the board's.
- **A CPS-1's raster counters.** The CPS-B-21 has three nine-bit counters a program can read, at 80014E (along the line, at
  8 MHz), 800150 and 800152 (lines), each counting down from what was written to it, 1FF at first. What is written is
  taken as the line starts, and the lines' as the CPS-A's frame signal comes: 20 lines before the picture, line 258. On a CPS-1
  they interrupt nothing. Only Champion Edition's and Hyper Fighting's chip has them there: the chips before it
  have none (World Warrior, Final Fight, Ghouls'n Ghosts), and the QSound boards' keys put all three at 3E. No game
  here reads them; a test ROM does. From simulating Coin-Op Collection's netlist of the chip
  ([DL-0921](https://github.com/Coin-OpCollection/Development-Modules/tree/develop/asic/capcom_dl0921), CC BY-NC 4.0), made from its
  die; no code of it is here.

What the port's own code does in place of the game's (the readable rewrites, `runtime/lift.h`) takes the time its
original takes without the board's waits; and a rewrite that calls into the game's code runs it to the end at once.
So with the board's timing the game's own code runs in place of the rewrites, unless the game's sources need them
for something the port adds (`Game::rewritesNeeded`: training mode, the sources' own modes, widescreen, the cheats
that work inside a rewrite). There the timing is close, not exact. The port's own code takes none of the board's
waits: a hook only looks at the game (it reads memory without the 68000), and a rewrite charges what it says
(`runtime/recomp.cpp`, `RunHook`).

## How it was found and checked

The reference is [jtcps2](https://github.com/jotego/jtcores) (jotego's CPS-2 core for MiSTer and other FPGA
systems, GPL-3.0-or-later), simulated with Verilator: a model of the board's chips clock by clock, its acknowledge
from Loic Petit's study of the DL-1827 ([petitl.fr/cps2](https://petitl.fr/cps2/DL-1827.pdf)) and its DMA matched by
jotego to measurements of a board. No code of it is in this repository; the rules above are what it does. The
simulation was made to log, at the start of every vertical blank, the 68000's work RAM and how many of the frame's
clocks went to the DMA and to the acknowledge, and was played the same input as the port (Street Fighter Alpha 2:
coins, Start, the character select and a whole fight against the CPU, to the knockout and after: 5,671 frames).

- **Without the board's timing**, the port's 68000 does about 1.35 times the board's work in a frame: the board's
  memory test, CPU-bound, takes 14 frames a step on the reference and 10 or 11 on the port, and the two part ways in
  the attract mode's introduction of the fighters, the busiest scene the run reaches.
- **With it**, work RAM is the same as the reference's at every one of the 5,671 frames but 32 (5,639 the same): a
  few in the board's
  first frames and single frames in the fight where the stack area or a routine's place to keep registers is caught
  at a different point of its work as the vertical blank begins (the game's state is the same). The DMA comes to the
  reference's within 0.3% a frame (33,554 clocks against 33,650).

The run found more on the way, now part of the rules: the refetch after a taken short branch and the interrupt's
waits (the settings memory's routine, all short loops, was 10% fast without them); a rewrite that runs game code to
the end at once (it put two frames of work into one at a knockout); and the settings memory's shortcut
(`runtime/board.h`), timed without the board's waits, which the game's own routine now replaces. And
`make check-blocks` with the board's timing on (every game's ladder movie, 6,000 frames: 33 to 38 million blocks)
found the interpreter's other ways of running an instruction counting the refetch differently, and hooks charged for
the memory they read: both fixed. With different timing a game can also reach code its exploration never did (Super
Puzzle Fighter II Turbo jumped into what the translator had taken for data): the interpreter runs it, and
`--record-entries` adds it for the next translation.

## What it does not do

- **Within a frame** the comparison is of the state at each vertical blank; the 68000 can be a few instructions
  further on or behind within a frame (the cases above). A difference that lands right at a frame's end can move a
  frame.
- **The settings memory** answers at once in the port, as it does in jtcps2. A real 93C46 is busy for a few
  milliseconds after a write, by an amount that differs from chip to chip, so a board's own timing differs a little
  there (the game writes it at a coin, at the end of a game and in the test menu).
- **The sound side**: the Z80 and the QSound are the port's as always. jtcps2 cannot run its QSound without the
  chip's own program (not part of a ROM set), so for the comparison its QSound said it was always ready; the port's
  kept its own timing (the game sees the sound side only in how soon the Z80 takes its requests).
- Street Fighter Alpha 2 was compared with jtcps2 and Hyper Fighting with jtcps1 and a board; the other games have the same
  boards and chips, and the same rules. The CPS-1 with QSound (Cadillacs and Dinosaurs, The Punisher) was
  compared with a board's numbers, and not with jtcps15.
- **One chip, one set of rules.** A CPS-2 has the same CPS-A, and since 2026-12-07 its DMA follows the chip's rules
  above, as a CPS-2 board's numbers show; the comparison with jtcps2 described here was of the rules before.

## How close it is

What this was compared with, what that shows, and the path to arcade perfect: [ARCADE_ACCURACY.md](ARCADE_ACCURACY.md).

## Against a board

`make check-cps1-bus` runs a board's published test loops on the port's CPS-1 and fails if one is more than 0.1% from the
board's; `make check-cps2-bus` a CPS-2 board's, 0.2% (0.5% for the QSound's eight). No game data; CI runs both. The
numbers: [ARCADE_ACCURACY.md](ARCADE_ACCURACY.md), "The CPS-2 against a real board" and "The CPS-1 against a real board".

## Logs

`CPS2RECOMP_BUS_LOG=FILE` writes, for each frame, the acknowledge waits and the DMA's clocks the port counted.
