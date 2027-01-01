/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Foot/Body.cpp and src/New/Type/Affiliated/TiberiumEaterTypeClass.cpp, GPL-3.0-only.

#include "always.h"

#include "phobosoreeater.h"

#include "phobosobject.h"
#include "_map.h"
#include "_rules.h"
#include "anim.h"
#include "animtype.h"
#include "autotest.h"
#include "cell.h"
#include "flyingtext.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "inline.h"
#include "map.h"
#include "phobosrules.h"
#include "phobostechno.h"
#include "rules.h"
#include "techtype.h"
#include "tiberium.h"

#include <algorithm>


// Of eight animations the one for the facing of the object plays, and otherwise one at random.
static void Play_Eater_Anim(FootClass & eater, TypeList<AnimTypeClass const *> const & anims, Coord const & where, bool is_moving)
{
	FootClass * const holder = is_moving ? &eater : NULL;
	if (anims.Count() != FACING_COUNT) {
		Play_Random_Anim(anims, where, eater.House, holder);
		return;
	}
	int const facing = (Dir_Facing(eater.PrimaryFacing.Current().As_Dir256()) + 1) % FACING_COUNT;
	TypeList<AnimTypeClass const *> for_facing;
	for_facing.Add(anims[facing]);
	Play_Random_Anim(for_facing, where, eater.House, holder);
}


// Eats at one cell. Returns whether there was ore.
static bool Eat_Ore(FootClass & eater, OreEaterKeys const & keys, TPoint2D<int> const & offset, int purifiers)
{
	Coord const where = eater.FLH_Coord(TPoint3D<int>(offset.X * CELL_LEPTON_W, offset.Y * CELL_LEPTON_H, 0), false);
	if (!Map.In_Radar(where)) {
		return(false);
	}
	CellClass & cell = Map[where];
	TiberiumType const kind = cell.Tiberium_Type_Here();
	if (kind == TIBERIUM_NONE) {
		return(false);
	}

	int const present = cell.OverlayData + 1;
	int const amount = keys.AmountPerCell > 0 ? std::min(keys.AmountPerCell, present) : present;
	cell.Reduce_Tiberium(amount);
	int const value = PhobosRules::Eaten_Ore_Value(amount, Tiberiums[kind]->CreditValue, keys.Multiplier, purifiers, Rule->PurifierBonus);
	eater.House->Earn_Money(value);
	AUTOTEST_LOG("ore eater %s takes %d of kind %d at %d,%d for %d\n", eater.TClass->Name(), amount, (int)kind, cell.CellID.X, cell.CellID.Y, value);
	if (keys.IsShown) {
		Coord centre = cell.Center_Coord();
		centre.Z = std::max(centre.Z, eater.PositionCoord.Z);
		Add_Flying_Money(value, &eater, eater.House, keys.ShownHouses, centre, Point2D(keys.ShownOffset.X, keys.ShownOffset.Y));
	}

	bool const has_own = kind < (int)keys.KindAnims.size() && keys.KindAnims[kind].Count() > 0;
	TypeList<AnimTypeClass const *> const & anims = has_own ? keys.KindAnims[kind] : keys.Anims;
	if (anims.Count() > 0) {
		Play_Eater_Anim(eater, anims, where, keys.IsAnimMoving);
	}
	return(true);
}


void Ore_Eater_AI(FootClass & eater)
{
	OreEaterKeys const & keys = eater.TClass->TechnoKeys->OreEater;
	int & wait = eater.TechnoState->OreEaterWait;
	if (eater.IsInLimbo || eater.House == NULL || (!keys.IsWorkingUnderEMP && (eater.IsDeactivated || eater.StunDuration > 0))) {
		return;
	}
	if (wait > 0 && --wait > 0) {
		return;
	}

	int const purifiers = eater.House->Ore_Purifiers();
	bool has_eaten = false;
	if (keys.Cells.empty()) {
		has_eaten = Eat_Ore(eater, keys, TPoint2D<int>(0, 0), purifiers);
	}
	for (TPoint2D<int> const & offset : keys.Cells) {
		has_eaten = Eat_Ore(eater, keys, offset, purifiers) || has_eaten;
	}
	if (has_eaten) {
		wait = keys.Delay;
	}
}
