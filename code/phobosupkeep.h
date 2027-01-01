/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno, src/Ext/House and src/Ext/Building, GPL-3.0-only.

#pragma once

#include <vector>

#include "_rect.h"
#include "point.h"

class BuildingClass;
class FootClass;
class TechnoClass;
class TechnoTypeClass;


// Mends the object by the InfantryGainSelfHeal or the UnitsGainSelfHeal of its house's structures, and of other houses by the
// GainSelfHeal keys.
void Gained_Healing_AI(TechnoClass & object);

// Draws the cross or the spanner of an object that these structures mend. The place is that of the pips, and the corner that of
// the health bar.
void Draw_Gained_Healing(TechnoClass const & object, Point2D const & pips, Point2D const & corner, Rect const & rect);

// Whether the jammer, which is close enough, jams this radar by the RadarJam keys.
bool Jams_Radar(TechnoClass const & jammer, BuildingClass const & radar);

// The frames between two checks of the radars for jammers, by RadarJamDelay.
int Radar_Jam_Interval(void);

// The animations of a promotion, and of an object that begins to cloak or decloak.
void Play_Promotion_Anim(TechnoClass & object, bool is_elite);
void Play_Cloak_Anim(TechnoClass & object, bool is_decloaking);

// Whether a parasite stays in an object that begins to cloak, by Cloak.KickOutParasite=no.
bool Cloak_Keeps_Parasite(TechnoClass const & victim);

// Leaves the crate of a destroyed object: that of the trigger action when there is one, or that of DropCrate.
void Leave_Crate(TechnoClass const & object);

// The announcer's line and the sound of a vehicle or a soldier that the local player sells.
void Announce_Sold_Foot(FootClass const & object);


/*
 * Which of the selected objects a deploy order leaves out, by LowDeployPriority, HighDeployPriority and DeployForbidTypes.
 */
class DeployFilterClass
{
	public:
		// Reads the objects that are selected now.
		DeployFilterClass(void);

		bool Is_Left_Out(TechnoClass const & object) const;

	private:
		std::vector<TechnoTypeClass const *> Types;
		bool IsAnyHigh = false;
		bool IsAnyNormal = false;
};
