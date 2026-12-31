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

#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"
#include "ui/uilobbyrows.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>


namespace
{

enum SlotField
{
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
	Show_Room();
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
/// Brings the player list in line with the lists the choices point into and with the map: the computer
/// players take the first rows, every choice is in range, no two rows share a color, and no two playing rows share a numbered start.
/// </summary>
void UISkirmishPresenterClass::Settle_Slots(void)
{
	UISkirmishState & state = State;

	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	if (!state.Layout.Coop) {
		std::stable_partition(state.Slots.begin() + 1, state.Slots.end(), [](UISkirmishSlot const & slot) { return(slot.Kind >= UI_SKIRMISH_SLOT_EASY); });
	}
	state.Rows = state.Starts.size() > 1 ? (int)state.Starts.size() - 1 : state.Rows;

	// A match of more players than the map has numbered starts adds rows by hand, up to sixteen.
	state.Rows = Clamp_Low_Wins(state.Rows, 2, UI_SKIRMISH_MAX_SLOTS);
	state.ExtraRows = std::clamp(state.ExtraRows, 0, UI_SKIRMISH_MAX_SLOTS - state.Rows);
	state.Rows += state.ExtraRows;

	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UISkirmishSlot & slot = state.Slots[row];
		slot.Kind = Clamp_Low_Wins(slot.Kind, 0, UI_SKIRMISH_SLOT_KINDS - 1);
		slot.AI = static_cast<int>(Computer_AI_From_Number(slot.AI));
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

}


int UISkirmishPresenterClass::Slot_Of(int row) const
{
	UIRoomRow const * const shown = Room.Row_At(row);
	return(shown != nullptr ? std::atoi(shown->Key.c_str()) : -1);
}


/// <summary>
/// Makes what the room screen shows from the state: a row for the person and one for each computer player.
/// </summary>
void UISkirmishPresenterClass::Show_Room(void)
{
	State.BasesLocked = State.Layout.ForceBases;
	Room.Host = true;
	Room.Skirmish = true;
	Room.Handle = State.Handle;
	Room.Sides = State.Sides;
	Room.Teams = State.Teams;
	Room.Starts = State.Starts;
	Room.Rows.clear();
	for (int slot = 0; slot < State.Rows && slot < static_cast<int>(State.Slots.size()); slot++) {
		if (State.Is_Active(slot)) {
			Show_Row(slot);
		}
	}
	bool const own_seats = !State.Layout.Coop;
	int const computers = State.Computer_Count();
	Room.CanAdd = own_seats && computers + 1 < UI_SKIRMISH_MAX_SLOTS;
	Room.CanRemove = own_seats && computers > 0;
	Room.AddTip = Room.CanAdd ? UI_ROOM_ADD_TIP : own_seats ? "No free seats." : UI_ROOM_SET_BY_MAP;
	Room.RemoveTip = Room.CanRemove ? "Removes the computer player you picked with a click on the name, or the last one."
		: own_seats ? "No computer players." : UI_ROOM_SET_BY_MAP;

	int const slot = Room.Computer.Open ? Slot_Of(Room.Computer.Row) : 0;
	if (slot > 0) {
		UI_Room_Settle_Window(Room, static_cast<ComputerAIType>(State.Slots[slot].AI), State.Slots[slot].Kind - UI_SKIRMISH_SLOT_EASY,
			State.Slots[slot].Style);
	} else {
		Room.Computer.Open = false;
	}

	Room.MapName = State.MapName;
	Room.Pins = UI_Room_Pins(State.PinSpots, Room);
	Room.HasModes = State.HasModes;
	Room.Modes = State.Modes;
	Room.Mode = State.Mode;
	Room.ModeTip = State.ModeTip;
	Room.Columns = UI_Room_Option_Columns(State, State.Declared, State.LobbyRows, false);
	Room.Changes = UI_Room_Changes(Room.Columns);
	Room.Notice = State.Notice;
	Room.StartNote = State.StartNote;
	Room.PresetsOn = State.PresetsOn;
	Room.PresetList = State.PresetList;
	Room.PresetPick = State.PresetPick;
	Room.PresetName = State.PresetName;
}


void UISkirmishPresenterClass::Show_Row(int slot)
{
	UISkirmishSlot const & held = State.Slots[slot];
	UIRoomRow row;
	row.Key = std::to_string(slot);
	row.Edit = true;
	row.Color = UI_Color_Readable(held.Swatch);
	row.Side = held.Side;
	row.Team = held.Team;
	row.Start = held.Start;
	row.StartNumber = held.Playing && Index_In_Range(held.Start, State.Starts.size()) ? State.Starts[held.Start].Value : 0;
	row.SideLock = held.Locked ? held.Note : "";
	row.ColorLock = held.Locked ? held.Note : held.Playing ? "" : UI_ROOM_WATCHING;
	row.TeamLock = !row.ColorLock.empty() || !State.TeamsLocked ? row.ColorLock : State.Layout.Coop ? UI_ROOM_SET_BY_MAP : UI_ROOM_SET_BY_MODE;
	row.StartLock = !row.ColorLock.empty() || !State.StartsLocked ? row.ColorLock : UI_ROOM_SET_BY_MODE;
	row.ColorName = held.ColorName;
	row.ColorTip = held.ColorTip;
	row.Swatch = held.Swatch;
	row.Note = held.Note;
	UI_Room_Name_Choices(Room, row);
	if (slot == 0) {
		row.Own = true;
		row.NameEdit = true;
		row.Name = State.Handle.empty() ? std::string("You") : State.Handle;
		row.Status = "You";
	} else {
		std::vector<ComputerAIType> ais;
		for (int other = 1; other < State.Rows; other++) {
			if (State.Is_Active(other)) {
				ais.push_back(State.Layout.Coop ? ComputerAIType::CLASSIC : static_cast<ComputerAIType>(State.Slots[other].AI));
			}
		}
		row.Computer = true;
		row.Name = Computer_Player_Names(ais)[Room.Rows.size() - 1];
		row.Level = UI_Room_Level_Name(held.Kind - UI_SKIRMISH_SLOT_EASY);
		UI_Room_Show_Style(row, ais[Room.Rows.size() - 1], held.Style);
		row.CanOpen = !held.Locked;
		row.Selected = slot == Picked;
	}
	Room.Rows.push_back(row);
}


/// <summary>
/// Seats another computer player like the last one. Past the map's numbered starts it brings a row for a seat on open ground.
/// </summary>
void UISkirmishPresenterClass::Add_Computer(void)
{
	int const slot = State.Computer_Count() + 1;
	if (!Room.CanAdd) {
		return;
	}
	if (slot >= State.Rows) {
		State.ExtraRows++;
	}
	// A smaller map hides rows without emptying them, so the row may still hold its player.
	UISkirmishSlot & added = State.Slots[slot];
	if (added.Kind < UI_SKIRMISH_SLOT_EASY) {
		added.Kind = slot > 1 ? State.Slots[slot - 1].Kind : static_cast<int>(UI_SKIRMISH_SLOT_MEDIUM);
		added.AI = slot > 1 ? State.Slots[slot - 1].AI : State.ComputerAI;
		added.Style = slot > 1 ? State.Slots[slot - 1].Style : PLAY_STYLE_RANDOM;
		added.Side = 0;
		added.Start = 0;
		added.Team = State.Layout.Teams == LobbyTeamRule::REQUIRED ? UI_SKIRMISH_MAX_TEAMS : 0;
	}
	State.Notice.clear();
	Settle_Slots();
}


void UISkirmishPresenterClass::Remove_Computer(void)
{
	if (!Room.CanRemove) {
		return;
	}
	int const slot = State.Is_Active(Picked) && Picked > 0 ? Picked : State.Computer_Count();
	if (State.ExtraRows > 0 && State.Computer_Count() + 1 == State.Rows) {
		State.ExtraRows--;
	}
	State.Slots[slot].Kind = UI_SKIRMISH_SLOT_OPEN;
	// The players a smaller map hides must not move up into the seat.
	for (int hidden = State.Rows; hidden < UI_SKIRMISH_MAX_SLOTS; hidden++) {
		State.Slots[hidden].Kind = UI_SKIRMISH_SLOT_OPEN;
	}
	State.Notice.clear();
	Settle_Slots();
	Picked = Picked > 0 ? std::min(Picked, State.Computer_Count()) : 0;
}


/// <summary>
/// Handles the changes to the list of computer players and to what the computer window sets.
/// </summary>
bool UISkirmishPresenterClass::Execute_Computers(UIIntent const & intent)
{
	bool const ai = intent.Name == "computerai";
	bool const level = intent.Name == "computerlevel";
	bool const style = intent.Name == "computerstyle";
	bool const copy = intent.Name == "computercopy";
	if (intent.Name == "addcomputer") {
		Add_Computer();
	} else if (intent.Name == "remove") {
		Remove_Computer();
	} else if (intent.Name == "pick") {
		Picked = std::max(0, Slot_Of(intent.Value));
	} else if (!ai && !level && !style && !copy) {
		return(false);
	}
	int const slot = (ai || level || style || copy) && Room.Computer.Open ? Slot_Of(Room.Computer.Row) : 0;
	if (slot <= 0 || State.Slots[slot].Locked) {
		return(true);
	}
	UISkirmishSlot & computer = State.Slots[slot];
	if (ai) {
		computer.AI = static_cast<int>(Computer_AI_From_Number(intent.Value));
		State.ComputerAI = computer.AI;
		if (Computer_AI_From_Number(computer.AI) != ComputerAIType::ADVANCED) {
			computer.Style = PLAY_STYLE_RANDOM;
		}
	} else if (level) {
		computer.Kind = UI_SKIRMISH_SLOT_EASY + Clamp_Low_Wins(intent.Value, 0, 2);
	} else if (style) {
		if (Computer_AI_From_Number(computer.AI) == ComputerAIType::ADVANCED) {
			computer.Style = Play_Style_Choice(intent.Value);
		}
	} else {
		for (int other = 1; other < State.Rows; other++) {
			if (State.Is_Active(other)) {
				State.Slots[other].AI = computer.AI;
				State.Slots[other].Style = computer.Style;
				State.Slots[other].Kind = computer.Kind;
			}
		}
	}
	return(true);
}


/// <summary>
/// Sets one drop-down choice of a row. A start another row holds changes places with it, so the
/// player list never shows two rows sharing one.
/// </summary>
void UISkirmishPresenterClass::Choose(int row, int field, int index)
{
	UISkirmishState & state = State;
	if (row < 0 || row >= state.Rows || state.Slots[row].Locked) {
		return;
	}

	UISkirmishSlot & slot = state.Slots[row];
	switch (field) {
		case FIELD_SIDE:
			if (Index_In_Range(index, state.Sides.size()) && !state.Sides[index].Disabled && (row == 0 || !state.Sides[index].Watch)) {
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
		state.Notice = Sides_Problem(Fighting_Sides(teams), 1);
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
	Execute_Intent(intent);
	Show_Room();
}


void UISkirmishPresenterClass::Execute_Intent(UIIntent const & intent)
{
	if (UI_Color_Pick_Intent(State.Picker, intent.Name, intent.Value, intent.Text)
		|| (!State.Picker.Open && UI_Room_Window_Execute(Room, intent)) || Execute_Computers(intent)) {
		if (intent.Name == "computeropen") {
			Picked = std::max(0, Slot_Of(intent.Value));
		}
		return;
	}
	if (State.Declared && UI_Setting_Row_Execute(State.LobbyRows, intent.Name, intent.Value)) {
		Take_Lobby_Rows();
		return;
	}
	State.BasesLocked = State.Layout.ForceBases;
	if (intent.Name == "optiondefaults") {
		UI_Room_Options_Reset(State);
		if (State.Declared) {
			UI_Setting_Rows_Reset(State.LobbyRows);
			Take_Lobby_Rows();
		}
		return;
	}
	if (UI_Room_Option_Execute(State, intent.Name, intent.Value)) {
		return;
	}
	if (intent.Name == "lobbymode") {
		if (Index_In_Range(intent.Value, State.Modes.size()) && intent.Value != State.Mode && !State.Modes[intent.Value].Disabled) {
			State.Mode = intent.Value;
			Service.Settle_Lobby(State, true);
			Settle_Slots();
		}
	} else if (intent.Name == "handle") {
		State.Handle = intent.Text;
	} else if (intent.Name == "slotside") {
		Choose(Slot_Of(intent.Value), FIELD_SIDE, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "slotstart") {
		Choose(Slot_Of(intent.Value), FIELD_START, std::atoi(intent.Text.c_str()));
	} else if (intent.Name == "pinstart") {
		// A click on a free pin gives the person's own seat that start; a pin another seat holds is left alone.
		for (UIMapPin const & pin : Room.Pins) {
			if (pin.Choice == intent.Value && !pin.Taken) {
				Choose(0, FIELD_START, intent.Value);
			}
		}
	} else if (intent.Name == "slotteam") {
		Choose(Slot_Of(intent.Value), FIELD_TEAM, std::atoi(intent.Text.c_str()));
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
		Open_Picker(Slot_Of(intent.Value));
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
	UI_Lobby_Take_Rows(State.LobbyRows, UI_SKIRMISH_LOBBY_KEY, State.Lobby);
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
		if (other == row || !State.Is_Playing(other)) {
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
/// color, the start's value, the team, the free color and the AI, separated by commas.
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

	char text[80];
	std::snprintf(text, sizeof(text), "%d,%d,%d,%d,%d,%u,%d,%d", slot.Kind, side, slot.Color, start, slot.Team, slot.Custom, slot.AI, slot.Style);
	return(text);
}


/// <summary>
/// Takes a row's choices from text written by UI_Skirmish_Slot_Text. A part that is missing or
/// names something the lists no longer hold leaves the row's own choice, or Random. Text saved without an AI takes the state's, and without a
/// style Random.
/// </summary>
void UI_Skirmish_Slot_Parse(UISkirmishState & state, int row, std::string const & text)
{
	if (!Index_In_Range(row, state.Slots.size())) {
		return;
	}

	int values[5];
	unsigned int custom = 0;
	int ai = state.ComputerAI;
	int style = PLAY_STYLE_RANDOM;
	int const read = std::sscanf(text.c_str(), "%d,%d,%d,%d,%d,%u,%d,%d", &values[0], &values[1], &values[2], &values[3], &values[4], &custom, &ai, &style);
	if (read < 5) {
		return;
	}

	UISkirmishSlot & slot = state.Slots[row];
	slot.Kind = values[0];
	slot.AI = ai;
	slot.Style = Computer_AI_From_Number(ai) == ComputerAIType::ADVANCED ? Play_Style_Choice(style) : PLAY_STYLE_RANDOM;

	int index = UI_Skirmish_Option_Index(state.Sides, values[1]);
	slot.Side = index >= 0 ? index : 0;
	slot.Color = values[2];
	index = UI_Skirmish_Option_Index(state.Starts, values[3]);
	slot.Start = index >= 0 ? index : 0;
	slot.Team = values[4];
	slot.Custom = (read >= 6 && Player_Color_Is_Custom(custom)) ? Player_Color_Pack(Player_Color_Unpack(custom)) : 0;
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


std::unique_ptr<UIViewClass> UI_Skirmish_View(UISkirmishPresenterClass & presenter)
{
	return(UI_Room_View(presenter, presenter.Room, presenter.State.Picker, presenter.State.Preview));
}
