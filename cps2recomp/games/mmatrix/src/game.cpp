// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TimeLincoln. Part of cps2recomp.
//
// Mars Matrix: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, start at
// stage, the cheats, and the modes (modes.cpp).
#include "mmatrix.h"
#include "shmup.h"
#include "state.h"

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace mmatrix;

    // "Straight to the title": the board's start runs unseen, and Start is pressed once as the logos begin, which (with
    // credits or without) takes the board to its title. (Kept with the state: online play runs frames again from it.)
    struct Title {
        bool skipping = false, fast = false, pressed = false;
        int32_t frames = 0;
    } g_title;

    void TitleBeforeFrame(Machine &machine) {
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.pressed = false;
                g_title.frames = 0;
            }
            if (g_title.skipping) {
                // (the show has begun: Start, held for a few frames, then let go)
                if (Ram16(kMode) == kModeShow) {
                    if (g_title.frames < 4) {
                        machine.players[0] |= kStart;
                    }
                    g_title.pressed = true;
                    g_title.frames++;
                }
                if ((g_title.pressed && g_title.frames > 8) || machine.frame > 3000) {
                    g_title.skipping = false;
                }
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    bool FreePlay() {
        return FeatureOn("free_play") && !ChoicesLeftOut();
    }

    // 16053E and 1606BA: the coin mode just read (D0), as Start is taken and as the coins are counted: free play's while
    // Free play is on. Where the board keeps the menu's Free play (the settings memory, game.cfg's board_free_play) the
    // coin mode in RAM is the board's own, so with Free play off a free play mode left in RAM goes back to the set's own
    // default (0, 1 coin 1 credit) at once, as it is on the next start.
    bool CoinModeRead(M68K &c) {
        if (FreePlay()) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | kCoinModeFreePlay;
        } else if (BoardKeepsFreePlay() && !FeatureOn("free_play") && Ram8(kCoinMode) == kCoinModeFreePlay) {
            SetRam8(kCoinMode, 0);
            c.d[0] &= 0xFFFF0000u;
        }
        return false;
    }

    // The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
    bool CheatsWork() {
        return !ChoicesLeftOut() || shmup::Practice();
    }

    const char *const kInvincible[kPlayers] = {"invincible", "invincible_2"};

    // Whether the ship (an object) is out of harm: a player's with the cheat, or any while a mode runs the game unseen
    bool Invincible(uint32_t ship) {
        for (int n = 0; n < kPlayers; n++) {
            if (ship != 0 && ship == Ram32(Player(n) + kPlayerShip)) {
                return (FeatureOn(kInvincible[n]) && CheatsWork()) || shmup::Protected();
            }
        }
        return false;
    }

    // 11EE2E: an enemy's shot hit the ship (A6): not with invincibility (the shot goes on through)
    bool ShotHit(M68K &c) {
        if (Invincible(c.a[6])) {
            Return(c);
            return true;
        }
        return false;
    }

    // 11EE76: an enemy's body touched the ship (A6): not with invincibility
    bool BodyHit(M68K &c) {
        if (Invincible(c.a[6])) {
            c.pc = kBodyHitDone;
            return true;
        }
        return false;
    }

    // 160180: a game's start sets the stage at 0 (D0) and loads its pictures: the stage chosen instead
    bool FirstStage(M68K &c) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(stage);
        }
        return false;
    }

    void Cheats() {
        if (Ram16(kMode) != kModePlay || !FeatureOn("infinite_ships")) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            // (a player whose ship is in play, never one at the continue)
            const uint32_t ships = Player(n) + kPlayerShips;
            if (Ram32(Player(n) + kPlayerShip) != 0 && Ram16(ships) < 2) {
                SetRam16(ships, 2);
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        TitleBeforeFrame(machine);
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        if (CheatsWork()) {
            Cheats();
        }
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x4D4D5458); // MMTX
        ar.Pod(g_title);
        BoardState(ar);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterBoard();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets.", 0});
    game.features.push_back({"infinite_ships", "Cheats", "Infinite ships", "A player who loses a ship always has another."});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Player 1's ship is never hit."});
    game.features.push_back({"invincible_2", "Cheats", "Invincibility, player 2", "Player 2's ship is never hit."});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(HookAt(kCoinModeRead1), "CoinModeRead", CoinModeRead);
    AddHook(HookAt(kCoinModeRead2), "CoinModeRead", CoinModeRead);
    AddHook(HookAt(kShotHit), "ShotHit", ShotHit);
    AddHook(HookAt(kBodyHit), "BodyHit", BodyHit);
    AddHook(HookAt(kFirstStage), "FirstStage", FirstStage);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
