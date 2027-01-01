/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "warheadblast.h"

#include "phobosplayer.h"

#include "_map.h"
#include "globals.h"
#include "_rand.h"
#include "_rules.h"
#include "_tactica.h"
#include "anim.h"
#include "autotest.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "goptions.h"
#include "logic.h"
#include "mouse.h"
#include "rules.h"
#include "scenario.h"
#include "stimer.h"
#include "tactical.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vanimtype.h"
#include "warhead.h"


TypeList<AnimTypeClass const *> const & Splash_List(WarheadTypeClass const * warhead)
{
	return(warhead->Blast.Splashes.Count() > 0 ? warhead->Blast.Splashes : Rule->SplashList);
}


LandType Burst_Land_Type(WarheadTypeClass const * warhead, Coord const & coord, LandType land)
{
	if (land != LAND_WATER || warhead == NULL || warhead->Blast.IsShipsIgnored.value_or(Rule->WarheadDefault.General.IsShipsIgnored)) {
		return(land);
	}
	// A ship that is not underwater counts as land (BulletClass::Detonate, 0x469B6F).
	ObjectClass const * object = Map[coord].Cell_Occupier();
	if (object != NULL && object->RTTI == RTTI_UNIT) {
		UnitTypeClass const * type = static_cast<UnitClass const *>(object)->Class;
		if (type->IsNaval && !type->IsUnderwater) {
			return(LAND_NONE);
		}
	}
	return(land);
}


bool Create_Blast_Anims(TechnoClass * firer, WarheadTypeClass const * warhead, AnimTypeClass const * chosen, Coord const & coord, bool splashed, bool critical)
{
	WarheadBlastKeys const & keys = warhead->Blast;
	WarheadBlastKeys::AnimRules const & rules = splashed ? keys.Splash : keys.Anims;

	Coord where = coord;
	int const floor = Map.Get_Height_GL(coord);
	if (keys.IsAnimRaised) {
		where.Z = std::max(where.Z, floor);
	}
	if (floor > where.Z && !keys.IsAnimUnderground) {
		return(false);
	}

	int & wait = rules.Interval > 0 && firer != NULL ? firer->BlastAnimWait : warhead->BlastAnimWait;
	if (rules.Interval > 0 && wait > 0) {
		wait--;
		return(false);
	}
	wait = std::max(rules.Interval, 0);

	TypeList<AnimTypeClass const *> const * all = NULL;
	if (splashed) {
		all = rules.IsAll ? &Splash_List(warhead) : NULL;
	} else if (critical && warhead->Crit.Replaces_Blast_Anim()) {
		all = PhobosRules::Set_Or(warhead->Crit.AnimListCreateAll, rules.IsAll) ? &warhead->Crit.AnimList : NULL;
	} else if (rules.IsAll) {
		all = &warhead->ExplosionSet;
	}

	int const count = all != NULL ? all->Count() : 1;
	for (int index = 0; index < count; index++) {
		AnimTypeClass const * const type = all != NULL ? (*all)[index] : chosen;
		if (type == NULL) {
			continue;
		}
		Coord spot = where;
		if (rules.Has_Scatter()) {
			int const least = std::max((int)(rules.ScatterMin * CELL_LEPTON), 0);
			int const most = std::max((int)(rules.ScatterMax * CELL_LEPTON), 0);
			spot = Coord_Scatter(where, Random_Pick(std::min(least, most), std::max(least, most)));
		}
		AnimClass * const blast = new AnimClass(type, spot, 0, 1, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER), keys.AnimZAdjust.value_or(Rule->WarheadDefault.Visual.AnimZAdjust));
		blast->Set_Invoker(firer);
		if (keys.Changes_Anims()) AUTOTEST_LOG("blast anim %s of %s at %d,%d,%d adjust %d\n", type->Name(), warhead->Name(), spot.X, spot.Y, spot.Z,
			keys.AnimZAdjust.value_or(Rule->WarheadDefault.Visual.AnimZAdjust));
	}
	return(count > 0);
}


bool Shakes_Screen(WarheadTypeClass const * warhead, Coord const & coord)
{
	if (!warhead->Blast.IsShakeLocal.value_or(Rule->WarheadDefault.General.IsShakeLocal)) {
		return(true);
	}
	Point2D pixel;
	bool const seen = TacticalMap->Coord_To_Pixel(coord, pixel);
	AUTOTEST_LOG("shake of %s seen %d\n", warhead->Name(), seen);
	return(seen);
}


bool Combat_Light_Shows(WarheadTypeClass const * warhead, bool is_colored)
{
	WarheadVisualDefaults const & rules = Rule->WarheadDefault.Visual;
	int level = rules.LightDetailLevel;
	bool for_colored = rules.IsLightDetailForColored;
	if (warhead != NULL) {
		WarheadBlastKeys const & keys = warhead->Blast;
		// Only the picture depends on the roll, so it leaves the generator of the game alone.
		if (keys.LightChance < 1.0 && Sim_Random_Pick(1, 100000) > keys.LightChance * 100000.0) {
			return(false);
		}
		level = keys.LightDetailLevel.value_or(level);
		for_colored = keys.IsLightDetailForColored.value_or(for_colored);
	}
	if (PhobosPlayer.IsLightFlashHidden) {
		return(false);
	}
	return((is_colored && !for_colored) || (Options.DetailLevel >= level && Detail_Min_Frame_Rate() <= LastFramesPerSecond));
}


int Debris_Count(DebrisKeys const & keys, int least, int most)
{
	return(Scen->RandomNumber(least, keys.Is_Set() ? most : most - 1));
}


int Throw_Counted_Debris(DebrisKeys const & keys, TypeList<VoxelAnimTypeClass const *> const & types, TypeList<int> const & maximums, int & remaining, Coord const & origin, HouseClass * house)
{
	if (!keys.Is_Set()) {
		return(Throw_Voxel_Debris(types, maximums, remaining, origin, house));
	}

	int const count = std::min(types.Count(), maximums.Count());
	bool const limited = keys.IsLimited.value_or(count > 1);
	int thrown = 0;
	for (int index = 0; remaining > 0 && count > 0; index++) {
		if (index == count) {
			if (limited) {
				break;
			}
			index = 0;
		}
		int const least = keys.Minimums.empty() ? 0 : std::max(PhobosRules::List_Entry<int>(keys.Minimums, index, 0), 0);
		int const pieces = std::min(remaining, Scen->RandomNumber(least, std::max(maximums[index], 1)));
		for (int piece = 0; piece < pieces; piece++) {
			new VoxelAnimClass(types[index], origin, house);
		}
		AUTOTEST_LOG("debris type %s pieces %d\n", types[index]->Name(), pieces);
		thrown += pieces;
		remaining -= pieces;
	}
	return(thrown);
}
