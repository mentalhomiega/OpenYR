/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "lanlobbymode.h"

#include <algorithm>
#include <cstdio>

#include "dbgprint.h"
#include "diff.hh"
#include "houstype.h"
#include "lobbycolor.h"
#include "modlobby.h"
#include "mplayer.h"
#include "netdlg2.h"
#include "netshare.h"
#include "playercolor.h"
#include "session.h"
#include "spawner.h"


namespace
{

LobbyChoiceType HostChoice;
LobbyChoiceType GuestChoice;
std::string GuestProblem;

}


bool Lan_Lobby_Offered(void)
{
	return(!Mod_Lobby_Network().Is_Empty());
}


LobbyChoiceType & Lan_Lobby_Host_Choice(void)
{
	return(HostChoice);
}


void Lan_Lobby_Settle_Host(void)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby_Network();
	if (lobby.Is_Empty()) {
		return;
	}
	if (!lobby.Mode_Is_Playable(lobby.Find_Mode(HostChoice.Mode))) {
		HostChoice.Mode = lobby.Modes[std::max(0, lobby.Playable_Mode(0))].Name;
	}
	int const mode = lobby.Find_Mode(HostChoice.Mode);
	int const index = Mod_Lobby_Map_For_Mode(lobby, mode);
	if (index >= 0 && index != Session.Options.ScenarioIndex) {
		Net2_Set_Map(index);
	}
	if (lobby.Modes[mode].HumanPlayersOnly) {
		Session.Options.AIPlayers = 0;
	}
}


LobbyLayoutType Lan_Lobby_Layout(bool host)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby_Network();
	LobbyChoiceType const & choice = host ? HostChoice : GuestChoice;
	return(lobby.Layout(lobby.Find_Mode(choice.Mode), Session.ScenarioFileName));
}


bool Lan_Lobby_Settle_Seats(void)
{
	LobbyLayoutType const layout = Lan_Lobby_Layout(true);
	if (!layout.Coop) {
		return(false);
	}
	Session.Options.AIPlayers = (int)layout.Computers().size();
	if (layout.Difficulty >= 0) {
		Session.Options.AIDifficulty = (DiffType)Opposite_Difficulty(layout.Difficulty);
	}

	std::vector<int> const countries = HouseTypeClass::Lobby_Countries();
	auto const first_country = std::find_if(countries.begin(), countries.end(), [&layout](int house) { return(layout.Side_Allowed(house)); });

	bool changed = false;
	for (int index = 0; index < Session.Players.Count(); index++) {
		auto & player = Session.Players[index]->Player;
		if (!layout.Side_Allowed(player.House) && first_country != countries.end()) {
			player.House = *first_country;
			changed = true;
		}
		if (layout.Color_Allowed(player.Color) && !Player_Color_Is_Custom(player.CustomColor)) {
			continue;
		}
		for (int color = 0; color < Lobby_Color_Count(); color++) {
			bool taken = false;
			for (int other = 0; other < Session.Players.Count(); other++) {
				taken = taken || (other != index && Session.Players[other]->Player.Color == color);
			}
			if (layout.Color_Allowed(color) && !taken) {
				player.Color = color;
				player.CustomColor = 0;
				changed = true;
				break;
			}
		}
	}
	if (Session.Players.Count() > 0) {
		Session.House = Session.Players[0]->Player.House;
		Session.ColorIdx = Session.Players[0]->Player.Color;
		Session.CustomColor = Session.Players[0]->Player.CustomColor;
	}
	return(changed);
}


void Lan_Lobby_Send(void)
{
	if (Net2LobbyPhase != NET2_LOBBY_HOST || !Lan_Lobby_Offered()) {
		return;
	}
	SendPublicGameopts(Mod_Lobby_Network().Network_Text(HostChoice).c_str());
}


bool Lan_Lobby_Take_Text(char const * text)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby_Network();
	LobbyChoiceType choice;
	using ReadType = LobbyDeclarationsClass::NetworkReadType;
	std::string why;
	ReadType const read = lobby.Is_Empty() ? ReadType::UNKNOWN_MODE : lobby.Network_Read(text, choice, &why);

	std::string problem;
	switch (read) {
		case ReadType::OK:
			break;
		case ReadType::UNKNOWN_MODE:
			problem = why.empty() ? "The host plays a game mode that your copy of the mod does not declare. Install the host's mod files." : why;
			break;
		case ReadType::UNPLAYABLE:
			problem = "The host's game mode " + choice.Mode + " cannot be played here. " + lobby.Modes[lobby.Find_Mode(choice.Mode)].Problem;
			break;
		case ReadType::DIFFERENT:
			problem = why;
			break;
		default:
			problem = "Your game mode and option files differ from the host's. Install the same mod files as the host.";
			break;
	}

	std::string const before = GuestChoice.To_Text() + "|" + GuestProblem;
	bool const received = !GuestChoice.Is_Empty() || !GuestProblem.empty();
	GuestChoice = read == ReadType::OK ? choice : LobbyChoiceType();
	GuestProblem = problem;
	bool const changed = GuestChoice.To_Text() + "|" + GuestProblem != before;
	if (changed) {
		DebugString("[Lobby] LAN lobby files: the host sent \"%.40s\", this machine declares %s\n", text, lobby.Declared_Text().c_str());
		DebugString("[Lobby] The LAN host's game mode is \"%s\", choice %s%s%s\n", choice.Mode.c_str(), GuestChoice.To_Text().c_str(),
			problem.empty() ? "" : "; problem: ", problem.c_str());
	}
	return(changed && received);
}


void Lan_Lobby_Forget_Guest(void)
{
	GuestChoice = LobbyChoiceType();
	GuestProblem.clear();
}


LobbyChoiceType const & Lan_Lobby_Guest_Choice(void)
{
	return(GuestChoice);
}


std::string const & Lan_Lobby_Guest_Problem(void)
{
	return(GuestProblem);
}


namespace
{

// A co-op or challenge map's computer players take the seats the map names, on every machine alike; the people's seats
// are the lobby's own, and their team is joined when the houses are made (Scenario.cpp).
void Seat_Layout_Computers(LobbyLayoutType const & layout)
{
	Clear_Vector(&Session.Computers);
	if (!layout.Coop) {
		return;
	}
	for (LobbyEnemyType const & enemy : layout.Computers()) {
		NodeNameType * node = new NodeNameType;
		node->Player.House = enemy.Side;
		node->Player.Color = enemy.Color;
		node->Player.SpawnChoice = enemy.Start;
		node->Player.Handicap = layout.Difficulty;
		std::snprintf(node->Name, sizeof(node->Name), "%s", Computer_Difficulty_Name(Opposite_Difficulty(layout.Difficulty >= 0 ? layout.Difficulty : DIFF_NORMAL)));
		Session.Computers.Add(node);
	}
	Session.Options.AIPlayers = (int)layout.Computers().size();
	DebugString("[Lobby] Co-op layout: %d computer players seated from the map.\n", (int)layout.Computers().size());
}

}


void Lan_Lobby_Commit(bool host)
{
	LobbyChoiceType const & choice = host ? HostChoice : GuestChoice;
	if (!Lan_Lobby_Offered() || choice.Is_Empty() || (!host && !GuestProblem.empty())) {
		Session.Options.LobbyChoice.clear();
		return;
	}
	Spawner_Commit_Lobby_Choice(choice, Session.ScenarioFileName, true);
	Seat_Layout_Computers(Lan_Lobby_Layout(host));
}
