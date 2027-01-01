/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno/Hooks.Misc.cpp,
// src/Ext/Techno/Hooks.Pips.cpp and src/Ext/Techno/Body.Visuals.cpp, GPL-3.0-only.

#include "always.h"
#include "phobosdraw.h"

#include "_convert.h"
#include "_map.h"
#include "_palette.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "anim.h"
#include "animtype.h"
#include "classids.h"
#include "custompalette.h"
#include "foot.h"
#include "building.h"
#include "cell.h"
#include "builtype.h"
#include "draw.h"
#include "jumpjet.h"
#include "jumpjet.h"
#include "globals.h"
#include "house.h"
#include "loco.h"
#include "objectdisplay.h"
#include "phobosgeneral.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "tactical.h"
#include "techno.h"
#include "techtype.h"
#include "tiberium.h"
#include "unit.h"
#include "unittype.h"

#include <algorithm>


AnimTypeClass const * Wake_Of(TechnoTypeClass const & type, WakeKind kind)
{
	AnimTypeClass const * const wake = type.DrawKeys.Wake.Value_Or(Rule->Wake);
	switch (kind) {
		case WAKE_GRAPPLE:
			return(type.DrawKeys.GrappleWake.Value_Or(wake));
		case WAKE_SINKING:
			return(type.DrawKeys.SinkingWake.Value_Or(wake));
		default:
			return(wake);
	}
}


void Leave_Moving_Wake(LocomotionClass & locomotor, FootClass const & foot, Coord const & where)
{
	if ((Frame % 10) != 0 || !locomotor.Is_Moving_Now() || foot.IsOnBridge || foot.Get_Cell_Ptr()->Land_Type() != LAND_WATER) {
		return;
	}

	ClassID const kind = locomotor.Class_ID();
	DrawVisualKeys const & rules = Rule->DrawVisuals;
	bool by_default = true;
	if (kind == ClassID_WalkLocomotion) {
		by_default = rules.IsWalkWake;
	} else if (kind == ClassID_ShipLocomotion) {
		by_default = rules.IsShipWake;
	} else if (kind == ClassID_DriveLocomotion) {
		by_default = rules.IsDriveWake;
	} else if (kind == ClassID_HoverLocomotion) {
		by_default = rules.IsHoverWake;
	}
	if (foot.TClass->DrawKeys.MakesWake.value_or(by_default)) {
		Spawn_Wake(where, Wake_Of(*foot.TClass, WAKE_MOVING));
	}
}


int Not_Human_Death(TechnoTypeClass const & type, int of_warhead)
{
	// The random number is drawn even when the warhead then decides, as Phobos does.
	int const own = type.DrawKeys.IsDeathRandom.value_or(Rule->DrawGeneral.IsDeathRandom) ? Scen->RandomNumber(1, 5) : 1;
	return(of_warhead > 0 ? std::min(of_warhead, 5) : own);
}


bool Is_Only_Using_Land_Sequences(TechnoTypeClass const & type)
{
	return(type.DrawArt.IsOnlyLandSequences.value_or(Rule->DrawGeneral.IsOnlyLandSequences));
}


bool Is_Secondary_Fire_For_Land(TechnoTypeClass const & type)
{
	std::optional<bool> const & set = type.DrawArt.IsSecondaryFireLandOnly ? type.DrawArt.IsSecondaryFireLandOnly : Rule->DrawGeneral.IsSecondaryFireLandOnly;
	return(set ? *set : Are_Phobos_Rules());
}


Point2D Pip_Step(TechnoClass const & object)
{
	DrawVisualKeys const & rules = Rule->DrawVisuals;
	bool const is_structure = object.RTTI == RTTI_BUILDING;
	if (object.TClass->PipScale == PIPSCALE_AMMO) {
		return(Point2D(object.TClass->DrawKeys.AmmoPipSize.value_or(is_structure ? rules.StructureAmmoPipSize : rules.AmmoPipSize)));
	}
	return(Point2D(is_structure ? rules.StructurePipSize : rules.PipSize));
}


static bool Is_Weed_Eater(TechnoClass const & object)
{
	if (object.RTTI == RTTI_UNIT) {
		return(static_cast<UnitClass const &>(object).Class->IsToVeinHarvest);
	}
	return(object.RTTI == RTTI_BUILDING && static_cast<BuildingClass const &>(object).Class->IsWeeder);
}


std::vector<int> Tiberium_Pip_Frames(TechnoClass const & object, int count)
{
	DrawVisualKeys const & rules = Rule->DrawVisuals;
	bool const is_phobos = Are_Phobos_Rules();
	double const capacity = object.TClass->Capacity;

	if ((is_phobos || rules.WeedPipFrame || rules.EmptyWeedPipFrame) && Is_Weed_Eater(object)) {
		double const share = object.RTTI == RTTI_BUILDING ? object.House->Weed_Fraction() : object.Storage.Get_Total_Amount() / capacity;
		int const full = (int)(share * count + 0.5);
		std::vector<int> row(std::max(count, 0), rules.EmptyWeedPipFrame.value_or(0));
		std::fill_n(row.begin(), std::clamp(full, 0, (int)row.size()), rules.WeedPipFrame.value_or(1));
		return(row);
	}

	// Without a word from Phobos the gems go first and the other kinds are rounded together, as gamemd does.
	if (!is_phobos && rules.TiberiumPipOrder.empty() && rules.TiberiumPipFrames.empty()) {
		double const ore = object.Storage.Get_Amount(0) + object.Storage.Get_Amount(2) + object.Storage.Get_Amount(3);
		std::vector<int> const held = {(int)(ore / capacity * count + 0.5), (int)(object.Storage.Get_Amount(1) / capacity * count + 0.5)};
		return(PhobosDrawRules::Pip_Row(count, held, {1, 0}, {}, rules.EmptyTiberiumPipFrame));
	}
	std::vector<int> held;
	for (int kind = 0; kind < Tiberiums.Count(); kind++) {
		held.push_back((int)(object.Storage.Get_Amount(kind) / capacity * count + 0.5));
	}
	return(PhobosDrawRules::Pip_Row(count, held, rules.TiberiumPipOrder, rules.TiberiumPipFrames, rules.EmptyTiberiumPipFrame));
}


std::vector<PipDrawn> * PipsNoted = NULL;


void Draw_Pip(ShapeSet const * shapes, int frame, Point2D const & at, Rect const & rect)
{
	if (PipsNoted != NULL) {
		PipsNoted->push_back(PipDrawn{frame, at});
		return;
	}
	Draw_Shape(*LogicalSurface, *NormalDrawer, shapes, frame, at, rect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL));
}


Point2D Insignia_Place(TechnoClass const & object)
{
	DrawVisualKeys const & rules = Rule->DrawVisuals;
	Point2D at(0, 0);
	if (object.RTTI == RTTI_INFANTRY) {
		at = Point2D(rules.InfantryInsigniaOffset);
	} else if (object.RTTI == RTTI_BUILDING) {
		at = Point2D(rules.BuildingInsigniaOffset);
		if (rules.BuildingInsigniaCorner.Value != DrawVisualKeys::NO_CORNER) {
			at += Structure_Bracket_Place(*static_cast<BuildingClass const &>(object).Class, rules.BuildingInsigniaCorner.Value);
		}
	} else {
		at = Point2D(rules.UnitInsigniaOffset);
	}
	if (rules.IsInsigniaUsingBracketDelta) {
		at.Y += object.TClass->PixelSelectionBracketDelta;
	}
	return(at);
}


bool Is_Insignia_Wanted(TechnoClass const & object)
{
	return(!Rule->DrawVisuals.IsInsigniaForSelected || object.IsSelected || Map.HoverObject == &object);
}


bool Is_Disguise_By_Phobos(void)
{
	return(Rule->DrawGeneral.DisguiseBlinkHouses.Flags.has_value() || Are_Phobos_Rules());
}


bool Is_Disguise_Blinking_To_Player(HouseClass const & owner)
{
	if (!Is_Disguise_By_Phobos()) {
		return(owner.Is_Player_Control());
	}
	if (PlayerPtr == NULL) {
		return(false);
	}
	unsigned const houses = Rule->DrawGeneral.DisguiseBlinkHouses.Flags.value_or(PhobosRules::HOUSE_OWNER);
	if (Session.Type == GAME_NORMAL && (owner.Is_Human_Player() || owner.Is_Player_Control())) {
		return((houses & PhobosRules::HOUSE_OWNER) != 0 || ((houses & PhobosRules::HOUSE_ALLIES) != 0 && PlayerPtr->Is_Ally(&owner)));
	}
	return(PlayerPtr->IsObserver || Phobos_House_Allowed(houses, PlayerPtr, &owner));
}


RGBClass Airstrike_Line_Color(TechnoTypeClass const & type)
{
	return(type.DrawKeys.AirstrikeLineColor.value_or(Rule->DrawVisuals.AirstrikeLineColor));
}


bool Find_Gather_Picture(UnitClass const & unit, GatherPicture & picture)
{
	TechnoDrawKeys const & keys = unit.Class->DrawKeys;
	if (keys.GatherAnims.Count() == 0 && keys.GatherFrames.empty()) {
		return(false);
	}
	int const kind = (int)unit.Get_Cell_Ptr()->Tiberium_Type_Here();
	if (kind < 0) {
		return(false);
	}
	int entry = 0;
	if (!keys.GatherTiberiums.empty()) {
		auto const found = std::find(keys.GatherTiberiums.begin(), keys.GatherTiberiums.end(), kind);
		if (found == keys.GatherTiberiums.end()) {
			return(false);
		}
		entry = (int)(found - keys.GatherTiberiums.begin());
	}
	if (entry < keys.GatherAnims.Count() && keys.GatherAnims[entry] != NULL) {
		picture.Shapes = (ShapeSet const *)keys.GatherAnims[entry]->Get_Image_Data();
		picture.Drawer = Custom_Palette_Drawer(keys.GatherAnims[entry]->CustomPalette);
	}
	if (entry < (int)keys.GatherFrames.size() && keys.GatherFrames[entry] > 0) {
		picture.Frames = keys.GatherFrames[entry];
	}
	return(true);
}


UnitTypeClass const * Damaged_Vehicle_Image(UnitClass const & unit)
{
	TechnoDrawKeys const & keys = unit.Class->DrawKeys;
	PhobosTechnoKeys const & images = *unit.Class->TechnoKeys;
	if (keys.YellowWaterImage == NULL && keys.RedWaterImage == NULL && images.YellowImage == NULL && images.RedImage == NULL) {
		return(NULL);
	}
	double const health = unit.HealthRatio;
	if (health > Rule->ConditionYellow || unit.IsSimpleDeployed) {
		return(NULL);
	}
	bool const is_on_water = !unit.IsOnBridge && unit.Get_Cell_Ptr()->Land_Type() == LAND_WATER;
	TechnoTypeClass const * const yellow = is_on_water ? keys.YellowWaterImage : images.YellowImage;
	TechnoTypeClass const * const red = is_on_water ? keys.RedWaterImage : images.RedImage;
	return(static_cast<UnitTypeClass const *>(health <= Rule->ConditionRed && red != NULL ? red : yellow));
}


void ExtraTurretKeys::Read(CCINIClass const & ini, char const * section, char const * key)
{
	static constexpr int MOST_PARTS = 64;
	int const turrets = std::clamp(ini.Get_Int(section, key, (int)Turrets.size()), 0, MOST_PARTS);
	int const barrels = std::clamp(ini.Get_Int(section, "ExtraBarrelCount", (int)Barrels.size()), 0, MOST_PARTS);
	Turrets.resize(turrets, TPoint3D<int>(0, 0, 0));
	Barrels.resize(barrels, 0);
	char name[32];
	for (int index = 0; index < turrets; index++) {
		snprintf(name, sizeof(name), "ExtraTurretOffset%d", index);
		Turrets[index] = ini.Get_Offset(section, name, Turrets[index]);
	}
	for (int index = 0; index < barrels; index++) {
		snprintf(name, sizeof(name), "ExtraBarrelOffset%d", index);
		Barrels[index] = ini.Get_Int(section, name, Barrels[index]);
	}
	BurstPerTurret = turrets > 0 ? std::max(ini.Get_Int(section, "BurstPerTurret", BurstPerTurret), 0) : 0;
}


void ExtraTurretKeys::Compute_CRC(CRCEngine & crc) const
{
	for (TPoint3D<int> const & place : Turrets) {
		crc(place.X);
		crc(place.Y);
		crc(place.Z);
	}
	for (int const place : Barrels) {
		crc(place);
	}
	crc(BurstPerTurret);
}


JumpjetLean Jumpjet_Lean(FootClass const & foot, double speed, double accel, int turn)
{
	TechnoDrawKeys const & keys = foot.TClass->DrawKeys;
	DrawVisualKeys const & all = Rule->DrawVisuals;
	JumpjetLean lean;
	if (!keys.IsJumpjetTilted.value_or(all.IsJumpjetTilted) || foot.RTTI != RTTI_UNIT || speed <= 0 || !foot.IsActive || foot.Strength <= 0) {
		return(lean);
	}
	lean.Forwards = PhobosDrawRules::Forward_Lean(speed * keys.TiltForwardSpeed.value_or(all.TiltForwardSpeed), accel * keys.TiltForwardAccel.value_or(all.TiltForwardAccel));
	lean.Sideways = PhobosDrawRules::Sideways_Lean(speed * keys.TiltSidewaysSpeed.value_or(all.TiltSidewaysSpeed), turn * keys.TiltSidewaysRotation.value_or(all.TiltSidewaysRotation));
	return(lean);
}


double Air_Shadow_Scale(FootClass const & foot, TechnoTypeClass const & image, int height, bool & is_changing)
{
	static constexpr double WHOLE_SCALE = 0.98;
	static constexpr int GROUND_VEHICLE_HEIGHT = 208;
	DrawVisualKeys const & keys = Rule->DrawVisuals;
	is_changing = false;
	if (!keys.AirShadowScale && !keys.IsShadowScaledByHeight && !Are_Phobos_Rules()) {
		return(1.0);
	}
	double const wanted = keys.AirShadowScale.value_or(0.5);
	double const base = wanted > 0 ? wanted : 0.5;
	if (!keys.IsShadowScaledByHeight || base > WHOLE_SCALE) {
		return(image.IsConsideredAircraft ? PhobosDrawRules::Shadow_Scale(base, 1.0, 0.0) : 1.0);
	}
	if (height <= 0) {
		return(1.0);
	}
	int whole = image.Flight_Level();
	if (foot.RTTI == RTTI_UNIT) {
		if (Locomotor_As<JumpjetLocomotionClass>(foot.Locomotion.get()) != NULL) {
			whole = foot.TClass->JumpjetHeight;
		} else {
			whole = Rule->JumpjetCruiseHeight;
			height -= GROUND_VEHICLE_HEIGHT;
		}
	}
	whole = image.DrawKeys.ShadowHeight.value_or(whole);
	if (whole <= 0 || height <= 0) {
		return(1.0);
	}
	is_changing = true;
	return(PhobosDrawRules::Shadow_Scale(base, (double)height / whole, keys.LeastShadowScale));
}
