/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "debugconsole.h"

#include "debugmode.h"
#include "debugspawn.h"

#include <algorithm>


namespace
{

bool Open = false;
DebugTab Tab = DebugTab::GENERAL;
int PlaceX = -1;
int PlaceY = -1;
int CoverX = 0;
int CoverY = 0;
int CoverWidth = 0;
int CoverHeight = 0;

// The id of the button that waits for a yes, or empty.
std::string Asking;

// The page of the shown list, and what the last click on a list answered.
int Page = 0;
std::string Note;
std::string Search;
bool Typing = false;


std::string Choice_Text(DebugAction const & action, int value)
{
	return(action.Text != nullptr ? action.Text(value) : std::to_string(value) + "x");
}


DebugViewItem Item_Of(DebugAction const & action)
{
	DebugViewItem item;
	item.Id = action.Id;
	item.Label = action.Label;
	item.Tip = action.Tip;
	item.Wide = action.Wide;
	switch (action.Kind) {
		case DebugActionKind::SWITCH:
			item.Kind = "switch";
			item.On = action.Is_On();
			item.State = item.On ? "ON" : "OFF";
			break;

		case DebugActionKind::BUTTON:
			item.Kind = "button";
			item.Asking = (Asking == action.Id);
			break;

		case DebugActionKind::CHOICE:
			item.Kind = "choice";
			item.Value = action.Value();
			item.Presets = !action.No_Presets;
			item.Stepper = !action.No_Stepper;
			item.ValueText = Choice_Text(action, item.Value);
			for (int value : action.Choices) {
				item.Choices.push_back(DebugViewChoice{value, Choice_Text(action, value), value == item.Value});
			}
			break;
	}
	return(item);
}


int Choice_Limit(DebugAction const & action, bool top)
{
	if (top && action.Top != nullptr) {
		return(action.Top());
	}
	return(top ? *std::max_element(action.Choices.begin(), action.Choices.end()) : *std::min_element(action.Choices.begin(), action.Choices.end()));
}

}


bool Debug_Console_Open(void)
{
	return(Open && Debug_Mode_Active());
}


void Debug_Console_Toggle(void)
{
	if (Open) {
		Debug_Console_Close();
	} else if (Debug_Mode_Active()) {
		Open = true;
	}
}


void Debug_Console_Close(void)
{
	Open = false;
	Asking.clear();
	Typing = false;
	Debug_Spawn_Cancel();
	Note.clear();
	CoverWidth = 0;
	CoverHeight = 0;
}


DebugTab Debug_Console_Tab(void)
{
	return(Tab);
}


void Debug_Console_Set_Tab(DebugTab tab)
{
	if (tab != Tab && (int)tab >= 0 && (int)tab < (int)DebugTab::COUNT) {
		Tab = tab;
		Asking.clear();
		Page = 0;
		Note.clear();
		Typing = false;
	}
}


void Debug_Console_Place(int & x, int & y)
{
	x = PlaceX;
	y = PlaceY;
}


void Debug_Console_Move(int x, int y)
{
	PlaceX = x;
	PlaceY = y;
}


void Debug_Console_Set_Cover(int x, int y, int width, int height)
{
	CoverX = x;
	CoverY = y;
	CoverWidth = width;
	CoverHeight = height;
}


bool Debug_Console_Covers(int x, int y)
{
	return(Debug_Console_Open() && x >= CoverX && y >= CoverY && x < CoverX + CoverWidth && y < CoverY + CoverHeight);
}


bool Debug_Console_Typing(void)
{
	return(Typing && Debug_Console_Open() && Tab == DebugTab::SPAWNER);
}


void Debug_Console_Type(int character)
{
	if (character >= 32 && character < 127 && Search.size() < 24) {
		Search += (char)character;
		Page = 0;
	}
}


void Debug_Console_Backspace(void)
{
	if (!Search.empty()) {
		Search.pop_back();
		Page = 0;
	}
}


void Debug_Console_End_Typing(void)
{
	Typing = false;
}


std::string const & Debug_Console_Search(void)
{
	return(Search);
}


void Debug_Console_Say(std::string const & text)
{
	Note = text;
}


std::string Debug_Console_Active_Text(void)
{
	std::string text;
	for (DebugAction const & action : Debug_Actions()) {
		if (action.Kind == DebugActionKind::SWITCH && action.Is_On()) {
			text += (text.empty() ? "" : ", ") + std::string(action.Label);
		} else if (action.Kind == DebugActionKind::CHOICE && action.Text == nullptr && action.Value() != 1) {
			text += (text.empty() ? "" : ", ") + std::string(action.Label) + " " + std::to_string(action.Value()) + "x";
		}
	}
	for (bool attacking : {false, true}) {
		if (Debug_Ai_Count(attacking) > 0) {
			text += (text.empty() ? "" : ", ") + std::string(attacking ? "AI attacking stopped" : "AI building stopped") + " (" + std::to_string(Debug_Ai_Count(attacking)) + ")";
		}
	}
	return(text.empty() ? "none" : text);
}


DebugView Debug_Console_View(void)
{
	DebugView view;
	for (int index = 0; index < (int)DebugTab::COUNT; index++) {
		DebugViewTab tab;
		tab.Index = index;
		tab.Label = Debug_Tab_Label((DebugTab)index);
		tab.Active = ((DebugTab)index == Tab);
		view.Tabs.push_back(tab);
	}

	for (DebugAction const & action : Debug_Actions()) {
		if (action.Tab != Tab) {
			continue;
		}
		auto group = std::find_if(view.Groups.begin(), view.Groups.end(), [&](DebugViewGroup const & shown) {return(shown.Title == action.Group);});
		if (group == view.Groups.end()) {
			view.Groups.push_back(DebugViewGroup{action.Group, {}});
			group = view.Groups.end() - 1;
		}
		group->Items.push_back(Item_Of(action));
	}

	if (!Asking.empty()) {
		DebugAction const * action = Debug_Action_Find(Asking.c_str());
		view.Question = std::string(action != nullptr ? action->Label : "Do this") + "?";
	}
	std::vector<DebugListEntry> const entries = Debug_List_Entries(Tab, Search);
	if (Tab == DebugTab::SPAWNER || Tab == DebugTab::AI || !entries.empty()) {
		int const slots = Tab == DebugTab::AI ? DEBUG_AI_SLOTS : DEBUG_LIST_SLOTS;
		int const pages = std::max(1, ((int)entries.size() + slots - 1) / slots);
		Page = std::clamp(Page, 0, pages - 1);
		view.List.Shown = true;
		view.List.Title = Tab == DebugTab::SPAWNER ? "Types" : Tab == DebugTab::AI ? "Computer players" : "All superweapon types";
		view.List.Ai = Tab == DebugTab::AI;
		if (entries.empty() && Tab == DebugTab::AI) {
			view.List.Empty = "No computer players in this game.";
		}
		view.List.Searchable = Tab == DebugTab::SPAWNER;
		view.List.Search = Search;
		view.List.Typing = Typing;
		view.List.Paged = pages > 1;
		view.List.PageText = std::to_string(Page + 1) + " / " + std::to_string(pages);
		for (int slot = 0; slot < slots && Page * slots + slot < (int)entries.size(); slot++) {
			DebugListEntry const & entry = entries[Page * slots + slot];
			view.List.Rows.push_back(DebugViewRow{entry.Id, slot, entry.Label, entry.Detail, entry.StopBuild, entry.StopAttack});
		}
		view.List.Count = (int)view.List.Rows.size();
	}
	if (!Note.empty()) {
		view.Active = Note;
	} else if (Debug_Spawn_Armed() >= 0) {
		view.Active = "Click the map to place. Right click or Escape stops.";
	} else {
		view.Active = "Active: " + Debug_Console_Active_Text();
	}
	return(view);
}


bool Debug_Console_Act(std::string const & name, int value, std::string const & text)
{
	DebugAction const * action = text.empty() ? nullptr : Debug_Action_Find(text.c_str());
	if (name != "page" && name != "pick") {
		Note.clear();
	}
	if (name != "search") {
		Typing = false;
	}
	if (name == "show") {
		Debug_Console_Set_Tab((DebugTab)value);
	} else if (name == "run" && action != nullptr && action->Run != nullptr) {
		if (action->Kind == DebugActionKind::SWITCH) {
			action->Run(action->Is_On() ? 0 : 1);
		} else if (action->Confirm) {
			Asking = action->Id;
		} else {
			action->Run(action->Argument);
		}
	} else if (name == "choose" && action != nullptr && action->Kind == DebugActionKind::CHOICE) {
		action->Run(std::clamp(value, Choice_Limit(*action, false), Choice_Limit(*action, true)));
	} else if (name == "step" && action != nullptr && action->Kind == DebugActionKind::CHOICE) {
		action->Run(std::clamp(action->Value() + value, Choice_Limit(*action, false), Choice_Limit(*action, true)));
	} else if (name == "page") {
		Page = std::max(0, Page + value);
	} else if (name == "aibuild" || name == "aiattack" || name == "aigive") {
		Note = Debug_Ai_Act(name.substr(2), value);
	} else if (name == "search") {
		Typing = true;
	} else if (name == "pick") {
		Note = Debug_List_Pick(Tab, value);
	} else if (name == "yes") {
		DebugAction const * asked = Asking.empty() ? nullptr : Debug_Action_Find(Asking.c_str());
		Asking.clear();
		if (asked != nullptr) {
			asked->Run(asked->Argument);
		}
	} else if (name == "no") {
		Asking.clear();
	} else if (name == "alloff") {
		Asking.clear();
		Note.clear();
		Debug_Cheats_Off();
	} else if (name == "close") {
		Debug_Console_Close();
	} else {
		return(false);
	}
	return(true);
}
