/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

class TeamClass;
class TeamMissionClass;

// Works on a team script line with a Phobos number (MapNumbers::PhobosScriptLines). is_next is true on the first turn the
// team spends on the line. Returns false for any other number, which is left to the caller.
bool Run_Phobos_Script_Line(TeamClass & team, TeamMissionClass const & mission, bool is_next);

// Ends the line the team is on when one of its timed jumps (script lines 16000 and 16001) is due. Returns whether it did.
bool Run_Phobos_Timed_Jump(TeamClass & team);
