# Arcade accuracy: the proof

CPS-2 Recomp runs every game at its arcade board's speed by default, slowdown included. For the Street Fighter II
games that's not a claim: it's measured, frame by frame, against a cycle-accurate model of the board.

![Super Turbo, Turbo 4: the FPGA core, CPS-2 Recomp, and 1.6.0-beta.3, the same fight](evidence/ssf2t-turbo4-vs-jtcps2.gif)

*Super Street Fighter II Turbo at Turbo 4. Left: the board, as jotego's FPGA core simulates it. Middle: CPS-2 Recomp.
Right: CPS-2 Recomp 1.6.0-beta.3, before the board's timing. Same inputs, same moment of the same fight: the board
and CPS-2 Recomp show the same frame.*

## What it was measured against

The reference is [jotego's FPGA cores](https://github.com/jotego/jtcores): **jtcps2** for the CPS-2 and **jtcps1**
for the CPS-1, the cores MiSTer players use. They rebuild the boards' chips from their schematics and measurements of
real boards, clock by clock. Here they ran in simulation (Verilator), so every frame of their memory could be read
and compared with CPS-2 Recomp's.

The comparison is of **the same fight**:

- the same inputs on the same game frames (each side's boot is a few frames different; that offset is measured from
  memory that's identical byte for byte before any input, and the inputs are moved by it);
- the same game state: the board's memory at character select is copied into CPS-2 Recomp, so the random number,
  the stage and every timer are the board's.

Then the round clock is read on both sides at every frame. A turbo setting is the game fitting in extra work
wherever a frame has time to spare, so the round clock's pace is the processor's speed, measured where players feel
it.

## The results

**Super Street Fighter II Turbo** (CPS-2), every turbo setting: frames per second of the round clock (more is slower).

| Turbo | The board (jtcps2) | CPS-2 Recomp | Difference |
| --- | --- | --- | --- |
| 1 | 32.118 | 32.118 | none |
| 2 | 31.579 | 31.474 | 0.3% |
| 3 | 30.923 | 30.923 | none |
| 4 | 30.067 | 30.600 | 1.8%* |

The game's state is the board's byte for byte through character select, the VS screen, the round's start and the
first seconds of the fight, at every setting. \*At Turbo 4 the two part a few seconds in (one game tick a frame
apart, where a frame's spare time sits right at the turbo's threshold), and the scripted fight then goes another
way; the speed after that point is of two different fights.

**Street Fighter II: Hyper Fighting** (CPS-1, at the board's 12 MHz), the same fight over 16 seconds of the round
clock: the board 32.867 frames a second, CPS-2 Recomp 32.933, its last tick one frame from the board's.

**Street Fighter II: The World Warrior** and **Champion Edition** (CPS-1): the same game state as the board through
the character select and into the fight, and the board's pace through the fight with no drift (World Warrior to
frame 2,169, Champion Edition for 1,000 frames of fighting). From power-on, the same inputs as the board: the game's tick counter the board's,
tick for tick, through the attract, the coins, the character select and the loading screens (World Warrior 2,300
frames, Champion Edition 3,000, its work RAM the board's byte for byte at 2,521 of 2,970 frames).

**Street Fighter Alpha 2** (CPS-2), the attract mode from power-on: the board's game state at 5,705 of 5,710 frames.

Super Turbo at Turbo 1: [evidence/ssf2t-turbo1-vs-jtcps2.gif](evidence/ssf2t-turbo1-vs-jtcps2.gif) (and `.mp4`).
Hyper Fighting at the board's 12 MHz, the same fight from the round's start (the board, CPS-2 Recomp, 1.6.0-beta.3):

![Hyper Fighting at 12 MHz: the FPGA core, CPS-2 Recomp, 1.6.0-beta.3](evidence/sf2hf-12mhz-vs-jtcps1.gif)

(and `.mp4`; the earlier comparison at 10 MHz: [evidence/sf2hf-timing-vs-jtcps1.gif](evidence/sf2hf-timing-vs-jtcps1.gif).)

## What the measuring found

Matching the board this closely took finding where CPS-2 Recomp's model of the 68000 and the board was off, by
tracing every bus access of the FPGA core and every block of CPS-2 Recomp over the same frames:

- the board's acknowledge: a clock of wait on each access outside its fast memory, and the 68000's own extra
  accesses (its refetch after a change of its status register, its read before CLR and Scc) waited for too;
- the video chip's DMA taking the bus for the palette, the tile rows, the row scroll and, on the CPS-1, the objects;
- the 68000's cycle counts where they're easy to get wrong: long ADD, SUB, AND, OR, ADDA and SUBA from a register
  or an immediate (8, not 6), EOR into a register (4, not 8), MOVE to `-(An)` (as `(An)`);
- a `dbra` loop's last pass reading a word more, waited for like any other;
- on the CPS-1, the time to hand the bus over and back each time the DMA takes it.

The CPS-1 has since been measured against **a real board** (2026-12-02, Coin-Op Collection's published numbers): 37 test
loops within 0.1% of the board's, 0.017% on average, where it was 2.95% before. So are 24 of them on a Cadillacs and Dinosaurs
board, whose QSound board's own ten are within 1%, 0.28% on average. Where jtcps1 differs from the board the port now follows the
board, so the CPS-1 comparisons with jtcps1 above, made before, no longer hold to the frame. The numbers, before and
after, and what they don't show: [ARCADE_ACCURACY.md](ARCADE_ACCURACY.md), "The CPS-1 against a real board".

**A real CPS-2 board** was measured too (2026-12-05, Coin-Op Collection's published numbers, a Super Street Fighter II X
board): 40 test loops, all within 0.5% of the board's now (the bus's 20 0.05% on average), where 2.0.0 was 7.7% from it
on the bus and up to 90% on the QSound's memory. Super Turbo at Turbo 2 gave up about 5% of its turbo frames with it:
2.0.0 played 4.8% faster than the board, now about 0.5% slower on average. So the CPS-2 comparisons with jtcps2 above,
made before, no longer hold to the frame either. The numbers: [ARCADE_ACCURACY.md](ARCADE_ACCURACY.md), "The CPS-2
against a real board".

All of it is on by default (**Game → Slowdown → Arcade perfect**). **None** gives the processor every clock instead,
for anyone who wants a game without its slowdown.

## Repeat it

Everything here can be run again: the harness patches, the movies and the scripts are described in
[ARCADE_ACCURACY.md](ARCADE_ACCURACY.md) ("The Street Fighter II family: the same fight on both sides" and "Repeating
it"), with `tools/reference/compare.py` for the numbers and `CPS2RECOMP_POKE` for giving CPS-2 Recomp the board's
state.

## What it doesn't cover

The CPS-2's reference is a model of the board, not a board itself. The port's own additions (training
mode, widescreen, the cheats) run some of their code outside the board's timing, close but not exact. The other games
in the collection follow the same rules and haven't each been measured yet.
