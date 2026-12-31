/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The attack and move script lines that Phobos adds, and what they share with its other lines.

#pragma once

#include "mission.hh"

class FootClass;
class TeamClass;
class TechnoClass;
class TechnoTypeClass;

// Works on an attack line. number counts from 10000.
void Run_Phobos_Attack_Line(TeamClass & team, int number, int argument, bool is_next);

// Works on a move line. number counts from 10050.
void Run_Phobos_Move_Line(TeamClass & team, int number, int argument);

// Tells the team of the killer that its target is destroyed, if the victim was that.
void Note_Phobos_Team_Kill(TechnoClass const & killer, TechnoClass const & victim);

// The member that picks the targets, or NULL when no member can act.
FootClass * Phobos_Team_Leader(TeamClass const & team);

// Is the object alive and on the map, outside any transport or structure?
bool Phobos_Is_Available(TechnoClass const * techno);

// The leptons within which a member counts as near.
int Phobos_Near_Distance(TeamClass const & team);

// Is the type in the list of [AITargetTypes] with that index?
bool Is_In_Target_List(TechnoTypeClass const & type, int index);

// Orders an object to a mission and starts it at once.
void Phobos_Order(FootClass & member, MissionType mission);
