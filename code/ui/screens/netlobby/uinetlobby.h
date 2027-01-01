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
#include "playerlimits.h"
#include "roomcomputers.h"
#include "startspots.h"
#include "ui/uimappins.h"
#include "ui/uipreview.h"
#include "ui/uisettingrows.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/room/uiroom.h"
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


using UINetOption = UIRoomOption;
using UINetChatLine = UIRoomChatLine;


struct UINetPlayerRow
{
	std::string Name;
	std::string Color;
	std::string Hint;       // The country.
	std::string MarkHint;   // What the status means, in more words.
	int Team = -1;          // The team from 0, or -1 for none.
	std::string Level;      // How hard a computer player that the map seats plays.
	std::string Note;       // A line under the name, such as a different build; empty for none.
	std::string ColorName;  // The player's color in words, where the lobby shows a color column.
	bool RandomColor = false;  // The color is left to the game.
	std::string Status;     // "Host", "Ready", "Not ready" or "In match", where the lobby shows a status column.
	bool Kickable = true;   // False for the host's own row.
	bool Own = false;       // The row of this player, who cannot kick, ban or ignore themselves.
	bool Ignored = false;   // This player's chat is hidden for us (CnCNet rooms); the row says so in words.
	bool Computer = false;  // A computer seat, which makes no sound when it comes or goes.
	int Start = 0;          // The number of the map start the player holds, from 1; 0 for none or where the lobby has no starts.

	/// Sets the status text from whether the player hosts the room or has accepted.
	void Set_Standing(bool host, bool ready)
	{
		Status = host ? "Host" : ready ? "Ready" : "Not ready";
		if (host) {
			MarkHint = "Host: this player runs the room and starts the game";
		} else if (ready) {
			MarkHint = "Ready: this player has accepted and is waiting for the host to start";
		}
	}

	/// Sets the status text of a player who is not back in the room from its last match.
	void Set_Away(void)
	{
		Status = "In match";
		MarkHint = "In match: this player is not back in the room yet";
	}
};


struct UINetLobbyState : UIRoomSetup
{
	UINetLobbyKind Kind = UI_NET_LOBBY_NONE;
	bool Host = false;

	bool Answered = false;

	std::string Handle;
	std::string Say;

	/// A room's name, shown above the player list; empty where the lobby has no named room.
	std::string RoomTitle;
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
	/// Is this person watching? The row then says so in place of a color.
	bool Watching = false;
	/// Whether this player's own row is locked, as it is until the host is back from the match.
	bool RowLocked = false;
	UIColorPickState Picker;
	/// Whether the room takes only the colors in Colors, as an online room does, so the picker's other colors are refused.
	bool ListedColorsOnly = false;
	/// The colors of the other players, for the picker's duplicate check.
	std::vector<UIColorPickRival> Rivals;

	std::string MapName;
	UIMapPreviewImage Preview;
	/// Where the map's numbered starts lie on the preview.
	std::vector<UIMapPinSpot> PinSpots;

	/// The computer players the host set up, in seat order, and whether there is room for another. A co-op map seats its own,
	/// which stand in Players instead.
	std::vector<RoomComputerType> Computers;
	bool CanAddComputer = false;
	/// Why no computer player fits, while CanAddComputer is false.
	std::string AddProblem;
	/// Whether the room has a seat left for another person.
	bool SeatFree = false;
	/// Says that players start on open ground; empty when none do.
	std::string SeatNote;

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
	/// players in NotReady. A start that cannot be forced stays off, with the reason in StartNote.
	bool GoForces = false;
	std::vector<std::string> NotReady;
	bool CanJoin = false;   // The Network games list has a game picked that can be joined or watched.
	std::string JoinLabel;  // What the Join button reads: Watch for a running game its host lets people watch, Running for another.
	std::string JoinTip;
	/// CnCNet rooms only. RoomTools shows the room's own controls: the ban, lock and auto-start buttons for the host
	/// (HostTools), and the ignore button for everyone. Locked and AutoStart are the host's two switches; AutoStartDue
	/// is set by the service when AutoStart is on and the match can start, and the presenter then acts as Start does.
	bool RoomTools = false;
	bool HostTools = false;
	bool Locked = false;
	bool AutoStart = false;
	bool AutoStartDue = false;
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
		/// The host changed an option; the service takes them all.
		virtual void Set_Options(UIRoomOptions const &) {}
		/// The host's computer players. Adding one takes a seat past the map's numbered starts when the others are filled, and
		/// removing one gives such a seat back.
		virtual void Set_Computers(std::vector<RoomComputerType> const &) {}
		virtual void Add_Computer(void) {}
		virtual void Remove_Computer(int) {}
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
		/// What the room screen shows, made from State.
		UIRoomState Room;
		UINetChoice Choice = UI_NET_NONE;
		/// The players the host agreed to start without when Choice is UI_NET_GO; empty for a start with everyone ready.
		std::vector<std::string> Forced;

	private:
		void Execute_Intent(UIIntent const & intent);
		bool Execute_Row(UIIntent const & intent);
		bool Execute_Computers(UIIntent const & intent);
		void Open_Picker(int row);
		void Apply_Picker(void);
		void Pick_Row(int index);
		void Remove_Picked(void);
		void Show_Room(void);
		void Show_People(void);
		void Show_Computers(void);
		void Mark_Picked(void);
		std::vector<UIColorPickRival> Rivals(int row) const;
		/// The computer seat of a row of the room, or -1 for another row.
		int Seat_Of(int row) const;

		UINetLobbyServiceClass & Service;
		UINetLobbyKind Opened;
		UILobbyCuesClass Cues;
		ForceStartAskClass Ask;

		// The player picked in the list: a person's name, or a computer player's seat.
		std::string Picked;
		int PickedSeat = -1;
};


std::unique_ptr<UIViewClass> UI_Net_Browser_View(UINetLobbyPresenterClass & presenter);
std::unique_ptr<UIViewClass> UI_Net_Room_View(UINetLobbyPresenterClass & presenter);

// The teams a lobby offers, lettered from A.
inline constexpr int UI_NET_TEAMS = MAX_ROOM_TEAMS;

// Shared by the LAN and CnCNet lobby services; defined in uinetlobbydlg.cpp.
// The map's start positions as waypoint numbers, read again only when the file name changes.
std::vector<int> const & Map_Starts(char const * name);
// The Team and Start choices for the current map, showing the team (from 0, -1 for none) and the start waypoint (-1 for
// Random) this player holds.
void UI_Net_Fill_Teams_Starts(UINetLobbyState & state, int team, int start);
// Fills the options, with the least credits the lobby offers, and the computer players from the session.
void UI_Net_Fill_Options(UINetLobbyState & state, int credits_min);
// Fills the late spectators' switches from the room's choice. people names who can watch, for the tip.
void UI_Net_Fill_Late_Spectators(UINetLobbyState & state, char const * people, bool may_lift_limit);
void UI_Net_Fill_Seats(UINetLobbyState & state, SeatCounts const & seats, int numbered_starts, int people);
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
// and the alliances a mode of the game rules, and for a co-op or challenge map a locked row for each computer seat in
// place of the host's computer players. `room` names the lobby in an autotest's log.
void UI_Net_Show_Layout(UINetLobbyState & state, LobbyLayoutType const & layout, char const * room);

UINetLobbyServiceClass & UI_Net_Lobby_Service(void);
UINetChoice UI_Net_Lobby_Run(void);
