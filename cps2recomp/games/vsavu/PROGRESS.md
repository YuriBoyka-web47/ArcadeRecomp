# Vampire Savior (USA): progress

ROM set `vsavu`. Added 2026-12-05: [another version of that game](../vampire_savior/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the Japanese one's but for a few instructions**: `tools/portmap.py` places 99.7% of its instructions, 17 of
  97,591 moved, and no variable moved. `family.h` lists the 630 places the sources name (`tools/places.py`, all found) and the
  names outside Japan first.
- **The region** is the word at 0010CC (`region_at`): the European, Asian, Hispanic and Brazilian sets of 970519 differ from this
  one only there and at 010A4A (data), and are in its Region list.
- **The PalMod colours** are in `vm3.10b`. Side art's frames are the Japanese set's, and give the same pictures.

## The checks (2026-12-05)

- `check`, `check-blocks` (40,000 frames of the ladder), versus, `check-rollback`, `check-online`, `check-rewrites`: ok, and `check-online` with each
  Region-list set joining.
- `check-widescreen`: ok but for one guest stage, Darkstalkers' Demitri's (27 unpainted columns at its left end, over the 20
  allowed). The Japanese game gives the same picture there: not this version's.
- Every mode looked at beside the same mode of `vampire_savior`.

## Next

- Nobody has played it by hand yet.
