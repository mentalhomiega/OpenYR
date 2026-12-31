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
#include "roomcomputers.h"
#include "session.h"
#include "spawner.h"


namespace
{

LobbyChoiceType HostChoice;
LobbyChoiceType GuestChoice;
std::string GuestProblem;
RoomOwnComputersClass OwnComputers;

}


bool Lan_Lobby_Offered(void)
{
	return(!Match_Lobby(true).Is_Empty());
}


LobbyChoiceType & Lan_Lobby_Host_Choice(void)
{
	return(HostChoice);
}


void Lan_Lobby_Settle_Host(bool opening)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	if (lobby.Is_Empty()) {
		return;
	}
	if (!lobby.Mode_Is_Playable(lobby.Find_Mode(HostChoice.Mode))) {
		HostChoice.Mode = lobby.Modes[std::max(0, lobby.Playable_Mode(0))].Name;
	}
	int const mode = lobby.Find_Mode(HostChoice.Mode);
	int const index = Mod_Lobby_Map_For_Mode(lobby, mode, opening);
	if (index >= 0 && index != Session.Options.ScenarioIndex) {
		Net2_Set_Map(index);
	}
	if (lobby.Modes[mode].HumanPlayersOnly) {
		if (Lan_Lobby_Layout(true).Coop && !OwnComputers.Is_Noted()) {
			OwnComputers.Note();
		}
		Session.Options.AIPlayers = 0;
	}
}


LobbyLayoutType Lan_Lobby_Layout(bool host)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	LobbyChoiceType const & choice = host ? HostChoice : GuestChoice;
	return(lobby.Layout(lobby.Find_Mode(choice.Mode), Session.ScenarioFileName));
}


void Lan_Lobby_Give_Back_Computers(void)
{
	OwnComputers.Give_Back(false);
}


bool Lan_Lobby_Settle_Seats(void)
{
	LobbyLayoutType const layout = Lan_Lobby_Layout(true);
	if (!layout.Coop) {
		LobbyDeclarationsClass const & lobby = Match_Lobby(true);
		int const mode = lobby.Find_Mode(HostChoice.Mode);
		return(OwnComputers.Give_Back(mode >= 0 && lobby.Modes[mode].HumanPlayersOnly));
	}
	if (!OwnComputers.Is_Noted()) {
		OwnComputers.Note();
	}
	Mod_Lobby_Settle_Computers(layout);

	int const first_country = layout.First_Side(HouseTypeClass::Lobby_Countries());

	bool changed = false;
	for (int index = 0; index < Session.Players.Count(); index++) {
		auto & player = Session.Players[index]->Player;
		if (!layout.Side_Allowed(player.House) && first_country >= 0) {
			player.House = first_country;
			changed = true;
		}
		if (layout.Color_Allowed(player.Color) && !Player_Color_Is_Custom(player.CustomColor)) {
			continue;
		}
		int const color = layout.First_Color(Lobby_Color_Count(), [index](int candidate) {
			for (int other = 0; other < Session.Players.Count(); other++) {
				if (other != index && Session.Players[other]->Player.Color == candidate) {
					return(true);
				}
			}
			return(false);
		});
		if (color >= 0) {
			player.Color = color;
			player.CustomColor = 0;
			changed = true;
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
	SendPublicGameopts(Match_Lobby(true).Network_Text(HostChoice).c_str());
}


bool Lan_Lobby_Take_Text(char const * text)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	LobbyChoiceType choice;
	using ReadType = LobbyDeclarationsClass::NetworkReadType;
	std::string why;
	ReadType const read = lobby.Is_Empty() ? ReadType::UNKNOWN_MODE : lobby.Network_Read(text, choice, &why);

	std::string problem;
	switch (read) {
		case ReadType::OK:
			break;
		case ReadType::UNKNOWN_MODE:
			problem = why.empty() ? "The host plays a game mode that your copy of the game does not have. Install the host's mod files." : why;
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
	for (LobbyEnemyType const & enemy : layout.Computers()) {
		NodeNameType * node = new NodeNameType;
		node->Player.House = enemy.Side;
		node->Player.Color = enemy.Color;
		node->Player.SpawnChoice = enemy.Start;
		node->Player.Handicap = layout.Difficulty;
		std::snprintf(node->Name, sizeof(node->Name), "%s", Computer_AI_Name(Session.Options.ComputerAI.For_Seat(Session.Computers.Count())));
		Session.Computers.Add(node);
	}
	Session.Options.AIPlayers = (int)layout.Computers().size();
	Session.ComputersFromLobby = true;
	DebugString("[Lobby] Co-op layout: %d computer players seated from the map.\n", (int)layout.Computers().size());
}

}


void Lan_Lobby_Commit(bool host)
{
	LobbyChoiceType const & choice = host ? HostChoice : GuestChoice;
	if (!Lan_Lobby_Offered() || choice.Is_Empty() || (!host && !GuestProblem.empty())) {
		Session.Options.LobbyChoice.clear();
	} else if (Match_Lobby(true).Stock) {
		Spawner_Commit_Stock_Mode(choice);
	} else {
		Spawner_Commit_Lobby_Choice(choice, Session.ScenarioFileName, true);
		LobbyLayoutType const layout = Lan_Lobby_Layout(host);
		if (layout.Coop) {
			Seat_Layout_Computers(layout);
			return;
		}
	}
	Room_Computers_Seat_Session(Net2_Seat_Limits());
}
