/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>


enum UIResult
{
	UI_RESULT_ACCEPTED,
	UI_RESULT_CANCELLED,
	UI_RESULT_SESSION_ENDED,
	UI_RESULT_FAILED_TO_OPEN,
};


struct UIIntent
{
	std::string Name;
	int Value = 0;
	std::string Text;
};


// One entry of a list of settings values, such as a frame rate, a filter or a mission difficulty.
struct UIChoice
{
	int Value = 0;
	std::string Label;
};


int Fill_Choices(std::vector<UIChoice> & list, std::initializer_list<UIChoice> choices, int current, char const * format);

int Fill_Count_Choices(std::vector<UIChoice> & list, std::vector<int> const & values, int limit);

// The name at index, or an empty string when index is outside the list.
std::string UI_Name_At(std::vector<std::string> const & names, int index);


/// <summary>
/// The pages of the tabbed Settings screen the modern menu style uses in place of separate
/// option screens. A declared page (Option_Setting_Pages) has the tab UI_TAB_COUNT plus its index.
/// </summary>
enum UISettingsTab : int
{
	UI_TAB_NONE = -1,
	UI_TAB_GAME,
	UI_TAB_DISPLAY,
	UI_TAB_GRAPHICS,
	UI_TAB_AUDIO,
	UI_TAB_KEYBOARD,
	UI_TAB_ACCESSIBILITY,
	UI_TAB_MODS,
	UI_TAB_INTERFACE,
	UI_TAB_COUNT
};


// The bit of a tab in a mask of offered tabs, or 0 for a tab number the mask cannot hold.
constexpr unsigned UI_Tab_Bit(int tab)
{
	return((tab >= 0 && tab < 32) ? (1u << tab) : 0u);
}


// One button of the Settings screen's tab bar. The button's id is tab-Name, and a page shown under it has the class tab-Name.
struct UISettingsTabEntry
{
	int Tab = UI_TAB_NONE;
	std::string Name;
	std::string Label;
	// Shown only while Debug mode is on.
	bool DebugOnly = false;
};


class UIClockClass
{
	public:
		virtual ~UIClockClass(void) = default;
		virtual int Milliseconds(void) = 0;
};


class UIPresenterClass
{
	public:
		virtual ~UIPresenterClass(void) = default;
		void Queue(UIIntent const & intent);
		// Runs the queued intents. A host presenter overrides this to drain the pages it holds.
		virtual void Drain(void);
		void Discard(void);
		bool Has_Pending(void) const;
		virtual void Execute(UIIntent const & intent) = 0;
		virtual void Refresh(void) = 0;

		std::optional<UIResult> Result;

		// Runs after this page handles Reset to defaults, so the tabbed Settings screen can reset the settings it moved to the Debug tab.
		std::function<void(void)> On_Reset;

		unsigned Settings_Tabs_Offered(void) const { return(Offered); }

		/// <summary>Sets the tabs a tab request may name, as a bit for every tab, without making this screen a page.</summary>
		void Offer_Tabs(unsigned offered) { Offered = offered; }

		/// <summary>The tab the player picked to leave this page for, or UI_TAB_NONE.</summary>
		UISettingsTab Tab_Request = UI_TAB_NONE;

	private:
		void Switch_Tab(int tab);

		unsigned Offered = 0;
		std::vector<UIIntent> Pending;
};
