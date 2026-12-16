# Cadillacs and Dinosaurs (Japan): progress

ROM set `dinoj`. Added 2026-12-04 (issue #593): [another version of that game](../dino/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the World's with its code moved**, and the same work RAM but for eight variables the sources do not use.
- **Its show is another one**: one title, which comes first, then the demonstrations, the story and the characters' files. Three of its parts'
  routines were found by hand in the show's loop (0976B4), and the second title there is none of (0 in `family.h`).
- **The board's start is over at 40**, not 50 (`family::kShowTitle`): the count stays 40 through the title, then goes on from 0. With 50 the viewers
  began in a demonstration.
- **Side art** is the title and the characters' files: the story's pictures have words over them here.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-rollback`, `check-online`: ok.
- By hand, beside the World's: attract mode's three choices, the stage and model viewers, score attack, straight to the title, Side art.

## Next

- Nobody has played it by hand yet.
