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
#pragma once

#include "keytable.h"
#include "objectdisplayrules.h"

#include <optional>
#include <string>
#include <vector>

class SaveStreamClass;
class BuildingTypeClass;
class TechnoClass;


// A color for an object in good health, and others for one that is hurt.
struct ConditionColor
{
	RGBClass Base;
	std::optional<RGBClass> Yellow;
	std::optional<RGBClass> Red;

	// Condition is 0 for a whole object, 1 for yellow and 2 for red.
	RGBClass Get(int condition) const
	{
		RGBClass const yellow = Yellow.value_or(Base);
		return(condition == 0 ? Base : (condition == 1 ? yellow : Red.value_or(yellow)));
	}
};


// The numbers over an object: one section that [DigitalDisplayTypes] lists.
class DigitalDisplayTypeClass
{
	public:
		enum InfoType : unsigned {
			INFO_HEALTH, INFO_SHIELD, INFO_AMMO, INFO_MIND_CONTROL, INFO_SPAWNS, INFO_PASSENGERS, INFO_TIBERIUM, INFO_EXPERIENCE,
			INFO_OCCUPANTS, INFO_GATTLING_STAGE, INFO_ROF, INFO_RELOAD, INFO_SPAWN_TIMER, INFO_GATTLING_TIMER, INFO_PRODUCE_CASH,
			INFO_PASSENGER_KILL, INFO_AUTO_DEATH, INFO_SUPER_WEAPON, INFO_IRON_CURTAIN, INFO_TEMPORAL_LIFE, INFO_FACTORY_PROCESS
		};
		static constexpr PhobosRules::FlagName INFO_NAMES[] = {
			{"health", INFO_HEALTH}, {"shield", INFO_SHIELD}, {"ammo", INFO_AMMO}, {"mindcontrol", INFO_MIND_CONTROL}, {"spawns", INFO_SPAWNS},
			{"passengers", INFO_PASSENGERS}, {"tiberium", INFO_TIBERIUM}, {"experience", INFO_EXPERIENCE}, {"occupants", INFO_OCCUPANTS},
			{"gattlingstage", INFO_GATTLING_STAGE}, {"rof", INFO_ROF}, {"reload", INFO_RELOAD}, {"spawntimer", INFO_SPAWN_TIMER},
			{"gattlingtimer", INFO_GATTLING_TIMER}, {"producecash", INFO_PRODUCE_CASH}, {"passengerkill", INFO_PASSENGER_KILL},
			{"autodeath", INFO_AUTO_DEATH}, {"superweapon", INFO_SUPER_WEAPON}, {"ironcurtain", INFO_IRON_CURTAIN},
			{"temporallife", INFO_TEMPORAL_LIFE}, {"factoryprocess", INFO_FACTORY_PROCESS}
		};
		static constexpr PhobosRules::FlagName ALIGN_NAMES[] = {
			{"right", ObjectDisplayRules::ALIGN_RIGHT}, {"left", ObjectDisplayRules::ALIGN_LEFT}, {"none", ObjectDisplayRules::ALIGN_LEFT},
			{"center", ObjectDisplayRules::ALIGN_CENTER}, {"centre", ObjectDisplayRules::ALIGN_CENTER}
		};
		static constexpr PhobosRules::FlagName HORIZONTAL_NAMES[] = {{"right", 2}, {"left", 0}, {"center", 1}, {"centre", 1}};
		static constexpr PhobosRules::FlagName VERTICAL_NAMES[] = {{"top", 0}, {"center", 1}, {"centre", 1}, {"bottom", 2}};
		static constexpr PhobosRules::FlagName CORNER_NAMES[] = {
			{"top", ObjectDisplayRules::CORNER_TOP}, {"lefttop", ObjectDisplayRules::CORNER_LEFT_TOP},
			{"leftbottom", ObjectDisplayRules::CORNER_LEFT_BOTTOM}, {"bottom", ObjectDisplayRules::CORNER_BOTTOM},
			{"rightbottom", ObjectDisplayRules::CORNER_RIGHT_BOTTOM}, {"righttop", ObjectDisplayRules::CORNER_RIGHT_TOP}
		};
		static constexpr PhobosRules::FlagName SHOW_NAMES[] = {
			{"select", ObjectDisplayRules::SHOW_HOVER | ObjectDisplayRules::SHOW_SELECTED}, {"cursorhover", ObjectDisplayRules::SHOW_HOVER},
			{"selected", ObjectDisplayRules::SHOW_SELECTED}, {"idle", ObjectDisplayRules::SHOW_IDLE}, {"all", ObjectDisplayRules::SHOW_ALL}
		};

		DigitalDisplayTypeClass(void) = default;
		explicit DigitalDisplayTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

		template<class SELF, class VISIT>
		static void Each(SELF && self, VISIT && visit)
		{
			visit("InfoType", self.Info);
			visit("InfoIndex", self.InfoIndex);
			visit("Offset", self.Offset);
			visit("Offset.ShieldDelta", self.ShieldOffset);
			visit("Align", self.Align);
			visit("Anchor.Horizontal", self.Horizontal);
			visit("Anchor.Vertical", self.Vertical);
			visit("Anchor.Building", self.Corner);
			visit("Percentage", self.IsPercentage);
			visit("HideMaxValue", self.IsMaxHidden);
			visit("VisibleToHouses", self.Houses);
			visit("VisibleToHouses.Observer", self.IsForObserver);
			visit("VisibleInSpecialState", self.IsInSpecialState);
			visit("ValueScaleDivisor", self.Divisor);
			visit("ValueAsTimer", self.IsTimer);
			visit("ShowType", self.Show);
			visit("Text.Color", self.Color.Base);
			visit("Text.Color.ConditionYellow", self.Color.Yellow);
			visit("Text.Color.ConditionRed", self.Color.Red);
			visit("Text.Background", self.IsBackground);
			visit("Shape", self.Shape);
			visit("Palette", self.Palette);
			visit("Shape.Spacing", self.Spacing);
			visit("Shape.PercentageFrame", self.IsShareFrame);
		}

		std::string Name;

		KeyTable::Choice<INFO_NAMES> Info;
		int InfoIndex = 0;
		TPoint2D<int> Offset = TPoint2D<int>(0, 0);
		std::optional<TPoint2D<int>> ShieldOffset;
		KeyTable::Choice<ALIGN_NAMES> Align;
		KeyTable::Choice<HORIZONTAL_NAMES> Horizontal;
		KeyTable::Choice<VERTICAL_NAMES> Vertical;
		KeyTable::Choice<CORNER_NAMES> Corner;
		bool IsPercentage = false;
		// Without the key the maximum is left out for a soldier.
		std::optional<bool> IsMaxHidden;
		KeyTable::HouseFlags Houses;
		bool IsForObserver = true;
		bool IsInSpecialState = true;
		std::optional<int> Divisor;
		bool IsTimer = false;
		KeyTable::Choices<SHOW_NAMES> Show;
		ConditionColor Color{RGBClass(0, 255, 0), RGBClass(255, 255, 0), RGBClass(255, 0, 0)};
		bool IsBackground = false;
		std::string Shape;
		std::string Palette;
		std::optional<TPoint2D<int>> Spacing;
		bool IsShareFrame = false;
};


// The picture around a selected object: one section that [SelectBoxTypes] lists.
class SelectBoxTypeClass
{
	public:
		SelectBoxTypeClass(void) = default;
		explicit SelectBoxTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

		template<class SELF, class VISIT>
		static void Each(SELF && self, VISIT && visit)
		{
			visit("Shape", self.Shape);
			visit("Palette", self.Palette);
			visit("Frames", self.Frames);
			visit("Offset", self.Offset);
			visit("Translucency", self.Translucency);
			visit("VisibleToHouses", self.Houses);
			visit("VisibleToHouses.Observer", self.IsForObserver);
			visit("DrawAboveTechno", self.IsAbove);
			visit("GroundShape", self.GroundShape);
			visit("GroundPalette", self.GroundPalette);
			visit("GroundFrames", self.GroundFrames);
			visit("GroundOffset", self.GroundOffset);
			visit("Ground.AlwaysDraw", self.IsGroundAlways);
			visit("GroundLine", self.IsGroundLine);
			visit("GroundLineColor", self.LineColor.Base);
			visit("GroundLineColor.ConditionYellow", self.LineColor.Yellow);
			visit("GroundLineColor.ConditionRed", self.LineColor.Red);
			visit("GroundLine.Dashed", self.IsLineDashed);
		}

		std::string Name;

		std::string Shape;
		std::string Palette;
		// The frames for a whole object and for one in yellow and red condition.
		std::vector<int> Frames;
		TPoint2D<int> Offset = TPoint2D<int>(0, 0);
		int Translucency = 0;
		KeyTable::HouseFlags Houses;
		bool IsForObserver = true;
		bool IsAbove = true;
		std::string GroundShape;
		std::string GroundPalette;
		std::vector<int> GroundFrames;
		TPoint2D<int> GroundOffset = TPoint2D<int>(0, 0);
		bool IsGroundAlways = true;
		bool IsGroundLine = false;
		ConditionColor LineColor{RGBClass(0, 255, 0), std::nullopt, std::nullopt};
		bool IsLineDashed = false;
};


// A list of digital display types, as their numbers.
struct DigitalDisplayList
{
	std::vector<int> Types;

	void Read(CCINIClass const & ini, char const * section, char const * key);
	void Compute_CRC(CRCEngine & crc) const;
	template<class S>
	void Serialize(S & stream) {stream.Serialize(Types);}
};


// One select box type as its number: -1 for none, or nothing where the key is left out.
struct SelectBoxChoice
{
	std::optional<int> Type;

	void Read(CCINIClass const & ini, char const * section, char const * key);
	void Compute_CRC(CRCEngine & crc) const;
	template<class S>
	void Serialize(S & stream) {stream.Serialize(Type);}
};


// The keys of a techno type for its numbers, its select box and its health bar.
struct ObjectDisplayKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DigitalDisplay.Disable", self.IsNumberless);
		visit("DigitalDisplayTypes", self.Numbers);
		visit("DigitalDisplay.Health.FakeAtDisguise", self.IsFakeHealth);
		visit("SelectBox", self.SelectBox);
		visit("HideSelectBox", self.IsSelectBoxHidden);
		visit("HealthBar.HidePips", self.IsHealthPipsHidden);
		visit("HealthBar.Permanent", self.IsHealthBarPermanent);
		visit("HealthBar.Permanent.PipScale", self.IsPipScalePermanent);
	}

	bool IsNumberless = false;
	DigitalDisplayList Numbers;
	std::optional<bool> IsFakeHealth;
	SelectBoxChoice SelectBox;
	bool IsSelectBoxHidden = false;
	bool IsHealthPipsHidden = false;
	bool IsHealthBarPermanent = false;
	bool IsPipScalePermanent = false;
};


// The [AudioVisual] keys for the objects whose type has none of its own.
struct ObjectDisplayDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Buildings.DefaultDigitalDisplayTypes", self.Buildings);
		visit("Infantry.DefaultDigitalDisplayTypes", self.Infantry);
		visit("Vehicles.DefaultDigitalDisplayTypes", self.Vehicles);
		visit("Aircraft.DefaultDigitalDisplayTypes", self.Aircraft);
		visit("DigitalDisplay.Health.FakeAtDisguise", self.IsFakeHealth);
		visit("DefaultInfantrySelectBox", self.InfantryBox);
		visit("DefaultUnitSelectBox", self.UnitBox);
	}

	DigitalDisplayList Buildings;
	DigitalDisplayList Infantry;
	DigitalDisplayList Vehicles;
	DigitalDisplayList Aircraft;
	bool IsFakeHealth = true;
	SelectBoxChoice InfantryBox;
	SelectBoxChoice UnitBox;
};


// Adds the types that [DigitalDisplayTypes] and [SelectBoxTypes] list, and reads their sections.
// A corner of the box around a selected structure, from the point of the structure on the screen.
Point2D Structure_Bracket_Place(BuildingTypeClass const & type, unsigned corner);

void Declare_Object_Display_Types(CCINIClass const & ini);
void Read_Object_Display_Types(CCINIClass const & ini);
void Clear_Object_Display_Types(void);
void Serialize_Object_Display_Types(SaveStreamClass & stream);

// Draws the numbers over an object whose health bar is drawn at the point.
void Draw_Object_Numbers(TechnoClass const & object, Point2D const & point, Rect const & cliprect);

// Draws the select box of a selected object: the one below the object, before it is drawn, or the one above it.
void Draw_Select_Box(TechnoClass const & object, Point2D const & point, Rect const & cliprect, bool above);
