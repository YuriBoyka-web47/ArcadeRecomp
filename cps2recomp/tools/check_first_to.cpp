// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
#include "../port/first_to.h"

#include <cassert>
#include <cstdio>

using port::FirstTo;

struct Match {
    FirstTo set;
    uint64_t frame = 0;
    explicit Match(int choice) { set.Begin(choice); }
    int Step(int result, bool versus = true, int rounds = 1) {
        return set.Confirm(frame++, {result, rounds, versus});
    }
    void Live() { for (int i = 0; i < 60; ++i) Step(0); }
    int Win(int side, int rounds = 1) {
        Live();
        return Step(side + 1, true, rounds);
    }
};

int main() {
    for (int choice : {1, 2, 3}) {
        Match match(choice);
        const int target = choice == 1 ? 3 : choice == 2 ? 5 : 10;
        assert(match.set.Target() == target);
        // Alternating wins accumulate on both sides, unlike a consecutive-win streak.
        for (int i = 1; i < target; ++i) {
            assert(match.Win(0) == 0);
            assert(match.Win(1) == 1);
            assert(match.set.Score(0) == i && match.set.Score(1) == i);
            assert(match.set.Winner() == -1);
        }
        assert(match.Win(0) == 0);
        assert(match.set.Winner() == 0);
        for (int i = 0; i < target + 2; ++i) match.Win(1);
        assert(match.set.Score(0) == target && match.set.Score(1) == target - 1);
        match.set.Begin(choice);
        assert(match.set.Winner() == -1 && match.set.Score(0) == 0 && match.set.Score(1) == 0);
    }
    for (int choice : {0, -1, 4, 10}) {
        // Casual (and anything else): the games won counted for the screen, never a winner of the set...
        Match casual(choice);
        for (int i = 0; i < 12; ++i) casual.Win(0);
        assert(casual.set.Target() == 0 && casual.set.Score(0) == 12 && casual.set.Winner() == -1);
        // ... unless nothing is counted (a game without online sets)
        casual.set.Begin(choice, false);
        casual.Win(0);
        assert(!casual.set.Counting() && casual.set.Score(0) == 0);
    }
    Match match(1);
    // A result already present on connection, a CPU fight, and a draw never award a game.
    assert(match.Step(1) == -1);
    match.Live();
    assert(match.Step(1, false) == -1);
    match.Live();
    assert(match.Step(3) == -1);
    assert(match.set.Score(0) == 0 && match.set.Score(1) == 0);
    assert(match.Win(1) == 1);
    for (int i = 0; i < 200; ++i) assert(match.Step(2) == -1);
    for (int i = 0; i < 59; ++i) match.Step(0);
    assert(match.Step(2) == -1); // a short gap does not re-arm the result
    assert(match.set.Score(1) == 1);
    match.Live();
    const uint64_t at = match.frame++;
    FirstTo::Frame kept{1, 1, true}; // prediction, not yet submitted to Confirm
    kept.result = 2;                // rollback replaces the predicted result
    assert(match.set.Confirm(at, kept) == 1);
    assert(match.set.Confirm(at, kept) == -1);
    assert(match.set.Confirm(at - 1, {1, 1, true}) == -1);
    assert(match.set.Score(0) == 0 && match.set.Score(1) == 2);

    Match rounds(2);
    assert(rounds.Win(0, 2) == -1);
    assert(rounds.Win(1, 2) == -1);
    assert(rounds.Win(1, 2) == 1);
    assert(rounds.set.Score(1) == 1);
    assert(rounds.Win(0, 2) == -1);
    for (int i = 0; i < 6; ++i) rounds.Step(0, false); // a few frames between rounds keep them
    assert(rounds.Win(0, 2) == 0);
    assert(rounds.set.Score(0) == 1);
    assert(rounds.Win(1, 2) == -1);
    for (int i = 0; i < FirstTo::kApart; ++i) rounds.Step(0, false); // leaving versus play discards partial round wins
    assert(rounds.Win(0, 2) == -1);
    assert(rounds.Win(0, 2) == 0);
    // A draw is a round to both: with one round each before it, it ends the match a draw (nobody's), and its rounds
    // don't carry into the next match; with one side a round up, it wins that side the match
    Match draws(2);
    assert(draws.Win(0, 2) == -1);
    assert(draws.Win(1, 2) == -1);
    assert(draws.Win(2, 2) == -1); // (2 is a draw's result less one)
    assert(draws.set.Score(0) == 0 && draws.set.Score(1) == 0);
    assert(draws.Win(0, 2) == -1); // a new match: one round, not a match
    assert(draws.Win(2, 2) == 0);  // a round up, then a draw: the left side's match
    assert(draws.set.Score(0) == 1 && draws.set.Score(1) == 0);
    // The game's own count (Hyper Fighting's): a draw is a round to nobody there, so a draw and then one round won is
    // not a match (it was counted one, 2026-12-08), and the match goes to whoever reaches two by the game's count
    Match game(2);
    const auto counted = [&](int result, int left, int right, bool versus = true) {
        return game.set.Confirm(game.frame++, {result, 2, versus, {left, right}});
    };
    for (int i = 0; i < 60; ++i) counted(0, 2, 0);
    assert(counted(1, 2, 0) == -1);                        // a match already won when the session began: not counted
    for (int i = 0; i < 60; ++i) counted(0, 0, 0, false);   // the next match: the counts back to 0
    for (int i = 0; i < 60; ++i) counted(0, 0, 0);
    assert(counted(3, 0, 0) == -1);                        // a draw: nobody's round
    for (int i = 0; i < 60; ++i) counted(0, 0, 0);
    assert(counted(2, 0, 1) == -1);                        // then a round: 0-1, not a match
    for (int i = 0; i < 60; ++i) counted(0, 0, 1);
    assert(counted(1, 1, 1) == -1);
    for (int i = 0; i < 60; ++i) counted(0, 1, 1);
    assert(counted(2, 1, 2) == 1);                         // two by the game's count: the match
    for (int i = 0; i < 200; ++i) assert(counted(2, 1, 2) == -1); // counted once, however long it stays
    for (int i = 0; i < 6; ++i) counted(0, 1, 2, false);
    assert(counted(2, 1, 2) == -1);
    for (int i = 0; i < 60; ++i) counted(0, 0, 0);          // the next match
    assert(counted(3, 1, 1) == -1);                        // a game whose draw is a round to both
    for (int i = 0; i < 60; ++i) counted(0, 1, 1);
    assert(counted(3, 2, 2) == -1);                        // and two each: a drawn match, nobody's
    for (int i = 0; i < 60; ++i) counted(0, 0, 0);
    assert(counted(1, 1, 0) == -1);
    assert(counted(3, 2, 1) == 0);                         // a round up, then a draw that gives both: the left side's
    assert(game.set.Score(0) == 1 && game.set.Score(1) == 1);
    FirstTo copy;
    copy.Load(game.set.Saved());                           // a viewer's copy counts on the same
    assert(copy.Score(0) == 1 && copy.Score(1) == 1);
    puts("ok: FT3/FT5/FT10 scoring, draws, CPU exclusion, repeated results, confirmation, session reset and the game's count");
}
