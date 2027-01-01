/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/netlobby/uinetlobby.h"

#include "computerai.h"
#include "spectators.h"
#include "strutil.h"
#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <algorithm>
#include <cstdlib>
#include <utility>


UINetLobbyPresenterClass::UINetLobbyPresenterClass(UINetLobbyServiceClass & service, UINetLobbyState state) :
	State(std::move(state)),
	Service(service),
	Opened(State.Kind)
{
	Show_Room();
}


int UINetLobbyPresenterClass::Seat_Of(int row) const
{
	UIRoomRow const * const shown = Room.Row_At(row);
	return(State.Host && shown != nullptr && shown->Computer && shown->Edit ? std::atoi(shown->Key.c_str()) - 1 : -1);
}


/// <summary>
/// The colors the picker holds a new one against: those of every player but the one whose color it is. Row 0 is the player at
/// this machine and the others are the computer players' seats, from 1.
/// </summary>
std::vector<UIColorPickRival> UINetLobbyPresenterClass::Rivals(int row) const
{
	std::vector<UIColorPickRival> rivals = State.Rivals;
	auto const add = [&rivals](int color, unsigned int custom) {
		if (color >= 0 || custom != 0) {
			UIColorPickRival rival;
			rival.Custom = custom != 0;
			rival.Color = rival.Custom ? Player_Color_Preview(custom) : UI_Stock_Color_RGB(color);
			rivals.push_back(rival);
		}
	};
	if (row != 0 && !State.Watching) {
		add(State.Color, State.CustomColor);
	}
	for (int seat = 0; seat < static_cast<int>(State.Computers.size()); seat++) {
		if (seat != row - 1) {
			add(State.Computers[seat].Seat.Color, 0);
		}
	}
	return(rivals);
}


void UINetLobbyPresenterClass::Open_Picker(int row)
{
	UIRoomRow const * const shown = Room.Row_At(row);
	if (shown == nullptr || !shown->Edit || !shown->ColorLock.empty()) {
		return;
	}
	int const seat = Seat_Of(row);
	if (seat < 0) {
		UI_Color_Pick_Open(State.Picker, 0, State.CustomColor, State.Color, Rivals(0));
	} else {
		UI_Color_Pick_Open(State.Picker, seat + 1, 0, std::max(0, State.Computers[seat].Seat.Color), Rivals(seat + 1));
	}
	State.Picker.CanRandom = seat >= 0;
}


/// <summary>
/// Applies the free color picker. A color too close to another player keeps the picker open.
/// </summary>
void UINetLobbyPresenterClass::Apply_Picker(void)
{
	UIColorPickState & picker = State.Picker;
	if (!picker.Open) {
		return;
	}
	int const seat = picker.Row - 1;
	if ((seat >= 0 || State.ListedColorsOnly) && (picker.Custom != 0 || picker.Seat >= (int)State.Colors.size())) {
		picker.Notice = seat >= 0 ? "A computer player takes only a listed color." : "This room takes only its listed colors.";
		return;
	}
	if (UI_Color_Pick_Clashes(picker, Rivals(picker.Row))) {
		picker.Notice = "Another player has a color too close to this one.";
		return;
	}

	if (seat < 0) {
		State.Color = picker.Seat;
		State.CustomColor = picker.Custom;
		Service.Set_Color(State.Color, State.CustomColor);
	} else if (Index_In_Range(seat, State.Computers.size())) {
		State.Computers[seat].Seat.Color = picker.Seat;
		Service.Set_Computers(State.Computers);
	}
	picker.Open = false;
	picker.Notice.clear();
}


/// <summary>
/// Handles a change to a row's boxes: the player's own, or a computer player's for the host.
/// </summary>
bool UINetLobbyPresenterClass::Execute_Row(UIIntent const & intent)
{
	bool const side = intent.Name == "slotside";
	bool const team = intent.Name == "slotteam";
	if (!side && !team && intent.Name != "slotstart") {
		return(false);
	}
	UIRoomRow const * const row = Room.Row_At(intent.Value);
	std::vector<UIRoomOption> const & choices = side ? Room.Sides : team ? Room.Teams : Room.Starts;
	int const place = std::atoi(intent.Text.c_str());
	if (row == nullptr || !row->Edit || !Index_In_Range(place, choices.size()) || !(side ? row->SideLock : team ? row->TeamLock : row->StartLock).empty()) {
		return(true);
	}

	UIRoomOption const & choice = choices[place];
	if (int const seat = Seat_Of(intent.Value); seat >= 0) {
		if (choice.Watch || choice.Disabled) {
			return(true);
		}
		ComputerSeatType & chosen = State.Computers[seat].Seat;
		(side ? chosen.Country : team ? chosen.Team : chosen.Start) = choice.Value;
		for (int other = 0; !side && !team && choice.Value >= 0 && other < static_cast<int>(State.Computers.size()); other++) {
			if (other != seat && State.Computers[other].Seat.Start == choice.Value) {
				State.Computers[other].Seat.Start = ComputerSeatType::RANDOM;
			}
		}
		Service.Set_Computers(State.Computers);
		return(true);
	}

	if (side) {
		int const own = place - (static_cast<int>(Room.Sides.size()) - static_cast<int>(State.Sides.size()));
		int const country = own >= 0 ? Service.Resolve_Side(State, own) : -1;
		if (country >= 0) {
			State.Side = own;
			Service.Set_Side(country);
		}
	} else if (team) {
		State.Team = place;
		Service.Set_Team(place);
	} else {
		State.Start = place;
		Service.Set_Start(place);
	}
	return(true);
}


/// <summary>
/// Handles the host's changes to the list of computer players and to what the computer window sets.
/// </summary>
bool UINetLobbyPresenterClass::Execute_Computers(UIIntent const & intent)
{
	bool const ai = intent.Name == "computerai";
	bool const level = intent.Name == "computerlevel";
	bool const style = intent.Name == "computerstyle";
	bool const copy = intent.Name == "computercopy";
	if (intent.Name == "addcomputer") {
		if (Room.CanAdd) {
			Service.Add_Computer();
		}
		return(true);
	}
	if (!ai && !level && !style && !copy) {
		return(false);
	}
	int const seat = Room.Computer.Open ? Seat_Of(Room.Computer.Row) : -1;
	if (seat < 0) {
		return(true);
	}
	RoomComputerType & computer = State.Computers[seat];
	if (ai) {
		computer.AI = Computer_AI_From_Number(intent.Value);
	} else if (level) {
		computer.Seat.Level = Clamp_Low_Wins(intent.Value, 0, 2);
	} else if (style) {
		if (computer.AI == ComputerAIType::ADVANCED) {
			computer.Style = Play_Style_Choice(intent.Value);
		}
	} else {
		for (RoomComputerType & other : State.Computers) {
			other.AI = computer.AI;
			other.Style = computer.Style;
			other.Seat.Level = computer.Seat.Level;
		}
	}
	Service.Set_Computers(State.Computers);
	return(true);
}


void UINetLobbyPresenterClass::Pick_Row(int index)
{
	if (UIRoomRow const * const row = Room.Row_At(index)) {
		PickedSeat = Seat_Of(index);
		Picked = row->Computer ? std::string() : row->Name;
	}
}


/// <summary>
/// Removes the player picked in the list, or the last computer player when none is picked.
/// </summary>
void UINetLobbyPresenterClass::Remove_Picked(void)
{
	if (!Room.CanRemove) {
		return;
	}
	if (!Picked.empty()) {
		Service.Kick({Picked});
		Picked.clear();
		return;
	}
	int const last = static_cast<int>(State.Computers.size()) - 1;
	Service.Remove_Computer(PickedSeat >= 0 ? PickedSeat : last);
	PickedSeat = PickedSeat >= 0 ? std::min(PickedSeat, last - 1) : -1;
}


void UINetLobbyPresenterClass::Execute(UIIntent const & intent)
{
	Execute_Intent(intent);
	Show_Room();
}


void UINetLobbyPresenterClass::Execute_Intent(UIIntent const & intent)
{
	if (UI_Color_Pick_Intent(State.Picker, intent.Name, intent.Value, intent.Text)
		|| (!State.Picker.Open && !Ask.Is_Open() && UI_Room_Window_Execute(Room, intent))
		|| Execute_Row(intent) || Execute_Computers(intent)) {
		if (intent.Name == "computeropen" && Room.Computer.Open) {
			Pick_Row(Room.Computer.Row);
		}
		return;
	}
	if (State.Host && State.Declared && UI_Setting_Row_Execute(State.LobbyRows, intent.Name, intent.Value)) {
		Service.Set_Lobby_Rows(State.LobbyRows);
		return;
	}
	if (State.Host && intent.Name == "optiondefaults") {
		UI_Room_Options_Reset(State);
		Service.Set_Options(State);
		if (State.Declared) {
			UI_Setting_Rows_Reset(State.LobbyRows);
			Service.Set_Lobby_Rows(State.LobbyRows);
		}
		return;
	}
	UIRoomOptions const before = State;
	if (State.Host && UI_Room_Option_Execute(State, intent.Name, intent.Value)) {
		if (before != State) {
			Service.Set_Options(State);
		}
		return;
	}
	if (intent.Name == "lobbymode") {
		if (State.Host && Index_In_Range(intent.Value, State.Modes.size()) && intent.Value != State.Mode
			&& !State.Modes[intent.Value].Disabled) {
			State.Mode = intent.Value;
			Service.Set_Lobby_Mode(State.Mode);
		}
	} else if (intent.Name == "handle") {
		State.Handle = intent.Text;
		Service.Set_Handle(State.Handle.c_str());
	} else if (intent.Name == "game") {
		if (Index_In_Range(intent.Value, State.Games.size()) && intent.Value != State.Game) {
			State.Game = intent.Value;
			State.CanJoin = State.Game >= 1;
			Service.Select_Game(State.Game);
		}
	} else if (intent.Name == "say") {
		State.Say = intent.Text;

		if (intent.Value != 0) {
			std::string const line = Trimmed(State.Say, TRIM_SPACE_TAB_EOL);
			if (!line.empty()) {
				Service.Say(line.c_str());
			}
			State.Say.clear();
		}
	} else if (intent.Name == "pinstart") {
		// A click on a free pin asks for that start; a pin another player holds, or one of a lobby that cannot choose, is left alone.
		for (UIMapPin const & pin : Room.Pins) {
			if (pin.Choice == intent.Value && pin.Choice >= 0 && !pin.Taken && State.HasTeams && Index_In_Range(pin.Choice, State.Starts.size())) {
				State.Start = pin.Choice;
				Service.Set_Start(State.Start);
			}
		}
	} else if (intent.Name == "pickopen") {
		Open_Picker(intent.Value);
	} else if (intent.Name == "pickrandom") {
		if (State.Picker.Open && Index_In_Range(State.Picker.Row - 1, State.Computers.size())) {
			State.Computers[State.Picker.Row - 1].Seat.Color = ComputerSeatType::RANDOM;
			State.Picker.Open = false;
			Service.Set_Computers(State.Computers);
		}
	} else if (intent.Name == "pickok" || (intent.Name == "ok" && State.Picker.Open)) {
		Apply_Picker();
	} else if (intent.Name == "pick") {
		Pick_Row(intent.Value);
	} else if (intent.Name == "remove") {
		Remove_Picked();
	} else if (intent.Name == "ban") {
		if (Room.CanBan) {
			Service.Ban({Picked});
			Picked.clear();
		}
	} else if (intent.Name == "lock") {
		if (State.HostTools) {
			State.Locked = !State.Locked;
			Service.Set_Locked(State.Locked);
		}
	} else if (intent.Name == "autostart") {
		if (State.HostTools) {
			State.AutoStart = intent.Value != 0;
			Service.Set_Auto_Start(State.AutoStart);
		}
	} else if (intent.Name == "ignore") {
		if (Room.CanIgnore) {
			Service.Set_Ignored(Picked, !Room.Rows[Room.Picked].Ignored);
		}
	} else if (intent.Name == "accept") {
		if (State.CanAccept) {
			State.CanAccept = false;
			Service.Accept();
		}
	} else if (intent.Name == "map") {
		if (State.Host) {
			Service.Pick_Map();
		}
	} else if (intent.Name == "new") {
		Service.Host();
	} else if (intent.Name == "join") {
		if (State.CanJoin) {
			Service.Join();
		}
	} else if (intent.Name == "go") {
		if (State.CanGo && Service.Can_Start()) {
			if (State.GoForces) {
				Ask.Open(State.NotReady);
			} else {
				Choice = UI_NET_GO;
				Result = UI_RESULT_ACCEPTED;
			}
		}
	} else if (intent.Name == "forceyes") {
		// Starts with the players the question names, which the service checks again against who is not ready now.
		if (Ask.Is_Open() && State.GoForces && State.CanGo && Service.Can_Start()) {
			Forced = Ask.Names();
			Ask.Close();
			Choice = UI_NET_GO;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "forceno") {
		Ask.Close();
	} else if (intent.Name == "cancel") {
		// Cancel closes the question first; it leaves the room only from the room itself.
		if (Ask.Is_Open()) {
			Ask.Close();
			return;
		}
		Choice = UI_NET_CANCEL;
		Result = UI_RESULT_CANCELLED;
	}
}


void UINetLobbyPresenterClass::Refresh(void)
{
	Service.Read(State);
	if (State.Picker.Open) {
		UI_Color_Pick_Mark_Taken(State.Picker, Rivals(State.Picker.Row));
	}

	if (!Result.has_value() && (State.Kind != Opened || State.Answered)) {
		Result = UI_RESULT_ACCEPTED;
	}

	// The question names the players who are not ready now, and closes when nobody is left or the start can no longer be forced.
	Ask.Update(State.NotReady, State.GoForces && State.CanGo);
	Show_Room();

	// A host who asked for it starts the match the moment everyone is ready, as a press of Start does.
	if (State.AutoStartDue && !Result.has_value() && State.CanGo && Service.Can_Start()) {
		Choice = UI_NET_GO;
		Result = UI_RESULT_ACCEPTED;
	}

	// A room plays a cue as players come and go, messages arrive and the host starts the game.
	if (State.Kind == UI_NET_LOBBY_HOST || State.Kind == UI_NET_LOBBY_GUEST) {
		UILobbyScene scene;
		size_t others = 0;
		for (UINetPlayerRow const & row : State.Players) {
			if (!row.Computer) {
				bool const own = row.Own || row.Name == State.Handle;
				scene.Players.push_back(UILobbyPlayer{row.Name, own, row.Ignored});
				others += own ? 0 : 1;
			}
		}
		scene.LastSaid = State.LastSaid;
		scene.Mentioned = Lobby_Line_Names(State.LastSaid, State.Handle);
		scene.Starting = State.Starting;
		scene.Host = State.Kind == UI_NET_LOBBY_HOST;
		scene.StartedByPlayer = scene.Host;
		scene.EveryoneReady = scene.Host && others > 0 && State.NotReady.empty() && State.CanGo && !State.GoForces;
		for (UILobbyEvent const & event : Cues.Changes(scene)) {
			UI_Lobby_Alert(event);
		}
	}
}


/// <summary>
/// Makes what the room screen shows from the state.
/// </summary>
void UINetLobbyPresenterClass::Show_Room(void)
{
	if (Opened == UI_NET_LOBBY_GAMES) {
		return;
	}
	Room.Host = State.Host;
	Room.Online = State.RoomTools;
	Room.RoomTitle = State.RoomTitle;
	Room.RoomTip = State.RoomTip;
	Room.Teams = State.Teams;
	Room.Starts = State.Starts;
	Room.Sides = State.Sides;
	if (State.Sides.empty() || State.Sides.front().Value != ComputerSeatType::RANDOM) {
		// A LAN player always has a country, so only the computer players may leave theirs to the game.
		UIRoomOption random;
		random.Label = "Random";
		random.Value = ComputerSeatType::RANDOM;
		random.ComputerOnly = true;
		Room.Sides.insert(Room.Sides.begin(), random);
	}

	Room.Rows.clear();
	Show_People();
	Show_Computers();
	Room.Waiting = State.SeatFree;
	Room.CanAdd = State.Host && State.CanAddComputer;
	Room.AddTip = Room.CanAdd ? UI_ROOM_ADD_TIP : State.AddProblem;
	Mark_Picked();
	// The people stand above the computer players, so one who joins or leaves moves the row the window was opened from.
	auto const opened = std::find_if(Room.Rows.begin(), Room.Rows.end(), [this](UIRoomRow const & row) { return(row.Computer && row.Key == Room.Computer.Key); });
	Room.Computer.Row = opened != Room.Rows.end() ? static_cast<int>(opened - Room.Rows.begin()) : -1;
	int const seat = Seat_Of(Room.Computer.Row);
	if (seat >= 0) {
		UI_Room_Settle_Window(Room, State.Computers[seat].AI, State.Computers[seat].Seat.Level, State.Computers[seat].Style);
	} else {
		Room.Computer.Open = false;
	}

	Room.MapName = State.MapName;
	Room.Pins = UI_Room_Pins(State.PinSpots, Room);
	Room.HasModes = State.HasModes;
	Room.Modes = State.Modes;
	Room.Mode = State.Mode;
	Room.ModeTip = State.Host ? State.ModeTip : "Set by the host. " + State.ModeTip;
	Room.Columns = UI_Room_Option_Columns(State, State.Declared, State.LobbyRows, !State.Host);
	Room.Changes = UI_Room_Changes(Room.Columns);

	Room.Chat = State.Chat;
	for (auto & line : Room.Chat) {
		line.Color = UI_Color_Readable(line.Color);
	}
	Room.Say = State.Say;
	Room.NetworkLine = State.NetworkLine;
	Room.NetworkTip = State.NetworkTip;
	Room.StartNote = State.StartNote;
	Room.SeatNote = State.SeatNote;
	Room.LeaveLabel = State.LeaveLabel;
	Room.LeaveTip = State.LeaveTip;
	Room.CanGo = State.CanGo;
	Room.GoForces = State.GoForces;
	Room.CanAccept = State.CanAccept;
	Room.ForceOpen = Ask.Is_Open();
	Room.ForceText = Ask.Text();
	Room.HostTools = State.HostTools;
	Room.Locked = State.Locked;
	Room.AutoStart = State.AutoStart;
}


/// The stripe of a color left to the game: grey, beside the word Random.
static char const * const RandomSwatch = "#777777";


/// <summary>
/// Adds the people's rows, and the locked ones of the computer players a co-op map seats. Only the row of the player at this
/// machine has boxes.
/// </summary>
void UINetLobbyPresenterClass::Show_People(void)
{
	bool found = false;
	for (UINetPlayerRow const & player : State.Players) {
		UIRoomRow row;
		row.Name = player.Name;
		row.Color = UI_Color_Readable(player.Color);
		row.Computer = player.Computer;
		row.Ignored = player.Ignored;
		row.SideName = player.Hint;
		row.ColorName = player.ColorName;
		row.ColorTip = player.ColorName;
		row.Swatch = player.ColorName.empty() ? std::string() : player.RandomColor ? std::string(RandomSwatch) : player.Color;
		bool const plays = !player.ColorName.empty();
		row.TeamName = plays ? UI_Room_Team_Name(player.Team) : std::string();
		row.StartName = player.Start > 0 ? std::to_string(player.Start) : std::string(plays ? "Random" : "");
		row.StartNumber = player.Start;
		row.Level = player.Level;
		row.Status = player.Status;
		row.StatusTip = player.MarkHint;
		row.Note = player.Note;

		if (!found && !player.Computer && (player.Own || player.Name == State.Handle)) {
			found = true;
			row.Own = true;
			row.Edit = !State.RowLocked;
			row.Key = "0";
			row.Side = State.Side + static_cast<int>(Room.Sides.size() - State.Sides.size());
			row.Team = State.Team;
			row.Start = State.Start;
			row.ColorLock = State.Watching ? UI_ROOM_WATCHING : "";
			row.TeamLock = State.Watching ? UI_ROOM_WATCHING : State.HasTeams ? "" : UI_ROOM_SET_BY_MAP;
			row.StartLock = row.TeamLock;
			std::string const team = row.TeamName;
			std::string const start = row.StartName;
			UI_Room_Name_Choices(Room, row);
			if (!State.HasTeams) {
				row.TeamName = team;
				row.StartName = start;
			}
			bool const listed = Index_In_Range(State.Color, State.Colors.size());
			std::string const stock = listed ? State.Colors[State.Color].Label : std::string();
			if (State.Watching) {
				row.ColorName = Spectator_Word();
				row.ColorTip = "A spectator takes no color.";
				row.Swatch.clear();
			} else if (listed || State.CustomColor != 0) {
				row.ColorName = UI_Color_Button_Name(stock, State.CustomColor);
				row.ColorTip = UI_Color_Name(stock, State.CustomColor);
				row.Swatch = State.CustomColor != 0 ? UI_Color_CSS(Player_Color_Preview(State.CustomColor)) : State.Colors[State.Color].Color;
			} else {
				// A room can leave a player's color open; it is picked when the game starts.
				row.ColorName = "Random";
				row.ColorTip = "The game picks a color when it starts.";
				row.Swatch = RandomSwatch;
			}
		}
		Room.Rows.push_back(row);
	}
}


void UINetLobbyPresenterClass::Show_Computers(void)
{
	std::vector<ComputerAIType> ais;
	for (RoomComputerType const & computer : State.Computers) {
		ais.push_back(computer.AI);
	}
	std::vector<std::string> const names = Computer_Player_Names(ais);
	for (int seat = 0; seat < static_cast<int>(State.Computers.size()); seat++) {
		ComputerSeatType const & chosen = State.Computers[seat].Seat;
		UIRoomRow row;
		row.Key = std::to_string(seat + 1);
		row.Name = names[seat];
		row.Computer = true;
		row.Edit = State.Host;
		row.CanOpen = State.Host;
		row.Level = UI_Room_Level_Name(chosen.Level);
		UI_Room_Show_Style(row, State.Computers[seat].AI, State.Computers[seat].Style);
		for (int side = 0; side < static_cast<int>(Room.Sides.size()); side++) {
			if (Room.Sides[side].Value == chosen.Country && !Room.Sides[side].Watch) {
				row.Side = side;
			}
		}
		row.Team = Clamp_Low_Wins(chosen.Team + 1, 0, static_cast<int>(Room.Teams.size()) - 1);
		for (int start = 0; start < static_cast<int>(Room.Starts.size()); start++) {
			if (Room.Starts[start].Value == chosen.Start) {
				row.Start = start;
			}
		}
		row.StartNumber = chosen.Start + 1;
		UI_Room_Name_Choices(Room, row);
		bool const listed = Index_In_Range(chosen.Color, State.Colors.size());
		row.ColorName = listed ? State.Colors[chosen.Color].Label : std::string("Random");
		row.ColorTip = listed ? row.ColorName : std::string("The game picks a color when it starts.");
		row.Swatch = listed ? State.Colors[chosen.Color].Color : std::string(RandomSwatch);
		row.Color = listed ? UI_Color_Readable(row.Swatch) : std::string();
		Room.Rows.push_back(row);
	}
}


/// <summary>
/// Marks the picked row and says what Remove, Ban and Ignore would do with it.
/// </summary>
void UINetLobbyPresenterClass::Mark_Picked(void)
{
	Room.Picked = -1;
	UINetPlayerRow const * person = nullptr;
	for (int index = 0; index < static_cast<int>(Room.Rows.size()); index++) {
		UIRoomRow & row = Room.Rows[index];
		row.Selected = row.Computer ? PickedSeat >= 0 && Seat_Of(index) == PickedSeat : !Picked.empty() && row.Name == Picked;
		if (row.Selected) {
			Room.Picked = index;
			person = row.Computer ? nullptr : &State.Players[index];
		}
	}
	if (Room.Picked < 0) {
		// A player who has left the list is no longer picked.
		Picked.clear();
		PickedSeat = -1;
	}

	bool const kickable = person != nullptr && person->Kickable;
	Room.CanRemove = State.Host && (person != nullptr ? kickable : !State.Computers.empty());
	if (kickable) {
		Room.RemoveTip = "Removes " + person->Name + " from the game.";
	} else if (person != nullptr) {
		Room.RemoveTip = "You cannot remove yourself. Click another name.";
	} else if (!Room.CanRemove) {
		Room.RemoveTip = "Pick a player to remove.";
	} else {
		Room.RemoveTip = "Removes the player you picked with a click on the name, or the last computer player.";
	}

	// Ban also keeps the player out of this room until it closes.
	Room.CanBan = State.HostTools && kickable;
	Room.BanTip = Room.CanBan ? "Remove " + person->Name + " and refuse them if they try to join this room again."
		: "Click a name in the list first, then use this to remove that player and keep them out of this room.";

	bool const own = person != nullptr && Room.Rows[Room.Picked].Own;
	Room.CanIgnore = State.RoomTools && person != nullptr && !own;
	Room.IgnoreLabel = Room.CanIgnore && person->Ignored ? "Unignore" : "Ignore";
	Room.IgnoreTip = !Room.CanIgnore ? "Click the name of another player first, then use this to hide the chat of that player."
		: person->Ignored ? "Show the chat of the player picked again." : "Hide the chat of the player picked, in the lobby and in rooms.";
}


namespace
{

class UINetBrowserViewClass : public UIRmlViewClass
{
	public:
		explicit UINetBrowserViewClass(UINetLobbyPresenterClass & presenter) :
			UIRmlViewClass(presenter, "netlobby.rml", "netlobby"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Dirty({"players", "chat", "say", "games", "game", "canjoin", "jointip", "joinlabel", "handle"});
			Rml::Element * const chat = (Document() != nullptr) ? Document()->GetElementById("chat") : nullptr;
			if (chat != nullptr) {
				chat->SetScrollTop(chat->GetScrollHeight());
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UINetOption> option = model.RegisterStruct<UINetOption>();
			Rml::StructHandle<UINetChatLine> line = model.RegisterStruct<UINetChatLine>();
			Rml::StructHandle<UINetPlayerRow> row = model.RegisterStruct<UINetPlayerRow>();
			if (!option || !line || !row) {
				return(false);
			}

			option.RegisterMember("label", &UINetOption::Label);
			option.RegisterMember("value", &UINetOption::Value);
			option.RegisterMember("color", &UINetOption::Color);
			option.RegisterMember("tip", &UINetOption::Tip);
			option.RegisterMember("note", &UINetOption::Note);
			line.RegisterMember("text", &UINetChatLine::Text);
			line.RegisterMember("color", &UINetChatLine::Color);
			row.RegisterMember("name", &UINetPlayerRow::Name);

			UINetLobbyState & state = Data.State;
			return(model.RegisterArray<std::vector<UINetOption>>()
				&& model.RegisterArray<std::vector<UINetChatLine>>()
				&& model.RegisterArray<std::vector<UINetPlayerRow>>()
				&& model.Bind("players", &state.Players)
				&& model.Bind("chat", &state.Chat)
				&& model.Bind("say", &state.Say)
				&& model.Bind("games", &state.Games)
				&& model.Bind("game", &state.Game)
				&& model.Bind("canjoin", &state.CanJoin)
				&& model.Bind("jointip", &state.JoinTip)
				&& model.Bind("joinlabel", &state.JoinLabel)
				&& model.Bind("handle", &state.Handle));
		}

	private:
		UINetLobbyPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Net_Browser_View(UINetLobbyPresenterClass & presenter)
{
	return(std::make_unique<UINetBrowserViewClass>(presenter));
}


std::unique_ptr<UIViewClass> UI_Net_Room_View(UINetLobbyPresenterClass & presenter)
{
	return(UI_Room_View(presenter, presenter.Room, presenter.State.Picker, presenter.State.Preview));
}
