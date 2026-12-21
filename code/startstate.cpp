/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "startstate.h"

#include "_map.h"
#include "aircraft.h"
#include "building.h"
#include "cell.h"
#include "conquer.h"
#include "crc.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "ipxmgr.h"
#include "netglobal.h"
#include "peercheck.h"
#include "scenario.h"
#include "session.h"
#include "stimer.h"
#include "syncreport.h"
#include "team.h"
#include "terrain.h"
#include "trigger.h"
#include "unit.h"
#include "winstub.h"

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <type_traits>

// How long the first frame waits for a player who has not reported, the longest a build without the
// check can delay a match.
static constexpr unsigned START_WAIT_TICKS = 2 * TIMER_SECOND;

namespace {
	struct Taken
	{
		int Frame;
		PeerCheck::StartState State;
	};
}

static std::optional<Taken> Local;
static std::array<std::optional<Taken>, MAX_NETWORK_PLAYERS> Reports;
static std::string Findings;


// Reads the game without drawing a random number or changing anything.
static PeerCheck::StartState Measure(void)
{
	using PeerCheck::StartValue;

	PeerCheck::StartState state;
	state[StartValue::NEXT_ID] = static_cast<std::uint32_t>(Scen->UniqueID + 1);
	state[StartValue::UNITS] = static_cast<std::uint32_t>(Units.Count());
	state[StartValue::INFANTRY] = static_cast<std::uint32_t>(Infantry.Count());
	state[StartValue::BUILDINGS] = static_cast<std::uint32_t>(Buildings.Count());
	state[StartValue::AIRCRAFT] = static_cast<std::uint32_t>(Aircraft.Count());
	state[StartValue::TERRAIN] = static_cast<std::uint32_t>(Terrains.Count());
	state[StartValue::TRIGGERS] = static_cast<std::uint32_t>(Triggers.Count());
	state[StartValue::TEAMS] = static_cast<std::uint32_t>(Teams.Count());

	// Overlays are cell contents once placed, so the cells that hold one are counted.
	CRCEngine map;
	map(Map.MapRect.X);
	map(Map.MapRect.Y);
	map(Map.MapRect.Width);
	map(Map.MapRect.Height);
	int const count = std::min<int>(Map.Array.Length(), MAP_CELL_TOTAL);
	for (int index = 0; index < count; index++) {
		CellClass const * cell = Map.Array[index];
		if (cell == NULL) {
			continue;
		}
		map(index);
		map(static_cast<int>(cell->ITType));
		map(static_cast<int>(cell->SubTile));
		map(static_cast<int>(cell->Height));
		map(static_cast<int>(cell->Ramp));
		map(static_cast<int>(cell->Overlay));
		map(static_cast<int>(cell->OverlayData));
		map(static_cast<int>(cell->Smudge));
		map(static_cast<int>(cell->SmudgeData));
		if (cell->Overlay != OVERLAY_NONE) {
			state[StartValue::OVERLAYS]++;
		}
	}
	state[StartValue::MAP] = static_cast<std::uint32_t>(map());

	static_assert(std::is_trivially_copyable_v<Random2Class>);
	state[StartValue::RANDOM] = CRC::Memory(reinterpret_cast<unsigned char const *>(&Scen->RandomNumber), sizeof(Scen->RandomNumber));

	return(state);
}


void Start_State_Announce(void)
{
	Local = Taken{Frame, Measure()};
	Findings.clear();
	DebugString("[StartState] Frame %d: %s.\n", Frame, PeerCheck::Describe_Start(Local->State).c_str());

	if (Session.Players.Count() < 2) {
		return;
	}

	GlobalPacketType packet;
	NetGlobal::Initialize_Packet(packet, NET_START_STATE);
	std::snprintf(packet.Name, sizeof(packet.Name), "%s", Session.Players[0]->Name);
	packet.StartState.Frame = Local->Frame;
	std::copy(Local->State.Values.begin(), Local->State.Values.end(), packet.StartState.Values);

	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[seat]->Address);
		Ipx.Service();
	}
}


static bool Is_House(int house)
{
	return(house >= 0 && house < MAX_NETWORK_PLAYERS);
}


/// <summary>Is there a connected player who has not reported on this game yet?</summary>
static bool Awaiting_Report(void)
{
	for (int seat = 1; seat < Session.Players.Count(); seat++) {
		int const house = Session.Players[seat]->Player.ID;
		if (Is_House(house) && Ipx.Connection_Index(house) >= 0
			&& (!Reports[house] || Reports[house]->Frame != Local->Frame)) {
			return(true);
		}
	}
	return(false);
}


void Start_State_Await(void)
{
	if (!Local) {
		return;
	}

	CDTimerClass<SystemTimerClass> timer = START_WAIT_TICKS;
	while (Awaiting_Report() && timer > 0) {
		Call_Back();
		Sleep(20);
	}
}


void Start_State_Receive(int house, GlobalPacketType const & packet)
{
	if (!Is_House(house)) {
		return;
	}

	Taken report = {packet.StartState.Frame, {}};
	std::copy(std::begin(packet.StartState.Values), std::end(packet.StartState.Values), report.State.Values.begin());
	Reports[house] = report;

	DebugString("[StartState] House %d reports frame %d: %s.\n", house, report.Frame, PeerCheck::Describe_Start(report.State).c_str());
}


bool Start_State_Judge(void)
{
	if (!Local) {
		return(false);
	}

	bool differs = false;
	for (int house = 0; house < MAX_NETWORK_PLAYERS; house++) {
		if (!Reports[house] || Reports[house]->Frame != Local->Frame) {
			continue;
		}
		PeerCheck::StartState const theirs = Reports[house]->State;
		Reports[house].reset();

		if (house >= Houses.Count() || Sync_Is_Out_Of_Sync(house)) {
			continue;
		}
		HouseClass const * hptr = Houses[static_cast<HousesType>(house)];
		if (hptr == NULL || (!hptr->IsHuman && !hptr->IsPlayerControl)) {
			continue;
		}

		std::string const name = hptr->IniName.c_str();
		std::string const found = PeerCheck::Start_Differences(Local->State, theirs, name);
		if (found.empty()) {
			DebugString("[StartState] %s starts with the same state.\n", name.c_str());
			continue;
		}

		DebugString("Player %s (house %d) has gone out of sync on frame %d\n", name.c_str(), house, Frame);
		DebugString("[StartState] %s started differently: %s.\n", name.c_str(), found.c_str());
		Findings += "Starting state differs from " + name + ": " + found + "\n";
		Sync_Mark_Out_Of_Sync(house);
		differs = true;
	}
	return(differs);
}


bool Start_State_Print(FILE * fp)
{
	if (Local) {
		fprintf(fp, "\nStarting state on frame %d: %s\n", Local->Frame, PeerCheck::Describe_Start(Local->State).c_str());
		fputs(Findings.c_str(), fp);
	}
	return(Local && !Findings.empty());
}


void Start_State_Forget_Local(void)
{
	Local.reset();
	Findings.clear();
}


void Start_State_Reset(void)
{
	Start_State_Forget_Local();
	for (std::optional<Taken> & report : Reports) {
		report.reset();
	}
}
