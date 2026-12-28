/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/skirmish/uiskirmish.h"
#include "computerai.h"
#include "spectators.h"

#include "ui/rml/rmlsettingrows.h"
#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/colorpick/uicolorpickview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Elements/ElementFormControlSelect.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <utility>


namespace
{

/// <summary>The drop-downs of a player row: kind, side, start and team. The color is a button of its own.</summary>
int const FIELDS = 4;

enum SlotField
{
	FIELD_KIND,
	FIELD_SIDE,
	FIELD_START,
	FIELD_TEAM,
};


}


int UI_Skirmish_Option_Index(std::vector<UISkirmishOption> const & options, int value)
{
	for (int index = 0; index < (int)options.size(); index++) {
		if (options[index].Value == value) {
			return(index);
		}
	}
	return(-1);
}


std::string UI_Skirmish_Preset_Name(std::string const & typed)
{
	std::string name;
	for (char const letter : typed) {
		if ((unsigned char)letter >= ' ' && letter != '\x7f' && std::string_view("[]=;").find(letter) == std::string_view::npos) {
			name += letter;
		}
	}
	size_t const first = name.find_first_not_of(' ');
	size_t const last = name.find_last_not_of(' ');
	name = first == std::string::npos ? std::string() : name.substr(first, last - first + 1);
	if (name.size() > 32) {
		name.resize(32);
		while (!name.empty() && ((unsigned char)name.back() & 0xC0) == 0x80) {
			name.pop_back();
		}
	}
	return(name);
}


int UISkirmishState::Computer_Count(void) const
{
	int count = 0;
	for (int row = 1; row < Rows && row < (int)Slots.size(); row++) {
		if (Slots[row].Kind >= UI_SKIRMISH_SLOT_EASY) {
			count++;
		}
	}
	return(count);
}


bool UISkirmishState::Watching(void) const
{
	return(!Slots.empty() && Index_In_Range(Slots[0].Side, Sides.size()) && Sides[Slots[0].Side].Watch);
}


bool UISkirmishState::Is_Playing(int row) const
{
	return(Is_Active(row) && !(row == 0 && Watching()));
}


bool UISkirmishState::Is_Active(int row) const
{
	if (row < 0 || row >= Rows || row >= (int)Slots.size()) {
		return(false);
	}
	return(row == 0 || Slots[row].Kind >= UI_SKIRMISH_SLOT_EASY);
}


UISkirmishPresenterClass::UISkirmishPresenterClass(UISkirmishServiceClass & service, UISkirmishState state) :
	State(std::move(state)),
	Service(service)
{
	Take_Presets("");
	Settle_Slots();
}


/// <summary>
/// Reads the preset names again and shows the one called pick; with no such name the list keeps its place as far as it can.
/// </summary>
void UISkirmishPresenterClass::Take_Presets(std::string const & pick)
{
	if (!State.PresetsOn) {
		return;
	}
	State.PresetList.clear();
	int pick_at = std::clamp(State.PresetPick, 0, 1000);
	for (std::string const & name : Service.Preset_Names()) {
		UISkirmishOption option;
		option.Label = name;
		option.Value = (int)State.PresetList.size();
		if (name == pick) {
			pick_at = option.Value;
		}
		State.PresetList.push_back(option);
	}
	State.PresetPick = State.PresetList.empty() ? 0 : std::min(pick_at, (int)State.PresetList.size() - 1);
}


/// <summary>
/// Brings the player list in line with the lists the choices point into and with the map: every
/// choice is in range, no two rows share a color, and no two playing rows share a numbered start.
/// </summary>
void UISkirmishPresenterClass::Settle_Slots(void)
{
	UISkirmishState & state = State;

	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	state.Rows = state.Starts.size() > 1 ? (int)state.Starts.size() - 1 : state.Rows;

	// A match of more players than the map has numbered starts adds rows by hand, up to sixteen.
	state.Rows = Clamp_Low_Wins(state.Rows, 2, UI_SKIRMISH_MAX_SLOTS);
	state.ExtraRows = std::clamp(state.ExtraRows, 0, UI_SKIRMISH_MAX_SLOTS - state.Rows);
	state.Rows += state.ExtraRows;

	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UISkirmishSlot & slot = state.Slots[row];
		slot.Kind = Clamp_Low_Wins(slot.Kind, 0, UI_SKIRMISH_SLOT_KINDS - 1);
		slot.Side = Clamp_Low_Wins(slot.Side, 0, state.Sides.empty() ? 0 : (int)state.Sides.size() - 1);
		slot.Color = Clamp_Low_Wins(slot.Color, 0, state.Colors.empty() ? 0 : (int)state.Colors.size() - 1);
		slot.Start = Clamp_Low_Wins(slot.Start, 0, state.Starts.empty() ? 0 : (int)state.Starts.size() - 1);
		slot.Team = Clamp_Low_Wins(slot.Team, 0, UI_SKIRMISH_MAX_TEAMS);
	}

	// A color already taken by an earlier row goes to the first one nobody holds.
	for (int row = 1; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		if (state.Slots[row].Locked) {
			continue;
		}
		bool taken = false;
		for (int other = 0; other < row; other++) {
			taken = taken || state.Slots[other].Color == state.Slots[row].Color;
		}

		for (int color = 0; taken && color < (int)state.Colors.size(); color++) {
			bool free = true;
			for (int other = 0; other < UI_SKIRMISH_MAX_SLOTS; other++) {
				free = free && (other == row || state.Slots[other].Color != color);
			}
			if (free) {
				state.Slots[row].Color = color;
				taken = false;
			}
		}
	}

	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UISkirmishSlot & slot = state.Slots[row];
		slot.Shown = row < state.Rows;
		slot.Active = state.Is_Active(row);
		slot.Playing = state.Is_Playing(row);
		if (row == 0 && !slot.Playing) {
			slot.Start = 0;
			slot.Team = 0;
		}

		if (slot.Start > 0 && slot.Playing && !slot.Locked) {
			for (int other = 0; other < row; other++) {
				if (state.Slots[other].Playing && state.Slots[other].Start == slot.Start) {
					slot.Start = 0;
				}
			}
		}

		if (slot.Custom != 0) {
			slot.Swatch = UI_Color_CSS(Player_Color_Preview(slot.Custom));
		} else {
			slot.Swatch = slot.Color < (int)state.Colors.size() ? state.Colors[slot.Color].Color : std::string();
		}

		std::string const stock = slot.Color < (int)state.Colors.size() ? state.Colors[slot.Color].Label : std::string();
		slot.ColorName = UI_Color_Button_Name(stock, slot.Custom);
		slot.ColorTip = UI_Color_Name(stock, slot.Custom);
		if (!slot.Playing && slot.Active) {
			slot.Swatch.clear();
			slot.ColorName = Spectator_Word();
			slot.ColorTip = "A spectator takes no color.";
		}
	}

	int const numbered = state.Starts.empty() ? 0 : (int)state.Starts.size() - 1;
	int const playing = state.Computer_Count() + (state.Watching() ? 0 : 1);
	state.StartNote.clear();
	if (numbered > 0 && playing > numbered) {
		state.StartNote = "This map has " + std::to_string(numbered) + " numbered start positions. The other " + std::to_string(playing - numbered) + " players start on open ground.";
	} else if (state.Layout.MinPeople > 1) {
		state.StartNote = "This map is made for " + std::to_string(state.Layout.MinPeople) + " people.";
	}

	Settle_Pins();
}


/// <summary>
/// Builds the pins over the map preview: one for each numbered start, taken by the playing row that holds it, in that row's
/// colour, and free otherwise. A row set to Random holds no pin until the game starts.
/// </summary>
void UISkirmishPresenterClass::Settle_Pins(void)
{
	UISkirmishState & state = State;
	state.Pins.clear();
	for (UIMapPinSpot const & spot : state.PinSpots) {
		std::string occupant;
		std::string color;
		for (int row = 0; row < state.Rows && occupant.empty(); row++) {
			UISkirmishSlot const & slot = state.Slots[row];
			if (state.Is_Playing(row) && slot.Start > 0 && slot.Start < (int)state.Starts.size() && state.Starts[slot.Start].Value == spot.Number) {
				occupant = row == 0 ? (state.Handle.empty() ? std::string("You") : state.Handle) : state.Kinds[slot.Kind].Label + " computer";
				color = slot.Swatch;
			}
		}
		UIMapPin pin = UI_Map_Pin_Make(spot, occupant, color);
		pin.Choice = UI_Skirmish_Option_Index(state.Starts, spot.Number);
		state.Pins.push_back(pin);
	}
}


/// <summary>
/// Sets one drop-down choice of a row. A start another row holds changes places with it, so the
/// player list never shows two rows sharing one.
/// </summary>
void UISkirmishPresenterClass::Choose(int row, int field, int index)
{
	UISkirmishState & state = State;
	if (row < 0 || row >= state.Rows || (field == FIELD_KIND && row == 0) || state.Slots[row].Locked) {
		return;
	}

	UISkirmishSlot & slot = state.Slots[row];
	switch (field) {
		case FIELD_KIND:
			if (index >= 0 && index < UI_SKIRMISH_SLOT_KINDS) {
				slot.Kind = index;
			}
			break;

		case FIELD_SIDE:
			if (Index_In_Range(index, state.Sides.size()) && !state.Sides[index].Disabled) {
				slot.Side = index;
			}
			break;

		case FIELD_START:
			if (Index_In_Range(index, state.Starts.size()) && !state.Starts[index].Disabled && !state.StartsLocked) {
				for (int other = 0; index > 0 && other < state.Rows; other++) {
					if (other != row && state.Is_Playing(other) && state.Slots[other].Start == index) {
						state.Slots[other].Start = slot.Start;
					}
				}
				slot.Start = index;
			}
			break;

		case FIELD_TEAM:
			if (Index_In_Range(index, state.Teams.size()) && !state.Teams[index].Disabled && !state.TeamsLocked) {
				slot.Team = index;
			}
			break;
	}

	state.Notice.clear();
	Settle_Slots();
}


/// <summary>
/// Gives a row a stock color. A color another row holds changes places with it, so no two rows share one.
/// </summary>
void UISkirmishPresenterClass::Take_Color(int row, int index)
{
	UISkirmishState & state = State;
	if (row < 0 || row >= state.Rows || !Index_In_Range(index, state.Colors.size()) || state.Slots[row].Locked
		|| (state.Layout.Coop && !state.Layout.Color_Allowed(index))) {
		return;
	}

	UISkirmishSlot & slot = state.Slots[row];
	for (UISkirmishSlot & other : state.Slots) {
		if (&other != &slot && other.Color == index) {
			other.Color = slot.Color;
			other.Custom = slot.Custom;
		}
	}
	slot.Color = index;
	slot.Custom = 0;

	state.Notice.clear();
	Settle_Slots();
}


/// <summary>
/// Judges whether the player list describes a game. With no computer player the person plays alone
/// and the list is accepted. With computer players, not everyone may be on one team, which nothing
/// could win. A refusal leaves its reason in the state's notice.
/// </summary>
bool UISkirmishPresenterClass::Judge_Setup(void)
{
	UISkirmishState & state = State;

	if (state.Watching()) {
		std::vector<int> teams;
		for (int row = 1; row < state.Rows; row++) {
			if (state.Is_Active(row)) {
				teams.push_back(state.Slots[row].Team == 0 ? -1 : state.Slots[row].Team);
			}
		}
		state.Notice = Sides_Problem(Fighting_Sides(teams, 0), 1);
		return(state.Notice.empty());
	}

	if (state.Computer_Count() == 0) {
		state.Notice.clear();
		return(true);
	}

	int shared = -1;
	bool alone = false;
	for (int row = 0; row < state.Rows; row++) {
		if (!state.Is_Playing(row)) {
			continue;
		}

		int team = state.Slots[row].Team;
		if (team == 0 || (shared != -1 && team != shared)) {
			alone = true;
		}
		shared = team;
	}
	if (!alone) {
		state.Notice = "Put a player on a different team to start.";
		return(false);
	}

	state.Notice.clear();
	return(true);
}


void UISkirmishPresenterClass::Execute(UIIntent const & intent)
{
	if (UI_Color_Pick_Intent(State.Picker, intent.Name, intent.Value, intent.Text)) {
		return;
	}
	if (UI_Setting_Row_Execute(State.LobbyRows, intent.Name, intent.Value)) {
		Take_Lobby_Rows();
		return;
	}
	if (intent.Name == "lobbymode") {
		if (Index_In_Range(intent.Value, State.Modes.size()) && intent.Value != State.Mode && !State.Modes[intent.Value].Disabled) {
			State.Mode = intent.Value;
			Service.Settle_Lobby(State, true);
			Settle_Slots();
		}
	} else if (intent.Name == "moreseats" || intent.Name == "fewerseats") {
		if (intent.Name == "fewerseats" && State.ExtraRows > 0) {
			State.Slots[State.Rows - 1].Kind = UI_SKIRMISH_SLOT_OPEN;
			State.ExtraRows--;
		} else if (intent.Name == "moreseats") {
			State.ExtraRows++;
		}
		Settle_Slots();
	} else if (intent.Name == "handle") {
		State.Handle = intent.Text;
	} else if (intent.Name == "slotkind") {
		Choose(intent.Value, FIELD_KIND, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "slotside") {
		Choose(intent.Value, FIELD_SIDE, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "slotstart") {
		Choose(intent.Value, FIELD_START, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "pinstart") {
		// A click on a free pin gives the person's own seat that start; a pin another seat holds is left alone.
		for (UIMapPin const & pin : State.Pins) {
			if (pin.Choice == intent.Value && !pin.Taken) {
				Choose(0, FIELD_START, intent.Value);
			}
		}
	} else if (intent.Name == "slotteam") {
		Choose(intent.Value, FIELD_TEAM, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "bases") {
		State.Bases = intent.Value != 0 || State.Layout.ForceBases;

		if (!State.Bases) {
			State.ShortGame = false;
		}
	} else if (intent.Name == "short") {
		State.ShortGame = intent.Value != 0;
		if (State.ShortGame) {
			State.Bases = true;
		}
	} else if (intent.Name == "crates") {
		State.Crates = intent.Value != 0;
	} else if (intent.Name == "fog") {
		State.Fog = intent.Value != 0;
	} else if (intent.Name == "bridges") {
		State.Bridges = intent.Value != 0;
	} else if (intent.Name == "redeploy") {
		State.Redeploy = intent.Value != 0;
	} else if (intent.Name == "engineer") {
		State.MultiEngineer = intent.Value != 0;
	} else if (intent.Name == "truce") {
		State.HarvesterTruce = intent.Value != 0;
	} else if (intent.Name == "superweapons") {
		State.SuperWeapons = intent.Value != 0;
	} else if (intent.Name == "buildoffally") {
		State.BuildOffAlly = intent.Value != 0;
	} else if (intent.Name == "computerai") {
		State.ComputerAI = Clamp_Low_Wins(intent.Value, 0, COMPUTER_AI_COUNT - 1);
	} else if (intent.Name == "units") {
		State.UnitCount = Clamp_Low_Wins(intent.Value, State.UnitCountMin, State.UnitCountMax);
	} else if (intent.Name == "credits") {
		State.Credits = Clamp_Low_Wins(intent.Value, State.CreditsMin, State.CreditsMax);
	} else if (intent.Name == "tech") {
		State.TechLevel = Clamp_Low_Wins(intent.Value, 1, State.TechLevelMax);
	} else if (intent.Name == "speed") {
		State.GameSpeed = Clamp_Low_Wins(intent.Value, 0, 6);
	} else if (intent.Name == "presetname") {
		State.PresetName = intent.Text;
	} else if (intent.Name == "presetpick") {
		State.PresetPick = intent.Value;
	} else if (intent.Name == "presetsave" && State.PresetsOn) {
		std::string const name = UI_Skirmish_Preset_Name(State.PresetName);
		if (name.empty()) {
			State.Notice = "Type a name for the preset first.";
		} else if (Service.Save_Preset(name, State)) {
			State.Notice = "Saved preset " + name + ".";
			Take_Presets(name);
		} else {
			State.Notice = "The preset could not be saved.";
		}
	} else if (intent.Name == "presetload" && State.PresetsOn) {
		if (Index_In_Range(State.PresetPick, State.PresetList.size())) {
			std::string const name = State.PresetList[State.PresetPick].Label;
			if (Service.Load_Preset(name, State)) {
				Settle_Slots();
				State.Notice = "Loaded preset " + name + ".";
			} else {
				State.Notice = "The preset could not be loaded.";
				Take_Presets("");
			}
		} else {
			State.Notice = "There is no preset to load.";
		}
	} else if (intent.Name == "presetdelete" && State.PresetsOn) {
		if (Index_In_Range(State.PresetPick, State.PresetList.size())) {
			std::string const name = State.PresetList[State.PresetPick].Label;
			Service.Delete_Preset(name);
			State.Notice = "Deleted preset " + name + ".";
			Take_Presets("");
		}
	} else if (intent.Name == "map") {
		Service.Pick_Map(State);
		State.Notice.clear();
		Settle_Slots();
	} else if (intent.Name == "pickopen") {
		Open_Picker(intent.Value);
	} else if (intent.Name == "pickok" || (intent.Name == "ok" && State.Picker.Open)) {
		Apply_Picker();
	} else if (intent.Name == "ok") {
		if (Judge_Setup() && Service.Can_Start(State)) {
			Choice = UI_SKIRMISH_START;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "cancel") {
		Choice = UI_SKIRMISH_CANCEL;
		Result = UI_RESULT_CANCELLED;
	}
}


void UISkirmishPresenterClass::Refresh(void)
{
}


/// <summary>
/// Keeps the value of each lobby row the person can change as their choice, and has the rows settled again, since a
/// value can change what the rows show. A locked row's value is the mode's or the map's, so the choice keeps its own.
/// </summary>
void UISkirmishPresenterClass::Take_Lobby_Rows(void)
{
	for (UISettingRow const & row : State.LobbyRows) {
		if (row.Kind != UISettingRowKind::HEADING && !row.Locked && row.Key.starts_with(UI_SKIRMISH_LOBBY_KEY)) {
			State.Lobby.Set(row.Key.substr(std::string_view(UI_SKIRMISH_LOBBY_KEY).size()), row.Value);
		}
	}
	Service.Settle_Lobby(State, false);
	Settle_Slots();
}


/// <summary>
/// Opens the free color picker on a row, starting from the color the row shows. A row that plays
/// nobody has no color to choose.
/// </summary>
void UISkirmishPresenterClass::Open_Picker(int row)
{
	if (row < 0 || row >= State.Rows || !State.Is_Active(row) || State.Slots[row].Locked) {
		return;
	}
	UI_Color_Pick_Open(State.Picker, row, State.Slots[row].Custom, State.Slots[row].Color, Rivals(row));
}


/// <summary>
/// The colors of the other playing rows, for the picker's duplicate check.
/// </summary>
std::vector<UIColorPickRival> UISkirmishPresenterClass::Rivals(int row) const
{
	std::vector<UIColorPickRival> rivals;
	for (int other = 0; other < State.Rows && other < (int)State.Slots.size(); other++) {
		if (other == row || !State.Is_Active(other)) {
			continue;
		}
		UISkirmishSlot const & slot = State.Slots[other];
		UIColorPickRival rival;
		rival.Custom = slot.Custom != 0;
		rival.Color = rival.Custom ? Player_Color_Preview(slot.Custom) : UI_Stock_Color_RGB(slot.Color);
		rivals.push_back(rival);
	}
	return(rivals);
}


/// <summary>
/// Applies the picker to its row. A color too close to another row keeps the picker open with a notice.
/// </summary>
void UISkirmishPresenterClass::Apply_Picker(void)
{
	UIColorPickState & picker = State.Picker;
	if (!picker.Open || picker.Row < 0 || picker.Row >= State.Rows) {
		picker.Open = false;
		return;
	}

	if (State.Layout.Coop && picker.Custom != 0) {
		picker.Notice = "This map only allows its own colors.";
		return;
	}
	if (State.Layout.Coop && picker.Custom == 0 && !State.Layout.Color_Allowed(picker.Seat)) {
		picker.Notice = "This map does not allow that color.";
		return;
	}
	if (UI_Color_Pick_Clashes(picker, Rivals(picker.Row))) {
		picker.Notice = "Another player has a color too close to this one.";
		return;
	}

	int const row = picker.Row;
	if (picker.Custom != 0) {
		State.Slots[row].Custom = picker.Custom;
	} else {
		Take_Color(row, picker.Seat);
	}

	picker.Open = false;
	picker.Notice.clear();
	State.Notice.clear();
	Settle_Slots();
}


/// <summary>
/// Writes a row's choices as the text kept in the settings file: the kind, the side's value, the
/// color, the start's value and the team, separated by commas.
/// </summary>
std::string UI_Skirmish_Slot_Text(UISkirmishState const & state, int row)
{
	if (!Index_In_Range(row, state.Slots.size())) {
		return(std::string());
	}

	UISkirmishSlot const & slot = state.Slots[row];
	// A spectator is not remembered: the next lobby opens with Random.
	int const side = slot.Side < (int)state.Sides.size() && !state.Sides[slot.Side].Watch ? state.Sides[slot.Side].Value : -1;
	int const start = slot.Start < (int)state.Starts.size() ? state.Starts[slot.Start].Value : 0;

	char text[64];
	std::snprintf(text, sizeof(text), "%d,%d,%d,%d,%d,%u", slot.Kind, side, slot.Color, start, slot.Team, slot.Custom);
	return(text);
}


/// <summary>
/// Takes a row's choices from text written by UI_Skirmish_Slot_Text. A part that is missing or
/// names something the lists no longer hold leaves the row's own choice, or Random.
/// </summary>
void UI_Skirmish_Slot_Parse(UISkirmishState & state, int row, std::string const & text)
{
	if (!Index_In_Range(row, state.Slots.size())) {
		return;
	}

	int values[5];
	unsigned int custom = 0;
	int const read = std::sscanf(text.c_str(), "%d,%d,%d,%d,%d,%u", &values[0], &values[1], &values[2], &values[3], &values[4], &custom);
	if (read < 5) {
		return;
	}

	UISkirmishSlot & slot = state.Slots[row];
	slot.Kind = values[0];

	int index = UI_Skirmish_Option_Index(state.Sides, values[1]);
	slot.Side = index >= 0 ? index : 0;
	slot.Color = values[2];
	index = UI_Skirmish_Option_Index(state.Starts, values[3]);
	slot.Start = index >= 0 ? index : 0;
	slot.Team = values[4];
	slot.Custom = (read == 6 && Player_Color_Is_Custom(custom)) ? Player_Color_Pack(Player_Color_Unpack(custom)) : 0;
}


int UI_Skirmish_Extra_Rows(UISkirmishState const & state, int saved)
{
	if (saved >= 0) {
		return(saved);
	}

	int last_player = 0;
	for (int row = 1; row < (int)state.Slots.size(); row++) {
		if (state.Slots[row].Kind >= UI_SKIRMISH_SLOT_EASY) {
			last_player = row;
		}
	}
	int const base = state.Starts.size() > 1 ? (int)state.Starts.size() - 1 : state.Rows;
	return(std::max(0, last_player + 1 - base));
}


namespace
{

class UISkirmishViewClass : public UIColorPickViewClass
{
	public:
		explicit UISkirmishViewClass(UISkirmishPresenterClass & presenter) :
			UIColorPickViewClass(presenter, "skirmish.rml", "skirmish"),
			Data(presenter),
			Shown(-1)
		{
			for (auto & row : Chosen) {
				for (int & chosen : row) {
					chosen = -2;
				}
			}
		}

		virtual void Sync(void) override
		{
			for (char const * name : Live) {
				Model.DirtyVariable(name);
			}

			Show_Surface("preview", Shown, Data.State.Preview);
			Fit_Overlay("preview", "pins", Data.State.Preview, PinFit);
			Show_Picker(Data.State.Picker);
		}

		/// <summary>
		/// Keeps each drop-down's shown text with its chosen option. A row the presenter gives
		/// another start moves the option's selected attribute behind the drop-down's back, which
		/// leaves the old text showing, so a drop-down whose option moved is told.
		/// </summary>
		virtual void Placed(void) override
		{
			UIRmlViewClass::Placed();

			static char const * const fields[FIELDS] = {"kind", "side", "start", "team"};
			Rml::ElementDocument * document = Document();
			for (int row = 0; document != nullptr && row < UI_SKIRMISH_MAX_SLOTS; row++) {
				for (int field = 0; field < FIELDS; field++) {
					Rml::ElementFormControlSelect * select = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById(fields[field] + std::to_string(row)));
					if (select == nullptr) {
						continue;
					}

					int const chosen = select->GetSelection();
					if (chosen != Chosen[row][field]) {
						Chosen[row][field] = chosen;
						if (chosen >= 0) {
							select->SetSelection(chosen);
						}
					}
				}
			}

			// A mode or a map can change a lobby drop-down's value, which leaves the old text showing in the same way.
			UI_Rml_Show_Selection(document, "lobby-mode", LobbyChosen);
			UI_Rml_Show_Selection(document, "computerai", LobbyChosen);
			UI_Rml_Show_Selection(document, "presetlist", LobbyChosen);
			for (UISettingRow const & row : Data.State.LobbyRows) {
				if (row.Kind == UISettingRowKind::CHOICE) {
					UI_Rml_Show_Selection(document, row.ElementId, LobbyChosen);
				}
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UISkirmishOption> option = model.RegisterStruct<UISkirmishOption>();
			Rml::StructHandle<UISkirmishSlot> slot = model.RegisterStruct<UISkirmishSlot>();
			if (!option || !slot) {
				return(false);
			}
			option.RegisterMember("label", &UISkirmishOption::Label);
			option.RegisterMember("value", &UISkirmishOption::Value);
			option.RegisterMember("color", &UISkirmishOption::Color);
			option.RegisterMember("tip", &UISkirmishOption::Tip);
			option.RegisterMember("disabled", &UISkirmishOption::Disabled);
			option.RegisterMember("watch", &UISkirmishOption::Watch);

			slot.RegisterMember("kind", &UISkirmishSlot::Kind);
			slot.RegisterMember("playing", &UISkirmishSlot::Playing);
			slot.RegisterMember("side", &UISkirmishSlot::Side);
			slot.RegisterMember("color", &UISkirmishSlot::Color);
			slot.RegisterMember("start", &UISkirmishSlot::Start);
			slot.RegisterMember("team", &UISkirmishSlot::Team);
			slot.RegisterMember("locked", &UISkirmishSlot::Locked);
			slot.RegisterMember("note", &UISkirmishSlot::Note);
			slot.RegisterMember("shown", &UISkirmishSlot::Shown);
			slot.RegisterMember("active", &UISkirmishSlot::Active);
			slot.RegisterMember("swatch", &UISkirmishSlot::Swatch);
			slot.RegisterMember("colorname", &UISkirmishSlot::ColorName);
			slot.RegisterMember("colortip", &UISkirmishSlot::ColorTip);

			if (!UI_Register_Map_Pin(model)) {
				return(false);
			}

			if (!UI_Register_Color_Structs(model)) {
				return(false);
			}

			UISkirmishState & state = Data.State;
			// A value the presenter changes is bound through live, so Sync dirties exactly the names bound here.
			Live.clear();
			auto live = [&](char const * name, auto * value) {
				Live.push_back(name);
				return(model.Bind(name, value));
			};
			Live.push_back("settingrows");
			return(UI_Rml_Setting_Rows_Bind(model, "settingrows", state.LobbyRows)
				&& model.RegisterArray<std::vector<UISkirmishOption>>()
				&& model.RegisterArray<std::vector<UISkirmishSlot>>()
				&& model.RegisterArray<std::vector<UIMapPin>>()
				&& live("pins", &state.Pins)
				&& live("presetson", &state.PresetsOn)
				&& live("presetlist", &state.PresetList)
				&& live("presetpick", &state.PresetPick)
				&& live("presetname", &state.PresetName)
				&& model.RegisterArray<std::vector<UIColorPresetOption>>()
				&& model.RegisterArray<std::vector<UIColorRampStep>>()
				&& live("handle", &state.Handle)
				&& model.Bind("kinds", &state.Kinds)
				&& live("sides", &state.Sides)
				&& live("starts", &state.Starts)
				&& live("teamslocked", &state.TeamsLocked)
				&& live("startslocked", &state.StartsLocked)
				&& live("teams", &state.Teams)
				&& model.Bind("declared", &state.Declared)
				&& model.Bind("modeson", &state.HasModes)
				&& model.Bind("modes", &state.Modes)
				&& live("mode", &state.Mode)
				&& live("modetip", &state.ModeTip)
				&& live("slots", &state.Slots)
				&& live("rows", &state.Rows)
				&& live("extrarows", &state.ExtraRows)
				&& live("notice", &state.Notice)
				&& live("startnote", &state.StartNote)
				&& live("mapname", &state.MapName)
				&& live("bases", &state.Bases)
				&& live("baseslocked", &state.Layout.ForceBases)
				&& live("crates", &state.Crates)
				&& live("fog", &state.Fog)
				&& live("bridges", &state.Bridges)
				&& live("truce", &state.HarvesterTruce)
				&& live("redeploy", &state.Redeploy)
				&& live("shortgame", &state.ShortGame)
				&& live("engineer", &state.MultiEngineer)
				&& live("superweapons", &state.SuperWeapons)
				&& live("buildoffally", &state.BuildOffAlly)
				&& live("computerai", &state.ComputerAI)
				&& live("ailocked", &state.Layout.Coop)
				&& live("units", &state.UnitCount)
				&& model.Bind("unitsmin", &state.UnitCountMin)
				&& model.Bind("unitsmax", &state.UnitCountMax)
				&& live("credits", &state.Credits)
				&& model.Bind("creditsmin", &state.CreditsMin)
				&& model.Bind("creditsmax", &state.CreditsMax)
				&& model.Bind("creditsstep", &state.CreditsStep)
				&& live("tech", &state.TechLevel)
				&& model.Bind("techmax", &state.TechLevelMax)
				&& live("speed", &state.GameSpeed)
				&& live("pickopen", &state.Picker.Open)
				&& live("pickswatch", &state.Picker.Swatch)
				&& live("picknotice", &state.Picker.Notice)
				&& live("pickvalue", &state.Picker.Value)
				&& live("pickstyle", &state.Picker.MarkerStyle)
				&& live("pickpresets", &state.Picker.Presets)
				&& live("pickrgb", &state.Picker.ReadRGB)
				&& live("pickhsv", &state.Picker.ReadHSV)
				&& live("picknear", &state.Picker.Nearest)
				&& live("pickramp", &state.Picker.Ramp));
		}

	private:
		UISkirmishPresenterClass & Data;
		// The names of the bound values Sync dirties, filled in by Bind.
		std::vector<char const *> Live;
		int Shown;
		// Where the pins' layer lies over the preview (see Fit_Overlay).
		int PinFit[4] = {-1, -1, -1, -1};
		int Chosen[UI_SKIRMISH_MAX_SLOTS][FIELDS];
		// The same for the lobby's drop-downs, by element id.
		std::map<std::string, int> LobbyChosen;
};

}


std::unique_ptr<UIViewClass> UI_Skirmish_View(UISkirmishPresenterClass & presenter)
{
	return(std::make_unique<UISkirmishViewClass>(presenter));
}
