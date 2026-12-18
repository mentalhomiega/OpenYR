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
			item.ValueText = std::to_string(item.Value) + "x";
			for (int value : action.Choices) {
				item.Choices.push_back(DebugViewChoice{value, std::to_string(value) + "x", value == item.Value});
			}
			break;
	}
	return(item);
}


int Choice_Limit(DebugAction const & action, bool top)
{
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


std::string Debug_Console_Active_Text(void)
{
	std::string text;
	for (DebugAction const & action : Debug_Actions()) {
		if (action.Kind == DebugActionKind::SWITCH && action.Is_On()) {
			text += (text.empty() ? "" : ", ") + std::string(action.Label);
		} else if (action.Kind == DebugActionKind::CHOICE && action.Value() != 1) {
			text += (text.empty() ? "" : ", ") + std::string(action.Label) + " " + std::to_string(action.Value()) + "x";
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
	std::vector<DebugListEntry> const entries = Debug_List_Entries(Tab);
	if (!entries.empty()) {
		int const pages = ((int)entries.size() + DEBUG_LIST_SLOTS - 1) / DEBUG_LIST_SLOTS;
		Page = std::clamp(Page, 0, pages - 1);
		view.List.Shown = true;
		view.List.Title = "All superweapon types";
		view.List.Paged = pages > 1;
		view.List.PageText = std::to_string(Page + 1) + " / " + std::to_string(pages);
		for (int slot = 0; slot < DEBUG_LIST_SLOTS && Page * DEBUG_LIST_SLOTS + slot < (int)entries.size(); slot++) {
			DebugListEntry const & entry = entries[Page * DEBUG_LIST_SLOTS + slot];
			view.List.Rows.push_back(DebugViewRow{entry.Id, slot, entry.Label, entry.Detail});
		}
		view.List.Count = (int)view.List.Rows.size();
	}
	view.Active = Note.empty() ? "Active: " + Debug_Console_Active_Text() : Note;
	return(view);
}


bool Debug_Console_Act(std::string const & name, int value, std::string const & text)
{
	DebugAction const * action = text.empty() ? nullptr : Debug_Action_Find(text.c_str());
	if (name != "page" && name != "pick") {
		Note.clear();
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
