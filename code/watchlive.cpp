/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "always.h"

#include "watchlive.h"

#include "watchstream.h"

#include "_deploymentconfig.h"
#include "buildidentity.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "house.h"
#include "ipxmgr.h"
#include "modsync.h"
#include "netshare.h"
#include "session.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "version.h"
#include "watchtable.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <optional>
#include <utility>


namespace {

bool IsAllowed = false;
std::optional<int> ForcedDelay;
// The delay of the room's host, on a guest's machine.
std::optional<int> HostDelay;

// Set while the match in play is served. The server itself runs on after a match, until its spectators have the rest.
bool IsServing = false;


WatchStream::ServerClass Server;
WatchStream::ClientClass Client;


WatchStream::IdentityType Own_Identity(void)
{
	return(WatchStream::IdentityType{Build_Identity_Encode(Running_Build()), ModSync::Encode(ModSync::Describe_Active())});
}


/// <summary>Tells the player why the host did not let us watch.</summary>
std::string Refusal_Text(WatchStream::AnswerType const & answer)
{
	switch (answer.Verdict) {
		case WatchStream::VerdictType::FULL:
			return("The match has no room for another spectator.");

		case WatchStream::VerdictType::OTHER_GAME: {
			BuildIdentity const host = Build_Identity_Decode(answer.Host.Build);
			if (!host.Same_Build(Running_Build())) {
				return(Build_Difference_Text(Running_Build(), host, "The host"));
			}
			ModSync::Signature const here = ModSync::Describe_Active();
			ModSync::Signature there;
			ModSync::Decode(answer.Host.Mods, there);
			return(ModSync::Describe_Difference(ModSync::Compare(here, there), here, there, "The host"));
		}

		default:
			return("The host runs another version of the game.");
	}
}


std::string Waiting_Text(void)
{
	if (Client.State() == WatchStream::ClientState::CONNECTING) {
		return("Connecting to the host.");
	}
	return("The match is shown with a delay. It starts in " + Watch_Clock_Text(Client.Seconds_Left()) + ".");
}


/// <summary>
/// Whether the match leaves a spectator nothing to give away: one side of people is left, and every other was beaten or
/// gave up. A machine that was cut off, or went another way than the others, also ends up alone while they play on.
/// </summary>
bool Is_Decided(bool in_sync)
{
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != NULL && Houses[index]->LostConnection) {
			return(false);
		}
	}
	return(in_sync && CountAliveTeams(NULL) == 1);
}

}


void Watch_Live_Allow(bool allowed)
{
	HostDelay.reset();
}


bool Watch_Live_Hear(bool allowed, int delay_seconds)
{
	if (allowed == IsAllowed && (!allowed || HostDelay == delay_seconds)) {
		return(false);
	}
	IsAllowed = allowed;
	HostDelay = delay_seconds;
	return(true);
	IsAllowed = allowed;
}


bool Watch_Live_Allowed(void)
{
	return(IsAllowed);
}


void Watch_Live_Force(int delay_seconds)
{
	ForcedDelay = std::max(delay_seconds, 0);
}


int Watch_Live_Delay(void)
{
	return(ForcedDelay.value_or(DeploymentConfig.LateSpectatorDelay));
}

int Watch_Live_Room_Delay(void)
{
	return(HostDelay.value_or(Watch_Live_Delay()));
}



bool Watch_Live_Wanted(void)
{
	if (!Session.Has_Peers()) {
		return(false);
	}
	return(ForcedDelay.has_value() || (IsAllowed && Session.Type == GAME_IPX && std::strcmp(Session.Handle, Session.GameName) == 0));
}


ReplayFile::WriterClass::ListenerType Watch_Live_Open(void)
{
	WatchStream::ServerSettings settings;
	settings.Delay = std::chrono::seconds(Watch_Live_Delay());
	if (!Ipx.Get_Local_Endpoint(settings.Address, settings.Port) || !Server.Open(settings, Own_Identity())) {
		DebugString("WATCH cannot serve this match: port %u is not free\n", static_cast<unsigned int>(settings.Port));
		return(nullptr);
	IsServing = true;
	}
	DebugString("WATCH serving this match on port %u with a delay of %d seconds\n", static_cast<unsigned int>(Server.Port()), Watch_Live_Delay());
	return([](std::vector<std::uint8_t> const & bytes) { Server.Append(bytes); });
}


void Watch_Live_Finish(bool in_sync)
{
	if (std::exchange(IsServing, false)) {
		bool const decided = Is_Decided(in_sync);
		DebugString("WATCH the recording ended, %s, spectators %d\n", decided ? "decided" : "not decided", Server.Watchers());
		Server.Finish(decided);
	}
}


bool Watch_Live_Is_Serving(void)
{
	return(IsServing && Server.Is_Running());
}


bool Watch_Live_Connect(std::string const & host, std::uint16_t port, ReplayFile::ReplayType & replay, std::string & fault)
{
	DebugString("WATCH connecting to %s port %u\n", host.c_str(), static_cast<unsigned int>(port));
	Client.Start(host, port, Own_Identity());

	bool const arrived = UI_Cancel_Box(Waiting_Text(), [](std::string & text) {
		text = Waiting_Text();
		WatchStream::ClientState const state = Client.State();
		return(state == WatchStream::ClientState::STREAMING || state == WatchStream::ClientState::ENDED);
	});
	if (!arrived) {
		DebugString("WATCH cancelled\n");
		Client.Stop();
		return(false);
	}

	std::vector<WatchStream::Bytes> const pieces = Client.Take();
	if (pieces.empty()) {
		switch (Client.End()) {
			case WatchStream::ClientEnd::UNREACHABLE:
				fault = "The host cannot be reached. The match may be over, or a firewall may block the game.";
				break;

			case WatchStream::ClientEnd::REFUSED:
				fault = Refusal_Text(Client.Answer());
				break;

			default:
				fault = "The host ended the connection.";
				break;
		}
	} else if (ReplayFile::Parse(pieces.front(), replay) != ReplayFile::LoadResult::OK || replay.Header.SpawnIni.empty()) {
		fault = "The host sent something this game cannot read.";
	}
	for (std::size_t index = 1; index < pieces.size() && fault.empty(); index++) {
		if (!pieces[index].empty() && ReplayFile::Append_Records(pieces[index], replay) != ReplayFile::LoadResult::OK) {
			fault = "The host sent something this game cannot read.";
		}
	}
	if (!fault.empty()) {
		Client.Stop();
		return(false);
	}
	DebugString("WATCH receiving, %d frames so far\n", Watch_Live_Safe_Frame(replay));
	return(true);
}


WatchLiveState Watch_Live_Take(ReplayFile::ReplayType & replay, int & decided_frame)
{
	// Asked before the pieces are taken, so that none can arrive between the two.
	bool const ended = Client.State() == WatchStream::ClientState::ENDED;

	for (WatchStream::Bytes const & piece : Client.Take()) {
		if (piece.empty()) {
			decided_frame = Watch_Live_Safe_Frame(replay);
		} else if (ReplayFile::Append_Records(piece, replay) != ReplayFile::LoadResult::OK) {
			Client.Stop();
			return(WatchLiveState::DAMAGED);
		}
	}
	if (!ended) {
		return(WatchLiveState::OPEN);
	}
	switch (Client.End()) {
		case WatchStream::ClientEnd::COMPLETE:
			return(replay.IsComplete ? WatchLiveState::COMPLETE : WatchLiveState::STOPPED);

		case WatchStream::ClientEnd::STOPPED:
			return(WatchLiveState::STOPPED);

		case WatchStream::ClientEnd::DAMAGED:
			return(WatchLiveState::DAMAGED);

		default:
			return(WatchLiveState::LOST);
	}
}


int Watch_Live_Safe_Frame(ReplayFile::ReplayType const & replay)
{
	if (replay.IsComplete) {
		return(static_cast<int>(replay.End.Frame));
	}
	return(replay.Hashes.empty() ? -1 : static_cast<int>(replay.Hashes.back().Frame));
}


void Watch_Live_Leave(void)
{
	Client.Stop();
}
