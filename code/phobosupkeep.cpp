/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno, src/Ext/House and src/Ext/Building, GPL-3.0-only.

#include "always.h"

#include "phobosupkeep.h"

#include "_convert.h"
#include "_map.h"
#include "_rules.h"
#include "_surface.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "convert.h"
#include "draw.h"
#include "foot.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "inline.h"
#include "map.h"
#include "options.h"
#include "parasite.h"
#include "partsys.h"
#include "phobosobject.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "rules.h"
#include "session.h"
#include "techno.h"
#include "techtype.h"
#include "voc.h"
#include "vox.h"

#include <algorithm>


// Whether the structures for infantry or those for vehicles mend the object, or neither.
static PhobosTechnoKeys::HealingType Gained_Healing_Type(TechnoClass const & object)
{
	if (!Rule->TechnoKeys->IsPassiveHouseHealing && object.House->Class->IsMultiplayPassive) {
		return(PhobosTechnoKeys::HEALING_NONE);
	}
	if (object.TClass->TechnoKeys->Healing != PhobosTechnoKeys::HEALING_BY_KIND) {
		return(object.TClass->TechnoKeys->Healing);
	}
	if (object.RTTI == RTTI_INFANTRY) {
		return(PhobosTechnoKeys::HEALING_INFANTRY);
	}
	if (object.RTTI == RTTI_UNIT) {
		return(object.TClass->IsOrganic ? PhobosTechnoKeys::HEALING_INFANTRY : PhobosTechnoKeys::HEALING_UNITS);
	}
	return(PhobosTechnoKeys::HEALING_NONE);
}


// The healing points that count for the house, its own and those it shares in, up to the cap.
static int Gained_Healing_Points(HouseClass const & house, bool infantry)
{
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	int points = house.Self_Heal_Points(infantry);
	bool const is_campaign = Session.Type == GAME_NORMAL;
	bool const from_player = rules.IsHealingFromPlayerControl && is_campaign && house.Is_Human_Player();
	if (from_player || rules.IsHealingFromAllies) {
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass const & other = *Houses[index];
			if (&other == &house) {
				continue;
			}
			bool const is_player = is_campaign && other.Is_Human_Player();
			if ((from_player && is_player) || (rules.IsHealingFromAllies && !is_player && other.Is_Ally(&house))) {
				points += other.Self_Heal_Points(infantry);
			}
		}
	}
	std::optional<int> const & cap = infantry ? rules.InfantryHealingCap : rules.UnitHealingCap;
	return(cap ? std::min(points, std::max(*cap, 1)) : points);
}


void Gained_Healing_AI(TechnoClass & object)
{
	if (object.Strength <= 0 || object.Strength >= object.TClass->MaxStrength) {
		return;
	}
	PhobosTechnoKeys::HealingType const healing = Gained_Healing_Type(object);
	if (healing == PhobosTechnoKeys::HEALING_NONE) {
		return;
	}
	bool const infantry = healing == PhobosTechnoKeys::HEALING_INFANTRY;
	int const frames = infantry ? Rule->SelfHealInfantryFrames : Rule->SelfHealUnitFrames;
	if (frames <= 0 || (Frame % frames) != 0) {
		return;
	}
	int const step = (infantry ? Rule->SelfHealInfantryAmount : Rule->SelfHealUnitAmount) * Gained_Healing_Points(*object.House, infantry);
	if (step <= 0) {
		return;
	}
	object.Strength = std::min(object.Strength + step, object.TClass->MaxStrength);
	AUTOTEST_LOG("structures mend %s by %d to %d\n", object.TClass->Name(), step, (int)object.Strength);
	if (object.RTTI == RTTI_BUILDING) {
		BuildingClass & building = static_cast<BuildingClass &>(object);
		building.Set_Anim_Damage_State(building.Is_Damaged_Art());
		building.Mark(MARK_CHANGE);
	}
	if (!infantry && (object.HealthRatio > Rule->ConditionYellow || object.HeightAGL < -10) && object.ParticleSystems[ATTACHED_PARTICLE_DAMAGE] != NULL) {
		object.ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
	}
}


void Draw_Gained_Healing(TechnoClass const & object, Point2D const & pips, Point2D const & corner, Rect const & rect)
{
	PhobosTechnoKeys::HealingType const healing = Gained_Healing_Type(object);
	if (healing == PhobosTechnoKeys::HEALING_NONE) {
		return;
	}
	bool const infantry = healing == PhobosTechnoKeys::HEALING_INFANTRY;
	if (Gained_Healing_Points(*object.House, infantry) <= 0) {
		return;
	}
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	int const frames = infantry ? Rule->SelfHealInfantryFrames : Rule->SelfHealUnitFrames;
	bool const blink = frames > 0 && (Frame % frames) <= 5 && object.Strength < object.TClass->MaxStrength;

	Point2D icon(0, 0);
	TPoint2D<int> shapes(0, 0);
	if (object.RTTI == RTTI_BUILDING) {
		BuildingTypeClass const & type = *static_cast<BuildingClass const &>(object).Class;
		int const half_cells = type.Height();
		shapes = rules.BuildingHealingPips;
		icon = corner + Point2D(rules.BuildingHealingOffset.X + CELL_PIXEL_W * half_cells,
			rules.BuildingHealingOffset.Y - CELL_PIXEL_W / 2 * (half_cells + type.ZHeight));
	} else {
		bool const is_soldier = object.RTTI == RTTI_INFANTRY;
		shapes = is_soldier ? rules.InfantryHealingPips : rules.UnitHealingPips;
		std::optional<TPoint2D<int>> const & offset = is_soldier ? rules.InfantryHealingOffset : rules.UnitHealingOffset;
		if (offset) {
			icon = corner + Point2D(offset->X, offset->Y + object.TClass->PixelSelectionBracketDelta);
		} else {
			icon = pips + (is_soldier ? Point2D(19, -35) : Point2D(38, -32));
		}
	}
	Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)object.Class_Of()->PipShapes, infantry ? shapes.X : shapes.Y, icon, rect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|(blink ? SHAPE_DARKEN : 0)));
}


bool Jams_Radar(TechnoClass const & jammer, BuildingClass const & radar)
{
	PhobosTechnoKeys const & keys = *jammer.TClass->TechnoKeys;
	return(Phobos_House_Allowed(keys.RadarJamHouses.value_or(Rule->TechnoKeys->RadarJamHouses), jammer.House, radar.House)
		&& !keys.RadarJamSpares.Is_In_List(radar.Class)
		&& (keys.RadarJamTypes.Count() == 0 || keys.RadarJamTypes.Is_In_List(radar.Class)));
}


// The shortest delay of all types that jam. Most rules have no such type, and then nothing asks.
int Radar_Jam_Interval(void)
{
	int & interval = TechnoTypeClass::RadarJamInterval;
	if (interval <= 0) {
		int const delay = Rule->TechnoKeys->RadarJamDelay.value_or(TICKS_PER_SECOND);
		for (int index = 0; index < TechnoTypes.Count(); index++) {
			if (TechnoTypes[index]->RadarJamRadius > 0) {
				int const own = std::max(TechnoTypes[index]->TechnoKeys->RadarJamDelay.value_or(delay), 1);
				interval = interval <= 0 ? own : std::min(interval, own);
			}
		}
		interval = std::max(interval, 1);
	}
	return(interval);
}


void Play_Promotion_Anim(TechnoClass & object, bool is_elite)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	TypeList<AnimTypeClass const *> const & elite = keys.EliteAnims.Count() > 0 ? keys.EliteAnims : rules.EliteAnims;
	TypeList<AnimTypeClass const *> const & veteran = keys.VeteranAnims.Count() > 0 ? keys.VeteranAnims : rules.VeteranAnims;
	// As in Phobos, a veteran without an animation of its own shows the elite one.
	Play_Random_Anim(!is_elite && veteran.Count() > 0 ? veteran : elite, object.Center_Coord(), object.House, &object);
}


void Play_Cloak_Anim(TechnoClass & object, bool is_decloaking)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	TypeList<AnimTypeClass const *> const & of_type = is_decloaking ? keys.DecloakAnims : keys.CloakAnims;
	Play_Random_Anim(of_type.Count() > 0 ? of_type : (is_decloaking ? rules.DecloakAnims : rules.CloakAnims), object.Center_Coord(), object.House, &object);
}


// The original game throws the parasite out (ParasiteClass::PointerExpired, 0x62A260), so only a key that is set to no keeps it.
bool Cloak_Keeps_Parasite(TechnoClass const & victim)
{
	return(!victim.IsInLimbo && victim.Strength > 0
		&& !victim.TClass->TechnoKeys->CloakKicksParasite.value_or(Rule->TechnoKeys->IsCloakKickingParasite.value_or(true)));
}


void Leave_Crate(TechnoClass const & object)
{
	int const crate = object.DeathCrate != TechnoClass::DEATH_CRATE_OF_TYPE ? object.DeathCrate : object.TClass->TechnoKeys->DropCrate;
	if (crate >= 0) {
		Map.Place_Crate(object.PositionCell, crate);
	}
}


void Announce_Sold_Foot(FootClass const & object)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	if (keys.EvaSold.empty()) {
		Speak(VOX_UNIT_SOLD);
	} else {
		Speak_Eva(keys.EvaSold.c_str());
	}
	if (keys.SellSound != VOC_NONE) {
		Sound_Effect(keys.SellSound, object.PositionCoord);
	} else {
		Sound_Effect(Rule->SellSound);
	}
}


DeployFilterClass::DeployFilterClass(void)
{
	if (CurrentObject.Count() < 2) {
		return;
	}
	for (int index = 0; index < CurrentObject.Count(); index++) {
		if (TechnoClass const * const object = CurrentObject[index]->As_TechnoClass()) {
			Types.push_back(object->TClass);
			IsAnyHigh = IsAnyHigh || object->TClass->TechnoKeys->IsHighDeployPriority;
			IsAnyNormal = IsAnyNormal || !object->TClass->TechnoKeys->IsLowDeployPriority;
		}
	}
}


bool DeployFilterClass::Is_Left_Out(TechnoClass const & object) const
{
	if (Types.empty()) {
		return(false);
	}
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	for (int index = 0; index < keys.DeployForbidTypes.Count(); index++) {
		if (std::find(Types.begin(), Types.end(), keys.DeployForbidTypes[index]) != Types.end()) {
			return(true);
		}
	}
	if (!Options.PriorityDeployFiltering) {
		return(false);
	}
	return((IsAnyHigh && !keys.IsHighDeployPriority) || (keys.IsLowDeployPriority && (IsAnyHigh || IsAnyNormal)));
}
