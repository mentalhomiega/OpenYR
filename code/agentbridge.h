/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>

class HouseClass;
class TechnoTypeClass;
class TriggerTypeClass;

/*
 * The agent bridge lets a program outside the game play a match one step at a time (docs/PLAYTEST.md). It
 * runs only in an unattended run started with -AUTOTEST=<script> and -AGENTBRIDGE=<pipe name>. Every
 * function here does nothing when the bridge is off, so a game without the switch plays as before.
 */

// Reads -AGENTBRIDGE=<name>, a Windows named pipe that only this computer can reach. Returns true when the
// text is that switch, whether or not the name is usable.
bool AgentBridge_Parse_Option(char const * option);

// True when the logic coverage mode (docs/PLAYTEST.md) keeps this house's objects from taking unforced damage. It is
// false in every game without the bridge, and in a bridge game that never asked for the mode.
bool AgentBridge_Protects(HouseClass const * house);

// True while the client has asked for frames without drawing. The main loop then skips its per-frame draw, which
// reads the simulation and never changes it.
bool AgentBridge_Skip_Render(void);

// Called once per game frame after the script's steps. Runs the step the client asked for, and waits for the next
// command once it is done.
void AgentBridge_Frame(void);

// A trigger sprang, a text line was shown to the player, the scenario is being cleared, or the match ended. The
// last of these answers the client and then waits for it to quit, so it does not return while a client is
// connected.
void AgentBridge_Trigger_Sprung(TriggerTypeClass const * type);
void AgentBridge_Note_Message(char const * text);
void AgentBridge_Scenario_Cleared(void);
void AgentBridge_Game_Over(bool won);

// Helpers that autotest.cpp shares with the bridge, so a placement and a type name mean the same to a script and
// to an agent. The place helper queues the player's PLACE event and returns "ok" or why it did not.
std::string AutoTest_Place_For_Agent(std::string const & name, bool at_cell, int x, int y);
TechnoTypeClass const * AutoTest_Find_Type(std::string const & name);
void AutoTest_Log_Bridge_Options(void);
