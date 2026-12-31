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

#include "_deploymentconfig.h"
#include "buildidentity.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "house.h"
#include "ipxmgr.h"
#include "modsync.h"
#include "monotonic.h"
#include "netshare.h"
#include "session.h"
#include "strutil.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "version.h"
#include "watchtable.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <optional>
#include <thread>
#include <utility>


namespace {

bool IsAllowed = false;
bool IsUnlimited = false;
std::optional<int> ForcedDelay;
std::uint16_t RelayPort = 0;

// The lobby on this machine takes the match as fast as it comes, and paces what goes out.
constexpr std::size_t RELAY_BYTES_PER_SECOND = 32 * 1024 * 1024;
constexpr int HAND_OVER_MS = 5000;

// Set when the match ended with nothing left to hold back.
bool IsAllReleased = false;

// The delay of the room's host, on a guest's machine.
std::optional<int> HostDelay;

// 127.0.0.1 in network order.
std::uint32_t const LOOPBACK_ADDRESS = 0x0100007F;

// Set while the match in play is served. The server itself runs on after a match, until its spectators have the rest.
bool IsServing = false;

char const REMOVED_TEXT[] = "The host removed you from this match.";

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

		case WatchStream::VerdictType::REMOVED:
			return(REMOVED_TEXT);

		case WatchStream::VerdictType::OTHER_GAME: {
			BuildIdentity const host = Build_Identity_Decode(answer.Host.Build);
			if (!host.Same_Build(Running_Build())) {
				return(Build_Difference_Text(Running_Build(), host, "The host"));
			}
			ModSync::Signature const here = ModSync::Describe_Active();
			ModSync::Signature there;
			ModSync::Decode(answer.Host.Mods, there);
			return(ModSync::Difference_Message(here, there, "The host"));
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
	if (std::optional<int> const percent = Client.Header_Percent()) {
		return("Receiving the match: " + std::to_string(*percent) + "%");
	}
	return("The match is shown with a delay. It starts in " + Watch_Clock_Text(Client.Seconds_Left()) + ".");
}


/// <summary>
/// Whether the match leaves a spectator nothing to give away: one side of people is left, or none after a defeat by the
/// computer. A machine that was cut off, or went another way than the others, also ends up alone while they play on.
/// </summary>
bool Is_Decided(bool in_sync, bool has_result)
{
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != NULL && Houses[index]->LostConnection) {
			return(false);
		}
	}
	int const sides = CountAliveTeams(NULL);
	return(in_sync && (sides == 1 || (sides == 0 && has_result)));
}

}


void Watch_Live_Allow(bool allowed)
{
	IsAllowed = allowed;
	IsUnlimited = IsUnlimited && allowed;
	HostDelay.reset();
}


void Watch_Live_Lift_Limit(bool lifted)
{
	IsUnlimited = lifted && IsAllowed;
}


NetGlobal::LateSpectators Watch_Live_Choice(void)
{
	return(NetGlobal::LateSpectators{IsAllowed, IsUnlimited, HostDelay.value_or(Watch_Live_Delay())});
}


bool Watch_Live_Hear(NetGlobal::LateSpectators const & choice)
{
	NetGlobal::LateSpectators const known = Watch_Live_Choice();
	if (choice == known || (!choice.Allowed && !known.Allowed)) {
		return(false);
	}
	IsAllowed = choice.Allowed;
	IsUnlimited = choice.Unlimited;
	HostDelay = choice.Delay;
	return(true);
}


void Watch_Live_Force(int delay_seconds)
{
	ForcedDelay = std::max(delay_seconds, 0);
}


void Watch_Live_Serve_Relay(std::uint16_t port)
{
	RelayPort = port;
}


int Watch_Live_Delay(void)
{
	return(ForcedDelay.value_or(DeploymentConfig.LateSpectatorDelay));
}


bool Watch_Live_Wanted(void)
{
	if (RelayPort != 0) {
		return(true);
	}
	if (!Session.Has_Peers()) {
		return(false);
	}
	return(ForcedDelay.has_value() || (IsAllowed && Session.Type == GAME_IPX && std::strcmp(Session.Handle, Session.GameName) == 0));
}


ReplayFile::WriterClass::ListenerType Watch_Live_Open(void)
{
	WatchStream::ServerSettings settings;
	settings.Delay = std::chrono::seconds(Watch_Live_Delay());
	settings.WatcherLimit = IsUnlimited ? WatchStream::WATCHER_CEILING : WatchStream::WATCHER_LIMIT;
	bool has_place = true;
	if (RelayPort != 0) {
		settings.Address = LOOPBACK_ADDRESS;
		settings.Port = RelayPort;
		settings.IsRelayed = true;
		settings.BytesPerSecond = RELAY_BYTES_PER_SECOND;
		settings.MostBytesPerSecond = RELAY_BYTES_PER_SECOND;
	} else {
		has_place = Ipx.Get_Local_Endpoint(settings.Address, settings.Port);
	}
	IsAllReleased = false;
	if (!has_place || !Server.Open(settings, Own_Identity())) {
		DebugString("WATCH cannot serve this match: port %u is not free\n", static_cast<unsigned int>(settings.Port));
		return(nullptr);
	}
	IsServing = true;
	DebugString("WATCH serving this match on port %u with a delay of %d seconds to at most %d spectators\n", static_cast<unsigned int>(Server.Port()),
		Watch_Live_Delay(), settings.WatcherLimit);
	return([](std::vector<std::uint8_t> const & bytes) { Server.Append(bytes); });
}


void Watch_Live_Finish(bool in_sync, bool has_result)
{
	if (std::exchange(IsServing, false)) {
		bool const decided = Is_Decided(in_sync, has_result);
		DebugString("WATCH the recording ended, %s, spectators %d\n", decided ? "decided" : "not decided", Server.Watchers());
		Server.Finish(decided);
		IsAllReleased = decided;
	}
}


void Watch_Live_Hand_Over(void)
{
	if (RelayPort == 0 || !IsAllReleased || !Server.Is_Running()) {
		return;
	}
	auto const start = std::chrono::steady_clock::now();
	while (Server.Is_Running() && Monotonic_Elapsed_Milliseconds(start) < HAND_OVER_MS) {
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	DebugString("WATCH the rest of the match went to the relay in %d ms\n", static_cast<int>(Monotonic_Elapsed_Milliseconds(start)));
}


bool Watch_Live_Is_Serving(void)
{
	return(IsServing && Server.Is_Running());
}


std::vector<WatchStream::WatcherType> Watch_Live_Spectators(void)
{
	std::vector<WatchStream::WatcherType> people = Watch_Live_Is_Serving() ? Server.List() : std::vector<WatchStream::WatcherType>();
	if (RelayPort != 0) {
		for (WatchStream::WatcherType & who : people) {
			who.Address = 0;
		}
	}
	return(people);
}


void Watch_Live_Remove(std::uint32_t id)
{
	for (WatchStream::WatcherType const & who : Watch_Live_Spectators()) {
		if (who.ID == id) {
			DebugString("WATCH the host removed spectator %s at %s on frame %d\n", who.Name.c_str(), Address_Text(who.Address).c_str(), Frame);
			Server.Remove(id);
		}
	}
}


bool Watch_Live_Connect(std::string const & host, std::uint16_t port, std::string const & name, ReplayFile::ReplayType & replay, int & decided_frame, std::string & fault)
{
	DebugString("WATCH connecting to %s port %u\n", host.c_str(), static_cast<unsigned int>(port));
	Client.Start(host, port, Own_Identity(), name);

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

	std::vector<WatchStream::Bytes> pieces = Client.Take();
	if (pieces.empty()) {
		switch (Client.End()) {
			case WatchStream::ClientEnd::UNREACHABLE:
				fault = "The host cannot be reached. The match may be over, or a firewall may block the game.";
				break;

			case WatchStream::ClientEnd::REFUSED:
				fault = Refusal_Text(Client.Answer());
				break;

			case WatchStream::ClientEnd::REMOVED:
				fault = REMOVED_TEXT;
				break;

			default:
				fault = "The host ended the connection.";
				break;
		}
	} else {
		WatchStream::Bytes const header = std::move(pieces.front());
		pieces.erase(pieces.begin());
		if (ReplayFile::Parse_Live_Header(header, replay) != ReplayFile::LoadResult::OK
			|| ReplayFile::Append_Live(pieces, replay, decided_frame) != ReplayFile::LoadResult::OK) {
			fault = "The host sent something this game cannot read.";
		}
	}
	if (!fault.empty()) {
		Client.Stop();
		return(false);
	}
	DebugString("WATCH receiving, %d frames so far, decided at frame %d\n", ReplayFile::Live_End(replay), decided_frame);
	return(true);
}


WatchLiveState Watch_Live_Take(ReplayFile::ReplayType & replay, int & decided_frame)
{
	// Asked before the pieces are taken, so that none can arrive between the two.
	bool const ended = Client.State() == WatchStream::ClientState::ENDED;

	if (ReplayFile::Append_Live(Client.Take(), replay, decided_frame) != ReplayFile::LoadResult::OK) {
		Client.Stop();
		return(WatchLiveState::DAMAGED);
	}
	if (!ended) {
		return(WatchLiveState::OPEN);
	}
	switch (Client.End()) {
		case WatchStream::ClientEnd::COMPLETE:
			return(replay.IsComplete ? WatchLiveState::COMPLETE : WatchLiveState::STOPPED);

		case WatchStream::ClientEnd::STOPPED:
			return(WatchLiveState::STOPPED);

		case WatchStream::ClientEnd::REMOVED:
			return(WatchLiveState::REMOVED);

		case WatchStream::ClientEnd::DAMAGED:
			return(WatchLiveState::DAMAGED);

		default:
			return(WatchLiveState::LOST);
	}
}


void Watch_Live_Leave(void)
{
	Client.Stop();
}
