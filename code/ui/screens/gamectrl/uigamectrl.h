/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


class UIGameControlsServiceClass
{
	public:
		virtual ~UIGameControlsServiceClass(void) = default;
		virtual void Set_Game_Speed(int speed) = 0;
		virtual void Set_Scroll_Rate(int rate) = 0;
		virtual void Set_Detail_Level(int level) = 0;
		virtual void Set_Action_Lines(bool on) = 0;
		virtual void Set_Tool_Tips(bool on) = 0;
		virtual void Set_Scroll_Coasting(bool on) = 0;
		virtual void Set_Edge_Scroll(bool on) = 0;
		virtual void Set_Show_Hidden(bool on) = 0;
		virtual void Set_Show_Defence_Range(bool on) = 0;
		virtual void Set_Difficulty(int difficulty) = 0;
		virtual void Set_Simulate_Unfocused(bool on) = 0;
		virtual void Set_Aircraft_Body_Pick(bool on) = 0;
		virtual void Set_Flat_Placement_Grid(bool on) = 0;
		virtual void Set_Show_Sidebar_Counters(bool on) = 0;
		virtual void Set_Support_Powers_Tab(bool on) = 0;
		virtual void Set_Cameo_Label_Plates(bool on) = 0;
		virtual void Set_Combat_Selection_First(bool on) = 0;
		virtual void Set_Sidebar_Sorting(bool on) = 0;
		virtual void Set_Autosave_Interval(int frames) = 0;
		virtual void Set_Debug_Mode(bool on) = 0;
		virtual void Set_Record_Replays(bool on) = 0;
		virtual void Set_Classic_Game_Speeds(bool on) = 0;
		virtual void Save(void) = 0;
};


struct UIGameControlsState
{
	int Speed = 0;
	int Scroll = 0;
	int Detail = 0;
	int Difficulty = 0;
	bool ActionLines = false;
	bool ToolTips = false;
	bool Coasting = false;
	bool EdgeScroll = false;
	bool ShowHidden = false;
	bool ShowDefenceRange = false;
	// The interface style chosen in Display; the defence range ring starts on for Modern and off for Classic.
	bool ModernInterface = false;
	bool InGame = false;
	bool HasSpeed = true;
	// Whether the game lets this player set its speed at all (not a watcher or an Internet game), and whether the
	// game now running is a campaign. With ClassicGameSpeeds on, a campaign has a fixed speed and so no slider.
	bool SpeedAllowed = true;
	bool Campaign = false;
	// The speed switch is hidden in a network game, which has one table.
	bool HasSpeedTable = true;
	bool ClassicSpeeds = false;
	bool HasDifficulty = true;
	bool SoundEnabled = false;

	// The settings Yuri's Revenge never offered, shown on the Settings tabs only.
	bool Extras = false;
	bool SimulateUnfocused = false;
	bool AircraftBodyPick = true;
	bool FlatPlacementGrid = true;
	bool ShowSidebarCounters = false;
	bool SupportPowersTab = true;
	bool CameoLabelPlates = true;
	bool CombatSelectionFirst = true;
	bool SidebarSorting = false;
	bool DebugMode = false;
	bool RecordReplays = false;
	std::vector<UIChoice> Autosaves;
	int Autosave = 0;

	std::vector<std::string> SpeedNames;
	std::vector<std::string> ScrollNames;
	std::vector<std::string> DetailNames;
	std::vector<std::string> DifficultyNames;
	std::string SpeedName;
	std::string ScrollName;
	std::string DetailName;
	std::string DifficultyName;

	// The accept button's text when it leaves the Settings tabs; empty keeps its usual one.
	std::string LeaveLabel;
};


class UIGameControlsPresenterClass : public UIPresenterClass
{
	public:
		enum {
			SPEED_LEVELS = 7,
			SCROLL_LEVELS = 7,
			DETAIL_LEVELS = 3,
			DIFFICULTY_LEVELS = 3
		};

		enum NextType {
			NEXT_NONE,
			NEXT_SOUND,
			NEXT_KEYBOARD,
			NEXT_INTERFACE
		};

		UIGameControlsPresenterClass(UIGameControlsServiceClass & service, UIGameControlsState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIGameControlsState State;
		NextType Next = NEXT_NONE;

	private:
		void Apply(void);
		void Update_Names(void);
		void Update_Speed_Shown(void);

		UIGameControlsServiceClass & Service;
		// The settings as the page opened. OK compares against these, and a bad pick falls back to them.
		UIGameControlsState const Start;
};


std::unique_ptr<UIViewClass> UI_Game_Controls_View(UIGameControlsPresenterClass & presenter);

namespace Rml
{
	class DataModelConstructor;
}

// Binds the game control fields the Game Controls and Classic Options pages share. The UIChoice array must be registered first.
bool UI_Bind_Game_Controls(Rml::DataModelConstructor & model, UIGameControlsState & state);

// The presenter of the game controls, with the settings as they stand now. Tabbed, it leaves with the Back label.
std::unique_ptr<UIGameControlsPresenterClass> UI_Game_Controls_New_Presenter(bool tabbed);

UIGameControlsServiceClass & UI_Game_Controls_Service(void);
void UI_Game_Controls_State(UIGameControlsState & state);

void UI_Game_Controls_Dialog(void);
