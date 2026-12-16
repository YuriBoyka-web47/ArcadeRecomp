# How close the arcade timing is to the board

The port's **arcade timing** (**Slowdown → Arcade perfect**, `slowdown=0`; the rules are in [TIMING.md](TIMING.md)) takes from the
68000 the clocks a CPS-2 board takes, so the games slow down where and as much as the board does. This page says
what it was compared with, what that comparison shows and leaves open, and what is still to do before the port can
be called arcade perfect. The work still to do is tracked in [#52](https://github.com/tmcleroy/cps2recomp/issues/52).

## What "arcade perfect" would mean here

For the same input from power-on, the port and a board would show:

1. the same game state at every frame: the 68000's work RAM, and the video and object RAM it writes;
2. the same picture at every frame, slowdown included;
3. the same sound, at the same moments;
4. the same frame rate and the same input-to-picture delay.

This needs to hold for every game the port carries, and with the port's own additions switched on where they claim
to keep the board's timing.

## The comparison that was done

**The reference.** [jtcps2](https://github.com/jotego/jtcores) (jotego's CPS-2 core for MiSTer), simulated
clock by clock with Verilator. Its 68000 wait states follow Loic Petit's study of the DL-1827
([petitl.fr/cps2](https://petitl.fr/cps2/DL-1827.pdf)), and jotego matched its video DMA to measurements of a real
board. It is a model of the board, not the board.

**The harness.** This is kept outside the repository, in a local checkout of jtcores at `bfced64` with four
small changes:

- `jtframe/verilator/test.cpp` dumps the 68000's 64 KB of work RAM at the start of every vertical blank, and logs
  that frame's DMA and wait clocks. `sdram.h` gets the `peek` this needs.
- `jtframe_68kdtack_cen.v`: the wait counter's width goes from 6 bits to 16. It overflowed during a long SDRAM hold
  in the simulation, which is something a board never does.
- `jtcps15_sound.v` (`DSP_ALWAYS_READY`): the QSound DSP always reports ready. The simulation can't run the DSP
  without the chip's own internal program, which isn't in any ROM set, and the sound program would otherwise wait
  for it forever.

The port was run on the same input script with the then-current `--features arcade_timing` (now `--features slowdown=0`), dumping its work RAM at the same point
of every frame. A small script (`track.py`) pairs each reference frame with an identical frame of the port's.
Pairs have to sit within 30 frames of the previous match. The stack area (`FF7C00-FF7FFF`) and two bytes
(`FF043C`, `FFDF63`) are left out of the comparison. `diffat.py` lists the bytes that differ at a given frame.

**The run.** Street Fighter Alpha 2 (`sfa2u`), 5,671 frames from power-on: the board's tests, the attract mode, two
real coins (no free play), Start, character select, a whole fight against the CPU to the knockout, and after.

### What it showed

| | Reference frames matched | First lasting divergence |
|---|---|---|
| Arcade timing off | 904 of 5,671 | frame 913 (attract mode, the fighters' introduction) |
| Arcade timing on | **5,639 of 5,671** | none |

- **Off:** the port's 68000 gets through about 1.35 times the board's work in a frame. The board's memory test
  takes 14 frames a step on the reference and 10 or 11 on the port.
- **On:**
  - From frame 80 to the end, the port's state follows the reference at a fixed offset of 11 frames (the port reaches each
    state 11 frames sooner), and it never drifts. The offset builds up during the boot sequence (frames 70 to 80), and its cause was not looked into.
  - The 32 frames that don't match are isolated frames: eight during boot, and 24 during the fight. In
    each one, a routine's saved registers or the stack area was caught at a slightly different point when the
    vertical blank began. The next frame matches again.
  - The DMA per frame comes within 0.3% of the reference's (33,554 clocks against 33,650).
  - With the DMA's scheduler counted (a step at each of its tasks' places, found on the CPS-1, below; 2026-11-20), the
    DMA comes within 0.16% (33,680 clocks against 33,735 over the run), and the work RAM is the reference's at 5,634
    of the 5,671 frames: five more single frames in the fight, the same fixed offset, no drift. The input for this
    run is the `versus` movie with real coins at 903 and 953 and a blank settings memory (all FF), as the
    reference's.

The run also turned up several bugs, which are now fixed and part of the rules:

- the 68000's refetch after a taken short branch;
- the wait clocks of an interrupt;
- a readable rewrite that ran two frames of game work in one at a knockout;
- the settings-memory shortcut, which was timed without the board's waits.

### What it does not show

- **Only SFA2.** Vampire Savior, Super Puzzle Fighter II Turbo, Alien vs. Predator and the Vampire Savior variants
  (`vsav2`, `vhunt2`, `vsav_definitive`) were never compared and passed. They use the same board and get the same
  rules.
  - A first Vampire Savior run (`vsavj`, 6,000 frames, coins at 1,100 and 1,150) was made after the merge. It
    follows the reference at the same fixed 11-frame offset up to reference frame 1,958. It then diverges for good:
    one byte differs at 1,965 (`FF0861`), eight at 1,970, and 139 by 2,100. That is shortly after the coins, in
    the menus or the start of the fight. The cause hasn't been found, and the run itself hasn't been checked for an
    input mismatch.
- **Only work RAM, only at frame boundaries.** Pictures, video RAM, object RAM and the 68000's position inside a
  frame weren't compared. A raster effect or a mid-frame write can be early or late within the frame and still
  leave the same work RAM at the vertical blank.
- **No sound.** The reference's QSound was stubbed to always ready, so the Z80, the QSound and the timing of the
  68000-to-Z80 handshake are the port's own and were never checked. Only the port's previous behaviour was checked.
- **No real board.** Everything was compared with jtcps2. Where jtcps2 differs from a board, so may the port. (Since
  then a board has been measured: "The CPS-2 against a real board" below. The port follows the board now, so this
  comparison is of the rules before.)
  - One known case: the 93C46 settings memory, which both answer at once. A real chip is busy for a few
    milliseconds after a write, by an amount that varies from chip to chip.
- **Not with the port's additions.** Training mode, widescreen, the sources' own modes, and cheats that work
  inside a rewrite keep the readable rewrites, and those don't take the board's waits. The timing there is close,
  not exact.
- **Partly reproducible from this repository.** The comparison (`tools/reference/compare.py`) and the port's side
  (`--ram-log`, `--cpu-clock`) are here, and the harness's changes are described below ([Repeating
  it](#repeating-it)); the harness itself, a jtcores checkout with those changes, is not.

## The CPS-2 against a real board

On 5 December 2026 Coin-Op Collection [published](https://www.patreon.com/atrac17/posts/coin-op-present-177219265) the same
kind of test on a CPS-2 board (a 93646A-7 A-board and a 93646B-6 B-board, Super Street Fighter II X Japan 940311): 20 loops
of their Bus Test, 29 of their Shared RAM Test (the object RAM and the QSound's shared memory), a DMA test and their
Stage Speed Test, run on the board, on emulators and cores, and on CPS-2 Recomp 2.0.0. 2.0.0 was 7.7% from the board
on average on the bus, every loop between 2% and 90% fast: its DMA was jtcps2's, which leaves out the objects' fetch,
and it had no wait at all for the QSound's memory or for the sprite chip's hold on the object RAM.

**What was done here**, as for the CPS-1: `tools/check_cps2_bus.cpp` remakes the loops from the numbers (MAME's column,
no waits and no DMA, comes out at whole clocks for each with the CPS-1 test's loops and a 4,056-clock handler). Run on
2.0.0's timing it gives what was published for 2.0.0 within 0.08 points on every loop. Then:

- the CPS-A's DMA follows the chip's own rules, the CPS-1's (the same chip): the objects fetched on every line, scroll 3
  every 32 lines, and the bus's handover, 7 clocks a line here, the one number fitted;
- the QSound's shared memory waits for the Z80's bus as the CPS-1's QSound board does (only the answer fitted);
- the object RAM waits for the sprite chip's reads of its list: an entry every 18.5 microseconds, 33 clocks each, as
  they measured it. Their probes read with a list of their test's own whose length isn't published: 690 entries is
  what the board's numbers give; with an empty list and a full one (both published) nothing is fitted.

The rules: [TIMING.md](TIMING.md). Not done: the DMA Test (how many times round a loop between the CPS-A's bus grants;
2.0.0's count was 6.4% low, a three-frame cycle where the board repeats five), whose loop isn't known; their eight
"VB" probes (the game's copy of its object list in vertical blanking), whose copy isn't known.

### The bus, before and after

Times round the loop a frame, all 20 probes of the Bus Test:

| Probe | Board | Port | Port against the board | v2.0.0, as published |
| --- | ---: | ---: | ---: | ---: |
| NOP ROM | 2522.30 | 2522.57 | +0.01% | +2.69% |
| NOP SEQ 16K | 5.97 | 5.97 | +0.00% | +2.63% |
| JUMP MISS | 9784.90 | 9787.56 | +0.03% | +2.70% |
| ROM READ | 1383.64 | 1382.42 | -0.09% | +2.58% |
| ROM WALK 64K | 1194.00 | 1193.61 | -0.03% | +2.64% |
| WRAM READ | 1383.64 | 1382.42 | -0.09% | +2.58% |
| WRAM WRITE | 1383.64 | 1382.42 | -0.09% | +2.58% |
| GFX READ | 1383.64 | 1382.42 | -0.09% | +2.58% |
| GFX WRITE | 1383.64 | 1382.42 | -0.09% | +2.58% |
| OBJ READ | 1413.67 | 1414.00 | +0.02% | +10.38% |
| OBJ WRITE | 1413.67 | 1414.00 | +0.02% | +10.38% |
| IO READ | 1383.64 | 1382.42 | -0.09% | +2.58% |
| CPSB READ | 1383.64 | 1382.42 | -0.09% | +2.58% |
| QSOUND READ | 822.40 | 823.73 | +0.16% | +89.75% |
| RASTER IRQ | 2520.30 | 2520.38 | +0.00% | +2.69% |
| NOP VC0E | 2453.50 | 2453.54 | +0.00% | +2.27% |
| NOP VC0F | 2442.50 | 2444.19 | +0.07% | +2.14% |
| PAL DMA | 2396.20 | 2396.54 | +0.01% | +2.79% |
| OBJ DMA | 2522.06 | 2522.57 | +0.02% | +2.69% |
| GFX RD VC0F | 1339.40 | 1339.47 | +0.01% | +2.08% |

### The Shared RAM Test

The object RAM, read with 0 to 7 nops after each read (OBJ RD +n), and with an empty list and a full one:

| Probe | Board | Port | Port against the board | v2.0.0, as published |
| --- | ---: | ---: | ---: | ---: |
| NOP ROM | 2522.30 | 2522.57 | +0.01% | +2.69% |
| WRAM READ | 1383.63 | 1382.42 | -0.09% | +2.59% |
| OBJ RD +0 | 1413.66 | 1414.00 | +0.02% | +10.38% |
| OBJ RD +1 | 947.00 | 947.00 | +0.00% | +10.08% |
| OBJ RD +2 | 706.47 | 706.50 | +0.00% | +10.79% |
| OBJ RD +3 | 579.00 | 579.14 | +0.02% | +8.21% |
| OBJ RD +4 | 491.00 | 490.75 | -0.05% | +6.38% |
| OBJ RD +5 | 418.00 | 417.50 | -0.12% | +7.14% |
| OBJ RD +6 | 369.00 | 369.67 | +0.18% | +6.22% |
| OBJ RD +7 | 320.00 | 320.00 | +0.00% | +8.89% |
| OBJ EMPTY | 1520.83 | 1519.81 | -0.07% | +2.61% |
| OBJ FULL | 1382.00 | 1379.67 | -0.17% | +12.91% |

The QSound's shared memory, the same way:

| Probe | Board | Port | Port against the board | v2.0.0, as published |
| --- | ---: | ---: | ---: | ---: |
| QS RD +0 | 822.52 | 823.73 | +0.15% | +89.72% |
| QS RD +1 | 612.96 | 611.23 | -0.28% | +70.07% |
| QS RD +2 | 528.81 | 529.02 | +0.04% | +48.01% |
| QS RD +3 | 458.42 | 460.42 | +0.44% | +36.67% |
| QS RD +4 | 379.98 | 379.99 | +0.00% | +37.46% |
| QS RD +5 | 332.64 | 332.23 | -0.12% | +34.63% |
| QS RD +6 | 290.95 | 289.91 | -0.36% | +34.71% |
| QS RD +7 | 277.73 | 277.50 | -0.08% | +25.47% |

| | 2.0.0, as published | Now |
| --- | ---: | ---: |
| Bus Test, average distance from the board | 7.7% | **0.050%** |
| Shared RAM Test, the object RAM | 2.6% to 12.9% | **within 0.2%** |
| Shared RAM Test, the QSound | 25% to 90% | **within 0.5%** |
| Within 1% | 0 of 40 | **40 of 40** |

`make check-cps2-bus` repeats it (no game data) and fails past 0.2% (0.5% for the QSound's eight);
`tools/check_cps2_bus.sh --table` prints the tables.

### Super Turbo's speed on each stage

Their Stage Speed Test plays the game's own fight, Ryu against Ken, both holding up, on each of the 16 stages, and counts the
game's idle passes at Turbo 2: each 112 of them (and about two) make a turbo frame, an extra game frame before the next
vertical blank, so they are the game's speed. 2.0.0 gave the game 4.7% more than the board on average, so it played
faster on every stage. `tools/reference/stage_speed_ssf2t.py` plays the same fight on the game as it is and counts the
turbo frames (FF801D, the game's frames). That is not their fight to the frame (their test ROM's own work, where their
600 frames start, the random number), and it puts 2.0.0's timing 9.8% fast where they measured 4.7%; so the measure here
is the change from 2.0.0's timing in the same fights (`--baseline`, a build of main before this), applied to what they
measured of 2.0.0. Four random numbers a stage:

| Stage | Board | Port | Port against the board | Change from 2.0.0's timing | So against the board | v2.0.0, as published |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ryu | 25.71 | 26.12 | +1.61% | -11.72% | -6.82% | +5.54% |
| E. Honda | 28.97 | 30.49 | +5.26% | -3.60% | +1.39% | +5.18% |
| Blanka | 27.82 | 29.50 | +6.03% | -5.62% | +0.10% | +6.07% |
| Guile | 31.25 | 32.49 | +3.97% | -3.66% | +0.71% | +4.54% |
| Ken | 27.00 | 29.02 | +7.49% | -5.12% | -0.68% | +4.69% |
| Chun-Li | 31.41 | 31.97 | +1.77% | -3.99% | -0.24% | +3.92% |
| Zangief | 36.17 | 36.58 | +1.12% | -5.06% | -1.93% | +3.29% |
| Dhalsim | 36.31 | 37.38 | +2.95% | -4.02% | -0.20% | +3.98% |
| M. Bison | 35.63 | 36.29 | +1.85% | -7.51% | -4.01% | +3.77% |
| Sagat | 35.53 | 36.67 | +3.21% | -3.98% | -1.04% | +3.06% |
| Balrog | 26.76 | 27.31 | +2.06% | -9.16% | -3.40% | +6.34% |
| Vega | 35.03 | 37.48 | +6.99% | -1.50% | +3.05% | +4.62% |
| Cammy | 30.88 | 32.63 | +5.68% | -1.86% | +3.85% | +5.81% |
| T. Hawk | 27.06 | 28.55 | +5.50% | -4.30% | +0.92% | +5.46% |
| Fei Long | 29.37 | 31.73 | +8.04% | -2.34% | +2.64% | +5.10% |
| Dee Jay | 27.26 | 28.64 | +5.07% | -6.37% | -1.89% | +4.78% |

| | 2.0.0, as published | Now |
| --- | ---: | ---: |
| On average | +4.76% | **-0.47%** |
| Average distance from the board | 4.76% | **2.06%** |

The game now gives up about 4.9% of its turbo frames, and lands on the board's speed on average. Stage by stage it is
within about 2% on most, up to 7% on Ryu's: one stage's 600 frames hold 150 to 200 turbo frames, and a few frames' shift
in where a fight's moments fall moves one by a percent or two, so this method can't say more stage by stage. Their
Turbo-off count is of a loop of their test ROM's own and isn't repeated here.

## The CPS-1 against a real board

On 2 December 2026 Coin-Op Collection [published](https://www.patreon.com/atrac17/posts/coin-op-update-176878556) what test
programs of theirs measured on real CPS-1 boards (a 12 MHz 89626A-4 DASH board, and a Cadillacs and Dinosaurs board), and
on emulators and cores, CPS-2 Recomp 2.0.0 among them. It is the first board's timing this port could be held to: until
then the reference was jtcps1, a model.

**What was done here.** Their programs weren't out yet, so `tools/check_cps1_bus.cpp` remakes the loops from the numbers: 16 of
an instruction, a count and a branch, over and over, and how many times round in a frame, with the video chip's layers on
and off. Before anything was changed, the remade test was run on the port's timing as it was in 2.0.0 (and 2.1.0): it gave
the percentages published for 2.0.0 within 0.03 points on every probe (0.075 on NOP SEQ 16K, whose 4.42 times round is given to two places). So the test is the same test, and "before" below
is both theirs and ours.

### The bus, before and after

Times round the loop a frame (more: the 68000 gets more done), all 37 probes published:

| Probe | Board | 2.0.0, as published | Before, measured here | After | After, against the board |
| --- | ---: | ---: | ---: | ---: | ---: |
| NOP ROM | 1866.56 | +2.80% | +2.81% | 1866.56 | **+0.00%** |
| ROM READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| WRAM READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| WRAM WRITE | 1023.00 | -5.73% | -5.73% | 1022.92 | **-0.01%** |
| WRAM READ.L | 704.81 | +2.75% | +2.76% | 704.50 | **-0.04%** |
| WRAM WRITE.L | 704.81 | -8.63% | -8.62% | 704.50 | **-0.04%** |
| GFX READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| GFX WRITE | 1023.00 | -5.73% | -5.73% | 1022.92 | **-0.01%** |
| CPSA WRITE | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| CPSB READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| CPSB WRITE | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| IO READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| NOP VC0E | 1814.85 | +2.39% | +2.40% | 1814.78 | **-0.00%** |
| NOP VC0F | 1806.68 | +2.13% | +2.14% | 1807.76 | **+0.06%** |
| PAL DMA | 1771.91 | +2.91% | +2.93% | 1772.10 | **+0.01%** |
| OBJ DMA | 1866.34 | +0.69% | +0.71% | 1866.56 | **+0.01%** |
| GFX RD VC0F | 991.05 | +2.03% | +2.04% | 990.70 | **-0.04%** |
| GFX RD VC03 | 1019.49 | +2.44% | +2.45% | 1019.07 | **-0.04%** |
| GFX RD VC06 | 998.53 | +2.81% | +2.81% | 998.51 | **-0.00%** |
| GFX RD VC0A | 1019.02 | +2.38% | +2.38% | 1018.95 | **-0.01%** |
| GFX RD VC0E | 994.56 | +2.39% | +2.40% | 994.54 | **-0.00%** |
| NOP VC03 | 1858.41 | +2.54% | +2.55% | 1859.54 | **+0.06%** |
| NOP VC06 | 1822.23 | +2.80% | +2.80% | 1822.02 | **-0.01%** |
| NOP VC0A | 1859.38 | +2.38% | +2.39% | 1859.32 | **-0.00%** |
| NOP SEQ 16K | 4.42 | +2.79% | +2.71% | 4.42 | **+0.00%** |
| JUMP MISS | 7237.85 | +2.86% | +2.87% | 7242.24 | **+0.06%** |
| NOP WRAM | 1866.56 | +2.80% | +2.81% | 1866.56 | **+0.00%** |
| ROM WALK 64K | 882.89 | +2.83% | +2.84% | 883.20 | **+0.04%** |
| LATCH WRITE | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| LATCH2 WRITE | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| NOP VC3F | 1806.68 | +2.13% | +2.14% | 1807.76 | **+0.06%** |
| RASTER IRQ | 1866.28 | +2.79% | +2.82% | 1866.56 | **+0.02%** |
| RASTER READ | 1023.00 | +2.79% | +2.80% | 1022.92 | **-0.01%** |
| MULT | 834.32 | +2.80% | +2.81% | 834.36 | **+0.00%** |
| MULT WRITES | 834.31 | +2.80% | +2.81% | 834.36 | **+0.01%** |
| MULT READS | 834.32 | +2.80% | +2.81% | 834.36 | **+0.00%** |
| MULT FETCHES | 834.31 | +2.80% | +2.81% | 834.36 | **+0.01%** |

| | Before | After |
| --- | ---: | ---: |
| Average distance from the board | 2.947% (2.94% as published) | **0.017%** |
| The worst probe | 8.619% | **0.061%** |
| Within 1% | 1 of 37 | **37 of 37** |
| Within 0.1% | 0 of 37 | **37 of 37** |

What was wrong: a clock too many on every write to work RAM and video RAM, the object fetch charged only for the 256
lines after the game set its base (and 4 words, not 5), scroll 3 fetched twice as often as it is, and the
handover of the bus a clock where it is about six. The rules now: [TIMING.md](TIMING.md), "The video DMA".

`make check-cps1-bus` repeats it (no game data, about 20 seconds) and fails past 0.1%; `tools/check_cps1_bus.sh --table`
prints the table.

### Cadillacs and Dinosaurs' board, before and after

They ran the same kind of test on a Cadillacs and Dinosaurs board, the CPS-1 with QSound: 24 of the loops above, and ten on its
QSound board. "Before" is main on 2026-12-02, with the rules above already in.

**The 24 A-board loops** were a prediction: nothing was fitted to this board. They come out 0.019% from it on average and
0.061% at worst.

**The QSound board's ten**, the memory its Z80 shares (with 0 to 7 nops after each read, and written) and the players' controls:

| Probe | Board | 2.0.0, as published | Before | After | After, against the board |
| --- | ---: | ---: | ---: | ---: | ---: |
| QSOUND READ | 629.11 | +83.75% | +78.76% | 629.06 | **-0.01%** |
| QS RD +1 | 516.80 | +49.43% | +45.37% | 516.35 | **-0.09%** |
| QS RD +2 | 443.60 | +30.71% | +27.15% | 445.04 | **+0.32%** |
| QS RD +3 | 341.78 | +35.80% | +32.11% | 340.10 | **-0.49%** |
| QS RD +4 | 287.18 | +34.74% | +31.08% | 284.30 | **-1.00%** |
| QS RD +5 | 270.41 | +22.69% | +19.35% | 271.31 | **+0.33%** |
| QS RD +6 | 241.10 | +20.43% | +17.16% | 241.71 | **+0.25%** |
| QS RD +7 | 215.74 | +19.66% | +16.40% | 215.15 | **-0.27%** |
| QSOUND WRITE | 629.09 | +83.76% | +78.76% | 629.06 | **-0.00%** |
| D-BOARD READ | 874.70 | +32.16% | +28.57% | 874.67 | **-0.00%** |

| | Before | After |
| --- | ---: | ---: |
| Average distance from the board | 37.47% | **0.28%** |
| The worst probe | 78.76% | **1.00%** |

These are a fit, unlike the 24: three delays, to these ten numbers (the model and what it rests on: [TIMING.md](TIMING.md), "The QSound board"). It takes
the Z80 to be in its idle loop, as the numbers say it was in their test; while the sound program is busy, one access can be a few clocks off.

**What it does to the game: next to nothing.** The ten loops do nothing but use this board. Cadillacs and Dinosaurs uses it 9.9 times
a frame (9,000 frames, its attract mode and play with made-up controls), and the waits come to 34 of a frame's 201,216 clocks:
0.017%.

### Hyper Fighting's speed on each stage, before and after

Hyper Fighting does an extra tick of the game for every 117 times its frame task comes round in spare time (with no
extra tick otherwise, so a frame with more to draw makes a slower game). They counted the times round a frame, over 600
frames from 60 frames into a fight (Ryu against Ken, both holding up) on each stage.
`tools/reference/stage_speed.py` plays that fight on the game itself.

**The allowance.** Their test ROM runs code of its own each frame (its counters on the screen), which the game as it is
doesn't. What it takes is not published. It was fitted once, on the timing **before** the change, to their published
2.0.0 numbers: 13,000 clocks a frame, which gives the times round of those within 0.8% a stage on average (3.7% at worst, Chun-Li's). The same
13,000 were then used after the change, so the last column is a prediction and not a fit. (Without the allowance the port
does about 13% more rounds than the board's test ROM: the test ROM's own code, not the port's speed.)

| Stage | Board | 2.0.0, as published | Before | Against the board | After | Against the board |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ryu | 28.39 | -3.10% | 27.22 | -4.12% | 27.96 | **-1.51%** |
| E. Honda | 26.50 | -3.36% | 25.61 | -3.34% | 26.40 | **-0.39%** |
| Blanka | 26.57 | -3.76% | 25.60 | -3.67% | 26.43 | **-0.54%** |
| Guile | 29.07 | -2.24% | 28.51 | -1.94% | 29.15 | **+0.27%** |
| Ken | 26.34 | -2.70% | 25.69 | -2.46% | 26.29 | **-0.19%** |
| Chun-Li | 27.53 | -3.01% | 27.69 | +0.59% | 28.52 | **+3.58%** |
| Zangief | 31.77 | -2.61% | 31.13 | -2.00% | 31.77 | **+0.00%** |
| Dhalsim | 32.08 | -2.52% | 31.45 | -1.96% | 32.00 | **-0.24%** |
| M. Bison | 31.81 | -3.27% | 30.81 | -3.13% | 31.56 | **-0.78%** |
| Sagat | 31.50 | -2.83% | 30.91 | -1.86% | 31.55 | **+0.17%** |
| Balrog | 27.03 | -3.44% | 26.29 | -2.73% | 27.08 | **+0.18%** |
| Vega | 31.02 | -2.80% | 30.40 | -2.01% | 31.06 | **+0.13%** |

| | Before | After |
| --- | ---: | ---: |
| Times round, average distance from the board | 2.48% | **0.67%** |
| ... the worst stage | 4.12% (Ryu's) | **3.58%** (Chun-Li's) |
| ... stages within 1% | 1 of 12 | **10 of 12** |
| The game's speed, average | -0.47% | **+0.01%** |
| ... the worst stage | 0.80% (Ryu's) | **0.68%** (Chun-Li's) |

(The game's speed: 1 + times round / 117 ticks a frame. Each stage from 8 random numbers, the mean.)

How good this test is: on the old timing it gives their own 2.0.0 numbers 0.12% of game speed too fast on average, so it
can't tell the new average from the board's, nor one a tenth of a percent off it. The random number their runs start from
isn't published, and with it what moves in a stage's background. On Chun-Li's that is worth 6% from one run to another
(27.45 to 29.22 times round, the board's 27.53 among them); the other stages move by 1.5% at most.

To repeat it: `make GAME=sf2hf NO_APP=1 port`, then `tools/reference/stage_speed.py --spend 13000 --seeds 8`.

### What this does not show

- It is one board's numbers, from a published chart, by loops remade here: what a loop and the test's own work each frame
  cost was solved from the published results of an emulator without waits and of jtcps1, and the bus handover (6 clocks) from the board's. When the test ROMs are out, they should be run on
  the port as they are.
- **The stage test's calibration** (3,450.89 times round on the board, 2.0.0 -9.57%) is not remade here. It is the test ROM's own
  code alone, and its numbers fit more than one loop. The bus probes' numbers fit one.
- **Some loops are the same time, not the same code.** The MULT probes and ROM WALK 64K have the clocks and accesses the published
  numbers give, but how theirs spend them is partly a guess, and NOP SEQ 16K's 4.42 is too coarse to say more than 0.1%.
- **A 10 MHz board** (World Warrior, Final Fight, Ghouls'n Ghosts) is not measured by anyone: the rules
  are in time and are carried over.
- **The CPS-B's raster counters** are checked against the chip's netlist, simulated with made-up line and frame signals, and not a board.
- **The comparisons with jtcps1 below** were made with the rules before this, which were jtcps1's. Where the two differ the
  port now follows the board, so it is further from jtcps1 than those numbers say. They have not been measured again.

## The CPS-1: Hyper Fighting against jtcps1

(Measured with the CPS-1's rules before 2026-12-02: see above.)

**The reference.** jtcps1 (jotego's CPS-1 core, the same jtcores checkout), simulated with Verilator. Its DMA is the
same engine as jtcps2's with the object table's copy on (`jtcps1_dma.v`), and its 68000 waits a clock on every bus
access to the ROM, work RAM and video RAM, as the board's PAL does. This jtcps1 clocks the 68000 at 10 MHz for every
game, where Hyper Fighting's board has 12 MHz (MAME: "verified on pcb"), so the port was run at 10 MHz for the
comparison (a test build only) and plays at 12 MHz. The rules are in time, per access and per word, so they carry
to 12 MHz unchanged.

**The harness.** As for CPS-2, with three more changes: the work RAM dump reads a CPS-1's place in the SDRAM (words
from 0x300000, in order), a bus log for the CPS-1 (the 68000's clocks and the DMA's each frame), and `RAWFRAMES=1`
writing each frame's picture as it is (the stock dump converts in a forked process from one shared file and loses
or mixes frames under load).

**The runs.** Hyper Fighting (`sf2hf`), with the board's DIP switches (FF FC 9F): from power-on with no input (the
board's tests, the warning, the title, the attract mode's demo fight), 4,203 frames; and from power-on with the
`versus` movie and two real coins (the select screen and a two-player fight), 2,606 frames.

| | Board timing (now the default) | Every clock (before) |
|---|---|---|
| DMA a frame (median, at 10 MHz) | 23,754 clocks against 23,767 | none counted |
| Ahead of the core after the boot tests (frame 154) | 14 frames | 48 frames |
| Ahead of the core at the demo fight's start | 17 frames (3 more over 2,826 frames: 0.1%) | 106 frames (58 more: 2.1%) |
| Player fight: frames a round-clock second (core: 34.96) | **34.90** | 30.89 (11.6% fast) |

- In a fight, Hyper Fighting's turbo speed fits in more of the game's work wherever a frame has time to spare, so
  the speed of the game itself follows the CPU's time: with every clock it ran 11.6% fast, with the board's
  timing within 0.2% of the core.
- After the boot tests the game state is the core's, frame for frame, at a fixed offset, until a frame where the
  core slows down and the port doesn't (frame 986, the title's start; three such frames before the demo fight).
  Two bytes flip with where the frame's end catches a routine (`FF0380`, `FF084F`, as `FF043C` and `FFDF63` on
  SFA2) and the stack (`FFFE00`-) are left out.
- A fight with inputs can't be compared press for press: a random number the game advances while it waits for the
  next frame (`FF02BE`) comes out one apart at the second player's Start, and the fights go their own ways from
  there. Its speed can be, as above.

### The evidence

The same input to the same frame, the 68000 at the core's 10 MHz: the FPGA core (jtcps1), the port with the
board's timing (the default), the port with every clock (as before). The core and the port tick the round clock
together; with every clock the fight runs ahead (90, 90, 86 here).

![Hyper Fighting's fight: jtcps1, the port with the board's timing, the port with every clock](evidence/sf2hf-timing-vs-jtcps1.gif)

![The same at 6.3 seconds into the fight, with the numbers](evidence/sf2hf-timing-vs-jtcps1.png)

The whole fight, 18 seconds, the three stacked at three times the size:
[evidence/sf2hf-timing-vs-jtcps1.mp4](evidence/sf2hf-timing-vs-jtcps1.mp4).

### Repeating it

**The reference.** [jtcores](https://github.com/jotego/jtcores) at `bfced64` (its `jt51` and `jt6295` submodules
too), Verilator 5, and jtframe's `setprj.sh` in a bash with GNU's tools first on the path. `jtframe mra cps1
--setname sf2hf --path <folder of MAME zips>` makes `rom/sf2hf.rom` and its DIP file. In
`modules/jtframe/verilator/test.cpp`:

- `WRAMLOG=1`: at the start of each vertical blank, append the 68000's 64 KB of work RAM, big-endian, to
  `wram.bin`: SDRAM bank 0 from word 0x300000 in order on a CPS-1 (`WRAM_OFFSET`); on a CPS-2 from word 0x600000,
  bits 9 and up of the word index one place up.
- `BUSLOG=1`: each frame's 68000 clocks (`u_dtack` `emit && phase`) and those with `BGACKn` low (the DMA's) to
  `buslog.txt`; on a CPS-2 also those with `board_wait` high.
- `MOVIE=file`: a cps2recomp input movie (`frame p1 p2`, the port's bits: joystick and buttons in the low ten,
  Start 0x400, coin 0x800) played into the cabinet inputs.
- `RAWFRAMES=1` (with `-video N`): each frame's picture as 384x224 RGBA to `frames/frame_NNNNN.rgba`, written in
  the simulation's own process.
- For a CPS-2: `jtframe_68kdtack_cen.v`'s wait counter 16 bits wide, and the QSound DSP always ready
  (`jtcps15_sound.v`); a blank settings memory (all FF).

Run from `cores/cps1/ver/sf2hf` (or `cps2/ver/sfa2u`): once `jtsim -verilator -load -time 200`, which writes the
loaded SDRAM to `sdram_bank*.bin` (keep a copy: a later `SDRAMAT` dump overwrites them); then
`WRAMLOG=1 BUSLOG=1 MOVIE=$PWD/versus_coins.txt jtsim -verilator -time 43700` (2,606 frames), with `-video 2606`
and `RAWFRAMES=1` for the pictures. `versus_coins.txt` is `games/sf2hf/movies/versus.txt` with a coin for each
player at 900 and 950, each held 6 frames as the movie's other presses are. About 70 frames a minute on an
M-series Mac with nothing else running.

**The port.** `build/sf2hf/sf2hf --rom rom/sf2hf --headless --frames 2606 --movie versus_coins.txt --cpu-clock 10
--ram-log new.bin`, and the same with `--features slowdown=1` for every clock. For SFA2, `--eeprom` a file of 128
FF bytes and the movie's coins at 903 and 953.

**The numbers.**
`tools/reference/compare.py clock core.bin new.bin old.bin` (frames a round-clock second);
`tools/reference/compare.py track core.bin new.bin --skip 0380 --skip 084F --skip FE00-FFFF` (Hyper Fighting:
its stack and two bytes that flip with where the frame's end catches a routine; SFA2's are
`--skip 043C --skip 7C00-7FFF --skip DF63`).

## The Street Fighter II family: the same fight on both sides

Comparing a fight's speed means comparing the same fight. Three things made earlier fight comparisons compare
different fights, and are now part of the method:

- **The boot offset, exact.** The core boots later than the port (a full `-load` ROM download: 520 frames for Super
  Turbo, 164 for World Warrior, 174 for Champion Edition; Hyper Fighting's preloaded run 14 the other way). Measured
  as the offset at which work RAM is the same byte for byte before any input, not estimated: a movie shifted by an
  estimate a few frames out puts the coins into another moment of the attract mode, and the two runs then play
  different fights.
- **The inputs on the same game frames.** The port's movie is the core's shifted by that offset, so each press lands
  on the same frame of the game on both sides.
- **The same random state.** Super Turbo stirs its random number (FF82D0) with everything it does, so the attract
  mode's few frames of difference leave the two sides different seeds, and a different stage and fight. For a speed
  comparison the core's work RAM at the frame before the first press of the character select is copied into the port
  (`CPS2RECOMP_POKE=FRAME:ADDR=BYTE,...`, the bytes that differ); from there both play the same fight.

Then the round clock's frames (FF8DCE in Super Turbo, FF8ACE in World Warrior, FF8ABE in Champion Edition and Hyper
Fighting) and the game's tick counter (FF801D) side by side:

| Game (core) | Settings | Same game state | Speed in the fight |
| --- | --- | --- | --- |
| Super Turbo (jtcps2) | Turbo 1 | to the round and 150 frames in | 32.118 frames a clock second, the core's 32.118 |
| | Turbo 2 | likewise | 31.474 against 31.579 (the last tick 2 frames sooner over 19 seconds) |
| | Turbo 3 | likewise | 30.923, the core's 30.923 |
| | Turbo 4 | likewise | 30.600 against 30.067 (8 frames later over 15 seconds, after the fights part) |
| Hyper Fighting (jtcps1, 10 MHz) | | to the fight | 34.88 against 34.96 |
| World Warrior (jtcps1) | | to frame 2,169 | the tick gap +3, the same through the fight (no drift) |
| Champion Edition (jtcps1) | | to frame 2,148 | the tick gap +2, the same for 1,000 frames of fight |
| Alpha 2 (jtcps2), attract | | 5,705 of 5,710 frames | in step to the end (3,760 and frame 4,785 before) |

Where the two parted (after 100 to 150 frames of a Super Turbo fight) it is by one tick landing a frame apart where a
frame's spare time is at the turbo's threshold; the scripted fight then goes another way, and the speeds after that
differ either way, not one way. World Warrior and Champion Edition run 2 or 3 more catch-up ticks than the core while
they set up a screen (after Start, at the VS screen), so their fight starts that many ticks sooner and then keeps the
core's pace.

The same fight side by side (the core's pictures from its saved state at the round's start, the port's from the
same frames; left to right the core, this release, and 1.6.0-beta.3 with every clock), Turbo 4 and Turbo 1:
[evidence/ssf2t-turbo4-vs-jtcps2.gif](evidence/ssf2t-turbo4-vs-jtcps2.gif) (and `.mp4`, at the board's 59.64 Hz; the
GIF plays at 50), [evidence/ssf2t-turbo1-vs-jtcps2.gif](evidence/ssf2t-turbo1-vs-jtcps2.gif), and a still,
[evidence/ssf2t-turbo4-vs-jtcps2.png](evidence/ssf2t-turbo4-vs-jtcps2.png).

What the runs found (TIMING.md, "The 68000's own clocks" and "A CPS-1's video RAM"): long ALU operations from a
register or an immediate 2 clocks short, EOR into a register 4 long, MOVE to `-(An)` 2 long, the refetch after a
change of SR or CCR and the read before a CLR or Scc not waited for, and the CPS-1's video RAM writes a clock short.
They were found by tracing every bus access of the core (the harness's `PCTRACE=from:to`) and every block of the
port (an experiment build's) over the same frames, from a saved state of the simulation just before them.

### Other emulators, measured the same way

For context, the same Super Turbo fights (the same inputs, the core's state copied in at character select) were run
on FinalBurn Neo, upstream's libretro core and Fightcade 2's own build of it (`fightcadeorg/fightcade-fbneo`, its
Capcom driver and 68000 built into upstream's libretro front end: `tools/reference/emulators/README.md`). FinalBurn
Neo takes a different approach to the boards' timing: rather than counting the waits and the DMA, it sets each game's
68000 clock (Super Turbo's 10.8675 MHz, Hyper Fighting's 8.5) to match recordings of real boards. Frames a second of
the round clock:

| Turbo | jtcps2 | CPS-2 Recomp | FinalBurn Neo (upstream) | Fightcade 2 |
| --- | --- | --- | --- | --- |
| 1 | 32.118 | 32.118 | 32.824 | 32.882 |
| 2 | 31.579 | 31.474 | 32.600 (16 seconds) | 32.158 |
| 3 | 30.923 | 30.923 | 31.692 | 31.538 |
| 4 | 30.067 | 30.600 | 30.600 | 30.800 |

All start the round on the core's frame. Hyper Fighting, the same way against jtcps1 at the board's 12 MHz (a
build of it with the CPU's clock enable at 48/4 and the DMA's bus requests kept: `CPS2RECOMP_BOARD12`, a local change
to `jtcps1_main.v`; jtcps1's own 12 MHz is its turbo, which also drops the DMA's requests), 16 seconds of the round
clock: jtcps1 32.867 frames a second, CPS-2 Recomp 32.933 (the last tick a frame from the core's), FinalBurn Neo
32.600 (4 frames), Fightcade 2 32.733 (2 frames). Where the copy of the core's state lands matters: each side's
round must start on the core's frame (1,562), found by trying the frames around the first press.

## Hyper Fighting's one-frame background glitch

Players of real Hyper Fighting boards see the whole stage background jump to another view for one frame, now and then
(about once a playthrough; MAME Testers [06981](https://mametesters.org/view.php?id=6981) and
[08393](https://mametesters.org/view.php?id=8393)). The port has it too, as the board does, and an Advanced option that
stops it (`fix_row_scroll_glitch`, [games/ssf2t/src/row_scroll.cpp](../games/ssf2t/src/row_scroll.cpp)): on in the
Enhanced preset, since nothing of the play changes, and off in Pure, which stays the board's.

**The cause.** The stage's floor slides by a row scroll table the game keeps four of (920000-923000), and it moves to the
next each frame in two instructions: `addi.b #$10,$FF802F` then `andi.b #$30,$FF802F`. Between them the byte is 0x40 after the
fourth table. The vertical blank's interrupt hands `$FF802E` to the row scroll base (800108) as it finds it, so an
interrupt taken between the two points the board at 924000, past the tables, for that frame. It can only be taken there
when the frame's work is still running at the vertical blank. Hyper Fighting has the two at 0A6428; Champion Edition at
09DA46 (its Japanese sets 09F594 and 09F59C); the World Warrior has no such step.

**Before.** Translated code takes interrupts only where a block starts, and the two instructions were one block: the port
never showed it (0 times in 800,000 frames below), though the board does.

**Now.** A hook at the second instruction starts a block there, so an interrupt asked for during the first is taken
between them, as the 68000 takes it. Counted with `CPS2RECOMP_ROW_SCROLL_LOG=1` over 100,000 frames of made-up play
(`--headless --frames 100000 --auto SEED`) a seed: Hyper Fighting seeds 1-8 (800,000 frames, 3.7 hours of play), Champion
Edition seeds 1-24 (2.4 million frames, 11 hours):

| Build | Hyper Fighting | Champion Edition |
|---|---|---|
| Before (the block not split) | 0 | not run |
| Now | 15 | 8 |
| The interpreter, an instruction at a time (`--cpu interp`) | 14 | 3 |

Every one was the interrupt at the second instruction with the byte at 0x40. The interpreter takes interrupts between
any two instructions, as the board does, and finds it too (Champion Edition's counts are few enough that 8 and 3 can be
chance). Hyper Fighting has it about once in 15 minutes of play, Champion Edition several times less often, as players say
(one owner saw it in Hyper Fighting and never in Champion Edition on the same board).

**The option.** On, the interrupt finds the byte as the second instruction will leave it (0x40 & 0x30), so the board shows
the table the game was moving to; the game's own `andi` then writes the same value. Seed 6 of Hyper Fighting, 100,000
frames, off and on: every frame's state is the same but on the four caught frames, where only the row scroll base register
differs (the frame after is the same again), and the pictures differ on those four frames alone. Frame 6819 (`--shot-every 1`):
the background shows another part of the stage off, and the right one on. Translated code is the interpreter run the same way
(`--cpu blocks`) through it, and online play's rollback (`--rollback-test 9`) the same as a plain run, off and on.

## Where it stands

For Street Fighter Alpha 2's game logic, the arcade timing matches a cycle-level model of the board frame for
frame. That covers a whole credit, with no drift beyond a fixed 11-frame offset from boot. Nothing has been measured
for the other games, the picture, the sound, or against real hardware, and the one other game tried (Vampire
Savior) diverges after about 2,000 frames.

A CPS-1's bus timing is a real 12 MHz board's within 0.1% on 37 test loops, and Hyper Fighting's speed the board's within
0.7% on every stage and about 0.1% on average, with one allowance (above, "The CPS-1 against a real board").

With the rules before that, Hyper Fighting's speed in a fight was jtcps1's within 0.2%, and its game state kept step with jtcps1's, a few
slowdown frames apart over its attract mode (above).

The Street Fighter II family (above) runs at its core's speed in a fight: Super Turbo at every turbo setting,
Hyper Fighting, World Warrior and Champion Edition, the same fight on both sides.

So the accurate claim is **"the Street Fighter II family and Alpha 2 run at the speed of jotego's FPGA cores, the
same fight frame for frame"**, not "arcade perfect": the cores are models of the boards, not the boards. It is the
default for every game.

## The path to arcade perfect

In rough order. Each step makes the next one's results mean more.

1. **Make the comparison reproducible.** ([#42](https://github.com/tmcleroy/cps2recomp/issues/42)) Put the harness patches, input scripts and comparison scripts under
   `tools/reference/`, with a `make compare-reference GAME=…` that builds the simulation, runs both sides, and
   prints the match table above. Every later step depends on this.
2. **Find the Vampire Savior divergence.** ([#43](https://github.com/tmcleroy/cps2recomp/issues/43)) Re-run it with a checked input script, find the first instruction where
   the two runs part using the bus logs and a per-line trace, and fix the rule that's missing. This is the clearest
   sign that the rules aren't complete yet.
3. **Compare every game.** ([#44](https://github.com/tmcleroy/cps2recomp/issues/44)) Run Super Puzzle Fighter II Turbo, Alien vs. Predator, and the Vampire Savior variants
   over a full credit each, and keep the results as checks that fail when the match count drops.
4. **Explain the 11-frame boot offset.** ([#45](https://github.com/tmcleroy/cps2recomp/issues/45)) The game runs in step after boot, but power-on should match too. Find what
   the port does differently during the tests: the settings memory's first read, the QSound's ready answer, or how
   the simulation's ROM download is counted.
5. **Compare inside the frame.** ([#46](https://github.com/tmcleroy/cps2recomp/issues/46)) Log the 68000's cycle count at every raster interrupt and every write to the
   video registers on both sides, and compare video and object RAM at each vertical blank. This catches timing
   that lands in the same frame but at the wrong line.
6. **Compare the picture.** ([#46](https://github.com/tmcleroy/cps2recomp/issues/46)) jtcps2's simulation writes frames (`frames/`, `test.mp4`), and the port has
   `--shot-every`. Compare them pixel for pixel, slowdown frames included, to cover the CPS-B priority, object
   latency and raster effects as drawn.
7. **The sound side.** ([#47](https://github.com/tmcleroy/cps2recomp/issues/47)) Compare the Z80 and the 68000-to-Z80 handshake timing with the QSound stub, then check the
   QSound itself against a capture from a board or a decapped-DSP emulation. jtcps2 can't do this without the
   DSP's program.
8. **The port's additions.** ([#48](https://github.com/tmcleroy/cps2recomp/issues/48)) Charge the board's waits inside readable rewrites, either by counting the original's
   bus accesses or by recording each rewrite's cost from the interpreter. Then training mode, widescreen and cheats
   keep the timing as well, and `rewritesNeeded` no longer trades accuracy away.
9. **Ground truth from a real board.** ([#49](https://github.com/tmcleroy/cps2recomp/issues/49)) Use a board, or published logic-analyser captures, for the cases a model
   can't settle: slowdown lengths in known scenes (a frame-counted video of a board, for example), the 93C46's busy
   time, and the DL-1827's wait in corner cases.
10. **The CPS-1 with QSound (Cadillacs and Dinosaurs, The Punisher).** ([#50](https://github.com/tmcleroy/cps2recomp/issues/50)) It has the CPS-1's rules
    (its PAL's waits outside F00000-FEFFFF, the CPS-1's DMA) and the QSound board's own answers, within 0.3% of a board's on
    average (2026-12-02). A game played beside its reference (jtcps15) is still to be done. The classic CPS-1's few slowdown frames the core has and the
    port doesn't (three in 2,826 frames of Hyper Fighting's attract mode) are to be found too.
11. **Frame rate and latency on the player's screen.** ([#51](https://github.com/tmcleroy/cps2recomp/issues/51)) The game runs at the board's 59.637 Hz, paced by a timer.
    On a 60 Hz display that means a repeated frame about every 2.75 seconds. Use variable refresh where the display
    has it, and measure input-to-picture delay against a board's.
