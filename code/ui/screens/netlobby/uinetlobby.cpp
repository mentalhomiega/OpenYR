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
#include "ui/rml/rmlsettingrows.h"
#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/colorpick/uicolorpickview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <algorithm>
#include <cstdlib>
#include <map>
#include <utility>


static void Settle_Colour(UINetLobbyState & state);


UINetLobbyPresenterClass::UINetLobbyPresenterClass(UINetLobbyServiceClass & service, UINetLobbyState state) :
	State(std::move(state)),
	Service(service),
	Opened(State.Kind)
{
	Settle_Colour(State);
	Mark_Picked();
}


/// The swatch of a player without a color: Random, or a spectator.
static char const * const NoSwatch = "transparent";


/// <summary>
/// Brings the color button's name and swatch in line with the player's color.
/// </summary>
static void Settle_Colour(UINetLobbyState & state)
{
	state.SideTip = state.Side >= 0 && state.Side < (int)state.Sides.size() ? state.Sides[state.Side].Tip : std::string();
	bool const listed = Index_In_Range(state.Color, state.Colors.size());
	std::string const stock = listed ? state.Colors[state.Color].Label : std::string();
	// A room can leave a player's color open (Random, picked when the game starts), as its player row says.
	bool const open = !listed && state.CustomColor == 0;
	state.ColorName = open ? std::string("Random") : UI_Color_Button_Name(stock, state.CustomColor);
	state.ColorTip = open ? std::string("Random: a color is picked when the game starts.") : UI_Color_Name(stock, state.CustomColor);

	std::string const swatch = state.CustomColor != 0 ? UI_Color_CSS(Player_Color_Preview(state.CustomColor))
		: (listed ? state.Colors[state.Color].Color : std::string());
	state.ColorSwatch = swatch.empty() ? NoSwatch : swatch;
	if (state.Watching) {
		state.ColorName = Spectator_Word();
		state.ColorTip = "A spectator takes no color.";
		state.ColorSwatch = NoSwatch;
	}
}


/// <summary>
/// Applies the free color picker. A color too close to another player keeps the picker open.
/// </summary>
static void Apply_Net_Picker(UINetLobbyState & state, UINetLobbyServiceClass & service)
{
	UIColorPickState & picker = state.Picker;
	if (!picker.Open) {
		return;
	}
	if (state.ListedColorsOnly && (picker.Custom != 0 || picker.Seat >= (int)state.Colors.size())) {
		picker.Notice = "This room takes only its listed colors.";
		return;
	}
	if (UI_Color_Pick_Clashes(picker, state.Rivals)) {
		picker.Notice = "Another player has a color too close to this one.";
		return;
	}

	state.Color = picker.Seat;
	state.CustomColor = picker.Custom;
	service.Set_Color(state.Color, state.CustomColor);
	picker.Open = false;
	picker.Notice.clear();
	Settle_Colour(state);
}


void UINetLobbyPresenterClass::Execute(UIIntent const & intent)
{
	if (UI_Color_Pick_Intent(State.Picker, intent.Name, intent.Value, intent.Text)) {
		return;
	}
	if (State.Host && UI_Setting_Row_Execute(State.LobbyRows, intent.Name, intent.Value)) {
		Service.Set_Lobby_Rows(State.LobbyRows);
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
	} else if (intent.Name == "side") {
		if (Index_In_Range(intent.Value, State.Sides.size())) {
			int const country = Service.Resolve_Side(State, intent.Value);
			if (country < 0) {
				return;
			}
			State.Side = intent.Value;
			Service.Set_Side(country);
			Settle_Colour(State);
		}
	} else if (intent.Name == "team") {
		if (Index_In_Range(intent.Value, State.Teams.size())) {
			State.Team = intent.Value;
			Service.Set_Team(State.Team);
		}
	} else if (intent.Name == "start") {
		if (Index_In_Range(intent.Value, State.Starts.size())) {
			State.Start = intent.Value;
			Service.Set_Start(State.Start);
		}
	} else if (intent.Name == "pinstart") {
		// A click on a free pin asks for that start; a pin another player holds, or one of a lobby that cannot choose, is left alone.
		for (UIMapPin const & pin : State.Pins) {
			if (pin.Choice == intent.Value && pin.Choice >= 0 && !pin.Taken && Index_In_Range(pin.Choice, State.Starts.size())) {
				State.Start = pin.Choice;
				Service.Set_Start(State.Start);
			}
		}
	} else if (intent.Name == "pickopen") {
		UI_Color_Pick_Open(State.Picker, 0, State.CustomColor, State.Color, State.Rivals);
	} else if (intent.Name == "pickok" || (intent.Name == "ok" && State.Picker.Open)) {
		Apply_Net_Picker(State, Service);
	} else if (intent.Name == "pick") {
		if (Index_In_Range(intent.Value, State.Players.size())) {
			std::string const & name = State.Players[intent.Value].Name;
			std::vector<std::string>::iterator found = std::find(Picked.begin(), Picked.end(), name);
			if (found != Picked.end()) {
				Picked.erase(found);
			} else {
				Picked.push_back(name);
			}
			Mark_Picked();
		}
	} else if (intent.Name == "kick") {
		std::vector<std::string> kicking;
		for (std::string const & name : Picked) {
			std::vector<UINetPlayerRow>::const_iterator const row = std::find_if(State.Players.begin(), State.Players.end(),
				[&name](UINetPlayerRow const & entry) { return(entry.Name == name); });
			if (row != State.Players.end() && row->Kickable) {
				kicking.push_back(name);
			}
		}
		if (!kicking.empty()) {
			Service.Kick(kicking);
			Picked.clear();
			Mark_Picked();
		}
	} else if (intent.Name == "ban") {
		std::vector<std::string> banning;
		for (std::string const & name : Picked) {
			std::vector<UINetPlayerRow>::const_iterator const row = std::find_if(State.Players.begin(), State.Players.end(),
				[&name](UINetPlayerRow const & entry) { return(entry.Name == name); });
			if (State.HostTools && row != State.Players.end() && row->Kickable) {
				banning.push_back(name);
			}
		}
		if (!banning.empty()) {
			Service.Ban(banning);
			Picked.clear();
			Mark_Picked();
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
		if (State.RoomTools && State.CanIgnore) {
			bool const on = State.IgnoreLabel == "Ignore";
			std::vector<std::string> const names = Picked;
			for (std::string const & name : names) {
				std::vector<UINetPlayerRow>::const_iterator const row = std::find_if(State.Players.begin(), State.Players.end(),
					[&name](UINetPlayerRow const & entry) { return(entry.Name == name); });
				if (row != State.Players.end() && !row->Own && !row->Computer) {
					Service.Set_Ignored(name, on);
				}
			}
		}
	} else if (intent.Name == "accept") {
		if (State.CanAccept) {
			State.CanAccept = false;
			Service.Accept();
		}
	} else if (intent.Name == "bases") {
		Toggle(UI_NET_BASES, intent.Value != 0);
	} else if (intent.Name == "crates") {
		Toggle(UI_NET_CRATES, intent.Value != 0);
	} else if (intent.Name == "short") {
		Toggle(UI_NET_SHORT_GAME, intent.Value != 0);
	} else if (intent.Name == "allies") {
		Toggle(UI_NET_ALLIES, intent.Value != 0);
	} else if (intent.Name == "truce") {
		Toggle(UI_NET_HARVESTER_TRUCE, intent.Value != 0);
	} else if (intent.Name == "fog") {
		Toggle(UI_NET_FOG_OF_WAR, intent.Value != 0);
	} else if (intent.Name == "bridges") {
		Toggle(UI_NET_BRIDGES, intent.Value != 0);
	} else if (intent.Name == "engineer") {
		Toggle(UI_NET_ENGINEER, intent.Value != 0);
	} else if (intent.Name == "redeploy") {
		Toggle(UI_NET_REDEPLOY, intent.Value != 0);
	} else if (intent.Name == "superweapons") {
		Toggle(UI_NET_SUPERWEAPONS, intent.Value != 0);
	} else if (intent.Name == "buildoffally") {
		Toggle(UI_NET_BUILD_OFF_ALLY, intent.Value != 0);
	} else if (intent.Name == "latespectators") {
		Toggle(UI_NET_LATE_SPECTATORS, intent.Value != 0);
	} else if (intent.Name == "unlimitedspectators") {
		if (State.LateSpectators) {
			Toggle(UI_NET_UNLIMITED_SPECTATORS, intent.Value != 0);
		}
	} else if (intent.Name == "speed") {
		Move(UI_NET_SPEED, intent.Value);
	} else if (intent.Name == "moreseats") {
		if (State.CanAddSeat) {
			Service.Set_Extra_Seats(State.ExtraSeats + 1);
		}
	} else if (intent.Name == "fewerseats") {
		if (State.CanRemoveSeat) {
			Service.Set_Extra_Seats(State.ExtraSeats - 1);
		}
	} else if (intent.Name == "aiplayers") {
		Move(UI_NET_AI_PLAYERS, intent.Value);
	} else if (intent.Name == "ailevel") {
		Move(UI_NET_AI_LEVEL, intent.Value);
	} else if (intent.Name == "computerai") {
		Move(UI_NET_COMPUTER_AI, intent.Value);
	} else if (intent.Name == "units") {
		Move(UI_NET_UNITS, intent.Value);
	} else if (intent.Name == "tech") {
		Move(UI_NET_TECH, intent.Value);
	} else if (intent.Name == "credits") {
		Move(UI_NET_CREDITS, intent.Value);
	} else if (intent.Name == "map") {
		Service.Pick_Map();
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
				State.ForceOpen = Ask.Is_Open();
				State.ForceText = Ask.Text();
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
			State.ForceOpen = false;
			Choice = UI_NET_GO;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "forceno") {
		Ask.Close();
		State.ForceOpen = false;
	} else if (intent.Name == "cancel") {
		// Cancel closes the question first; it leaves the room only from the room itself.
		if (Ask.Is_Open()) {
			Ask.Close();
			State.ForceOpen = false;
			return;
		}
		Choice = UI_NET_CANCEL;
		Result = UI_RESULT_CANCELLED;
	}
}


void UINetLobbyPresenterClass::Toggle(UINetSwitch which, bool on)
{
	switch (which) {
		case UI_NET_BASES:
			State.Bases = on;

			if (!on) {
				State.ShortGame = false;
			}
			break;

		case UI_NET_SHORT_GAME:
			State.ShortGame = on;
			if (on) {
				State.Bases = true;
			}
			break;

		case UI_NET_CRATES: State.Crates = on; break;
		case UI_NET_ALLIES: State.Allies = on; break;
		case UI_NET_HARVESTER_TRUCE: State.HarvesterTruce = on; break;
		case UI_NET_FOG_OF_WAR: State.FogOfWar = on; break;
		case UI_NET_BRIDGES: State.Bridges = on; break;
		case UI_NET_ENGINEER: State.MultiEngineer = on; break;
		case UI_NET_REDEPLOY: State.Redeploy = on; break;
		case UI_NET_SUPERWEAPONS: State.SuperWeapons = on; break;
		case UI_NET_BUILD_OFF_ALLY: State.BuildOffAlly = on; break;
		case UI_NET_LATE_SPECTATORS:
			State.LateSpectators = on;
			State.UnlimitedSpectators = State.UnlimitedSpectators && on;
			break;
		case UI_NET_UNLIMITED_SPECTATORS: State.UnlimitedSpectators = on; break;
		default: return;
	}

	Service.Set_Switch(which, on);
	if (which == UI_NET_BASES || which == UI_NET_SHORT_GAME) {
		Service.Set_Switch(UI_NET_BASES, State.Bases);
		Service.Set_Switch(UI_NET_SHORT_GAME, State.ShortGame);
	}
}


void UINetLobbyPresenterClass::Move(UINetSlider which, int value)
{
	int const before = Reading(which);

	switch (which) {
		case UI_NET_SPEED: State.GameSpeed = Clamp_Low_Wins(value, 0, 6); break;
		case UI_NET_AI_PLAYERS: State.AIPlayers = State.AILocked ? State.AIPlayers : Clamp_Low_Wins(value, 0, State.AIPlayersMax); break;
		case UI_NET_AI_LEVEL: State.AILevel = State.AILocked ? State.AILevel : Clamp_Low_Wins(value, 0, 2); break;
		case UI_NET_COMPUTER_AI: State.ComputerAI = State.AILocked ? State.ComputerAI : Clamp_Low_Wins(value, 0, COMPUTER_AI_COUNT - 1); break;
		case UI_NET_UNITS: State.UnitCount = Clamp_Low_Wins(value, State.UnitCountMin, State.UnitCountMax); break;
		case UI_NET_TECH: State.TechLevel = Clamp_Low_Wins(value, 1, State.TechLevelMax); break;
		case UI_NET_CREDITS: State.Credits = Clamp_Low_Wins(value, State.CreditsMin, State.CreditsMax); break;
		default: return;
	}

	if (Reading(which) != before) {
		Service.Set_Slider(which, Reading(which));
	}
}


int UINetLobbyPresenterClass::Reading(UINetSlider which) const
{
	switch (which) {
		case UI_NET_SPEED: return(State.GameSpeed);
		case UI_NET_AI_PLAYERS: return(State.AIPlayers);
		case UI_NET_AI_LEVEL: return(State.AILevel);
		case UI_NET_COMPUTER_AI: return(State.ComputerAI);
		case UI_NET_UNITS: return(State.UnitCount);
		case UI_NET_TECH: return(State.TechLevel);
		case UI_NET_CREDITS: return(State.Credits);
		default: return(0);
	}
}


void UINetLobbyPresenterClass::Refresh(void)
{
	Service.Read(State);
	Settle_Colour(State);
	if (State.Picker.Open) {
		UI_Color_Pick_Mark_Taken(State.Picker, State.Rivals);
	}

	if (!Result.has_value() && (State.Kind != Opened || State.Answered)) {
		Result = UI_RESULT_ACCEPTED;
	}

	Mark_Picked();
	Settle_Pins();

	// The question names the players who are not ready now, and closes when nobody is left or the start can no longer be forced.
	Ask.Update(State.NotReady, State.GoForces && State.CanGo);
	State.ForceOpen = Ask.Is_Open();
	State.ForceText = Ask.Text();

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
/// Builds the pins over the map preview: one for each numbered start, taken by the player who holds it, in that player's
/// colour, and free otherwise. A pin can be clicked only where the lobby lets a player choose a start.
/// </summary>
void UINetLobbyPresenterClass::Settle_Pins(void)
{
	State.Pins.clear();
	for (UIMapPinSpot const & spot : State.PinSpots) {
		UINetPlayerRow const * holder = nullptr;
		for (UINetPlayerRow const & row : State.Players) {
			if (row.Start == spot.Number) {
				holder = &row;
				break;
			}
		}
		UIMapPin pin = UI_Map_Pin_Make(spot, holder != nullptr ? holder->Name : std::string(), holder != nullptr ? holder->Color : std::string());
		for (size_t index = 0; index < State.Starts.size(); index++) {
			if (State.Starts[index].Value == spot.Number - 1 && !State.Starts[index].Disabled) {
				pin.Choice = static_cast<int>(index);
			}
		}
		State.Pins.push_back(pin);
	}
}


void UINetLobbyPresenterClass::Mark_Picked(void)
{
	// A player who has left the list is no longer picked.
	Picked.erase(std::remove_if(Picked.begin(), Picked.end(), [this](std::string const & name) {
		return(std::none_of(State.Players.begin(), State.Players.end(), [&name](UINetPlayerRow const & row) { return(row.Name == name); }));
	}), Picked.end());

	std::string removable;
	bool host_picked = false;
	int others = 0;
	int others_ignored = 0;
	for (UINetPlayerRow & row : State.Players) {
		row.Selected = std::find(Picked.begin(), Picked.end(), row.Name) != Picked.end();
		if (row.Selected) {
			if (!row.Own && !row.Computer) {
				++others;
				others_ignored += row.Ignored ? 1 : 0;
			}
			if (row.Kickable) {
				removable += (removable.empty() ? "" : ", ") + row.Name;
			} else {
				host_picked = true;
			}
		}
	}

	// The kick button is on only when it has someone to remove, and its tip says what it will do or what to do first.
	State.CanKick = !removable.empty();
	if (State.CanKick) {
		State.KickTip = "Remove " + removable + " from the game.";
	} else if (host_picked) {
		State.KickTip = "You cannot remove yourself. Pick another player, or use the leave button.";
	} else {
		State.KickTip = "Click a player in the list first, then use this to remove that player from the game.";
	}

	// Ban is Kick that also keeps the player out of this room until it closes.
	State.CanBan = State.HostTools && State.CanKick;
	State.BanTip = State.CanBan ? "Remove " + removable + " and refuse them if they try to join this room again."
		: "Click a player in the list first, then use this to remove that player and keep them out of this room.";

	// Ignore hides the chat of the players picked; it reads Unignore when every one of them is ignored already.
	State.CanIgnore = State.RoomTools && others > 0;
	State.IgnoreLabel = others > 0 && others_ignored == others ? "Unignore" : "Ignore";
	State.IgnoreTip = !State.CanIgnore ? "Click another player in the list first, then use this to hide that player's chat."
		: State.IgnoreLabel == "Ignore" ? "Hide the chat of the player picked, in the lobby and in rooms."
		: "Show the chat of the player picked again.";
}


namespace
{

/// <summary>Registers the free color picker's presets and binds its variables into a document model.</summary>
static bool Bind_Color_Picker(Rml::DataModelConstructor & model, UIColorPickState & picker)
{
	return(UI_Register_Color_Structs(model)
		&& model.RegisterArray<std::vector<UIColorPresetOption>>()
		&& model.RegisterArray<std::vector<UIColorRampStep>>()
		&& model.Bind("pickopen", &picker.Open)
		&& model.Bind("pickswatch", &picker.Swatch)
		&& model.Bind("picknotice", &picker.Notice)
		&& model.Bind("pickvalue", &picker.Value)
		&& model.Bind("pickstyle", &picker.MarkerStyle)
		&& model.Bind("pickpresets", &picker.Presets)
		&& model.Bind("pickrgb", &picker.ReadRGB)
		&& model.Bind("pickhsv", &picker.ReadHSV)
		&& model.Bind("picknear", &picker.Nearest)
		&& model.Bind("pickramp", &picker.Ramp));
}

/// <summary>Marks the picker's variables as changed in a document model.</summary>
static void Dirty_Color_Picker(Rml::DataModelHandle model)
{
	model.DirtyVariable("pickopen");
	model.DirtyVariable("pickswatch");
	model.DirtyVariable("picknotice");
	model.DirtyVariable("pickvalue");
	model.DirtyVariable("pickstyle");
	model.DirtyVariable("pickpresets");
	model.DirtyVariable("pickrgb");
	model.DirtyVariable("pickhsv");
	model.DirtyVariable("picknear");
	model.DirtyVariable("pickramp");
}


class UINetLobbyViewClass : public UIColorPickViewClass
{
	public:
		UINetLobbyViewClass(UINetLobbyPresenterClass & presenter, char const * document) :
			UIColorPickViewClass(presenter, document, "netlobby"),
			Data(presenter),
			Shown(-1)
		{
		}

	protected:
		bool Bind_Shared(Rml::DataModelConstructor & model)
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
			option.RegisterMember("disabled", &UINetOption::Disabled);
			line.RegisterMember("text", &UINetChatLine::Text);
			line.RegisterMember("color", &UINetChatLine::Color);
			row.RegisterMember("name", &UINetPlayerRow::Name);
			row.RegisterMember("color", &UINetPlayerRow::Color);
			row.RegisterMember("house", &UINetPlayerRow::House);
			row.RegisterMember("hint", &UINetPlayerRow::Hint);
			row.RegisterMember("mark", &UINetPlayerRow::Mark);
			row.RegisterMember("markhint", &UINetPlayerRow::MarkHint);
			row.RegisterMember("colorname", &UINetPlayerRow::ColorName);
			row.RegisterMember("status", &UINetPlayerRow::Status);
			row.RegisterMember("detail", &UINetPlayerRow::Detail);
			row.RegisterMember("note", &UINetPlayerRow::Note);
			row.RegisterMember("selected", &UINetPlayerRow::Selected);
			row.RegisterMember("ignored", &UINetPlayerRow::Ignored);

			if (!UI_Register_Map_Pin(model)) {
				return(false);
			}

			UINetLobbyState & state = Data.State;
			return(model.RegisterArray<std::vector<UINetOption>>()
				&& model.RegisterArray<std::vector<UINetChatLine>>()
				&& model.RegisterArray<std::vector<UINetPlayerRow>>()
				&& model.RegisterArray<std::vector<UIMapPin>>()
				&& model.Bind("players", &state.Players)
				&& model.Bind("chat", &state.Chat)
				&& model.Bind("say", &state.Say)
				&& model.Bind("roomtitle", &state.RoomTitle)
				&& model.Bind("roomchannel", &state.RoomChannel)
				&& model.Bind("roomtip", &state.RoomTip)
				&& model.Bind("networkline", &state.NetworkLine)
				&& model.Bind("networktip", &state.NetworkTip)
				&& model.Bind("startnote", &state.StartNote)
				&& model.Bind("leavelabel", &state.LeaveLabel)
				&& model.Bind("leavetip", &state.LeaveTip)
				&& model.Bind("cankick", &state.CanKick)
				&& model.Bind("kicktip", &state.KickTip)
				&& model.Bind("roomtools", &state.RoomTools)
				&& model.Bind("hosttools", &state.HostTools)
				&& model.Bind("locked", &state.Locked)
				&& model.Bind("autostart", &state.AutoStart)
				&& model.Bind("canban", &state.CanBan)
				&& model.Bind("bantip", &state.BanTip)
				&& model.Bind("canignore", &state.CanIgnore)
				&& model.Bind("ignorelabel", &state.IgnoreLabel)
				&& model.Bind("ignoretip", &state.IgnoreTip));
		}

		void Sync_Shared(void)
		{
			Dirty({"players", "chat"});

			Dirty({"say", "roomtitle", "roomchannel", "roomtip", "networkline", "networktip", "startnote",
				"leavelabel", "leavetip", "cankick", "kicktip", "roomtools", "hosttools", "locked", "autostart", "canban", "bantip",
				"canignore", "ignorelabel", "ignoretip"});

			Show_Newest_Chat();
		}

		void Show_Newest_Chat(void)
		{
			Rml::Element * chat = (Document() != nullptr) ? Document()->GetElementById("chat") : nullptr;
			if (chat != nullptr) {
				chat->SetScrollTop(chat->GetScrollHeight());
			}
		}

		UINetLobbyPresenterClass & Data;

	protected:
		int Shown;
};


class UINetBrowserViewClass : public UINetLobbyViewClass
{
	public:
		explicit UINetBrowserViewClass(UINetLobbyPresenterClass & presenter) :
			UINetLobbyViewClass(presenter, "netlobby.rml")
		{
		}

		virtual void Sync(void) override
		{
			Sync_Shared();
			Dirty({"games", "game", "canjoin", "canwatch", "joinlabel", "handle"});
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			UINetLobbyState & state = Data.State;
			return(Bind_Shared(model)
				&& model.Bind("games", &state.Games)
				&& model.Bind("game", &state.Game)
				&& model.Bind("canjoin", &state.CanJoin)
				&& model.Bind("jointip", &state.JoinTip)
				&& model.Bind("joinlabel", &state.JoinLabel)
				&& model.Bind("handle", &state.Handle));
		}
};


class UINetSetupViewClass : public UINetLobbyViewClass
{
	public:
		explicit UINetSetupViewClass(UINetLobbyPresenterClass & presenter) :
			UINetLobbyViewClass(presenter, "netgame.rml")
		{
		}

		virtual void Loaded(void) override
		{
			UINetLobbyViewClass::Loaded();
			if (Document() != nullptr) {
				Document()->SetClass("host", Data.State.Kind == UI_NET_LOBBY_HOST);
				Document()->SetClass("guest", Data.State.Kind != UI_NET_LOBBY_HOST);
				Document()->SetClass("teams", Data.State.HasTeams);
				Document()->SetClass("seatrow", Data.State.SeatRow);
				Document()->SetClass("titled", !Data.State.RoomTitle.empty());
			}
		}

		virtual void Sync(void) override
		{
			Sync_Shared();
			Dirty({"host", "side", "sidetip", "teams", "team", "starts", "start", "colorname", "colortip", "colorswatch",
				"mapname", "bases", "crates", "shortgame", "allies", "truce", "fog", "bridges", "engineer",
				"redeploy", "superweapons", "buildoffally", "laterow", "latespectators", "latetip", "unlimitedspectators", "unlimitedtip", "speed", "seatrow", "seatnote", "extraseats", "canaddseat", "canremoveseat", "aiplayersmax", "aiplayers", "ailevel", "computerai", "ailocked", "sides", "units", "tech", "credits", "canaccept", "cango", "goforces", "forceopen", "forcetext",
				"declared", "modeson", "baseslocked", "allieslocked", "modes", "mode", "modetip", "settingrows", "pins"});
			Dirty_Color_Picker(Model);

			Show_Surface("preview", Shown, Data.State.Preview);
			Fit_Overlay("preview", "pins", Data.State.Preview, PinFit);
			Show_Picker(Data.State.Picker);
		}

		/// <summary>
		/// A mode or a map can change a lobby drop-down's value, which leaves the old text showing, so the drop-downs
		/// are kept with their chosen option.
		/// </summary>
		virtual void Placed(void) override
		{
			UINetLobbyViewClass::Placed();

			// A room can move our side, team or start behind the drop-down (the host seats us, or answers our request).
			for (char const * id : {"side", "team", "start"}) {
				UI_Rml_Show_Selection(Document(), id, LobbyChosen);
			}
			UI_Rml_Show_Selection(Document(), "lobby-mode", LobbyChosen);
			UI_Rml_Show_Selection(Document(), "computerai", LobbyChosen);
			for (UISettingRow const & row : Data.State.LobbyRows) {
				if (row.Kind == UISettingRowKind::CHOICE) {
					UI_Rml_Show_Selection(Document(), row.ElementId, LobbyChosen);
				}
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			UINetLobbyState & state = Data.State;
			return(Bind_Shared(model)
				&& model.Bind("host", &state.Host)
				&& model.Bind("sides", &state.Sides)
				&& model.Bind("side", &state.Side)
				&& model.Bind("hasteams", &state.HasTeams)
				&& model.Bind("teams", &state.Teams)
				&& model.Bind("team", &state.Team)
				&& model.Bind("starts", &state.Starts)
				&& model.Bind("start", &state.Start)
				&& model.Bind("sidetip", &state.SideTip)
				&& model.Bind("colorname", &state.ColorName)
				&& model.Bind("colortip", &state.ColorTip)
				&& model.Bind("colorswatch", &state.ColorSwatch)
				&& Bind_Color_Picker(model, state.Picker)
				&& model.Bind("mapname", &state.MapName)
				&& model.Bind("pins", &state.Pins)
				&& model.Bind("bases", &state.Bases)
				&& model.Bind("crates", &state.Crates)
				&& model.Bind("shortgame", &state.ShortGame)
				&& model.Bind("allies", &state.Allies)
				&& model.Bind("truce", &state.HarvesterTruce)
				&& model.Bind("fog", &state.FogOfWar)
				&& model.Bind("bridges", &state.Bridges)
				&& model.Bind("engineer", &state.MultiEngineer)
				&& model.Bind("redeploy", &state.Redeploy)
				&& model.Bind("superweapons", &state.SuperWeapons)
				&& model.Bind("buildoffally", &state.BuildOffAlly)
				&& model.Bind("laterow", &state.LateRow)
				&& model.Bind("latespectators", &state.LateSpectators)
				&& model.Bind("latetip", &state.LateTip)
				&& model.Bind("unlimitedspectators", &state.UnlimitedSpectators)
				&& model.Bind("unlimitedtip", &state.UnlimitedTip)
				&& model.Bind("speed", &state.GameSpeed)
				&& model.Bind("seatrow", &state.SeatRow)
				&& model.Bind("seatnote", &state.SeatNote)
				&& model.Bind("extraseats", &state.ExtraSeats)
				&& model.Bind("canaddseat", &state.CanAddSeat)
				&& model.Bind("canremoveseat", &state.CanRemoveSeat)
				&& model.Bind("aiplayers", &state.AIPlayers)
				&& model.Bind("aiplayersmax", &state.AIPlayersMax)
				&& model.Bind("ailevel", &state.AILevel)
				&& model.Bind("computerai", &state.ComputerAI)
				&& model.Bind("ailocked", &state.AILocked)
				&& model.Bind("units", &state.UnitCount)
				&& model.Bind("unitsmin", &state.UnitCountMin)
				&& model.Bind("unitsmax", &state.UnitCountMax)
				&& model.Bind("tech", &state.TechLevel)
				&& model.Bind("techmax", &state.TechLevelMax)
				&& model.Bind("credits", &state.Credits)
				&& model.Bind("creditsmin", &state.CreditsMin)
				&& model.Bind("creditsmax", &state.CreditsMax)
				&& model.Bind("creditsstep", &state.CreditsStep)
				&& model.Bind("canaccept", &state.CanAccept)
				&& model.Bind("cango", &state.CanGo)
				&& model.Bind("goforces", &state.GoForces)
				&& model.Bind("forceopen", &state.ForceOpen)
				&& model.Bind("forcetext", &state.ForceText)
				&& UI_Rml_Setting_Rows_Bind(model, "settingrows", state.LobbyRows)
				&& model.Bind("declared", &state.Declared)
				&& model.Bind("modeson", &state.HasModes)
				&& model.Bind("baseslocked", &state.BasesLocked)
				&& model.Bind("allieslocked", &state.AlliesLocked)
				&& model.Bind("modes", &state.Modes)
				&& model.Bind("mode", &state.Mode)
				&& model.Bind("modetip", &state.ModeTip));
		}

	private:
		// The lobby's drop-downs' chosen options by element id, for UI_Rml_Show_Selection.
		std::map<std::string, int> LobbyChosen;
		// Where the pins' layer lies over the preview (see Fit_Overlay).
		int PinFit[4] = {-1, -1, -1, -1};
};

}


std::unique_ptr<UIViewClass> UI_Net_Browser_View(UINetLobbyPresenterClass & presenter)
{
	return(std::make_unique<UINetBrowserViewClass>(presenter));
}


std::unique_ptr<UIViewClass> UI_Net_Setup_View(UINetLobbyPresenterClass & presenter)
{
	return(std::make_unique<UINetSetupViewClass>(presenter));
}
