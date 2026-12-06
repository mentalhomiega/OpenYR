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

#include "dbgprint.h"
#include "modlobby.h"
#include "netdlg2.h"
#include "netshare.h"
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
	ReadType const read = lobby.Is_Empty() ? ReadType::UNKNOWN_MODE : lobby.Network_Read(text, choice);

	std::string problem;
	switch (read) {
		case ReadType::OK:
			break;
		case ReadType::UNKNOWN_MODE:
			problem = "The host plays a game mode that your copy of the mod does not declare. Install the host's mod files.";
			break;
		case ReadType::UNPLAYABLE:
			problem = "The host's game mode " + choice.Mode + " cannot be played here. " + lobby.Modes[lobby.Find_Mode(choice.Mode)].Problem;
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


void Lan_Lobby_Commit(bool host)
{
	LobbyChoiceType const & choice = host ? HostChoice : GuestChoice;
	if (!Lan_Lobby_Offered() || choice.Is_Empty() || (!host && !GuestProblem.empty())) {
		Session.Options.LobbyChoice.clear();
		return;
	}
	Spawner_Commit_Lobby_Choice(choice, Session.ScenarioFileName, true);
}
