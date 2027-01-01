/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/New/Type/DigitalDisplayTypeClass.cpp,
// src/New/Type/SelectBoxTypeClass.cpp and src/Ext/Techno/Body.Visuals.cpp, GPL-3.0-only.

#include "always.h"

#include "objectdisplay.h"

#include "_convert.h"
#include "_map.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "crc.h"
#include "custompalette.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "factory.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "infatype.h"
#include "keptshape.h"
#include "map.h"
#include "namedtypes.h"
#include "passengerdeletion.h"
#include "phobosplayer.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "shapeset.h"
#include "super.h"
#include "tactical.h"
#include "techno.h"
#include "techtype.h"
#include "tiberium.h"
#include "uicolors.h"
#include "xsurface.h"

#include <algorithm>


Point2D Structure_Bracket_Place(BuildingTypeClass const & type, unsigned corner)
{
	Coord const dim = type.Lepton_Dimensions();
	Point2D const top = TacticalMap->Coord_To_Pixel_Absolute(Coord(-dim.X / 2, dim.Y / 2, dim.Z));
	int const height = type.Height(false);
	int const edge = height * 7 + height / 2;
	ObjectDisplayRules::Place const place = ObjectDisplayRules::Structure_Place(corner, type.Width(), height, dim.Z * 12 / LEVEL_LEPTON_H);
	return(Point2D(place.X + top.X + 3 + edge * 4, place.Y + top.Y + 4 - edge * 2));
}


namespace {

NamedTypeList<DigitalDisplayTypeClass> DigitalDisplayTypes;
NamedTypeList<SelectBoxTypeClass> SelectBoxTypes;

// What a display shows. Nothing is shown with a negative value or without a maximum.
struct Reading
{
	int Value = -1;
	int Maximum = 0;
};


Reading Timer_Reading(CDTimerClass<FrameTimerClass> const & timer)
{
	return(Reading{timer.Value(), timer.Total()});
}


// Another player sees the health a disguised object would have as what it looks like.
Reading Health_Reading(TechnoClass const & object)
{
	TechnoTypeClass const & type = *object.TClass;
	Reading reading{object.Strength, type.MaxStrength};
	if (object.DisguiseType != NULL && !object.House->Is_Ally(PlayerPtr)
		&& type.Display.IsFakeHealth.value_or(Rule->ObjectDisplay.IsFakeHealth)) {
		int const maximum = object.DisguiseType->MaxStrength;
		reading.Value = (int)((double)reading.Value / reading.Maximum * maximum);
		reading.Maximum = maximum;
	}
	return(reading);
}


Reading Spawns_Reading(TechnoClass const & object, int index)
{
	if (!object.SpawnManager.has_value() || object.TClass->Spawns == NULL) {
		return(Reading{});
	}
	SpawnManagerClass const & spawns = *object.SpawnManager;
	int const count = index == 1 ? spawns.Docked_Count() : (index == 2 ? spawns.Launching_Count() : spawns.Alive_Count());
	return(Reading{count, object.TClass->SpawnsNumber});
}


Reading Gattling_Timer_Reading(TechnoClass const & object)
{
	if (!object.TClass->IsGattling) {
		return(Reading{});
	}
	int const * const stages = object.Gattling_Stages();
	int const stage = object.CurrentGattlingStage;
	int const before = stage > 0 ? stages[stage - 1] : 0;
	return(Reading{object.GattlingValue - before, stages[stage] - before});
}


Reading Auto_Death_Reading(TechnoClass const & object)
{
	AutoDeathRules const & rules = object.TClass->AutoDeath;
	if (!rules.Is_Set()) {
		return(Reading{});
	}
	if (rules.AfterDelay > 0) {
		return(object.AutoDeathFrame >= 0 ? Reading{std::max(object.AutoDeathFrame - Frame, 0), rules.AfterDelay} : Reading{});
	}
	return(rules.OnAmmoDepletion ? Reading{object.Ammo, object.TClass->MaxAmmo} : Reading{});
}


// Index 0 is the first super weapon the structure gives, 1 and 2 are SuperWeapon and SuperWeapon2, and 3 on are SuperWeapons.
Reading Super_Reading(BuildingClass const * building, int index)
{
	if (building == NULL) {
		return(Reading{});
	}
	BuildingTypeClass const & type = *building->Class;
	int const first_listed = type.SuperWeaponList.Count() > 0 ? type.SuperWeaponList[0] : (int)SUPER_NONE;
	int super = SUPER_NONE;
	if (index == 1) {
		super = type.SuperWeapon;
	} else if (index == 2) {
		super = type.SuperWeapon2;
	} else if (index > 2 && index - 3 < type.SuperWeaponList.Count()) {
		super = type.SuperWeaponList[index - 3];
	} else {
		super = type.SuperWeapon != SUPER_NONE ? (int)type.SuperWeapon : (type.SuperWeapon2 != SUPER_NONE ? (int)type.SuperWeapon2 : first_listed);
	}
	SuperClass const * const weapon = super != SUPER_NONE ? building->House->Find_Super((SuperWeaponType)super) : NULL;
	return(weapon != NULL ? Timer_Reading(weapon->Control) : Reading{});
}


// Index 1 is the production of the primary factory and 2 that of defenses. With 0 it is the first of them that builds.
FactoryClass * Shown_Factory(BuildingClass const & building, int index)
{
	HouseClass const & house = *building.House;
	RTTIType const kind = building.Class->ToBuild;
	if (!house.Is_Human_Player()) {
		return(index != 2 ? building.Factory : NULL);
	}
	if (!building.IsLeader || kind == RTTI_NONE) {
		return(NULL);
	}
	FactoryClass * const defenses = kind == RTTI_BUILDINGTYPE ? house.Fetch_Factory(kind, BUILDCAT_COMBAT, false) : NULL;
	if (index == 2) {
		return(defenses);
	}
	FactoryClass * const factory = house.Fetch_Factory(kind, BUILDCAT_DONTCARE, building.Class->IsNaval);
	return(index == 1 || (factory != NULL && factory->Get_Object() != NULL) || defenses == NULL ? factory : defenses);
}


Reading Factory_Reading(BuildingClass const * building, int index)
{
	FactoryClass * const factory = building != NULL ? Shown_Factory(*building, index) : NULL;
	return(factory != NULL && factory->Get_Object() != NULL ? Reading{factory->Completion(), FactoryClass::STEP_COUNT} : Reading{});
}


Reading Passenger_Kill_Reading(TechnoClass const & object)
{
	return(object.TClass->PassengerDeletion.Is_Active() && object.PassengerDeletion.IsRunning
		? Reading{object.PassengerDeletion.Left, Passenger_Deletion_Time(&object)} : Reading{});
}


Reading Experience_Reading(TechnoClass const & object)
{
	double const rank = Rule->VeteranRatio * object.TClass->Cost_Of();
	return(Reading{(int)(object.Veterancy.Experience * rank), (int)(2.0 * rank)});
}


Reading Object_Reading(TechnoClass const & object, DigitalDisplayTypeClass const & display)
{
	TechnoTypeClass const & type = *object.TClass;
	BuildingClass const * const building = object.As_BuildingClass();
	int const index = display.InfoIndex;

	switch (display.Info.Value) {
		case DigitalDisplayTypeClass::INFO_SHIELD:
			return(object.Shield.Type() != NULL && !object.Shield.Is_Broken_And_Non_Respawning() ? Reading{object.Shield.Strength_Left(), object.Shield.Type()->Strength} : Reading{});

		case DigitalDisplayTypeClass::INFO_AMMO:
			return(Reading{object.Ammo, type.MaxAmmo});

		case DigitalDisplayTypeClass::INFO_MIND_CONTROL:
			return(object.CaptureManager.has_value() ? Reading{object.CaptureManager->Controlled_Count(), object.CaptureManager->Max_Nodes()} : Reading{});

		case DigitalDisplayTypeClass::INFO_SPAWNS:
			return(Spawns_Reading(object, index));

		case DigitalDisplayTypeClass::INFO_PASSENGERS:
			return(Reading{object.Cargo.How_Many(), type.Max_Passengers()});

		case DigitalDisplayTypeClass::INFO_TIBERIUM:
			return(Reading{index > 0 && index <= Tiberiums.Count() ? object.Storage.Get_Amount(index - 1) : object.Storage.Get_Total_Amount(), type.Capacity});

		case DigitalDisplayTypeClass::INFO_EXPERIENCE:
			return(Experience_Reading(object));

		case DigitalDisplayTypeClass::INFO_OCCUPANTS:
			return(building != NULL && building->Class->IsCanBeOccupied ? Reading{building->Occupants.Count(), building->Class->MaxNumberOccupants} : Reading{});

		case DigitalDisplayTypeClass::INFO_GATTLING_STAGE:
			return(type.IsGattling ? Reading{object.GattlingValue > 0 ? object.CurrentGattlingStage + 1 : 0, type.WeaponStages} : Reading{});

		case DigitalDisplayTypeClass::INFO_ROF:
			return(object.Is_Weapon_Equipped() ? Timer_Reading(object.Arm) : Reading{});

		case DigitalDisplayTypeClass::INFO_RELOAD:
			if (type.MaxAmmo <= 0) {
				return(Reading{});
			}
			return(Reading{object.Ammo >= type.MaxAmmo ? 0 : object.Reload.Value(),
				object.Reload.Total() > 0 ? object.Reload.Total() : (object.Ammo > 0 || type.EmptyReloadDelay <= 0 ? type.ReloadDelay : type.EmptyReloadDelay)});

		case DigitalDisplayTypeClass::INFO_SPAWN_TIMER:
			return(object.SpawnManager.has_value() && type.Spawns != NULL ? Reading{object.SpawnManager->Regen_Time_Left(index), object.SpawnManager->Regen_Rate()} : Reading{});

		case DigitalDisplayTypeClass::INFO_GATTLING_TIMER:
			return(Gattling_Timer_Reading(object));

		case DigitalDisplayTypeClass::INFO_PRODUCE_CASH:
			return(building != NULL && building->Class->ProduceCashAmount > 0 ? Timer_Reading(building->ProduceCashTimer) : Reading{});

		case DigitalDisplayTypeClass::INFO_PASSENGER_KILL:
			return(Passenger_Kill_Reading(object));

		case DigitalDisplayTypeClass::INFO_AUTO_DEATH:
			return(Auto_Death_Reading(object));

		case DigitalDisplayTypeClass::INFO_SUPER_WEAPON:
			return(Super_Reading(building, index));

		case DigitalDisplayTypeClass::INFO_IRON_CURTAIN:
			return(object.Is_Iron_Curtained() ? Timer_Reading(object.IronCurtainTimer) : Reading{});

		case DigitalDisplayTypeClass::INFO_TEMPORAL_LIFE:
			return(object.WarpedBy != NULL && object.WarpedBy->TemporalImUsing.has_value() ? Reading{object.WarpedBy->TemporalImUsing->WarpRemaining, type.MaxStrength * 10} : Reading{});

		case DigitalDisplayTypeClass::INFO_FACTORY_PROCESS:
			return(Factory_Reading(building, index));

		default:
			return(Health_Reading(object));
	}
}


bool Player_Sees(TechnoClass const & object, KeyTable::HouseFlags const & houses, bool for_observer)
{
	return(PlayerPtr != NULL && (PlayerPtr->IsObserver ? for_observer : Phobos_House_Allowed(houses.Flags, object.House, PlayerPtr)));
}


bool Is_Shown(TechnoClass const & object, DigitalDisplayTypeClass const & display)
{
	if (!Player_Sees(object, display.Houses, display.IsForObserver)) {
		return(false);
	}
	if (!display.IsInSpecialState && (object.WarpedBy != NULL || object.Is_Iron_Curtained())) {
		return(false);
	}
	unsigned const now = (Map.HoverObject == &object ? ObjectDisplayRules::SHOW_HOVER : 0u) | (object.IsSelected ? ObjectDisplayRules::SHOW_SELECTED : 0u);
	return((display.Show.Value & (now != 0 ? now : (unsigned)ObjectDisplayRules::SHOW_IDLE)) != 0);
}


DigitalDisplayList const & Numbers_Of(TechnoClass const & object)
{
	if (!object.TClass->Display.Numbers.Types.empty()) {
		return(object.TClass->Display.Numbers);
	}
	switch (object.RTTI) {
		case RTTI_BUILDING:
			return(Rule->ObjectDisplay.Buildings);
		case RTTI_INFANTRY:
			return(Rule->ObjectDisplay.Infantry);
		case RTTI_AIRCRAFT:
			return(Rule->ObjectDisplay.Aircraft);
		default:
			return(Rule->ObjectDisplay.Vehicles);
	}
}


ConvertClass & Drawer_Of(std::string const & palette)
{
	ConvertClass * const drawer = Custom_Palette_Drawer(palette);
	return(drawer != NULL ? *drawer : *NormalDrawer);
}


// Where the numbers of an object start, before the offsets of the type.
Point2D Numbers_Place(TechnoClass const & object, DigitalDisplayTypeClass const & display, bool shielded)
{
	ObjectDisplayRules::Place place;
	BuildingClass const * const building = object.As_BuildingClass();
	if (building != NULL) {
		Point2D const corner = Structure_Bracket_Place(*building->Class, display.Corner.Value);
		place.X = corner.X;
		place.Y = corner.Y;
		if (display.Corner.Value == ObjectDisplayRules::CORNER_TOP) {
			place.Y -= 4;
		} else if (display.Corner.Value == ObjectDisplayRules::CORNER_LEFT_TOP || display.Corner.Value == ObjectDisplayRules::CORNER_LEFT_BOTTOM) {
			place.X -= 8;
		}
	} else {
		place = ObjectDisplayRules::Foot_Place(object.RTTI == RTTI_INFANTRY, display.Horizontal.Value, display.Vertical.Value);
	}
	Point2D at(place.X + display.Offset.X, place.Y + display.Offset.Y + object.TClass->PixelSelectionBracketDelta);
	bool const for_shield = display.Info.Value == DigitalDisplayTypeClass::INFO_SHIELD;
	if (for_shield) {
		at.Y += object.Shield.Type()->BracketDelta;
	}
	if (shielded) {
		at += display.ShieldOffset ? Point2D(display.ShieldOffset->X, display.ShieldOffset->Y) : Point2D(0, for_shield ? -10 : 0);
	}
	return(at);
}


void Draw_Digits(DigitalDisplayTypeClass const & display, ShapeSet const & shape, std::string const & text, double ratio, Point2D at, Rect const & cliprect, bool structure)
{
	ConvertClass & drawer = Drawer_Of(display.Palette);
	if (display.IsShareFrame) {
		at.X -= display.Align.Value == ObjectDisplayRules::ALIGN_CENTER ? shape.Get_Width() / 2 : (display.Align.Value == ObjectDisplayRules::ALIGN_RIGHT ? shape.Get_Width() : 0);
		Draw_Shape(*LogicalSurface, drawer, &shape, ObjectDisplayRules::Share_Frame(ratio, shape.Get_Count()), at, cliprect, SHAPE_WIN_REL);
		return;
	}

	TPoint2D<int> step = display.Spacing.value_or(TPoint2D<int>(4, structure ? -2 : 0));
	int const count = (int)text.size();
	bool const backward = display.Align.Value == ObjectDisplayRules::ALIGN_RIGHT;
	if (backward) {
		at.X -= step.X;
		step.X = -step.X;
	} else if (display.Align.Value == ObjectDisplayRules::ALIGN_CENTER) {
		at.X -= count * step.X / 2;
		at.Y += count * step.Y / 2;
	}
	int const condition = ObjectDisplayRules::Condition(ratio, Rule->ConditionYellow, Rule->ConditionRed);
	for (int index = 0; index < count; index++) {
		int const frame = ObjectDisplayRules::Digit_Frame(text[backward ? count - 1 - index : index], condition);
		if (frame >= 0 && frame < shape.Get_Count()) {
			Draw_Shape(*LogicalSurface, drawer, &shape, frame, at, cliprect, SHAPE_WIN_REL);
		}
		at.X += step.X;
		at.Y -= step.Y;
	}
}


void Draw_Text(DigitalDisplayTypeClass const & display, std::string const & text, double ratio, Point2D const & at, Rect const & cliprect)
{
	unsigned flags = TPF_FULLSHADOW | TPF_8POINT;
	if (display.Align.Value == ObjectDisplayRules::ALIGN_CENTER) {
		flags |= TPF_CENTER;
	} else if (display.Align.Value == ObjectDisplayRules::ALIGN_RIGHT) {
		flags |= TPF_RIGHT;
	}
	UITextColorScope const color(display.Color.Get(ObjectDisplayRules::Condition(ratio, Rule->ConditionYellow, Rule->ConditionRed)));
	Simple_Text_Print(text.c_str(), *LogicalSurface, cliprect, at, NULL, display.IsBackground ? BLACK : TBLACK, (TextPrintType)flags, 1);
}


SelectBoxTypeClass const * Select_Box_Of(TechnoClass const & object)
{
	if (object.TClass->Display.SelectBox.Type) {
		return(SelectBoxTypes.Get(*object.TClass->Display.SelectBox.Type));
	}
	if (object.RTTI == RTTI_BUILDING) {
		return(NULL);
	}
	return(SelectBoxTypes.Get((object.RTTI == RTTI_INFANTRY ? Rule->ObjectDisplay.InfantryBox : Rule->ObjectDisplay.UnitBox).Type.value_or(-1)));
}


void Draw_Box_Shape(std::string const & file, std::string const & palette, std::vector<int> const & frames, int fallback, int condition, int translucency, Point2D const & at, Rect const & cliprect)
{
	ShapeSet const * const shape = Named_Shape(file);
	if (shape == NULL) {
		return;
	}
	int const frame = frames.empty() ? fallback : frames[std::min<size_t>(condition, frames.size() - 1)];
	if (frame < 0 || frame >= shape->Get_Count()) {
		return;
	}
	unsigned const fading = translucency >= 75 ? SHAPE_TRANSLUCENT75 : (translucency >= 50 ? SHAPE_TRANSLUCENT50 : (translucency >= 25 ? SHAPE_TRANSLUCENT25 : 0));
	Draw_Shape(*LogicalSurface, Drawer_Of(palette), shape, frame, at, cliprect, (ShapeFlags_Type)(SHAPE_CENTER | SHAPE_WIN_REL | fading));
}


void Draw_Ground_Line(SelectBoxTypeClass const & box, int condition, Point2D const & from, Point2D const & to, Rect const & cliprect)
{
	int const color = DSurface::Build_Hicolor_Pixel(box.LineColor.Get(condition));
	if (!box.IsLineDashed) {
		LogicalSurface->Draw_Line(cliprect, from, to, color);
		return;
	}
	static LineDashPattern const pattern = {true, true, true, true, false, false, false, false, true, true, true, true, false, false, false, false};
	Point2D start = from + cliprect.Top_Left();
	Point2D end = to + cliprect.Top_Left();
	if (Clip_Line_To_Rect(start, end, cliprect)) {
		LogicalSurface->Draw_Dashed_Line(start, end, color, pattern, 0);
	}
}

}


void DigitalDisplayTypeClass::Read_INI(CCINIClass const & ini)
{
	if (ini.Section_Present(Name.c_str())) {
		KeyTable::Read(*this, ini, Name.c_str());
	}
}


void DigitalDisplayTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	KeyTable::Serialize(*this, stream);
}


void SelectBoxTypeClass::Read_INI(CCINIClass const & ini)
{
	if (ini.Section_Present(Name.c_str())) {
		KeyTable::Read(*this, ini, Name.c_str());
	}
}


void SelectBoxTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	KeyTable::Serialize(*this, stream);
}


void DigitalDisplayList::Read(CCINIClass const & ini, char const * section, char const * key)
{
	Types = DigitalDisplayTypes.Get_List(ini, section, key, Types, false);
}


void DigitalDisplayList::Compute_CRC(CRCEngine & crc) const
{
	crc((int)Types.size());
	for (int const type : Types) {
		crc(type);
	}
}


void SelectBoxChoice::Read(CCINIClass const & ini, char const * section, char const * key)
{
	if (ini.Is_Present(section, key)) {
		Type = SelectBoxTypes.Get_One(ini, section, key, -1, false);
	}
}


void SelectBoxChoice::Compute_CRC(CRCEngine & crc) const
{
	crc(Type.has_value());
	crc(Type.value_or(-1));
}


void Declare_Object_Display_Types(CCINIClass const & ini)
{
	DigitalDisplayTypes.Declare(ini, "DigitalDisplayTypes");
	SelectBoxTypes.Declare(ini, "SelectBoxTypes");
}


void Read_Object_Display_Types(CCINIClass const & ini)
{
	DigitalDisplayTypes.Read_All(ini);
	SelectBoxTypes.Read_All(ini);
}


void Clear_Object_Display_Types(void)
{
	DigitalDisplayTypes.Clear();
	SelectBoxTypes.Clear();
}


void Serialize_Object_Display_Types(SaveStreamClass & stream)
{
	DigitalDisplayTypes.Serialize(stream);
	SelectBoxTypes.Serialize(stream);
}


void Draw_Object_Numbers(TechnoClass const & object, Point2D const & point, Rect const & cliprect)
{
	if (!PhobosPlayer.IsDigitalDisplay || object.TClass->Display.IsNumberless) {
		return;
	}
	bool const shielded = object.Shield.Type() != NULL && !object.Shield.Is_Broken_And_Non_Respawning();
	for (int const number : Numbers_Of(object).Types) {
		DigitalDisplayTypeClass const * const display = DigitalDisplayTypes.Get(number);
		if (display == NULL || !Is_Shown(object, *display)) {
			continue;
		}
		Reading reading = Object_Reading(object, *display);
		if (reading.Value < 0 || reading.Maximum <= 0) {
			continue;
		}
		ObjectDisplayRules::Scale(display->Divisor.value_or(display->IsTimer ? 15 : 1), reading.Value, reading.Maximum);
		double const ratio = (double)reading.Value / reading.Maximum;
		ObjectDisplayRules::FormatType const format{display->IsTimer, display->IsPercentage, display->IsMaxHidden.value_or(object.RTTI == RTTI_INFANTRY)};
		std::string const text = ObjectDisplayRules::Text(reading.Value, reading.Maximum, format);

		Point2D at = point + Numbers_Place(object, *display, shielded);
		ShapeSet const * const shape = Named_Shape(display->Shape);
		if (display->Vertical.Value == 0) {
			at.Y -= (shape != NULL ? shape->Get_Height() : 12) + (shielded ? 4 : 0);
		}
		if (shape != NULL) {
			Draw_Digits(*display, *shape, text, ratio, at, cliprect, object.RTTI == RTTI_BUILDING);
		} else {
			Draw_Text(*display, text, ratio, at, cliprect);
		}
		AUTOTEST_LOG("numbers %s of %s: %s at %d,%d from it%s\n", display->Name.c_str(), object.TClass->Name(), text.c_str(), at.X - point.X, at.Y - point.Y, shape != NULL ? " as shapes" : "");
	}
}


void Draw_Select_Box(TechnoClass const & object, Point2D const & point, Rect const & cliprect, bool above)
{
	if (!PhobosPlayer.IsSelectBox || !object.IsSelected || object.TClass->Display.IsSelectBoxHidden || object.TClass->IsHealthBarHidden) {
		return;
	}
	SelectBoxTypeClass const * const box = Select_Box_Of(object);
	if (box == NULL || box->IsAbove != above || !Player_Sees(object, box->Houses, box->IsForObserver)) {
		return;
	}

	bool const infantry = object.RTTI == RTTI_INFANTRY;
	int const condition = ObjectDisplayRules::Condition(object.HealthRatio, Rule->ConditionYellow, Rule->ConditionRed);
	int const fallback = infantry ? 1 : 0;

	if (object.RTTI != RTTI_BUILDING && (box->IsGroundAlways || object.HeightAGL > 0)) {
		Point2D const ground = point + Point2D(0, TacticalMap->Z_Lepton_To_Pixel(object.HeightAGL));
		Draw_Box_Shape(box->GroundShape, box->GroundPalette, box->GroundFrames, fallback, condition, box->Translucency, ground + Point2D(box->GroundOffset.X, box->GroundOffset.Y), cliprect);
		if (box->IsGroundLine) {
			Draw_Ground_Line(*box, condition, point, ground, cliprect);
		}
	}

	Point2D at = point + (infantry ? Point2D(8, -3) : Point2D(1, -4)) + Point2D(box->Offset.X, box->Offset.Y);
	if (above) {
		at.Y += object.TClass->PixelSelectionBracketDelta;
	}
	Draw_Box_Shape(box->Shape, box->Palette, box->Frames, fallback, condition, box->Translucency, at, cliprect);
	AUTOTEST_LOG("select box %s of %s %s it, condition %d\n", box->Name.c_str(), object.TClass->Name(), above ? "above" : "below", condition);
}
