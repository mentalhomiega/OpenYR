/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdio>

class IPXAddressClass;
struct GlobalPacketType;

/*
 * The players of a network match compare what their games hold before the first orders run, so that a
 * match whose copies differ from the start is reported at once, with the values that differ. A player
 * who sends nothing, as a build without the check does, is not reported.
 */

// Records and logs this game's state and sends it to the other players.
void Start_State_Announce(void);

// Gives the other players' reports a short time to arrive, so that every machine judges them together.
void Start_State_Await(void);

// Takes in the report of the player at this address, the one the session's list gives him.
void Start_State_Receive(char const * name, IPXAddressClass const & address, GlobalPacketType const & packet);

// Marks as out of sync each player whose reported state differs from this one, and logs each value that
// does. A report is judged once. Answers whether this call marked any player.
bool Start_State_Judge(void);

// Writes this game's starting state and the differences found into an out-of-sync report. Answers
// whether it wrote a difference.
bool Start_State_Print(FILE * fp);

// Forgets this game's own state, which a new or loaded game replaces. Reports received are kept.
void Start_State_Forget_Local(void);

// Forgets everything, once a match is over.
void Start_State_Reset(void);
