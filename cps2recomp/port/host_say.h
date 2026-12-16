// SPDX-License-Identifier: GPL-3.0-only
// ArcadeRecomp addition (not cps2recomp's): the host's say in who plays an online match.
//
// The host can be asked before a player comes in, turn a player away, let friends straight in, and remove the other
// players from a running match. Arcade Launcher chooses how through the environment (a game started by itself has
// none of it and works as cps2recomp's: anyone with the code comes in):
//   ARCADERECOMP_NET_DOOR   ask (asked about everyone), open (nobody is asked about), known (the people of the
//                           file come straight in, the others are asked about), only (only the people of the file)
//   ARCADERECOMP_NET_KNOWN  the file of people played with, a name a line ("Ali#7K2Q"); a match's other players are
//                           added to it when it begins
// Tests: ARCADERECOMP_NET_TEST_ANSWERS=n,y (the answers, in turn, each ARCADERECOMP_NET_TEST_ANSWER_MS after it was
// asked: 1500 unless said) and ARCADERECOMP_NET_TEST_KICK_AT=FRAME (the host removes the others at that frame).
//
// port/netplay.cpp asks Admit and KickAsked (declared there); the game's screens use the rest.
#pragma once
#include <cstdint>
#include <string>

namespace arcaderecomp {
// Whether the game can show its question now (the waiting screen is up and someone is there to answer). While it
// cannot, a player who would be asked about is let in, as before.
void DoorCanAsk(bool can);
// The name of the player asking to join ("" if they gave none), or nullptr if nobody is asking
const char *DoorAsking();
void DoorAnswer(bool letIn);
// The host removes the other players: the match ends for them ("The host removed you from the match.")
void DoorKick();
// A match began with this player: among the people played with from now on (only a name with its tag)
void DoorRemember(const std::string &name);
// (tests) called each frame of a match
void DoorTestFrame(uint64_t frame);
}
