/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Commands, GPL-3.0-only.

#include "always.h"

#include "interfacecommands.h"

#include "_command.h"
#include "_map.h"
#include "_rules.h"
#include "command.h"
#include "conquer.h"
#include "csf.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "language/language.h"
#include "messageboard.h"
#include "objectdisplay.h"
#include "phobosplayer.h"
#include "playerdisplay.h"
#include "rules.h"
#include "sidecounters.h"
#include "strutil.h"
#include "tactical.h"
#include "techno.h"
#include "techtype.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>


namespace {

void Post_Message(char const * label, char const * fallback)
{
	Post_Player_Message(StringTable.Find_UTF8(label, fallback).c_str(), int(Rule->MessageDelay * TICKS_PER_MINUTE));
}


void Post_Nothing_Selected(void)
{
	Post_Message("MSG:NothingSelected", "Nothing selected.");
}


// The modes of the pointer end before a command picks objects of its own.
void Leave_Pointer_Modes(void)
{
	Map.Power_Mode_Control(0);
	Map.Waypoint_Mode_Control(0, false);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
}


bool Is_Own_And_Present(TechnoClass const * techno)
{
	return(techno != NULL && techno->IsActive && !techno->IsInLimbo && techno->Strength > 0 && techno->House->Is_Player_Control());
}


std::vector<TechnoClass *> Selected_Technos(void)
{
	std::vector<TechnoClass *> chosen;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		if (CurrentObject[index] != NULL && CurrentObject[index]->Is_Techno()) {
			chosen.push_back((TechnoClass *)CurrentObject[index]);
		}
	}
	return(chosen);
}


void Select_Only(std::vector<TechnoClass *> const & chosen)
{
	Unselect_All();
	for (TechnoClass * techno : chosen) {
		techno->Select();
	}
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


/*
 * A walk through the selection that a command started with. It starts again once the selection is another than the one the
 * walk made, so a click in between ends it.
 */
struct SelectionWalk
{
	std::vector<TechnoClass *> Objects;
	std::vector<TechnoClass *> Shown;
	int Index = -1;

	// Returns true when the walk starts with the selection as it is now.
	bool Begin(void)
	{
		std::vector<TechnoClass *> const now = Selected_Technos();
		if (!now.empty() && now == Shown) {
			return(false);
		}
		Objects = now;
		Index = -1;
		return(true);
	}

	void Show(std::vector<TechnoClass *> const & chosen)
	{
		Select_Only(chosen);
		Shown = Selected_Technos();
	}

	// The object may have gone since the walk started, so it is looked for by its address before it is read.
	static bool Is_There(TechnoClass * techno)
	{
		return(Technos.ID(techno) >= 0 && Is_Own_And_Present(techno));
	}
};


void Cycle_Selection(void)
{
	static SelectionWalk walk;
	walk.Begin();
	int const count = (int)walk.Objects.size();
	for (int step = 1; step <= count; step++) {
		int const index = (walk.Index + step) % count;
		if (SelectionWalk::Is_There(walk.Objects[index])) {
			walk.Index = index;
			walk.Show({walk.Objects[index]});
			return;
		}
	}
	walk.Objects.clear();
	Post_Nothing_Selected();
}


// Says how many objects of the shown type are selected and what they cost together.
void Post_Selection_Summary(void)
{
	std::vector<TechnoClass *> const chosen = Selected_Technos();
	std::string const format = StringTable.Find_UTF8("MSG:UnitsWorth");
	if (chosen.empty() || format.empty()) {
		return;
	}
	int worth = 0;
	for (TechnoClass const * techno : chosen) {
		worth += techno->TClass->Cost_Of(techno->House);
	}
	char text[256];
	std::snprintf(text, sizeof(text), "%s", format.c_str());
	std::string line = text;
	auto const fill = [&line](char const * token, std::string const & value) {
		size_t const at = line.find(token);
		if (at != std::string::npos) line.replace(at, 2, value);
	};
	fill("%d", std::to_string(chosen.size()));
	fill("%s", chosen[0]->Full_Name());
	fill("%d", std::to_string(worth));
	Post_Player_Message(line.c_str(), int(Rule->MessageDelay * TICKS_PER_MINUTE));
}


int Type_Order(TechnoTypeClass const & type)
{
	return(TechnoTypes.ID(const_cast<TechnoTypeClass *>(&type)));
}


void Cycle_Types(void)
{
	static SelectionWalk walk;
	static std::vector<TechnoTypeClass const *> kinds;
	if (walk.Begin()) {
		kinds.clear();
		for (TechnoClass const * techno : walk.Objects) {
			bool const known = std::ranges::any_of(kinds, [&](TechnoTypeClass const * kind) {return(Equals_No_Case(kind->Select_Group(), techno->TClass->Select_Group()));});
			if (!known) kinds.push_back(techno->TClass);
		}
		// A higher priority comes first, then a higher cost, then the type that the rules list later.
		std::ranges::stable_sort(kinds, [](TechnoTypeClass const * left, TechnoTypeClass const * right) {
			if (left->InterfaceKeys.CyclePriority != right->InterfaceKeys.CyclePriority) return(left->InterfaceKeys.CyclePriority > right->InterfaceKeys.CyclePriority);
			if (left->Cost != right->Cost) return(left->Cost > right->Cost);
			return(Type_Order(*left) > Type_Order(*right));
		});
	}

	int const count = (int)kinds.size();
	for (int step = 1; step <= count; step++) {
		int const index = (walk.Index + step) % count;
		std::vector<TechnoClass *> chosen;
		for (TechnoClass * techno : walk.Objects) {
			if (SelectionWalk::Is_There(techno) && Equals_No_Case(techno->TClass->Select_Group(), kinds[index]->Select_Group())) {
				chosen.push_back(techno);
			}
		}
		if (!chosen.empty()) {
			walk.Index = index;
			walk.Show(chosen);
			if (Rule->InterfaceKeys.Commands.IsCycleSummary) {
				Post_Selection_Summary();
			}
			return;
		}
	}
	walk.Objects.clear();
	kinds.clear();
	Post_Nothing_Selected();
}


template<int COUNT>
void Deselect(void)
{
	for (int index = 0; index < COUNT && CurrentObject.Count() > 0; index++) {
		CurrentObject[0]->Unselect();
	}
}


void Next_Idle_Harvester(void)
{
	Leave_Pointer_Modes();
	int const from = CurrentObject.Count() > 0 ? Technos.ID((TechnoClass *)CurrentObject[0]) : -1;
	for (int step = 1; step <= Technos.Count(); step++) {
		TechnoClass * const techno = Technos[(from + step) % Technos.Count()];
		if (Is_Own_And_Present(techno) && Is_Counted_Harvester(*techno) && !Is_Harvester_Busy(*techno)) {
			Select_Only({techno});
			Map.Center_Map();
			return;
		}
	}
	Post_Nothing_Selected();
}


// Selects the units in view that the player holds by a mind control that can end.
void Select_Captured(void)
{
	Leave_Pointer_Modes();
	std::vector<TechnoClass *> chosen;
	for (Tactical::Selectable const & entry : Tactical::SelectableObjects) {
		if (entry.Object == NULL || !entry.Object->Is_Techno()) {
			continue;
		}
		TechnoClass * const techno = (TechnoClass *)entry.Object;
		if (Is_Own_And_Present(techno) && techno->MindControlledBy != NULL && !techno->IsPermaControlled && techno->TClass->IsSelectable) {
			chosen.push_back(techno);
		}
	}
	if (chosen.empty()) {
		Post_Nothing_Selected();
		return;
	}
	Select_Only(chosen);
	Post_Message("MSG:SelectCaptured", "Captured units selected.");
}


void Toggle_Designator_Range(void)
{
	PhobosPlayer.IsDesignatorRange = !PhobosPlayer.IsDesignatorRange;
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


void Toggle_Numbers(void)
{
	PhobosPlayer.IsDigitalDisplay = !PhobosPlayer.IsDigitalDisplay;
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


struct CommandEntry
{
	char const * Name;
	char const * Label;
	char const * Fallback;
	char const * Text;
	bool CommandInterfaceKeys::* Enabled;
	bool IsSelection;
	void (*Act)(void);
};


CommandEntry const ENTRIES[] = {
	{"CycleSelection", "TXT_CYCLE_SELECTION", "Cycle Selection", "Selects the objects of the selection one after another.", &CommandInterfaceKeys::IsCycleSelection, true, Cycle_Selection},
	{"CycleTypeSelection", "TXT_CYCLE_TYPE_SELECTION", "Cycle Type Selection", "Selects the types of the selection one after another.", &CommandInterfaceKeys::IsCycleType, true, Cycle_Types},
	{"DeselectOne", "TXT_DESELECT", "Deselect 1 Object", "Takes one object out of the selection.", &CommandInterfaceKeys::IsDeselect, true, Deselect<1>},
	{"DeselectFive", "TXT_DESELECT5", "Deselect 5 Objects", "Takes five objects out of the selection.", &CommandInterfaceKeys::IsDeselect, true, Deselect<5>},
	{"NextIdleHarvester", "TXT_NEXT_IDLE_HARVESTER", "Next Idle Harvester", "Selects the next harvester without work and centers the view on it.", &CommandInterfaceKeys::IsIdleHarvester, true, Next_Idle_Harvester},
	{"SelectCaptured", "TXT_SELECT_CAPTURED", "Select Captured Units", "Selects the mind-controlled units on screen.", &CommandInterfaceKeys::IsSelectCaptured, true, Select_Captured},
	{"ToggleDesignatorRange", "TXT_DESIGNATOR_RANGE", "Toggle Designator Range", "Shows or hides the designator ranges of a superweapon.", &CommandInterfaceKeys::IsToggleDesignator, false, Toggle_Designator_Range},
	{"ToggleDigitalDisplay", "TXT_DIGITAL_DISPLAY", "Toggle Digital Display", "Shows or hides the numbers over objects.", &CommandInterfaceKeys::IsToggleNumbers, false, Toggle_Numbers},
	{"ToggleMessageList", "TXT_TOGGLE_MESSAGE", "Toggle Message Label", "Shows or hides the list of mission messages.", &CommandInterfaceKeys::IsToggleMessages, false, Message_Board_Toggle},
};


class InterfaceCommandClass : public CommandClass
{
	public:
		explicit InterfaceCommandClass(CommandEntry const & entry) : Entry(entry) {}

		virtual char const * Get_Unique_Name(void) const override {return(Entry.Name);}
		virtual char const * Get_Display_Name(void) const override {return(Shown(Name, Entry.Label, Entry.Fallback));}
		virtual char const * Get_Category(void) const override {return(Fetch_String(Entry.IsSelection ? TXT_SELECTION : TXT_INTERFACE));}
		virtual char const * Get_Description(void) const override {return(Shown(Description, (std::string(Entry.Label) + "_DESC").c_str(), Entry.Text));}
		virtual bool Is_Listed(void) const override {return(Rule != NULL && Rule->InterfaceKeys.Commands.*Entry.Enabled);}

		virtual void Execute(void) const override
		{
			if (Is_Listed() && !PlayerPtr->Is_Watching()) {
				Entry.Act();
			}
		}

	private:
		static char const * Shown(std::string & kept, char const * label, char const * fallback)
		{
			kept = StringTable.Find_UTF8(label, fallback);
			return(kept.c_str());
		}

		CommandEntry const & Entry;
		mutable std::string Name;
		mutable std::string Description;
};

}


void Add_Interface_Commands(void)
{
	for (CommandEntry const & entry : ENTRIES) {
		AllCommands.Add(new InterfaceCommandClass(entry));
	}
}
