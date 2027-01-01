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

#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "autotest.h"
#include "building.h"
#include "bullet.h"
#include "cell.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "mouse.h"
#include "phobostarget.h"
#include "rules.h"
#include "techtype.h"
#include "unit.h"
#include "warhead.h"

#include <vector>


void WarheadShotKeys::Read(CCINIClass const & ini, char const * section)
{
	EverywhereHouses.Flags = Get_Affected_Houses(ini, section, "DetonateOnAllMapObjects.AffectHouses", EverywhereHouses.Flags);
	EverywhereTargets.Flags = Get_Affected_Targets(ini, section, "DetonateOnAllMapObjects.AffectTargets", EverywhereTargets.Flags);
	KeyTable::Read(*this, ini, section);
}


// Adds the objects of one kind: those of the one type, or all when type is null.
template<class T>
static void Add_Objects(std::vector<TechnoClass *> & list, DynamicVectorClass<T *> const & objects, TechnoTypeClass const * type)
{
	for (int index = 0; index < objects.Count(); index++) {
		if (type == NULL || objects[index]->TClass == type) {
			list.push_back(objects[index]);
		}
	}
}


static std::vector<TechnoClass *> Objects_To_Burst_On(WarheadShotKeys const & keys)
{
	unsigned const kinds = keys.EverywhereTargets.Flags;
	std::vector<TechnoClass *> list;
	auto const add = [&](TechnoTypeClass const * type) {
		if ((kinds & PhobosRules::TARGET_AIRCRAFT) != 0) Add_Objects(list, Aircraft, type);
		if ((kinds & PhobosRules::TARGET_BUILDINGS) != 0) Add_Objects(list, Buildings, type);
		if ((kinds & PhobosRules::TARGET_INFANTRY) != 0) Add_Objects(list, Infantry, type);
		if ((kinds & PhobosRules::TARGET_UNITS) != 0) Add_Objects(list, Units, type);
	};
	if (keys.EverywhereTypes.Count() == 0) {
		add(NULL);
	}
	for (int index = 0; index < keys.EverywhereTypes.Count(); index++) {
		add(keys.EverywhereTypes[index]);
	}
	return(list);
}


bool BulletClass::Detonate_Everywhere(void)
{
	static WarheadTypeClass const * current = NULL;
	WarheadTypeClass const * const warhead = Warhead;
	WarheadShotKeys const & keys = warhead->Shot;
	if (current == warhead || keys.EverywhereTargets.Flags == 0 || keys.EverywhereHouses.Flags == 0) {
		return(false);
	}

	WarheadTypeClass const * const outer = current;
	current = warhead;
	HouseClass * const house = Payback != NULL ? Payback->House : CreditedHouse;
	Coord const place = PositionCoord;
	AbstractClass * const aimed = TarCom;
	int bursts = 0;
	for (TechnoClass * target : Objects_To_Burst_On(keys)) {
		// The objects stay in memory until the frame ends, so one that an earlier burst destroyed can still be asked.
		if (!target->IsActive || target->IsInLimbo || target->IsSinking || target->Strength <= 0) {
			continue;
		}
		if ((house != NULL && !Phobos_House_Allowed(keys.EverywhereHouses.Flags, house, target->House)) || keys.EverywhereSpared.Is_In_List(target->TClass)) {
			continue;
		}
		if (keys.IsEverywhereByVerses && warhead->Modifier[target->Targeting_Armor(warhead)] == 0.0) {
			continue;
		}
		bursts++;
		Coord const where = target->Get_Coord();
		if (keys.IsEverywhereFull) {
			Assign_Target(target);
			Detonate_Placed(where);
			if (!IsActive) {
				break;
			}
		} else {
			Detonate_Warhead_At(where, target, warhead, Strength, Payback, house, false, false, Class);
		}
	}
	current = outer;
	AUTOTEST_LOG("%s bursts on %d objects\n", warhead->Name(), bursts);
	if (IsActive) {
		Assign_Target(aimed);
		PositionCoord = place;
	}
	return(true);
}


void BulletClass::Land_Firer(Coord const & coord)
{
	TechnoClass * const firer = Payback;
	WarheadShotKeys const & keys = Warhead->Shot;
	TechnoClass * const target = dynamic_cast<TechnoClass *>(TarCom);
	bool const in_air = target != NULL && target->Is_Foot() && target->In_Air();

	Coord where = coord;
	Cell cell = coord.As_Cell();
	if (!keys.IsFirerForced) {
		cell = Map.Nearby_Location(cell, firer->TClass->Speed, -1, firer->TClass->MZone, false, Point2D(1, 1), true, false, false, true);
		if (Map.In_Radar(cell)) {
			where = Map[cell].Cell_Coord();
			if (Map[cell].IsUnderBridge) {
				where.Z += BRIDGE_LEPTON_HEIGHT;
			}
		}
		if (in_air) {
			where.Z = coord.Z;
		}
	}
	firer->IsOnBridge = Map.In_Radar(cell) && Map[cell].IsUnderBridge;

	if (keys.IsFirerForced) {
		ScenarioInit++;
	}
	bool const placed = firer->Unlimbo(where, firer->PrimaryFacing.Current().As_Dir256());
	if (keys.IsFirerForced) {
		ScenarioInit--;
	}
	AUTOTEST_LOG("%s lands at %d,%d from its shot, placed %d\n", firer->TClass->Name(), where.As_Cell().X, where.As_Cell().Y, placed);

	bool const select = firer->Is_Selected_When_Landed();
	if (placed) {
		if (in_air) {
			firer->IsFalling = true;
		}
		firer->Assign_Target(keys.IsFirerTargetKept ? dynamic_cast<ObjectClass *>(TarCom) : NULL);
		if (select) {
			firer->Select();
		}
	} else {
		firer->PositionCoord = where;
		int damage = firer->Strength;
		firer->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false, firer->House);
	}
}
