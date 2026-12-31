/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/cncnetlobby/uicncnetroom.h"

#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetnative.h"
#include "cncnet/cncnetsession.h"
#include "cncnet/cncnettunnellist.h"
#include "cncnet/watchrelay.h"
#include "cncnet/watchrequest.h"
#include "dbgprint.h"
#include "strutil.h"
#include "ui/screens/cncnetlobby/uicncnetmatch.h"
#include "ui/screens/msgbox/uimsgbox.h"

#include <optional>
#include <random>
#include <string>


namespace {

// The host answers one request in three seconds, and a line of ours may wait that long too.
constexpr uint64_t ASK_AGAIN_MS = 6000;
constexpr uint64_t GIVE_UP_MS = 20000;


/// <summary>
/// Asks the host to let us watch, behind a box the player can cancel, and waits for the tunnel list that the answer is checked with.
/// </summary>
/// <returns>The answer, or nothing when none came or the player cancelled. cancelled tells which.</returns>
std::optional<CnCNetWatchAnswerType> Ask_Host(CnCNetSessionClass & session, UICnCNetRoomSetupType const & setup, CnCNetWatchRequestType const & request, bool & cancelled)
{
	std::optional<CnCNetWatchAnswerType> answer;
	uint64_t const begin = CnCNet_Clock();
	uint64_t next = begin;
	session.Take_Room_Messages();
	cancelled = !UI_Cancel_Box("Asking the host.", [&](std::string &) {
		for (IRCEventType const & event : session.Take_Room_Messages()) {
			if (event.Kind == IRCEventKind::CTCP && event.Command == CNCNET_WATCH_ANSWER && !event.Channel.starts_with('#') && CnCNetLobbyClass::Same_Nick(event.Nick, setup.HostNick)) {
				std::optional<CnCNetWatchAnswerType> const heard = CnCNet_Parse_Watch_Answer(event.Text);
				if (heard && heard->Nonce == request.Nonce) {
					answer = heard;
				}
			}
		}
		uint64_t const now = CnCNet_Clock();
		if (!answer && now >= next) {
			next = now + ASK_AGAIN_MS;
			session.Send_CTCP(setup.HostNick, CNCNET_WATCH_REQUEST, CnCNet_Format_Watch_Request(request), 60, "watch:" + setup.HostNick);
		}
		bool const is_complete = answer && (answer->Verdict != CnCNetWatchVerdict::WELCOME || CnCNetRelayCheckClass::Can_Check(setup, answer->TunnelHost, answer->TunnelPort));
		return(is_complete || now - begin >= GIVE_UP_MS);
	});
	return(answer);
}

}


std::string UI_CnCNet_Watch(CnCNetSessionClass & session, UICnCNetRoomSetupType const & setup)
{
	std::random_device random;
	CnCNetWatchRequestType request;
	request.Channel = setup.Channel;
	request.TunnelId = random() | 1u;
	request.Nonce = random();
	request.Proof = CnCNet_Watch_Proof(request, setup.Nick, setup.Password);

	bool cancelled = false;
	std::optional<CnCNetWatchAnswerType> const answer = Ask_Host(session, setup, request, cancelled);
	if (cancelled) {
		return(std::string());
	}
	if (!answer) {
		return("The host did not answer. The match may be over.");
	}
	if (answer->Verdict != CnCNetWatchVerdict::WELCOME) {
		return(CnCNet_Watch_Refusal(answer->Verdict));
	}

	CnCNetRelayCheckClass check;
	std::string const problem = check.Refusal(setup, answer->TunnelHost, answer->TunnelPort, "The host's relay");
	if (!problem.empty()) {
		return(problem + ", so the match cannot be watched.");
	}
	std::optional<uint32_t> const address = CnCNet_Resolve_IPv4(check.Address(), 3000);
	WatchRelayGuestClass relay;
	if (!address || !relay.Start(Address_Text(*address), answer->TunnelPort, request.TunnelId, answer->TunnelId, CnCNet_Watch_Key(request, setup.Password))) {
		return("The tunnel " + answer->TunnelHost + " cannot be reached.");
	}
	DebugString("[CnCNet] Watching through tunnel %s:%u, own tunnel id %08x, port %u.\n", check.Address().c_str(), static_cast<unsigned>(answer->TunnelPort),
		request.TunnelId, static_cast<unsigned>(relay.Port()));

	CnCNetGameCopyType const copy = CnCNet_Run_Game_Copy("-WATCH=" + std::to_string(relay.Port()) + "," + setup.Nick, setup.MatchArguments, [&session](void) {
		// Nothing said meanwhile is about a room of ours.
		session.Take_Room_Messages();
		return(true);
	});
	if (!copy.Started) {
		return("The match could not be shown (error " + std::to_string(copy.Code) + ").");
	}
	return("You stopped watching.");
}
