# Testing guide: add a game and play

For the test package `ArcadeLauncher-04A1-test-<commit>.zip`. The package is not in Git: Ans sends it to you.
Unpack it into a new folder and open `arcade-launcher.exe`. `READ ME FIRST.txt` has the steps and the keys.

## Free games to test with

Their own makers give these away. We added and played each one with this launcher.

| Game | Where | Which file |
|---|---|---|
| NeoBaja (racing) | https://github.com/gregcmartin/neobaja | `roms/neodrift.zip` |
| E-SRG 2.0.0 | https://github.com/emmulator/neo-geo-e-srg/releases/tag/v2.0.0 | `e-srg-neogeo-2.0.0.zip` |
| Warrior Man (racing, shooting, fighting) | https://nicoklem.itch.io/warrior-man | `Warrior Man.neo`, not the Darksoft or BackBit file |
| 1ST Defence (tower defence, 2 players) | https://tss-homebrew-studios.itch.io/1st-defence-the-final-upgrade | unpack `1stdef.7z` once, then add `1stdef-mame.zip` |

On itch.io, "No thanks, just take me to the downloads" gives the file without paying.

All four are Neo Geo games. The first Play prepares the game; that can take a few minutes. After that it starts at once.

**Capcom games:** we know of no free ones. Please test with the ZIPs you already own. We played `dino`, `ffight`, `sfa`,
`sfa3u` and `punisheru`. The other 58 Capcom games in the package were only built and loaded, so your copies of those
tell us most. Please do not put game files in Git, issues or pull requests.

## What to check

Note pass, fail or not tested for each.

1. **Add:** press "+ Add games", or put the file in the folder `games`. The game appears with the right name.
2. **Play:** picture, sound, keyboard and a controller. Coin is 5, start is 1, F1 opens the menu.
3. **Keep:** close the launcher and open it again. The game is still there and does not need adding again.
4. **Save:** F5 saves, F9 loads, F6 and F7 change the slot.
5. **Continue:** close a game in the middle, then press Continue. It goes on where you were.
6. **Two at one keyboard:** player 2 has I J K L to move, F G H and V B N to attack, 6 coin, 2 start (Neo Geo: 7 8 9 0
   to attack).
7. **Three or four at one PC:** players 3 and 4 need controllers. Cadillacs seats three; for four, set Players on its
   board page (F1).

## Online, with two PCs

This has only been tested on one PC, with several launchers. A test between two PCs on two networks is the one we miss
most.

1. Both PCs use the same package and the same game file.
2. On one PC choose the game and press "Host match". Send the code it makes to the other person.
3. On the other PC open "Private match" and paste the code. The launcher makes a reply code: send that back.
4. The first PC pastes the reply code, the other presses start. On one home network no reply code is needed.

- Capcom games that can host: `dino` (2 to 4 players), `ffight`, `punisher`, `sfa` and `sfa3` (2). For all others it is
  switched off until they are tested.
- The package has no `online_service.txt`, so it uses these direct codes, between two people. Short codes, and matches of
  3 or 4, need a match service; we tested those with one running on our own PC. If two networks cannot reach each other
  with direct codes, note it: that is a result too.

## What to send back

The game, the file's name, what you did and what the message said. `user\config\neogeo-launcher\cps\<game>\game.log`
helps for a Capcom game. Never send game files.
