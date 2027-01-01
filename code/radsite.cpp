/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "radsite.h"

#include "_map.h"
#include "_rules.h"
#include "autotest.h"
#include "building.h"
#include "bullet.h"
#include "cell.h"
#include "computerai.h"
#include "globals.h"
#include "foot.h"
#include "house.h"
#include "houstype.h"
#include "light.h"
#include "map.h"
#include "rules.h"
#include "savestream.h"
#include "warhead.h"

#include <algorithm>
#include <cmath>


DynamicVectorClass<RadSiteClass *> RadSiteClass::Sites;

namespace {

// A site found under a shot takes its level on top: any site on the cell, or with radiation types one of the same kind and reach.
bool Is_Same_Kind(int site_type, int site_spread, int type, int spread)
{
	return(!Rule->RadiationKinds.Is_Custom() || (site_type == type && site_spread == spread));
}

}


/// <summary>
/// Leaves radiation of the level given around where a shot went off (BulletClass::Detonate,
/// 0x469210). A site already centered on that cell takes the new level on top of what it has
/// left; otherwise a new site starts with a reach of spread cells.
/// </summary>
void RadSiteClass::Irradiate(Coord const & where, int spread, int level, int type, HouseClass * house, TechnoClass * firer)
{
	if (level <= 0) {
		return;
	}
	Cell const cell = where.As_Cell();
	bool const custom = Rule->RadiationKinds.Is_Custom();
	RadiationValues const values = Rule->RadiationKinds.Values(type);
	for (int index = 0; index < Sites.Count(); index++) {
		RadSiteClass * const site = Sites[index];
		bool const same_firer = site->Firer == NULL || firer == NULL || site->Firer == firer;
		if (site->BaseCell == cell && Is_Same_Kind(site->Type, site->Spread, type, spread) && same_firer) {
			site->Add(custom ? std::min(level, values.LevelMax - site->Level_Left()) : level);
			return;
		}
	}

	RadSiteClass * site = new RadSiteClass;
	site->BaseCell = cell;
	site->Spread = spread;
	site->SpreadInLeptons = spread * CELL_LEPTON_W + CELL_LEPTON_W / 2;
	site->Type = type;
	site->House = values.IsOwned ? house : NULL;
	site->Firer = values.IsInvokerKept ? firer : NULL;
	site->RadLevel = custom ? std::min(level, values.LevelMax) : level;
	site->RadDuration = values.DurationMultiple * site->RadLevel;
	site->RadTimeLeft = site->RadDuration;
	site->Light = NULL;
	Sites.Add(site);
	site->Activate();
}


/// <summary>
/// Returns the level left in the site centered on the cell (RadSiteClass::GetRadLevel, 0x65B510),
/// or -1 when no site is centered there. With radiation types, only a site of the same kind and reach counts.
/// </summary>
int RadSiteClass::Level_Centered_On(Cell const & cell, int spread, int type)
{
	for (int index = 0; index < Sites.Count(); index++) {
		RadSiteClass const * site = Sites[index];
		if (site->BaseCell == cell && Is_Same_Kind(site->Type, site->Spread, type, spread)) {
			return(site->Level_Left());
		}
	}
	return(-1);
}


int RadSiteClass::Level_Left(void) const
{
	return(RadDuration > 0 ? RadLevel * RadTimeLeft / RadDuration : 0);
}


// The part of the site's level this cell gets: all of it at the center, falling to none at the reach.
double RadSiteClass::Share(Cell const & cell) const
{
	Coord const delta = Map[BaseCell].Center_Coord() - Map[cell].Center_Coord();
	int const distance = delta.Gamemd_Length();
	if (SpreadInLeptons <= 0 || distance > SpreadInLeptons) {
		return(0.0);
	}
	return((double)(SpreadInLeptons - distance) / SpreadInLeptons * RadLevel);
}


// Adds factor times each cell's share to its radiation, which never drops below zero.
void RadSiteClass::Change_Cells(double factor)
{
	for (int y = BaseCell.Y - Spread; y <= BaseCell.Y + Spread; y++) {
		for (int x = BaseCell.X - Spread; x <= BaseCell.X + Spread; x++) {
			Cell const cell(x, y);
			if (!Map.In_Radar(cell)) {
				continue;
			}
			CellClass & cellptr = Map[cell];
			cellptr.RadLevel = std::max(cellptr.RadLevel + Share(cell) * factor, 0.0);
		}
	}
}


/// <summary>
/// Starts the site's fade and lights its cells (RadSiteClass::Activate, 0x65B580). The light
/// reaches as far as the radiation, with RadLevel times RadLightFactor intensity and RadColor
/// times RadTintFactor tint, each capped at 2000.
/// </summary>
void RadSiteClass::Activate(void)
{
	RadiationValues const values = Rule->RadiationKinds.Values(Type);
	LevelTimer = values.LevelDelay;
	LightTimer = values.LightDelay;
	StepsLeft = -1;

	Intensity = (int)std::min(RadLevel * values.LightFactor, 2000.0);
	Red = (int)std::min(values.Color.Get_Red() * 1000 / 255 * values.TintFactor, 2000.0);
	Green = (int)std::min(values.Color.Get_Green() * 1000 / 255 * values.TintFactor, 2000.0);
	Blue = (int)std::min(values.Color.Get_Blue() * 1000 / 255 * values.TintFactor, 2000.0);
	LevelSteps = std::max(RadDuration / values.LevelDelay, 1);
	IntensityDecrement = Intensity / std::max(RadDuration / values.LightDelay, 1);

	if (Light == NULL) {
		Light = new LightSourceClass(Map[BaseCell].Center_Coord(), SpreadInLeptons, Intensity, Red, Green, Blue);
		Light->Enable(true);
	} else {
		Light->Intensity = Intensity;
		Light->RedTint = Red;
		Light->GreenTint = Green;
		Light->BlueTint = Blue;
		Light->Recalculate_Affected_Cells(true);
	}
	Change_Cells(1.0);
}


/// <summary>
/// Adds the level given to what the site has left and restarts its fade (RadSiteClass::Add,
/// 0x65B530).
/// </summary>
void RadSiteClass::Add(int level)
{
	RadiationValues const values = Rule->RadiationKinds.Values(Type);
	int const left = Level_Left();
	Change_Cells(-(double)(RadTimeLeft / values.LevelDelay + 1) / LevelSteps);
	RadLevel = left + level;
	RadDuration = values.DurationMultiple * RadLevel;
	RadTimeLeft = RadDuration;
	Activate();
}


/// <summary>
/// Fades the site by one frame (RadSiteClass::Update, 0x65B800): every RadLevelDelay frames its
/// cells lose one step of radiation, and every RadLightDelay frames its light dims one step.
/// </summary>
/// <returns>bool; Has the site run out?</returns>
bool RadSiteClass::Update(void)
{
	RadTimeLeft--;
	if (--LevelTimer <= 0) {
		Change_Cells(-1.0 / LevelSteps);
		LevelTimer = Rule->RadiationKinds.Values(Type).LevelDelay;
		StepsLeft = RadTimeLeft / LevelTimer;
	}
	if (--LightTimer <= 0 && Light != NULL && RadDuration > 0) {
		Light->Intensity = std::max(Light->Intensity - IntensityDecrement, 0);
		Light->RedTint = Red * std::max(RadTimeLeft, 0) / RadDuration;
		Light->GreenTint = Green * std::max(RadTimeLeft, 0) / RadDuration;
		Light->BlueTint = Blue * std::max(RadTimeLeft, 0) / RadDuration;
		Light->Recalculate_Affected_Cells(true);
		LightTimer = Rule->RadiationKinds.Values(Type).LightDelay;
	}
	return(RadTimeLeft < 1);
}


// The level an object on the cell takes from this site: the whole share until the site's first step down, then the share of the
// steps left.
int RadSiteClass::Level_At(Cell const & cell) const
{
	double const share = Share(cell);
	return(std::max(StepsLeft < 0 ? (int)share : (int)(share / LevelSteps * StepsLeft), 0));
}


// Deals one dose of the site's radiation. Returns false when the object did not live through it.
bool RadSiteClass::Hurt(TechnoClass * object, int damage) const
{
	RadiationValues const values = Rule->RadiationKinds.Values(Type);
	int const before = object->Strength;
	AUTOTEST_LOG("radiation %s reaches %s %s with %d by %s of %s\n", Rule->RadiationKinds.Name(Type), object->Class_Of()->Name(), object->House->Class->Name(), damage,
		Firer != NULL ? Firer->Class_Of()->Name() : "-", House != NULL ? House->Class->Name() : "-");
	if (values.IsWarheadDetonated) {
		Detonate_Warhead_At(object->Center_Coord(), object, values.SiteWarhead, damage, Firer, House, values.IsWarheadDetonatedFull, values.SiteWarhead->IsBright);
		return(object->IsActive && object->Strength > 0);
	}
	ResultType const result = object->Take_Damage(damage, 0, values.SiteWarhead, Firer, false, true, House);
	AUTOTEST_LOG("radiation took %d\n", before - (int)object->Strength);
	return(result != RESULT_DESTROYED);
}


// Applies the sites that reach a cell to an object on it: type by type, the strongest site first, until LevelMax of the type is
// reached. counts limits how often a site hurts a structure. Returns false when the object died.
bool RadSiteClass::Radiate(TechnoClass * object, Cell const & cell, std::map<RadSiteClass const *, int> * counts)
{
	struct Dose
	{
		RadSiteClass const * Site;
		int Level;
	};
	std::vector<std::vector<Dose>> doses;

	for (int index = 0; index < Sites.Count(); index++) {
		RadSiteClass const * const site = Sites[index];
		if (abs(site->BaseCell.X - cell.X) > site->Spread || abs(site->BaseCell.Y - cell.Y) > site->Spread) {
			continue;
		}
		int const level = site->Level_At(cell);
		RadiationValues const values = Rule->RadiationKinds.Values(site->Type);
		int const delay = counts != NULL ? values.BuildingApplicationDelay : values.ApplicationDelay;
		if (level <= 0 || values.SiteWarhead == NULL || delay <= 0 || Frame % delay != 0) {
			continue;
		}
		if (counts != NULL && values.BuildingDamageMaxCount > 0) {
			if ((*counts)[site] >= values.BuildingDamageMaxCount) {
				continue;
			}
			(*counts)[site]++;
		}
		auto const same = std::ranges::find_if(doses, [site](std::vector<Dose> const & entry) {return(entry.front().Site->Type == site->Type);});
		if (same != doses.end()) {
			same->push_back({site, level});
		} else {
			doses.push_back({{site, level}});
		}
	}

	for (std::vector<Dose> & type : doses) {
		std::ranges::stable_sort(type, [](Dose const & left, Dose const & right) {return(left.Level > right.Level);});
		RadiationValues const values = Rule->RadiationKinds.Values(type.front().Site->Type);
		int left = values.LevelMax;
		for (Dose const & dose : type) {
			if (!dose.Site->Hurt(object, (int)(std::min(dose.Level, left) * values.LevelFactor))) {
				return(false);
			}
			if (dose.Level >= left) {
				break;
			}
			left -= dose.Level;
		}
	}
	return(true);
}


void RadSiteClass::Radiate_Foot(FootClass * foot)
{
	if (Sites.Count() > 0 && !foot->IsBeingWarpedOut) {
		Radiate(foot, foot->Get_Cell(), NULL);
	}
}


void RadSiteClass::Radiate_Building(BuildingClass * building)
{
	if (Sites.Count() == 0 || building->IsInLimbo || building->IsBeingWarpedOut || building->Is_Immune_To_Radiation()) {
		return;
	}
	std::map<RadSiteClass const *, int> counts;
	Cell const corner = building->Get_Cell();
	for (Cell const * offset = building->Occupy_List(); *offset != REFRESH_EOL; offset++) {
		Cell const cell = corner + *offset;
		if (Map.In_Radar(cell) && !Radiate(building, cell, &counts)) {
			return;
		}
	}
}


void RadSiteClass::Update_All(void)
{
	for (int index = Sites.Count() - 1; index >= 0; index--) {
		RadSiteClass * site = Sites[index];
		if (site->Update()) {
			Sites.Delete_Index(index);
			delete site->Light;
			delete site;
		}
	}
}


/// <summary>
/// Removes every site, as when a scenario ends. The lights go with the scenario's own.
/// </summary>
void RadSiteClass::Clear_All(void)
{
	for (int index = 0; index < Sites.Count(); index++) {
		delete Sites[index];
	}
	Sites.Clear();
}


void RadSiteClass::Detach_All(void const * target)
{
	for (int index = 0; index < Sites.Count(); index++) {
		if (Sites[index]->Light == target) {
			Sites[index]->Light = NULL;
		}
		if (Sites[index]->Firer == target) {
			Sites[index]->Firer = NULL;
		}
	}
}


void RadSiteClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(BaseCell);
	stream.Serialize(Spread);
	stream.Serialize(SpreadInLeptons);
	stream.Serialize(RadLevel);
	stream.Serialize(LevelSteps);
	stream.Serialize(Intensity);
	stream.Serialize(IntensityDecrement);
	stream.Serialize(Red);
	stream.Serialize(Green);
	stream.Serialize(Blue);
	stream.Serialize(RadDuration);
	stream.Serialize(RadTimeLeft);
	stream.Serialize(LevelTimer);
	stream.Serialize(LightTimer);
	// gamemd's RadSiteClass::Load restarts both timers, so there a loaded site fades one step on its first update.
	stream.Serialize(Light);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Type);
		stream.Serialize(StepsLeft);
		stream.Serialize(House);
		stream.Serialize(Firer);
	}
}


void RadSiteClass::Serialize_All(SaveStreamClass & stream)
{
	int count = Sites.Count();
	stream.Serialize(count);
	if (stream.Is_Loading()) {
		Clear_All();
		for (int index = 0; index < count; index++) {
			Sites.Add(new RadSiteClass);
		}
	}
	for (int index = 0; index < count; index++) {
		Sites[index]->Serialize(stream);
	}
}
