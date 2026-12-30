/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The trigger events that Phobos adds.

#include "always.h"

#include "phobosevent.h"

#include "_rules.h"
#include "attacheffect.h"
#include "globals.h"
#include "house.h"
#include "mapvariables.h"
#include "rules.h"
#include "scenario.h"
#include "techno.h"
#include "techtype.h"
#include "tevent.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>


namespace {

constexpr int FIRST_COMPARISON = 500;
constexpr int LAST_COMPARISON = 535;

// What the right side of a comparison is.
enum OperandType
{
	OPERAND_NUMBER,
	OPERAND_LOCAL,
	OPERAND_GLOBAL,
};

struct ComparisonType
{
	int Comparison;
	bool IsGlobal;
	OperandType Operand;
};


/// <summary>
/// Takes the number of a comparison event apart. Six comparisons follow each other for a local and then a global
/// variable, first against a number, then against a local and at last against a global variable.
/// </summary>
/// <returns>bool; Is it a comparison event?</returns>
bool Split_Comparison(int number, ComparisonType & comparison)
{
	if (number < FIRST_COMPARISON || number > LAST_COMPARISON) {
		return(false);
	}
	int const offset = number - FIRST_COMPARISON;
	int const row = offset / MapVariables::COMPARISON_COUNT;
	comparison.Comparison = offset % MapVariables::COMPARISON_COUNT;
	comparison.IsGlobal = row % 2 != 0;
	comparison.Operand = (OperandType)(row / 2);
	return(true);
}


/// <summary>
/// Compares the variable that the event's number names with the number, or the variable, that its text gives.
/// </summary>
bool Comparison_Holds(TEventClass const & event, ComparisonType const & comparison)
{
	int value = 0;
	if (!Scen->Fetch_Variable(comparison.IsGlobal, event.Data.Value, value)) {
		return(false);
	}
	int operand = std::atoi(event.TechnoName);
	if (comparison.Operand != OPERAND_NUMBER && !Scen->Fetch_Variable(comparison.Operand == OPERAND_GLOBAL, operand, operand)) {
		return(false);
	}
	return(MapVariables::Compare(comparison.Comparison, value, operand));
}


/// <summary>
/// Does the house that the event's number names own an object of the type that its text names? Buildings have to stand
/// on the map.
/// </summary>
bool House_Owns_Named_Type(TEventClass & event)
{
	TechnoTypeClass const * type = event.Named_Techno_Type();
	HouseClass const * house = House_From_HousesType(event.Data.House);
	if (type == NULL || house == NULL) {
		return(false);
	}
	if (type->Fetch_RTTI() == RTTI_BUILDINGTYPE) {
		return(house->ABQuantity.Value(type->Fetch_Heap_ID()) > 0);
	}
	return(house->Owned_Count(type) > 0);
}


/// <summary>
/// Is the object one of the list of [AITargetTypes] whose index the event's text gives?
/// </summary>
bool Is_In_Named_List(TEventClass const & event, TechnoClass const & techno)
{
	int const index = std::atoi(event.TechnoName);
	if (index < 0 || index >= (int)Rule->AITargetTypeLists.size()) {
		return(false);
	}
	std::vector<std::string> const & names = Rule->AITargetTypeLists[index];
	return(std::any_of(names.begin(), names.end(), [&techno](std::string const & name) { return(stricmp(name.c_str(), techno.TClass->Name()) == 0); }));
}


/// <summary>
/// Is the owner of the object the house that the event asks for: -2 for the trigger's own, -1 for any, or the number of a
/// house? A number that no house has asks for any house as well.
/// </summary>
bool Belongs_To_Named_House(TEventClass const & event, TechnoClass const & techno, HouseClass const * trigger_house)
{
	HouseClass const * wanted = event.Data.Value <= -2 ? trigger_house : House_From_HousesType(event.Data.House);
	return(wanted == NULL || techno.House == wanted);
}

}


bool Phobos_Event_Holds(TEventClass & event, TEventType sprung, HouseClass const * house, ObjectClass const * object)
{
	ComparisonType comparison;
	if (Split_Comparison(event.Event, comparison)) {
		return(Comparison_Holds(event, comparison));
	}

	TechnoClass const * techno = object != NULL && object->Is_Techno() ? static_cast<TechnoClass const *>(object) : NULL;
	switch ((int)event.Event) {
		case PHOBOS_EVENT_SHIELD_BROKEN: return(sprung == event.Event);
		case 601: return(House_Owns_Named_Type(event));
		case 602: return(!House_Owns_Named_Type(event));
		case 604: return(techno != NULL && techno->TClass == event.Named_Techno_Type() && Belongs_To_Named_House(event, *techno, house));
		case 605: return(techno != NULL && Is_In_Named_List(event, *techno) && Belongs_To_Named_House(event, *techno, house));
		case PHOBOS_EVENT_EFFECT_ATTACHED: return(techno != NULL && techno->AttachedEffects.Phobos.Has_Active(event.TechnoName));
		default: return(false);
	}
}


bool Phobos_Event_Reads_Variable(TEventClass const & event, bool is_global, int index)
{
	ComparisonType comparison;
	if (!Split_Comparison(event.Event, comparison)) {
		return(false);
	}
	if (comparison.IsGlobal == is_global && event.Data.Value == index) {
		return(true);
	}
	return(comparison.Operand == (is_global ? OPERAND_GLOBAL : OPERAND_LOCAL) && std::atoi(event.TechnoName) == index);
}
