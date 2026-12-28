/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "forcestart.h"
#include "lobbymodes.h"
#include "ui/uimappins.h"
#include "ui/uipreview.h"
#include "ui/uisettingrows.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/uilobbysounds.h"
#include "ui/uiscreen.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


enum UINetLobbyKind
{
	UI_NET_LOBBY_NONE,
	UI_NET_LOBBY_GAMES,
	UI_NET_LOBBY_HOST,
	UI_NET_LOBBY_GUEST
};


enum UINetChoice
{
	UI_NET_NONE,
	UI_NET_CANCEL,
	UI_NET_GO,
	UI_NET_STARTED,
};


enum UINetSwitch
{
	UI_NET_BASES,
	UI_NET_CRATES,
	UI_NET_SHORT_GAME,
	UI_NET_ALLIES,
	UI_NET_HARVESTER_TRUCE,
	UI_NET_FOG_OF_WAR,
	UI_NET_BRIDGES,
	UI_NET_ENGINEER,
	UI_NET_REDEPLOY,
	UI_NET_SUPERWEAPONS,
	UI_NET_BUILD_OFF_ALLY,
	UI_NET_LATE_SPECTATORS,
	UI_NET_UNLIMITED_SPECTATORS
};


enum UINetSlider
{
	UI_NET_SPEED,
	UI_NET_AI_PLAYERS,
	UI_NET_AI_LEVEL,
	UI_NET_COMPUTER_AI,
	UI_NET_UNITS,
	UI_NET_TECH,
	UI_NET_CREDITS
};


struct UINetOption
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
};


struct UINetChatLine
{
	std::string Text;
	std::string Color;
};


struct UINetPlayerRow
{
	std::string Name;
	std::string Color;
	std::string House;
	std::string Hint;
	std::string Mark;
	std::string MarkHint;   // What the mark picture means, in words, such as "Host" or "Ready".
	std::string Detail;     // Team and start, where the lobby has them.
	std::string Note;       // A line under the name, such as a different build; empty for none.
	std::string ColorName;  // The player's color in words, where the lobby shows a color column.
	std::string Status;     // "Host", "Ready" or "Not ready", where the lobby shows a status column.
	bool Selected = false;
	bool Kickable = true;   // False for the host's own row.
	bool Own = false;       // The row of this player, who cannot kick, ban or ignore themselves.
	bool Ignored = false;   // This player's chat is hidden for us (CnCNet rooms); the row says so in words.
	bool Computer = false;  // A computer seat, which makes no sound when it comes or goes.
	int Start = 0;          // The number of the map start the player holds, from 1; 0 for none or where the lobby has no starts.

	/// Sets the status text, the mark picture and its hint from whether the player hosts the room or has accepted, as a LAN
	/// and a CnCNet room both show them.
	void Set_Standing(bool host, bool ready)
	{
		Status = host ? "Host" : ready ? "Ready" : "Not ready";
		if (host) {
			Mark = "wolhost.pcx";
			MarkHint = "Host: this player runs the room and starts the game";
		} else if (ready) {
			Mark = "wolacpt.pcx";
			MarkHint = "Ready: this player has accepted and is waiting for the host to start";
		}
	}
};


struct UINetLobbyState
{
	UINetLobbyKind Kind = UI_NET_LOBBY_NONE;
	bool Host = false;

	bool Answered = false;

	std::string Handle;
	std::string Say;

	/// A room's name and channel, shown above the player list; empty where the lobby has no named room.
	std::string RoomTitle;
	std::string RoomChannel;
	std::string RoomTip;    // The hover tip of the room's title. Shown as markup, so it holds no text that others chose.
	/// One line about the match's network options, with the longer text for its hover tip; empty for none.
	std::string NetworkLine;
	std::string NetworkTip;
	/// Says in words why Start or Accept is off, or what happens next; empty for none.
	std::string StartNote;
	/// What the leave button says; empty keeps the stock Cancel.
	std::string LeaveLabel;
	std::string LeaveTip;

	std::vector<UINetOption> Games;
	int Game = 0;

	std::vector<UINetPlayerRow> Players;
	std::vector<UINetChatLine> Chat;
	/// For the lobby's sound cues: the newest chat line another player wrote, and whether the host has started the game.
	std::string LastSaid;
	bool Starting = false;

	std::vector<UINetOption> Sides;
	int Side = 0;
	/// The tip of the box that holds the chosen country.
	std::string SideTip;
	/// Set by the services: the place of the first random selector in Sides, which holds only selectors from there on, and the
	/// selector the player picked with the country it settled on (PickedSelector is 0 for none).
	int FirstSelector = 0;
	int PickedSelector = 0;
	int PickedHouse = -1;
	std::vector<UINetOption> Colors;
	int Color = 0;
	/// Whether the lobby lets each player choose a team and a start; a co-op map settles both itself.
	bool HasTeams = false;
	std::vector<UINetOption> Teams;
	int Team = 0;
	std::vector<UINetOption> Starts;
	int Start = 0;
	/// The free color, zero for the stock color at Color, and the picker over the lobby.
	unsigned int CustomColor = 0;
	/// What the color button shows: its name, its hover tip with the full name of a free color, and
	/// its swatch as a CSS color.
	std::string ColorName;
	std::string ColorTip;
	std::string ColorSwatch;
	/// Is this person watching? The color button then says so and shows no swatch.
	bool Watching = false;
	UIColorPickState Picker;
	/// Whether the room takes only the colors in Colors, as an online room does, so the picker's other colors are refused.
	bool ListedColorsOnly = false;
	/// The colors of the other players, for the picker's duplicate check.
	std::vector<UIColorPickRival> Rivals;

	std::string MapName;
	UIMapPreviewImage Preview;
	/// Where the map's numbered starts lie on the preview (set by the service), and the pins the lobby draws there: free, or
	/// taken by the player who holds the start. The presenter keeps the pins in step with the players.
	std::vector<UIMapPinSpot> PinSpots;
	std::vector<UIMapPin> Pins;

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
	/// LAN lobby only: whether people may watch the match once it runs. A CnCNet room does not show the switch.
	bool LateRow = false;
	bool LateSpectators = false;
	std::string LateTip;
	/// Any number may watch. Only on while LateSpectators is.
	bool UnlimitedSpectators = false;
	std::string UnlimitedTip;

	int GameSpeed = 0;
	int AIPlayers = 0;
	int AIPlayersMax = 7;
	/// LAN lobby only. The seat row shows the seats the host added past the map's numbered starts, the buttons that add
	/// and remove one (the host's), and a note when players start on open ground. A CnCNet room shows none of it.
	bool SeatRow = false;
	int ExtraSeats = 0;
	bool CanAddSeat = false;
	bool CanRemoveSeat = false;
	std::string SeatNote;
	int AILevel = 0;
	/// How the computer players think (computerai.h).
	int ComputerAI = 0;
	/// The mode sets the Bases or the Allies allowed switch.
	bool BasesLocked = false;
	bool AlliesLocked = false;
	/// A co-op or challenge map fixes the computer players and their level, so the host cannot change them.
	bool AILocked = false;
	int UnitCount = 0;
	int UnitCountMin = 0;
	int UnitCountMax = 0;
	int TechLevel = 1;
	int TechLevelMax = 1;
	int Credits = 0;
	int CreditsMin = 0;
	int CreditsMax = 0;
	int CreditsStep = 1;

	/// A mod's declared lobby (docs/LOBBY_MODES.md) for the room: its game modes, the chosen one, and the game options
	/// as rows, which take the place of the switches and the sliders but the AI ones. Declared is false, and the rest
	/// empty, when no mod declares one. A guest's mode and rows are the host's, locked.
	bool Declared = false;
	/// Whether there are modes to choose from: a mod's, or the game's own, which keep the switches and sliders.
	bool HasModes = false;
	std::vector<UINetOption> Modes;
	int Mode = 0;
	std::string ModeTip;
	std::vector<UISettingRow> LobbyRows;

	bool CanAccept = false;
	bool CanGo = true;
	/// Host only. Players are not ready and the start can be forced, so Start reads Force start and asks first, naming the
	/// players in NotReady. A start that cannot be forced stays off, with the reason in StartNote. ForceOpen shows the
	/// question, ForceText is its text; the presenter keeps both true to NotReady (forcestart.h).
	bool GoForces = false;
	std::vector<std::string> NotReady;
	bool ForceOpen = false;
	std::string ForceText;
	bool CanJoin = false;   // The Network games list has a game picked that can be joined or watched.
	std::string JoinLabel;  // What the Join button reads: Watch for a running game its host lets people watch, Running for another.
	std::string JoinTip;
	/// Set by the presenter: whether a player the host may remove is picked in the list, and the kick button's tip.
	bool CanKick = false;
	std::string KickTip;

	/// CnCNet rooms only. RoomTools shows the room's own controls: the ban, lock and auto-start buttons for the host
	/// (HostTools), and the ignore button for everyone. Locked and AutoStart are the host's two switches; AutoStartDue
	/// is set by the service when AutoStart is on and the match can start, and the presenter then acts as Start does.
	bool RoomTools = false;
	bool HostTools = false;
	bool Locked = false;
	bool AutoStart = false;
	bool AutoStartDue = false;
	/// Set by the presenter from the picked players, like CanKick.
	bool CanBan = false;
	std::string BanTip;
	bool CanIgnore = false;
	std::string IgnoreLabel = "Ignore";
	std::string IgnoreTip;
};


class UINetLobbyServiceClass
{
	public:
		virtual ~UINetLobbyServiceClass(void) = default;
		virtual void Read(UINetLobbyState & state) = 0;
		virtual void Set_Handle(char const * name) = 0;
		virtual void Select_Game(int index) = 0;
		virtual void Say(char const * text) = 0;
		virtual void Set_Side(int index) = 0;
		/// The row of the country that choosing this row of State.Sides gives: the row itself for a country, a country picked at
		/// random for a selector, or -1 when none can be had.
		virtual int Resolve_Side(UINetLobbyState &, int row) { return(row); }
		virtual void Set_Color(int index, unsigned int custom) = 0;
		virtual void Set_Team(int) {}
		virtual void Set_Start(int) {}
		virtual void Set_Switch(UINetSwitch which, bool on) = 0;
		virtual void Set_Slider(UINetSlider which, int value) = 0;
		/// The host asks for this many seats past the map's numbered starts (LAN only).
		virtual void Set_Extra_Seats(int) {}
		/// The host picked the mode at this place in State.Modes, or changed a lobby row; the service reads the rows' values.
		virtual void Set_Lobby_Mode(int) {}
		virtual void Set_Lobby_Rows(std::vector<UISettingRow> const &) {}
		virtual void Kick(std::vector<std::string> const & names) = 0;
		/// CnCNet rooms only: the host removes the players and refuses them for the rest of the room's session; the host
		/// locks or unlocks the room, or sets whether the match starts by itself once everyone is ready; a player hides
		/// the chat of another or shows it again. The LAN lobby has none of these.
		virtual void Ban(std::vector<std::string> const &) {}
		virtual void Set_Locked(bool) {}
		virtual void Set_Auto_Start(bool) {}
		virtual void Set_Ignored(std::string const &, bool) {}
		virtual void Accept(void) = 0;
		virtual void Pick_Map(void) = 0;

		virtual void Join(void) = 0;
		virtual void Host(void) = 0;
		virtual bool Can_Start(void) = 0;
};


class UINetLobbyPresenterClass : public UIPresenterClass
{
	public:
		UINetLobbyPresenterClass(UINetLobbyServiceClass & service, UINetLobbyState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UINetLobbyState State;
		UINetChoice Choice = UI_NET_NONE;
		/// The players the host agreed to start without when Choice is UI_NET_GO; empty for a start with everyone ready.
		std::vector<std::string> Forced;

	private:
		void Toggle(UINetSwitch which, bool on);
		void Move(UINetSlider which, int value);
		int Reading(UINetSlider which) const;
		void Mark_Picked(void);
		void Settle_Pins(void);

		UINetLobbyServiceClass & Service;
		UINetLobbyKind Opened;
		UILobbyCuesClass Cues;
		ForceStartAskClass Ask;

		std::vector<std::string> Picked;
};


std::unique_ptr<UIViewClass> UI_Net_Browser_View(UINetLobbyPresenterClass & presenter);
std::unique_ptr<UIViewClass> UI_Net_Setup_View(UINetLobbyPresenterClass & presenter);

// The teams a lobby offers, lettered from A.
inline constexpr int UI_NET_TEAMS = 4;

// Shared by the LAN and CnCNet lobby services; defined in uinetlobbydlg.cpp.
// The map's start positions as waypoint numbers, read again only when the file name changes.
std::vector<int> const & Map_Starts(char const * name);
// The Team and Start choices for the current map, showing the team (from 0, -1 for none) and the start waypoint (-1 for
// Random) this player holds.
void UI_Net_Fill_Teams_Starts(UINetLobbyState & state, int team, int start);
// Adds a player's team letter and start number to their row.
void UI_Net_Add_Team_Start(UINetPlayerRow & row, int team, int start);
bool UI_Net_Apply_Switch(UINetSwitch which, bool on);
bool UI_Net_Apply_Slider(UINetSlider which, int value);
void UI_Net_Fill_Options(UINetLobbyState & state, int ai_players_max, int credits_min);
// Appends the mod's random selectors to State.Sides, showing the picked one while the player's country is the one it settled
// on, and settles a choice of a selector row into a country row (the services' Resolve_Side).
void UI_Net_Add_Selectors(UINetLobbyState & state);
int UI_Net_Resolve_Side(UINetLobbyState & state, int row);

// A declared lobby row's key is this followed by the declared option's name.
inline constexpr char UI_NET_LOBBY_KEY[] = "LobbyOption";

// Shows the declared lobby: its modes with the unplayable ones disabled, the chosen mode, and the options as rows,
// which read_only locks, as a guest's are. The state shows no declared lobby when the choice names no declared mode.
void UI_Net_Fill_Lobby(UINetLobbyState & state, LobbyDeclarationsClass const & lobby, LobbyChoiceType const & choice, bool read_only);
// Greys the countries a co-op or challenge map bars, in a list that holds only countries.
void UI_Net_Bar_Sides(UINetLobbyState & state, LobbyLayoutType const & layout);
// Shows what the mode and the map fix, after the player rows, the teams and the options are filled: the teams, the bases
// and the alliances a mode of the game rules, and for a co-op or challenge map a locked row for each computer seat, and the
// AI players and level locked at the map's. `room` names the lobby in an autotest's log.
void UI_Net_Show_Layout(UINetLobbyState & state, LobbyLayoutType const & layout, char const * room);

UINetLobbyServiceClass & UI_Net_Lobby_Service(void);
UINetChoice UI_Net_Lobby_Run(void);
