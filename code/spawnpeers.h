/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "peercheck.h"

struct GlobalPacketType;

// Sends every other player of a launch-file match the facts the others judge, once the connections are open.
void Peers_Announce(PeerCheck::Mode mode);

// Takes in the report of the player in the given seat of the session's list.
void Peers_Receive(int seat, GlobalPacketType const & packet);

// Judges every other player's report before the first frame. Answers false after telling the player why
// when the match must not start.
bool Peers_Verify(void);

// Judges a report that arrived after Peers_Verify, from a player whose network opened late. The wait for the first frame
// asks this. Answers true after telling the player why when the match must end.
bool Peers_Refuse_Late(void);

// True once a match's peer check found that every other player reported and runs the same
// development switches as this machine, the autotest harness among them. Only then may the harness
// change the game state of this copy alone in a network game, as the netsync tests expect.
bool Peers_Harness_Agreed(void);
