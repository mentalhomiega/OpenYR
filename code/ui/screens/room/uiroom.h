/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The room screen (ui/room.rml): the setup of a skirmish, a LAN game and a CnCNet room. Each of them keeps its own presenter
// and service, and shows its state here as a UIRoomState.

#pragma once

#include "computerai.h"
#include "ui/uimappins.h"
#include "ui/uipreview.h"
#include "ui/uiscreen.h"
#include "ui/uisettingrows.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;
struct UIColorPickState;


struct UIRoomOption
{
	std::string Label;
	int Value = 0;
	std::string Color;
	/// The tip shown while the pointer rests on the box that holds the option; empty for none.
	std::string Tip;
	/// A second text on the row of a game in the Network games list: the mods it runs. Empty for none.
	std::string Note;
	/// Shown but not pickable, such as a game mode whose files the mod lacks.
	bool Disabled = false;
	/// The Spectator choice of a country box, which only the player's own row offers.
	bool Watch = false;
	/// A choice only the computer players' rows offer.
	bool ComputerOnly = false;
};


struct UIRoomChatLine
{
	std::string Text;
	std::string Color;
};


/// The match options every room has, as the options window shows them. GameSpeed is the slider's place, 6 the fastest.
struct UIRoomOptions
{
	bool Bases = true;
	bool Crates = true;
	bool ShortGame = false;
	bool Allies = true;
	bool HarvesterTruce = false;
	bool FogOfWar = false;
	bool Bridges = true;
	bool MultiEngineer = false;
	bool Redeploy = true;
	bool SuperWeapons = true;
	bool BuildOffAlly = false;
	bool LateSpectators = false;
	/// Any number may watch. Only on while LateSpectators is.
	bool UnlimitedSpectators = false;

	int GameSpeed = 0;
	int Credits = 0;
	int UnitCount = 0;
	int TechLevel = 1;
	/// Seats past the map's numbered starts, which the host of a LAN game or CnCNet room adds.
	int ExtraSeats = 0;

	bool operator==(UIRoomOptions const &) const = default;
};


/// The options with what a room allows for them.
struct UIRoomSetup : UIRoomOptions
{
	UIRoomOptions Defaults;

	int CreditsMin = 0;
	int CreditsMax = 0;
	int CreditsStep = 1;
	int UnitCountMin = 0;
	int UnitCountMax = 0;
	int TechLevelMax = 1;
	int ExtraSeatsMax = 0;

	/// The mode sets the Bases or the Allies Allowed switch: Bases to on, Allies Allowed to ModeAllies. The room keeps its own
	/// choice for the next mode.
	bool BasesLocked = false;
	bool AlliesLocked = false;
	bool ModeAllies = false;
	/// Which options the room has besides those of every room.
	bool AlliesRow = false;
	bool SeatsRow = false;
	bool LateRow = false;
	bool UnlimitedRow = true;
	std::string LateTip;
	std::string UnlimitedTip;
};


/// The options window's rows under their group headings, in two columns. `declared` holds a mod's own options, which take the
/// place of the match options where the room says so; read_only locks every row, as a guest's are.
std::vector<std::vector<UISettingRow>> UI_Room_Option_Columns(UIRoomSetup const & setup, bool has_declared, std::vector<UISettingRow> const & declared, bool read_only);

/// Applies an option's intent. Returns false, changing nothing, when no option has that name. An option the room locks or
/// does not have keeps its value.
bool UI_Room_Option_Execute(UIRoomSetup & setup, std::string const & intent, int value);

/// Gives every option its default value, apart from the seats added to the room and what the mode sets.
void UI_Room_Options_Reset(UIRoomSetup & setup);


/// An option that differs from its default, as the room lists it.
struct UIRoomChange
{
	std::string Label;
	std::string Value;
	std::string Tip;
};

std::vector<UIRoomChange> UI_Room_Changes(std::vector<std::vector<UISettingRow>> const & columns);


/// The hints of a control that is off, and of Add Computer while it is on.
inline constexpr char const * UI_ROOM_SET_BY_MAP = "Set by the map.";
inline constexpr char const * UI_ROOM_SET_BY_MODE = "Set by the game mode.";
inline constexpr char const * UI_ROOM_WATCHING = "Not used by spectators.";
inline constexpr char const * UI_ROOM_ADD_TIP = "Adds a computer player. With every start of the map taken, it starts on open ground.";


/// One player of the room. A row that can be edited has drop-downs whose choices are places in the room's lists; the others
/// show the same things as text.
struct UIRoomRow
{
	/// The end of the ids of the row's controls: 0 for the player at this machine, the seat's number for a computer player,
	/// and empty for a row without controls.
	std::string Key;
	std::string Name;
	std::string Color;
	bool Own = false;
	bool Computer = false;
	bool NameEdit = false;
	bool Edit = false;
	bool Selected = false;
	bool Ignored = false;

	int Side = 0;
	int Team = 0;
	int Start = 0;
	/// Why the player here cannot change the box, shown as its hint; empty for a box that can be changed.
	std::string SideLock;
	std::string ColorLock;
	std::string TeamLock;
	std::string StartLock;

	std::string SideName;
	std::string SideTip;
	std::string ColorName;
	std::string ColorTip;
	std::string Swatch;
	std::string TeamName;
	std::string StartName;
	/// The number of the map start the player holds, from 1, or 0.
	int StartNumber = 0;

	/// A computer player's button: its difficulty, and its style when its AI has styles.
	std::string Level;
	std::string Style;
	bool CanOpen = false;

	std::string Status;
	std::string StatusTip;
	/// A second line under the status, such as a different build; empty for none.
	std::string Note;
};


/// The small window that sets how a computer player plays.
struct UIRoomComputerWindow
{
	bool Open = false;
	/// The row it was opened from.
	int Row = 0;
	std::string Key;
	std::string Title;
	std::string Color;
	int AI = 0;
	int Level = 0;
	/// The number of a PlayStyleType, PLAY_STYLE_RANDOM, or NO_STYLE while the AI has no styles.
	static constexpr int NO_STYLE = -2;
	int Style = NO_STYLE;
	bool HasStyles = false;
	bool CanCopy = false;
	/// The shown name of ComputerAIType::ADVANCED, and what the AI choice says when pointed at.
	std::string AdvancedName = ADVANCED_AI_NAME;
	std::string Help = "How this computer player thinks. Improved defends against aircraft and answers what its enemies own. " + AdvancedName
		+ " scouts, plans its base by need and gathers its army before it attacks.";
	std::string StyleHelp = "Rusher attacks early, Defender builds more defenses and attacks late, Raider hunts harvesters. Random picks a style in each match.";
	std::string NoStyleHelp = "Only " + AdvancedName + " has playing styles.";
};


struct UIRoomState
{
	/// Whether the player here may change the options, the map and the computer players.
	bool Host = false;
	/// What the room is, for the parts only one of them has.
	bool Skirmish = false;
	bool Online = false;

	std::string RoomTitle;
	/// Shown as markup, so it holds no text that others chose.
	std::string RoomTip;

	/// The name typed in a row whose name can be edited.
	std::string Handle;
	std::vector<UIRoomRow> Rows;
	/// Whether the room has a seat for another person.
	bool Waiting = false;
	std::vector<UIRoomOption> Sides;
	std::vector<UIRoomOption> Teams;
	std::vector<UIRoomOption> Starts;
	/// The place in Rows of the player picked with a click on the name, or -1.
	int Picked = -1;
	/// The tips say why a button is off.
	bool CanAdd = false;
	std::string AddTip;
	bool CanRemove = false;
	std::string RemoveTip;
	UIRoomComputerWindow Computer;

	std::string MapName;
	std::vector<UIMapPin> Pins;
	bool HasModes = false;
	std::vector<UIRoomOption> Modes;
	int Mode = 0;
	std::string ModeTip;

	bool OptionsOpen = false;
	std::vector<std::vector<UISettingRow>> Columns;
	std::vector<UIRoomChange> Changes;

	std::vector<UIRoomChatLine> Chat;
	std::string Say;
	std::string NetworkLine;
	std::string NetworkTip;

	/// What just happened, why the match cannot start or what it waits for, and who starts on open ground; empty for none.
	std::string Notice;
	std::string StartNote;
	std::string SeatNote;

	std::string LeaveLabel;
	std::string LeaveTip;
	bool CanGo = true;
	bool GoForces = false;
	bool CanAccept = false;
	bool ForceOpen = false;
	std::string ForceText;

	/// The tools of a CnCNet room, those of the host and Ignore, which everyone has.
	bool HostTools = false;
	bool Locked = false;
	bool AutoStart = false;
	bool CanBan = false;
	std::string BanTip;
	bool CanIgnore = false;
	std::string IgnoreLabel;
	std::string IgnoreTip;

	/// The named setups of a skirmish.
	bool PresetsOn = false;
	std::vector<UIRoomOption> PresetList;
	int PresetPick = 0;
	std::string PresetName;

	UIRoomRow const * Row_At(int place) const;
	/// The row whose controls end in the key given, or null.
	UIRoomRow const * Row_Keyed(std::string const & key) const;
};


/// The text of a difficulty, 0 the easiest, and of a team from 0, "None" below it.
std::string UI_Room_Level_Name(int level);
std::string UI_Room_Team_Name(int team);

/// Shows the style of a computer player on its button, and nothing for an AI without styles.
void UI_Room_Show_Style(UIRoomRow & row, ComputerAIType ai, int style);

/// The choices of a team box: None, then the teams a room has, each with its number as its value.
std::vector<UIRoomOption> UI_Room_Teams(void);

/// Gives an editable row the names of the choices its boxes show.
void UI_Room_Name_Choices(UIRoomState const & room, UIRoomRow & row);

/// Handles the room's own windows: opens and closes the options and a computer player's settings. Escape and Enter close the
/// one that is open. Returns whether the intent was one of these.
bool UI_Room_Window_Execute(UIRoomState & room, UIIntent const & intent);

/// Brings the computer window in line with its row after the rows were rebuilt, and closes it when the row is gone.
void UI_Room_Settle_Window(UIRoomState & room, ComputerAIType ai, int level, int style);

/// The pins over the map preview: one for each numbered start, taken by the row that holds it and free otherwise.
std::vector<UIMapPin> UI_Room_Pins(std::vector<UIMapPinSpot> const & spots, UIRoomState const & room);

/// The view of a room. The state, the picker and the preview must outlive it.
std::unique_ptr<UIViewClass> UI_Room_View(UIPresenterClass & presenter, UIRoomState & room, UIColorPickState & picker, UIMapPreviewImage const & preview);
