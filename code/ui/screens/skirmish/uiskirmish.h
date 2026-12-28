/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "lobbymodes.h"
#include "playerlimits.h"
#include "ui/uimappins.h"
#include "ui/uipreview.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/uiscreen.h"
#include "ui/uisettingrows.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


enum UISkirmishChoice
{
	UI_SKIRMISH_START,
	UI_SKIRMISH_CANCEL,
};


/// <summary>
/// What a row of the player list holds. The first row is always the person at the keyboard;
/// the others are empty seats or a computer player at one of three levels.
/// </summary>
enum UISkirmishSlotKind
{
	UI_SKIRMISH_SLOT_OPEN,
	UI_SKIRMISH_SLOT_CLOSED,
	UI_SKIRMISH_SLOT_EASY,
	UI_SKIRMISH_SLOT_MEDIUM,
	UI_SKIRMISH_SLOT_HARD,
	UI_SKIRMISH_SLOT_KINDS,
};

int const UI_SKIRMISH_MAX_SLOTS = MAX_MATCH_HOUSES;

// A lobby row's key is this followed by the declared option's name, which keeps its intent apart from the screen's own.
inline constexpr char UI_SKIRMISH_LOBBY_KEY[] = "LobbyOption";
int const UI_SKIRMISH_MAX_TEAMS = 4;


struct UISkirmishState;


class UISkirmishServiceClass
{
	public:
		virtual ~UISkirmishServiceClass(void) = default;
		virtual void Pick_Map(UISkirmishState & state) = 0;
		virtual bool Can_Start(UISkirmishState const & state) = 0;
		// Brings a declared lobby's rows in line with the choice and the map. A new mode first moves to a map it offers.
		virtual void Settle_Lobby(UISkirmishState &, bool) {}
		// The named presets of the player's skirmish setups, in the order saved. Screens with none keep these.
		virtual std::vector<std::string> Preset_Names(void) { return(std::vector<std::string>()); }
		virtual bool Save_Preset(std::string const &, UISkirmishState const &) { return(false); }
		virtual bool Load_Preset(std::string const &, UISkirmishState &) { return(false); }
		virtual void Delete_Preset(std::string const &) {}
};


struct UISkirmishOption
{
	std::string Label;
	int Value = 0;
	std::string Color;
	/// The tip shown while the pointer rests on the box that holds the option; empty for none.
	std::string Tip;
	/// Shown but not pickable, such as a game mode whose files the mod lacks.
	bool Disabled = false;
	/// The country box's Spectator choice, which only the person's own row offers.
	bool Watch = false;
};


/// <summary>
/// One row of the player list. The choices are positions in the state's lists of kinds, sides,
/// colors, start positions and teams.
/// </summary>
struct UISkirmishSlot
{
	int Kind = UI_SKIRMISH_SLOT_OPEN;
	int Side = 0;
	int Color = 0;
	unsigned int Custom = 0;
	int Start = 0;
	int Team = 0;

	/// A mode or a map fixes the row (a co-op map's computer seat, or a seat it closes); none of its choices can change.
	bool Locked = false;
	/// Who fixes the row, for its tip; empty when none does.
	std::string Note;

	/// Does the map hold the row, and does it hold somebody who plays? The presenter keeps these,
	/// the swatch and the color name in step.
	bool Shown = false;
	bool Active = false;
	/// Does the row take a start, a color and a team? The person's row does not while they watch.
	bool Playing = false;
	std::string Swatch;
	/// What the row's color button says, and its hover tip with the full name of a free color.
	std::string ColorName;
	std::string ColorTip;
};


struct UISkirmishState
{
	std::string Handle;

	/// The first side is Random, and the first start position is Random.
	std::vector<UISkirmishOption> Kinds;
	std::vector<UISkirmishOption> Sides;
	std::vector<UISkirmishOption> Colors;
	std::vector<UISkirmishOption> Starts;
	std::vector<UISkirmishOption> Teams;

	/// Always UI_SKIRMISH_MAX_SLOTS entries, of which the first Rows show.
	std::vector<UISkirmishSlot> Slots;
	int Rows = 2;
	/// Rows added past the map's numbered starts, for a match of more players than the map has starts.
	int ExtraRows = 0;
	std::string Notice;
	/// Says how many players start on open ground because the map has fewer numbered starts; empty when none do.
	std::string StartNote;

	std::string MapName;
	UIMapPreviewImage Preview;
	/// Where the map's numbered starts lie on the preview (set with Starts), and the pins the lobby draws there: free, or
	/// taken by the seat that holds the start. The presenter keeps the pins in step with the rows.
	std::vector<UIMapPinSpot> PinSpots;
	std::vector<UIMapPin> Pins;

	bool Bases = true;
	bool Crates = true;
	bool Fog = false;
	bool Bridges = true;
	bool Redeploy = true;
	bool ShortGame = false;
	bool MultiEngineer = false;
	bool SuperWeapons = true;
	bool HarvesterTruce = false;
	bool BuildOffAlly = false;
	/// How the computer players think (computerai.h). A layout that seats its own plays Classic.
	int ComputerAI = 0;

	int UnitCount = 0;
	int UnitCountMin = 0;
	int UnitCountMax = 0;
	int Credits = 0;
	int CreditsMin = 0;
	int CreditsMax = 0;
	int CreditsStep = 1;
	int TechLevel = 1;
	int TechLevelMax = 1;
	int GameSpeed = 0;

	/// The free color picker, open over the lobby when Picker.Open is set.
	UIColorPickState Picker;

	/// A mod's declared lobby (docs/LOBBY_MODES.md): its game modes, the person's choice, and the game options as
	/// rows, which take the place of the switches and sliders above. Declared is false, and the rows empty, without one.
	bool Declared = false;
	/// Whether there are modes to choose from: a mod's, or the game's own, which keep the switches and sliders.
	bool HasModes = false;
	std::vector<UISkirmishOption> Modes;
	int Mode = 0;
	std::string ModeTip;
	LobbyChoiceType Lobby;
	std::vector<UISettingRow> LobbyRows;

	/// The seats the chosen mode and map fix (a co-op or challenge map's computer seats, the countries and colors the
	/// people may take, locked teams and starts). Coop is false, and the rest empty, when none are fixed.
	LobbyLayoutType Layout;
	/// The person's own rows, kept while a co-op layout holds the list, so a later mode gets them back.
	std::vector<UISkirmishSlot> OwnSlots;
	bool OwnKept = false;
	/// Each row's team, kept while a mode of the game rules the teams, so another mode gets them back; empty otherwise.
	std::vector<int> OwnTeams;
	bool TeamsLocked = false;
	bool StartsLocked = false;

	/// Whether the lobby offers its presets (a mod can turn them off), their names, the one the list shows, and the name
	/// typed for a save.
	bool PresetsOn = false;
	std::vector<UISkirmishOption> PresetList;
	int PresetPick = 0;
	std::string PresetName;

	int Computer_Count(void) const;
	bool Is_Active(int row) const;
	/// Whether the person's row has chosen Spectator, and whether a row's seat plays in the match.
	bool Watching(void) const;
	bool Is_Playing(int row) const;
};


/// A preset name as the lobby keeps it: trimmed, with no control character or any of "[]=;" and at most 32 bytes. Empty
/// when nothing is left.
std::string UI_Skirmish_Preset_Name(std::string const & typed);


class UISkirmishPresenterClass : public UIPresenterClass
{
	public:
		UISkirmishPresenterClass(UISkirmishServiceClass & service, UISkirmishState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UISkirmishState State;
		UISkirmishChoice Choice = UI_SKIRMISH_CANCEL;

	private:
		void Settle_Slots(void);
		void Settle_Pins(void);
		void Take_Presets(std::string const & pick);
		void Take_Lobby_Rows(void);
		void Choose(int row, int field, int index);
		void Take_Color(int row, int index);
		bool Judge_Setup(void);
		void Open_Picker(int row);
		void Apply_Picker(void);
		std::vector<UIColorPickRival> Rivals(int row) const;

		UISkirmishServiceClass & Service;
};


std::unique_ptr<UIViewClass> UI_Skirmish_View(UISkirmishPresenterClass & presenter);

void UI_Skirmish_State(UISkirmishState & state);

bool UI_Skirmish_Dialog(void);

/// The position of the first option holding the value, or -1.
int UI_Skirmish_Option_Index(std::vector<UISkirmishOption> const & options, int value);

std::string UI_Skirmish_Slot_Text(UISkirmishState const & state, int row);
void UI_Skirmish_Slot_Parse(UISkirmishState & state, int row, std::string const & text);

/// The rows added past the map's numbered starts that a saved setup brings back: the saved count, or for a setup saved
/// without one (saved below 0), as many as reach its last computer player. The rows must hold that setup already.
int UI_Skirmish_Extra_Rows(UISkirmishState const & state, int saved);
