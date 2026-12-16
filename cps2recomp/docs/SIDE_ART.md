# Side art

**Side art** (Display > Bezels and side art) shows the game's own illustrations (its title, cards of its opening, the portraits of
its fighters) in the room a 4:3 picture leaves at the sides of a wide window. Nothing is shipped: each picture is made
from the player's own ROM set, by the launcher's **Tools > Make side art** (every game's at once, two games at a time),
never while a game plays. With widescreen on, only what is left beside the wider picture is filled; in an arcade
monitor mode (the picture fills the screen) and on Android (where the program cannot run itself again) there is none
of it, and a game with no `side_art_` lines in its `game.cfg` has only **Blurred game** on the page (the game's own
picture, blurred, which needs no pictures: `port/backdrop.h`).

`port/side_art.h` is the same file as sf3comp's `cps3recomp/port/side_art.h` (and spelunkomp's, which it came from), so
that the three can share one copy in recomp-common later. `port/art_scan.h` is sf3comp's, unchanged.

## Adding side art to a game, step by step

1. **Build the game and look at its first minutes.** `make GAME=<id>`, then run it unseen and write a picture every so
   often, from the power on (the same run `--make-side-art` makes: free play on, widescreen off):

   ```sh
   mkdir -p /tmp/scan
   build/<id>/<id> --rom rom/<id> --headless --mute --unthrottled --features free_play \
       --frames 3000 --shot-every 25:/tmp/scan/s
   magick montage -geometry 240x140+1+1 -tile 8x /tmp/scan/s*.png /tmp/scan.png
   ```

   `--art-scan FOLDER` (`port/art_scan.h`) does a first pass by itself: it keeps the pictures that held still for
   half a second, drops the black, flat and repeated ones, and writes the rest with an `index.txt`. Look at its pictures
   before using any; it picks candidates, not final pictures. Frame numbers are the run's own (`--shot-every` names the
   file by frame), so a moment is the file's number. An opening that changes its pictures quickly needs a shorter hold:
   `ART_SCAN_HOLD=12` (frames) finds every card of Alpha 3's. (sf3comp's `art_scan.h` was changed after this copy for
   Third Strike's slow endings and misses cards like these: compare the two on your game before taking its copy.)
2. **Pick the frames that are a whole illustration.** What is wanted: title art, cards of the opening, a stage's or
   boss's card, the endings, the portraits of the character choice and of the versus screen. What is not: play frames,
   the HUD, text or INSERT COIN / FREE PLAY over a picture, a logo or a head cut off, tiles still being drawn (a fade
   or a wipe shows half a card), a black frame. Look at each at full size, and compare a crop with the uncropped screen:
   a card that ends at an odd place is often drawn in two pieces, and the frame before or after has the rest.
   A cinematic's cards are bands between black bars: cut the bars off (`0 48 384 128`: the rows that are not black;
   `magick FRAME.png -fuzz 3% -trim -format %wx%h%O info:` says which).
3. **Write the moments in `games/<id>/game.cfg`:**

   ```
   side_art_1 = Title | 2475                       (name | frame | part kept: x y w h in the board's 384 x 224; none: all)
   side_art_2 = M. Bison | 2100 | 0 48 384 128
   side_art_3 = Versus | 1250 | | | 1000:6:0x400:1 1030:6:0x400:2 1120:6:0x10:1 1120:6:0x10:2 1160:6:0x10:1 1160:6:0x10:2
   ```

   The first two pictures that are not a fighter's portrait are the default left and right ("Title and opening"), so
   put the title first and a picture of the opening second. A moment may add, after the part, the features of a run of its
   own and that run's controls (`side_art_features = ` and `side_art_press = ` set both for every moment); moments that
   need the same are made in one run, each set of them in a run of its own. Controls are `FRAME:COUNT:BITS[:PLAYER]`
   (the bits as `machine/machine.h`'s `Button`: start is 0x400, the first punch 0x10), held from FRAME for COUNT
   frames. Each run starts with free play on and widescreen off, a new board (its own settings memory, nothing of the
   player's), and no window.
   A turned game's moments are in the picture stood upright (what the window shows), and its pictures are made so.
4. **Pictures from the board's layers.** Where text or a cursor is drawn on another layer than the art, take only the
   art's layers: `side_art_4 = Name | 2295 | layers scroll1+scroll2 0 0 384 180` (`port/scene.h`'s layers: `scroll1`
   to `scroll3` and `objects-N` (`objects`: all of them, `scroll`: all three scroll screens, a name ending in `*` a
   prefix, `!name` leaves one out). Run with `SIDE_ART_LAYERS=1` and a moment at the frame: it says each layer's pixel
   count, and `--make-side-art DIR` writes the pictures so that each layer can be looked at alone.
   A CPS-2 board draws most of its art as objects, which share one layer, so a card with text on the same
   layer has to be cut by its part instead.
5. **Fighters' portraits, "Follow the fighters".** A moment named `Fighter: NAME` is that fighter's portrait; the game
   says which fighter a player is with `TheGame().fighterName` (`runtime/game.h`), and Side art picture's "Follow the
   fighters" then shows each player's. (Each is on the Side art picture row by the fighter's name too, after the others.) Portraits are best made from the versus screen (a fighter on each side of it:
   one run per pair, a crop for each) or from the select screen with the cursor moved by the controls.
6. **Make them and look.** `build/<id>/<id> --make-side-art DIR --rom rom/<id>` runs each moment's run unseen and writes
   `DIR/<name>.png` and `DIR/side-art.txt` (which moments the pictures are made for; a changed list makes the pictures
   again on the launcher). Look at every picture at full size. Fewer good ones beat more. `--make-side-art-here` is
   what the launcher runs: it writes to `side-art/` beside the game's saves, and does nothing where they are made already.
7. **Check.** The game runs the same with the feature off: `--hash-log` of a movie must not change (`make GAME=<id>
   check` and the one run before and after). Never add the pictures, or anything from the game, to the repository;
   the audit fails on pictures.

## What the player sees

Display > Bezels and side art: **Side art** (Off, On, Split, Blurred game), **Side art blur** (for Blurred game), **Side art size** (Fit:
each picture whole over a blurred, darkened copy of itself; Fill: as large as fills the side) and **Side art picture**,
whose last choices are the launcher's covers of the game (**Cover**, **Two covers**: `recomp-common/game_covers.h`). The window opens 16:9 with it on (unless the picture shape is Fill). Until
the pictures are made, a notice says to make them on the launcher. A player's own `left.png`, `right.png` or
`split.png` in the game's `side-art/` folder is shown instead of the made picture. The pictures are drawn under the
game's picture, in the backdrop (`Presenter::SetBackdrop`) in every way the picture is shown (SDL's GPU API, a shader
preset, SDL's renderer), never over it, and never read by the board.