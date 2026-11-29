/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "lasertrail.h"

#include "autotest.h"
#include "ccini.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "laser.h"
#include "map.h"
#include "namedtypes.h"
#include "phobostarget.h"
#include "savestream.h"
#include "techno.h"
#include "techtype.h"


namespace {

NamedTypeList<LaserTrailTypeClass> LaserTrailTypes;

}


void LaserTrailTypeClass::Read_INI(CCINIClass const & ini)
{
	char const * const section = Name.c_str();
	if (!ini.Is_Present(section)) {
		return;
	}

	DrawType = Get_Phobos_Choice(ini, section, "DrawType", DrawType, PhobosRules::LASER_TRAIL_DRAW_NAMES);
	Color = ini.Get_RGBClass(section, "Color", Color);
	IsHouseColor = ini.Get_Bool(section, "IsHouseColor", IsHouseColor);
	Thickness = ini.Get_Int(section, "Thickness", Thickness);
	FadeDuration = ini.Get_Int(section, "FadeDuration", FadeDuration);
	SegmentLength = ini.Get_Int(section, "SegmentLength", SegmentLength);
	IsIgnoreVertical = ini.Get_Bool(section, "IgnoreVertical", IsIgnoreVertical);
	IsIntense = ini.Get_Bool(section, "IsIntense", IsIntense);
	IsCloakVisible = ini.Get_Bool(section, "CloakVisible", IsCloakVisible);
	IsCloakVisibleDetectedOnly = ini.Get_Bool(section, "CloakVisible.DetectedOnly", IsCloakVisibleDetectedOnly);
}


void LaserTrailTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	stream.Serialize(DrawType);
	stream.Serialize(Color);
	stream.Serialize(IsHouseColor);
	stream.Serialize(Thickness);
	stream.Serialize(FadeDuration);
	stream.Serialize(SegmentLength);
	stream.Serialize(IsIgnoreVertical);
	stream.Serialize(IsIntense);
	stream.Serialize(IsCloakVisible);
	stream.Serialize(IsCloakVisibleDetectedOnly);
}


int Laser_Trail_Type_Count(void)
{
	return(LaserTrailTypes.Count());
}


LaserTrailTypeClass const * Laser_Trail_Type(int index)
{
	return(LaserTrailTypes.Get(index));
}


int Get_Laser_Trail_Type(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return(LaserTrailTypes.Get_One(ini, section, entry, fallback, false));
}


std::vector<int> Get_Laser_Trail_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(LaserTrailTypes.Get_List(ini, section, entry, fallback, false));
}


void Declare_Laser_Trail_Types(CCINIClass const & art)
{
	LaserTrailTypes.Declare(art, "LaserTrailTypes");
}


void Read_Laser_Trail_Types(CCINIClass const & art)
{
	LaserTrailTypes.Read_All(art);
}


void Clear_Laser_Trail_Types(void)
{
	LaserTrailTypes.Clear();
}


void Serialize_Laser_Trail_Types(SaveStreamClass & stream)
{
	LaserTrailTypes.Serialize(stream);
}


/// <summary>
/// Moves one trail to a new point. The first point only starts the trail. After that, a point further than the
/// type's SegmentLength from the end of the last segment ends the trail's next segment there, which is drawn as a
/// fading house-coloured laser when visible and, under IgnoreVertical, only when it crossed the ground.
/// </summary>
void LaserTrailsClass::Extend(LaserTrailTypeClass const & type, std::optional<Coord> & last, Coord const & at, RGBClass const & color, bool visible)
{
	if (!last.has_value()) {
		last = at;
		return;
	}
	int const dx = at.X - last->X;
	int const dy = at.Y - last->Y;
	if (!PhobosRules::Trail_Segment_Due(dx, dy, at.Z - last->Z, type.SegmentLength)) {
		return;
	}
	if (visible && type.DrawType == PhobosRules::LASER_TRAIL_LASER && PhobosRules::Trail_Segment_Drawn(dx, dy, type.IsIgnoreVertical)) {
		int const duration = type.FadeDuration >= 0 ? type.FadeDuration : 64;
		LaserDrawClass * beam = new LaserDrawClass(*last, at, 0, color, RGBClass(0, 0, 0), RGBClass(0, 0, 0), duration, false, true, 1.0f, 0.0f);
		beam->IsHouseColor = true;
		beam->Thickness = type.Thickness;
		beam->IsSupported = type.IsIntense;
		AUTOTEST_LOG("laser trail %s from %d,%d,%d to %d,%d,%d\n", type.Name.c_str(), last->X, last->Y, last->Z, at.X, at.Y, at.Z);
	}
	last = at;
}


/// <summary>
/// Moves the trails of the object's art LaserTrailN entries to their mounting points. An object in limbo starts
/// its trails afresh when it comes back. A cloaked object's trail is hidden unless its type is CloakVisible; under
/// CloakVisible.DetectedOnly it shows to an enemy player only where the player's sensors reach.
/// </summary>
void LaserTrailsClass::Update_Techno(TechnoClass const * techno)
{
	std::vector<LaserTrailMount> const & own = techno->TClass->LaserTrails;
	std::vector<int> const effects = techno->AttachedEffects.Phobos.Laser_Trail_Types();
	size_t const count = own.size() + effects.size();
	if (count == 0) {
		Last.clear();
		return;
	}
	if (techno->IsInLimbo) {
		Last.assign(count, std::nullopt);
		return;
	}
	// The attached effects' trails follow the type's own; as they all start at the centre, an effect that ends only
	// moves the later ones' last points between trails at the same place.
	Last.resize(count);

	for (size_t index = 0; index < count; index++) {
		LaserTrailMount mount;
		if (index < own.size()) {
			mount = own[index];
		} else {
			mount.Type = effects[index - own.size()];
		}
		LaserTrailTypeClass const * const type = Laser_Trail_Type(mount.Type);
		if (type == nullptr) {
			continue;
		}
		bool hidden = false;
		if (techno->Cloak == CLOAKED) {
			if (!type->IsCloakVisible) {
				hidden = true;
			} else if (type->IsCloakVisibleDetectedOnly && PlayerPtr != NULL && !PlayerPtr->IsObserver && !techno->House->Is_Ally(PlayerPtr)) {
				hidden = !Map[techno->Get_Cell()].Is_Sensed(PlayerPtr);
			}
		}
		Coord const at = techno->FLH_Coord(mount.FLH, mount.IsOnTurret);
		if (techno->Cloak == UNCLOAKING && !type->IsCloakVisible) {
			Last[index] = at;
		} else {
			Extend(*type, Last[index], at, type->IsHouseColor ? techno->House->Laser_Color() : type->Color, !hidden);
		}
	}
}


// Moves a projectile's LaserTrail.Types trails from where it was to where it is; a new trail starts at from.
void LaserTrailsClass::Update_Projectile(std::vector<int> const & types, Coord const & from, Coord const & at, HouseClass const * house)
{
	if (types.empty()) {
		return;
	}
	if (Last.size() != types.size()) {
		Last.assign(types.size(), std::nullopt);
	}
	for (size_t index = 0; index < types.size(); index++) {
		LaserTrailTypeClass const * const type = Laser_Trail_Type(types[index]);
		if (type == nullptr) {
			continue;
		}
		if (!Last[index].has_value()) {
			Last[index] = from;
		}
		Extend(*type, Last[index], at, type->IsHouseColor && house != NULL ? house->Laser_Color() : type->Color, true);
	}
}


void LaserTrailsClass::Reset(void)
{
	Last.assign(Last.size(), std::nullopt);
}
