/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Infantry and src/Ext/InfantryType, GPL-3.0-only.

#pragma once

#include "do.hh"
#include "point.h"

#include <optional>

class InfantryClass;
class InfantryTypeClass;
class WarheadTypeClass;


// Reads the rate keys of the sequences and the mountings for a prone and a deployed soldier from the art section of the type.
void Read_Infantry_Art(InfantryTypeClass & type);

// Where a prone or deployed soldier's weapon is mounted. Without a place of its own for the stance it is the normal one.
// A place for one shot of a burst is used without the sideways flip of every second shot.
struct StanceMounting
{
	std::optional<TPoint3D<int>> Place;
	// The stance leaves out the places for the shots of a burst of the normal stance.
	bool HasStance = false;
	bool IsForShot = false;
};
StanceMounting Stance_Mounting(InfantryClass const & soldier, int which);

// The frames between two stages of the sequence, by its rate keys or else at the rate given.
int Sequence_Rate(InfantryTypeClass const & type, DoType sequence, int rate, bool follows_speed);
