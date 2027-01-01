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

#include "unitservice.h"

#include "_map.h"
#include "_rand.h"
#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "animtype.h"
#include "building.h"
#include "ccrand.h"
#include "cell.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "jumpjet.h"
#include "phobostarget.h"
#include "rules.h"
#include "scenario.h"
#include "inline.h"
#include "unit.h"
#include "unittype.h"


/// <summary>
/// The houses that see what this object sees for its owner: those RevealHouses names, for the type, its country or all, or
/// without the key the owner and the houses it shares its sight with.
/// </summary>
HouseSet TechnoClass::Own_Look_Viewers(void) const
{
	std::optional<unsigned> flags = TClass->Unit.Service.RevealHouses.Flags;
	if (!flags) {
		flags = House->Class->RevealHouses.Flags;
	}
	if (!flags) {
		flags = Rule->UnitDefault.Visual.RevealHouses.Flags;
	}
	if (!flags) {
		return(House->Sight_Viewers());
	}
	HouseSet viewers;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Phobos_House_Allowed(*flags, House, Houses[index])) {
			viewers.Set(Houses[index]);
		}
	}
	return(viewers);
}


bool Is_Hidden_On_Radar(TechnoClass const & techno)
{
	if (PlayerPtr == NULL) {
		return(true);
	}
	std::optional<unsigned> const & flags = techno.TClass->Unit.Service.RadarHiddenFrom.Flags;
	return(flags ? Phobos_House_Allowed(*flags, techno.House, PlayerPtr) : !PlayerPtr->Is_Ally(&techno));
}


bool Is_Unfinished_Without_Blast(TechnoClass const & techno)
{
	return(techno.RTTI == RTTI_BUILDING && (techno.Mission == MISSION_CONSTRUCTION || techno.Mission == MISSION_DECONSTRUCTION)
		&& !techno.TClass->Unit.Service.IsExplodingInBuildup.value_or(Rule->UnitDefault.General.IsExplodingInBuildup));
}


AnimTypeClass const * Wreck_Anim(TechnoClass const & techno)
{
	TypeList<AnimTypeClass const *> const & anims = techno.TClass->DestroyAnim;
	if (techno.TClass->Unit.Service.IsDestroyAnimRandom.value_or(Rule->UnitDefault.General.IsDestroyAnimRandom)) {
		return(anims.Pick(Scen->RandomNumber));
	}
	int const count = anims.Count();
	if (count < 8) {
		return(anims[0]);
	}
	return(anims[count % 2 == 0 ? (int)techno.PrimaryFacing.Current().As_Dir256() * (count - 1) / 256 : count - 1]);
}


AnimTypeClass const * Warp_Anim(TypeList<AnimTypeClass const *> const & anims, TypeList<AnimTypeClass const *> const & others, AnimTypeClass const * fallback)
{
	TypeList<AnimTypeClass const *> const & list = anims.Count() > 0 ? anims : others;
	if (list.Count() == 0) {
		return(fallback);
	}
	return(list.Count() == 1 ? list[0] : list[Scen->RandomNumber(0, list.Count() - 1)]);
}


void Add_Unit_Power(HouseClass & house)
{
	if (!Rule->UnitDefault.General.IsUnitPowerCounted) {
		return;
	}
	auto const add = [&house](auto const & types) {
		for (int index = 0; index < types.Count(); index++) {
			int const power = types[index]->Unit.Service.Power;
			if (power != 0) {
				(power > 0 ? house.Power : house.Drain) += std::abs(power) * house.Active_Count(types[index]);
			}
		}
	};
	add(InfantryTypes);
	add(UnitTypes);
	add(AircraftTypes);
}


bool Ignores_Buildings_In_Climb(TechnoTypeClass const & type)
{
	return(type.Unit.Service.IsClimbIgnoringBuildings.value_or(Rule->UnitDefault.General.IsClimbIgnoringBuildings));
}


std::string Select_Group_Of(TechnoClass const & techno)
{
	std::string group = techno.TClass->Select_Group();
	if (Rule->UnitDefault.General.IsSelectByGunnerMode && techno.TClass->IsGunner) {
		group += ':' + std::to_string(techno.CurrentWeaponNumber);
	}
	return(group);
}


/// <summary>
/// Can a team take this type where its task force names the other one? TeamMember.ConsideredAs lists the types it stands in for.
/// </summary>
bool TechnoTypeClass::Serves_As(TechnoTypeClass const * type) const
{
	return(type == this || Unit.Service.TeamTypes.Is_In_List(type));
}


/// <summary>
/// Does this structure of a computer player wait while another one that builds the same kind is at work? It does with
/// AllowParallelAIQueues=no (Ares), and where ForbidParallelAIQueues names its kind or the type (Phobos).
/// </summary>
bool BuildingClass::Builds_Alone(TechnoTypeClass const * type) const
{
	UnitControlDefaults const & control = Rule->UnitDefault.Control;
	if (!Rule->IsAllowParallelAIQueues || (type != NULL && type->Unit.Service.IsBuiltAlone)) {
		return(true);
	}
	switch (Class->ToBuild) {
		case RTTI_INFANTRYTYPE:
			return(control.IsInfantryBuiltAlone);
		case RTTI_UNITTYPE:
			return(Class->IsNaval ? control.IsShipBuiltAlone : control.IsVehicleBuiltAlone);
		case RTTI_AIRCRAFTTYPE:
			return(control.IsAircraftBuiltAlone);
		case RTTI_BUILDINGTYPE:
			return(control.IsBuildingBuiltAlone);
		default:
			return(false);
	}
}


/// <summary>
/// Does this harvester of a person go on guarding an area instead of going back to the ore (Harvester.CanGuardArea)?
/// </summary>
bool FootClass::Is_Guarding_Miner(void)
{
	ServiceKeys const & keys = TClass->Unit.Service;
	return(keys.IsGuardingMiner && House->Is_Human_Player() && (!keys.IsGuardingMinerWithTarget || TarCom != NULL || Target_Something_Nearby(PositionCoord, THREAT_AREA)));
}


/// <summary>
/// The height a jumpjet has to clear with JumpjetClimbPredictHeight: that of the highest cell on its way, up to five cells ahead.
/// </summary>
/// <param name="is_way_clear">Set when it is already high enough for the next cell, so that it does not have to stop and climb.</param>
int JumpjetLocomotionClass::Predicted_Flight_Level(bool & is_way_clear) const
{
	bool const bare = Ignores_Buildings_In_Climb(*LinkedTo->TClass);
	auto const height_at = [bare](Coord const & coord) {
		CellClass const & cell = Map[coord];
		int const top = bare ? Map.Get_Height_GL(coord) : (int)cell.Occupier_Height();
		return(top + (!bare && cell.IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0));
	};

	is_way_clear = false;
	Coord const from = LinkedTo->PositionCoord;
	int highest = height_at(from);
	if (CurrentSpeed <= 0) {
		return(highest);
	}

	int reach = CELL_LEPTON_W;
	if (!Facing.Is_Rotating() && LinkedTo->NavCom != NULL) {
		reach = std::min(5 * CELL_LEPTON_W, LinkedTo->Distance(LinkedTo->NavCom));
	}
	int const steps = reach / (CELL_LEPTON_W / 2) + 1;
	for (int step = 1; step <= steps; step++) {
		Coord const ahead = Move_Coord(from, Facing.Current(), (double)reach * step / steps);
		if (!Map.In_Radar(ahead)) {
			break;
		}
		highest = std::max(highest, height_at(ahead));
		if (step == std::min(2, steps)) {
			is_way_clear = from.Z - highest >= LinkedTo->TClass->JumpjetHeight;
		}
	}
	return(highest);
}
