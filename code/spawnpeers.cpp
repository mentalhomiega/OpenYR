/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "spawnpeers.h"

#include "autotest.h"
#include "conquer.h"
#include "dbgprint.h"
#include "ipxmgr.h"
#include "netglobal.h"
#include "pathahead.h"
#include "rules.h"
#include "session.h"
#include "spawner.h"
#include "stimer.h"
#include "utf8.h"
#include "version.h"
#include "winstub.h"

#include <algorithm>
#include <bitset>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

// How long the first frame waits for a player who has not yet reported. A build without the check never
// reports, so this is the longest delay such a player costs a match.
static constexpr unsigned PEER_WAIT_TICKS = 2 * TIMER_SECOND;

// How long copies under the test harness wait for them.
static constexpr unsigned PEER_HARNESS_WAIT_TICKS = 15 * TIMER_SECOND;

// How long a machine that ends the start keeps its network open so that its own report is delivered.
static constexpr unsigned PEER_LINGER_TICKS = 3 * TIMER_SECOND;

// Off until the match of a launch file announces itself, so that no other game judges a report.
static PeerCheck::Mode CheckMode = PeerCheck::Mode::OFF;
static PeerCheck::Facts LocalFacts;
static PeerCheck::Roster Reports;
// The seats whose report has been judged.
static std::bitset<PeerCheck::Roster::SEATS> Judged;
static bool HarnessAgreed = false;


/// <summary>
/// The facts this machine runs, as they stand when the connections open. They are kept, because the
/// scenario's own rules overlay changes the live identities later and every machine must judge the same moment.
/// </summary>
static PeerCheck::Facts Describe_Local(void)
{
	PeerCheck::Facts facts;
	facts.Build = Build_Number();
	facts.Identity = Running_Build();
	facts.Rules = RulesClass::Get_Rule_Unique_ID();
	facts.Art = RulesClass::Get_Art_Unique_ID();
	facts.AI = RulesClass::Get_AI_Unique_ID();
	facts.Mods = ModSync::Describe_Active();
	if (AutoTest_Active()) {
		facts.Switches |= PeerCheck::SWITCH_HARNESS;
	}
	int const path_ahead = Path_Ahead_Override();
	if (path_ahead >= 0) {
		facts.Switches |= path_ahead > 0 ? PeerCheck::SWITCH_PATH_AHEAD_ON : PeerCheck::SWITCH_PATH_AHEAD_OFF;
	}
	return(facts);
}


static void Log_Facts(char const * who, PeerCheck::Facts const & facts)
{
	std::string const build = facts.Identity.Id.empty() ? PeerCheck::Describe_Build(facts.Build) : facts.Identity.Id;
	DebugString("[PeerCheck] %s runs build %s, rules %08X, art %08X, AI %08X, mods %s.\n", who, build.c_str(),
		static_cast<unsigned>(facts.Rules), static_cast<unsigned>(facts.Art), static_cast<unsigned>(facts.AI),
		ModSync::List_Names(facts.Mods).c_str());
}


/// <summary>Sends this machine's report to the player in one seat.</summary>
static void Send_Report(int seat)
{
	GlobalPacketType packet;
	NetGlobal::Initialize_Packet(packet, NET_PEER_CHECK);
	std::snprintf(packet.Name, sizeof(packet.Name), "%s", Session.Players[0]->Name);
	packet.PeerCheck.BuildNumber = LocalFacts.Build;
	packet.PeerCheck.RulesID = LocalFacts.Rules;
	packet.PeerCheck.ArtID = LocalFacts.Art;
	packet.PeerCheck.AIID = LocalFacts.AI;
	std::string const mods = ModSync::Encode(LocalFacts.Mods);
	std::memcpy(packet.PeerCheck.Mods, mods.data(), std::min(mods.size(), sizeof(packet.PeerCheck.Mods) - 1));
	packet.PeerCheck.Switches = LocalFacts.Switches;
	UTF8::Copy(packet.PeerCheck.Build, sizeof(packet.PeerCheck.Build), Build_Identity_Encode(LocalFacts.Identity).c_str());

	Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[seat]->Address);
	Ipx.Service();
}


void Peers_Announce(PeerCheck::Mode mode)
{
	CheckMode = mode;
	Reports.Clear();
	Judged.reset();
	LocalFacts = Describe_Local();

	if (mode == PeerCheck::Mode::OFF || Session.Players.Count() < 2) {
		return;
	}

	Log_Facts("This machine", LocalFacts);
	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		Send_Report(seat);
	}
}


void Peers_Receive(int seat, GlobalPacketType const & packet)
{
	if (CheckMode == PeerCheck::Mode::OFF || seat < 1 || seat >= Session.Players.Count()) {
		return;
	}

	PeerCheck::Facts facts;
	facts.Build = packet.PeerCheck.BuildNumber;
	facts.Rules = packet.PeerCheck.RulesID;
	facts.Art = packet.PeerCheck.ArtID;
	facts.AI = packet.PeerCheck.AIID;
	ModSync::Decode(std::string_view(packet.PeerCheck.Mods, strnlen(packet.PeerCheck.Mods, sizeof(packet.PeerCheck.Mods))), facts.Mods);
	facts.Switches = packet.PeerCheck.Switches;
	facts.Identity = Build_Identity_Decode(std::string_view(packet.PeerCheck.Build, strnlen(packet.PeerCheck.Build, sizeof(packet.PeerCheck.Build))));
	bool const is_first = !Reports.Has(static_cast<std::size_t>(seat));
	Reports.Note(static_cast<std::size_t>(seat), facts);

	Log_Facts(Session.Players[seat]->Name, facts);

	// The global channel gives up on a packet after ten seconds. A player whose network opened later than that never got
	// this machine's report, so the first report from each player is answered with it.
	if (is_first) {
		Send_Report(seat);
	}
}


/// <summary>Is there a player who has not reported yet?</summary>
static bool Awaiting_Report(void)
{
	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		if (!Reports.Has(static_cast<std::size_t>(seat))) {
			return(true);
		}
	}
	return(false);
}


/// <summary>Has a player reported whose report has not been judged?</summary>
static bool Has_New_Report(void)
{
	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		if (Reports.Has(static_cast<std::size_t>(seat)) && !Judged.test(static_cast<std::size_t>(seat))) {
			return(true);
		}
	}
	return(false);
}


/// <summary>Judges the reports that have not been judged yet and logs what differs.</summary>
/// <returns>The text for the player, empty when every one of them matches.</returns>
static std::string New_Differences(void)
{
	std::string differences;
	std::vector<ModClass> const installed = Find_Mods(Data_Directory());
	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		std::size_t const index = static_cast<std::size_t>(seat);
		if (!Reports.Has(index) || Judged.test(index)) {
			continue;
		}
		Judged.set(index);

		std::string const name = Session.Players[seat]->Name;
		PeerCheck::Verdict const verdict = PeerCheck::Judge(LocalFacts, Reports.Get(index), name, installed);
		if (verdict.Differs == PeerCheck::Level::SAME) {
			continue;
		}

		DebugString("[PeerCheck] %s differs (%s): %s\n", name.c_str(),
			verdict.Differs == PeerCheck::Level::BUILD ? "game build" : verdict.Differs == PeerCheck::Level::MODS ? "mod list"
				: verdict.Differs == PeerCheck::Level::SWITCHES ? "development switches" : "game data",
			verdict.Text.c_str());
		differences += (differences.empty() ? "" : " ") + verdict.Text;
	}
	return(differences);
}


/// <summary>Ends the start over the differences, unless PeerCheck=Warn asks to play on.</summary>
/// <returns>bool; May the match start?</returns>
static bool Accept_Differences(std::string const & differences)
{
	if (CheckMode == PeerCheck::Mode::WARN) {
		DebugString("[PeerCheck] PeerCheck=Warn: the match starts anyway, and is likely to go out of sync.\n");
		return(true);
	}

	// A player whose machine opened its network later may still be waiting for this machine's report, so the
	// report is given time to arrive before this machine leaves.
	CDTimerClass<SystemTimerClass> linger = PEER_LINGER_TICKS;
	while (Ipx.Global_Num_Send() > 0 && linger > 0) {
		Call_Back();
		Sleep(20);
	}

	return(Spawner_Refuse("The match did not start, because the players do not run the same game. %s", differences.c_str()));
}


bool Peers_Harness_Agreed(void)
{
	return(HarnessAgreed);
}


bool Peers_Verify(void)
{
	HarnessAgreed = false;
	if (CheckMode == PeerCheck::Mode::OFF || Session.Players.Count() < 2) {
		return(true);
	}

	// The reports go out as the connections open and are long since in on a normal start, so this
	// waits only for a player who is slow or whose build does not report at all.
	// Copies under the harness wait longer, since the steps they may play depend on every report.
	bool const is_harness = (LocalFacts.Switches & PeerCheck::SWITCH_HARNESS) != 0;
	CDTimerClass<SystemTimerClass> timer = is_harness ? PEER_HARNESS_WAIT_TICKS : PEER_WAIT_TICKS;
	while (Awaiting_Report() && timer > 0) {
		Call_Back();
		Sleep(20);
	}

	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		if (!Reports.Has(static_cast<std::size_t>(seat))) {
			std::string const name = Session.Players[seat]->Name;
			DebugString("[PeerCheck] %s sent no report, as a build without the check does; whether %s matches is unknown.\n", name.c_str(), name.c_str());
		}
	}

	std::string const differences = New_Differences();
	if (differences.empty()) {
		// Equal switches from every player, and the harness among them: the players run the same script.
		HarnessAgreed = !Awaiting_Report() && (LocalFacts.Switches & PeerCheck::SWITCH_HARNESS) != 0;
		return(true);
	}
	return(Accept_Differences(differences));
}


bool Peers_Refuse_Late(void)
{
	if (CheckMode == PeerCheck::Mode::OFF || !Has_New_Report()) {
		return(false);
	}

	std::string const differences = New_Differences();
	return(!differences.empty() && !Accept_Differences(differences));
}
