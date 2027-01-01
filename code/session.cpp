/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /counterstrike/SESSION.CPP 3     3/10/97 6:23p Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : SESSION.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Bill R. Randolph                                             *
 *                                                                                             *
 *                   Start Date : 11/30/95                                                     *
 *                                                                                             *
 *                  Last Update : September 10, 1996 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   SessionClass::SessionClass -- Constructor                                                 *
 *   SessionClass::~SessionClass -- Destructor                                                 *
 *   SessionClass::One_Time -- one-time initializations                                        *
 *   SessionClass::Init -- Initializes all values                                              *
 *   SessionClass::Create_Connections -- forms connections to other players                    *
 *   SessionClass::Am_I_Master -- tells if the local system is the "master"                    *
 *   SessionClass::Save -- Saves this class to a file                                          *
 *   SessionClass::Load -- Loads this class from a file                                        *
 *   SessionClass::Read_MultiPlayer_Settings -- reads settings from INI                        *
 *   SessionClass::Write_MultiPlayer_Settings -- writes settings to INI                        *
 *   SessionClass::Read_Scenario_Descriptions -- reads scen. descriptions                      *
 *   SessionClass::Free_Scenario_Descriptions -- frees scen. descriptions                      *
 *   SessionClass::Trap_Object -- searches for an object, for debugging                        *
 *   SessionClass::Compute_Unique_ID -- computes unique local ID number                        *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "session.h"
#include "mods.h"
#include "modlobby.h"
#include "mapgen.h"
#include "houstype.h"
#include "mplayer.h"
#include "mpmode.h"
#include "lobbycolor.h"

#include "_deploymentconfig.h"
#include "_keyboar.h"
#include "_map.h"
#include "_mixfile.h"
#include "_pk.h"
#include "_rules.h"
#include "addon.h"
#include "ccini.h"
#include "conquer.h"
#include "csf.h"
#include "data.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "gamedirs.h"		// for Search_Files.
#include "globals.h"
#include "goptions.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "mixfile.h"
#include "msgloop.h"
#include "netglobal.h"
#include "playercolor.h"
#include "progress.h"
#include "queue.h"
#include "rawfile.h"
#include "replay.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "scheme.h"
#include "spawner.h"
#include "spawnhouse.h"
#include "special.h"
#include "stats.h"
#include "utf8.h"
#include "xstraw.h"

#include "strutil.h"

#include <algorithm>
#include <ctime> // for station ID computation
#include <dos.h> // for station ID computation
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <winsock.h> // for ntohl


/***************************** Globals *************************************/
/*---------------------------------------------------------------------------
Min & Max unit count values; index0 = bases OFF, index1 = bases ON
---------------------------------------------------------------------------*/
int SessionClass::CountMin[2] = {1,1};
int SessionClass::CountMax[2] = {50,10};

// How much of a loose .MAP file is searched for its Basic section.
static int const MAP_HEAD_BYTES = 262144;

static char const MAIN_SCENARIO_PACKET[] = "MISSIONSMD.PKT";

// Yuri's Revenge never lists a map pack of this name.
static char const RESERVED_MAP_PACK[] = "MISSIONS.YRO";

//---------------------------------------------------------------------------
// This is a list of all the names of the multiplayer scenarios
//---------------------------------------------------------------------------
char SessionClass::Descriptions[100][40];

#if _DEBUG

//---------------------------------------------------------------------------
// These values are used purely for the Mono debug display.  They show the
// names of the Global Channel packet types, and the event types.
//---------------------------------------------------------------------------
char const * SessionClass::GlobalPacketNames[] = {
	"NET_QUERY_GAME",
	"NET_ANSWER_GAME",
	"NET_QUERY_PLAYER",
	"NET_ANSWER_PLAYER",
	"NET_CHAT_ANNOUNCE",
	"NET_CHAT_REQUEST",
	"NET_QUERY_JOIN",
	"NET_CONFIRM_JOIN",
	"NET_REJECT_JOIN",
	"NET_GAME_OPTIONS",
	"NET_SIGN_OFF",
	"NET_GO",
	"NET_MESSAGE",
	"NET_PING",
	"NET_LOADGAME",
	"NET_PROGRESS_REPORT",
	"NET_REQ_SCENARIO",
	"NET_FILE_INFO",
	"NET_FILE_CHUNK",
	"NET_READY_TO_GO",
	"NET_NO_SCENARIO",
	"NET_FILE_INFO_ACK",
	"NET_PUB_GAMEOPT",
	"NET_PRIV_GAMEOPT",
	"NET_PREVIEW_MODE",
	"NET_PREVIEW_ACK",
	"NET_REQ_PREVIEW",
	"NET_PROPOSE_KICK",
	"NET_MOVIE_SKIP",
};

#endif

/***************************************************************************
 * SessionClass::SessionClass -- Constructor                               *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/30/1995 BRR : Created.                                             *
 *=========================================================================*/
SessionClass::SessionClass(void)
{
	Type = GAME_NORMAL;
	CommProtocol = DEFAULT_COMM_PROTOCOL;

	Options.ScenarioIndex = 0;
	Options.Bases = false;
	Options.Credits = 0;
	//Options.Tiberium = 0;
	Options.BridgeDestruction = 0;
	Options.Goodies = 0;
	Options.Ghosts = 0;
	Options.UnitCount = 0;
	Options.ShortGame = 0;
	Options.GameSpeed = 0;
	Options.CrapEngineers = 0;

	Options.AlliesAllowed=0;
	Options.HarvTruce=0;
	Options.CTF=0;
	Options.FogOfWar=false;
	Options.MCVRedeploy=false;
	Options.BuildOffAlly = false;
	Options.SWAllowed = true;
	Options.Reset_Unoffered();
	Options.AIDifficulty = DIFF_NORMAL;

	UniqueID = 0;

	Handle[0] = 0;
	PrefColor = 0;
	PrefCustomColor = 0;
	ColorIdx = 0;
	CustomColor = 0;
	House = HOUSE_FIRST;

	ObiWan = 0;
	Solo = 0;
	CampaignDifficulty = DIFF_NORMAL;
	CampaignCDifficulty = DIFF_NORMAL;

	MasterPlayerID = -1;
	memset(MasterPlayerName, 0, sizeof(MasterPlayerName));

	SquadAlliances = false;
	SawGameCompletion = false;
	OutOfSync = false;

	MaxPlayers = MAX_NETWORK_PLAYERS;
	NumPlayers = 0;
	ExtraSeats = 0;

	FrameSendRate = DEFAULT_FRAME_SEND_RATE;

	MaxAhead = FrameSendRate * 3;
	MaxMaxAhead = MaxAhead;
	NetworkTimingReports.Reset();
	NetworkTimingPolicy.Reset(0);
	PendingNetworkTiming.reset();
	NetworkTimingPolicyOwner = -1;

	ConnTimeout = 60 * TIMER_SECOND;
	ReconnectTimeout = 40 * TIMER_SECOND;

	memset(ConnectionStats, 0, sizeof(ConnectionStats));

	ShowInternetDebug = false;
	DrawMPDebugStats = false;

	LoadGame = 0;
	EmergencySave = 0;

	MessageScope = ChatScopeType::Everyone;
	MessageTarget = -1;
	LastMessage[0] = 0;

	RecordFile.Set_Name("RECORD.BIN");  // always uses this name
	Record= 0;                          // set via command line
	Play = 0;                           // set via command line
	Attract = 0;                        // set via command line

	NetStealth = 0;
	NetOpen = 0;
	PlayMovies = false;
	SkipScoreScreen = false;
	QuickMatch = false;
	LoadScreen[0] = '\0';
	LoadScreenX = 0;
	LoadScreenY = 0;
	DifficultyName[0] = '\0';
	GameName[0] = 0;
	GProductID = 0;
	Suspended = 0;

	LatencyFudge = 1;

	MetaSize = MAX_IPX_PACKET_SIZE;

	PlayerHouse = HOUSE_FIRST;

	memset(KickVoteCount, 0, sizeof(KickVoteCount));
	memset(KickVoteWho, -1, sizeof(KickVoteWho));

	TrapFrame = 0x7fffffff;     // frame to start trapping object values at
	TrapObjType = RTTI_NONE;    // type of object to trap
	TrapObject.Ptr.All = NULL;  // ptr to object being trapped
	TrapCoord = COORD_NONE;     // COORDINATE of object to trap
	TrapTarget.Invalidate();    // TARGET value of object to trap
	TrapCell = NULL;            // for trapping a cell
	TrapCheckHeap = 0;          // start checking the Heap
	TrapPrintCRC = 0;           // output CRC file
	ForceDesyncFrame = -1;      // deliberate checksum mismatch, disarmed
}	// end of SessionClass


/***************************************************************************
 * SessionClass::~SessionClass -- Destructor                               *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/30/1995 BRR : Created.                                             *
 *=========================================================================*/
SessionClass::~SessionClass(void)
{
}	// end of ~SessionClass


/***************************************************************************
 * SessionClass::One_Time -- one-time initializations                      *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/01/1995 BRR : Created.                                             *
 *=========================================================================*/
void SessionClass::One_Time(void)
{
	//Read_MultiPlayer_Settings();

	// A client-launched game names its scenario outright and never shows the map list.
	if (!Spawner_Is_Requested()) {
		Read_Scenario_Descriptions();
	}

	UniqueID = Compute_Unique_ID();
	DebugString("Session one time init. UniqueID is %08x\n", UniqueID);
}	// end of One_Time


/***************************************************************************
 * SessionClass::Init -- Initializes all values                            *
 *                                                                         *
 * This function should be called for every new game played; it only sets  *
 * those variables that should be set for a new game.                      *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/30/1995 BRR : Created.                                             *
 *=========================================================================*/
void SessionClass::Init(void)
{

}	// end of Init


/***************************************************************************
 * SessionClass::Create_Connections -- forms connections to other players  *
 *                                                                         *
 * This routine uses the contents of the Players vector, combined with     *
 * that of the Houses array, to create connections to each other player.   *
 * It is assumed that 'Players' contains all the other players to connect  *
 * to, and that the HouseClass's have been filled in with players' data.   *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      1 = success, 0 = failure                                           *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/30/1995 BRR : Created.                                             *
 *=========================================================================*/
int SessionClass::Create_Connections(void)
{
	int i;

	DebugString("Entering Create_Connections\n");


	if (Session.Type != GAME_IPX && Session.Type != GAME_INTERNET) {
		return(0);
	}

	//------------------------------------------------------------------------
	// Loop through all entries in 'Players'
	//------------------------------------------------------------------------
	for (i = 0; i < Players.Count(); i++) {
		DebugString("Player %d, Name: %s, ID %d\n", i, Players[i]->Name, Players[i]->Player.ID);

		//.....................................................................
		// Make sure the name matches before creating the connection
		//.....................................................................
		if (!stricmp(Players[i]->Name,
			Houses[Players[i]->Player.ID]->IniName)) {

			if (stricmp(Players[i]->Name, MasterPlayerName) == 0) {
				MasterPlayerID = Players[i]->Player.ID;
			}

			Houses[Players[i]->Player.ID]->SquadID = Players[i]->Player.SquadID;

			unsigned int ip = ntohl(Session.Players[i]->Address.Get_IP());

			DebugString("House[%d] IP = %X  Clan=%d\n",Players[i]->Player.ID, ip, Players[i]->Player.SquadID);

			Houses[Players[i]->Player.ID]->IPAddress = ip;
			Houses[Players[i]->Player.ID]->LostConnection = false;

			// To avoid connecting to myself, skip the 1st entry.
			if (i > 0) {
				Ipx.Create_Connection((int)Players[i]->Player.ID, Players[i]->Name,
					&(Players[i]->Address) );
				Players[i]->Player.ProcessTime = -1;
			}
		} else {
			return(0);
		}
	}

	Reset_Network_Timing(Frame >= 0 ? static_cast<unsigned int>(Frame) : 0u);

	DebugString("Leaving Create_Connections\n");

	return(1);

}	// end of Create_Connections


/***************************************************************************
 * SessionClass::Am_I_Master -- tells if the local system is the "master"  *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/29/1995 BRR : Created.                                             *
 *=========================================================================*/
bool SessionClass::Am_I_Master(void)
{
	return(PlayerPtr != NULL && PlayerPtr->HeapID == Master_Player_ID());

}	// end of Am_I_Master


bool SessionClass::Has_Peers(void) const
{
	return((Type == GAME_IPX || Type == GAME_INTERNET) && !Play && !Replay_Is_Requested());
}


/// <summary>
/// Returns the house that decides for the match: the timing authority while it still holds a
/// seat under the adaptive protocol, otherwise the announced host, otherwise the lowest
/// seated house. The timing events, the out-of-sync dialog and an in-game load all answer to
/// this one master, and every machine names the same one.
/// </summary>
int SessionClass::Master_Player_ID(void) const
{
	if (CommProtocol == COMM_PROTOCOL_MULTI_E_COMP && NetworkTimingPolicyOwner >= 0) {
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass const * house = Houses[index];
			if (house != NULL && house->HeapID == NetworkTimingPolicyOwner && house->IsHuman
				&& Is_Network_Timing_Player_Active(house->HeapID)) {
				return(house->HeapID);
			}
		}

		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass const * house = Houses[index];
			if (house != NULL && house->IsHuman && Is_Network_Timing_Player_Active(house->HeapID)) {
				return(house->HeapID);
			}
		}
		return(-1);
	}

	int lowest = -1;
	for (int index = 0; index < Players.Count(); index++) {
		if (Players[index] == NULL) {
			continue;
		}
		int house = Players[index]->Player.ID;
		if (MasterPlayerID >= 0 && house == MasterPlayerID) {
			return(MasterPlayerID);
		}
		if (house >= 0 && (lowest < 0 || house < lowest)) {
			lowest = house;
		}
	}
	return(lowest);
}


/// <summary>
/// Tells every seat that this machine is the host. Sent once the connections exist and again
/// after an in-place load, since a seat learns the host from nothing else.
/// </summary>
void SessionClass::Announce_Master(void)
{
	if (Players.Count() == 0) {
		return;
	}

	Adopt_Master(Players[0]->Player.ID, Players[0]->Name);

	GlobalPacketType packet;
	NetGlobal::Initialize_Packet(packet, NET_HOST_ANNOUNCE);
	std::snprintf(packet.Name, sizeof(packet.Name), "%s", Players[0]->Name);

	for (int index = 1; index < Players.Count(); index++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Players[index]->Address);
		Ipx.Service();
	}
}


void SessionClass::Adopt_Master(int house, char const * name)
{
	MasterPlayerID = house;
	std::snprintf(MasterPlayerName, sizeof(MasterPlayerName), "%s", name != NULL ? name : "");

	// Before the first frame, the announced host replaces the lowest seat that connection setup chose,
	// so every machine names the same timing master.
	if (CommProtocol == COMM_PROTOCOL_MULTI_E_COMP && house >= 0) {
		if (Frame <= 0) {
			NetworkTimingPolicyOwner = -1;
		}
		Prepare_Network_Timing_Master(house, Frame > 0 ? static_cast<unsigned int>(Frame) : 0u);
	}
}


bool SessionClass::Is_Network_Timing_Player_Active(int id) const
{
	return(id >= 0 && id < static_cast<int>(NetTiming::MAX_TIMING_PLAYERS) && NetworkTimingReports.Is_Player_Active(id));
}


/// <summary>Starts a fresh adaptive-timing census from the synchronized initial roster.</summary>
void SessionClass::Reset_Network_Timing(unsigned int frame)
{
	if (CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
		// gamemd sets the start values from the game speed before the first frame, so the rate starts at the speed's rate.
		NetTiming::TimingSettings const start = Network_Start_Timing();
		FrameSendRate = start.FrameSendRate;
		MaxAhead = start.MaxAhead;
		if (!NetworkTimingAdaptive) {
			DesiredFrameRate = static_cast<int>(NetTiming::Game_Speed_Frame_Rate(Options.GameSpeed));
		}
		MaxMaxAhead = MaxAhead;
		NetworkPeerLag = 0;
	} else if (CommProtocol == COMM_PROTOCOL_SINGLE_NO_COMP) {
		// Protocol 0 sends every frame and takes no timing events, so the look-ahead set here holds for the match.
		// The host's choice names it; otherwise it is the look-ahead gamemd's timing starts with.
		FrameSendRate = 1;
		MaxAhead = NetworkTimingChoice.MaxAhead != 0 ? NetworkTimingChoice.MaxAhead : Network_Start_Timing().MaxAhead;
		MaxMaxAhead = MaxAhead;
		DesiredFrameRate = static_cast<int>(NetTiming::Game_Speed_Frame_Rate(Options.GameSpeed));
		NetworkPeerLag = 0;
	}
	NetworkTimingReports.Reset();
	NetworkTimingPolicy.Reset(frame);
	PendingNetworkTiming.reset();
	NetworkTimingPolicyOwner = -1;

	for (int i = 0; i < Players.Count(); i++) {
		int const id = Players[i] != NULL ? Players[i]->Player.ID : -1;
		if (id >= 0 && id < static_cast<int>(NetTiming::MAX_TIMING_PLAYERS)) {
			NetworkTimingReports.Set_Player_Active(id, true, frame);
		}
	}
	Prepare_Network_Timing_Master(Master_Player_ID(), frame);
}


/// <summary>Validates and records a seated player's synchronized timing report.</summary>
bool SessionClass::Record_Network_Report(int id, unsigned int process_milliseconds, unsigned int round_trip_milliseconds, unsigned int stall_milliseconds,
	unsigned int frame)
{
	std::optional<NetTiming::Milliseconds> round_trip;
	if (round_trip_milliseconds != EventClass::NETWORK_RTT_UNAVAILABLE) {
		round_trip = round_trip_milliseconds;
	}
	if (!NetworkTimingReports.Record_Report(id, process_milliseconds, round_trip, frame, stall_milliseconds)) {
		return(false);
	}

	for (int i = 0; i < Players.Count(); i++) {
		if (Players[i] != NULL && Players[i]->Player.ID == id) {
			Players[i]->Player.ProcessTime = process_milliseconds;
			break;
		}
	}
	return(true);
}


/// <summary>Removes a departed player and re-picks the timing authority.</summary>
void SessionClass::Remove_Network_Timing_Player(int id, unsigned int frame)
{
	if (Is_Network_Timing_Player_Active(id)) {
		NetworkTimingReports.Set_Player_Active(id, false, frame);
		Prepare_Network_Timing_Master(Master_Player_ID(), frame);
	}
}


NetTiming::TimingCensus SessionClass::Network_Timing_Census(unsigned int frame)
{
	return(NetworkTimingReports.Inspect(frame));
}


NetTiming::TimingEvaluation SessionClass::Evaluate_Network_Timing(NetTiming::TimingCensus const & census, unsigned int target_fps, unsigned int frame)
{
	return(NetworkTimingPolicy.Evaluate(census, target_fps, frame));
}


/// <summary>Returns the synchronized target behind any active transition.</summary>
NetTiming::TimingSettings SessionClass::Network_Timing_Target(void) const
{
	return(PendingNetworkTiming ? PendingNetworkTiming->Timing.Plan.Settings : NetTiming::TimingSettings{FrameSendRate, MaxAhead});
}


/// <summary>The send period and look-ahead every machine starts a network game with.</summary>
NetTiming::TimingSettings SessionClass::Network_Start_Timing(void) const
{
	if (NetworkTimingAdaptive) {
		return(NetTiming::Settings_For_Rung(NetTiming::INITIAL_TIMING_RUNG));
	}
	if (NetworkMeasuredMaxAhead && NetworkStartRoundTrip != 0) {
		return(NetTiming::Measured_Timing_Settings(NetworkStartRoundTrip, NetTiming::Game_Speed_Frame_Rate(Options.GameSpeed), 0,
			NetworkTimingChoice));
	}
	return(NetTiming::Apply_Host_Choice(NetTiming::Gamemd_Start_Settings(Options.GameSpeed, NetworkThroughTunnel), NetworkTimingChoice));
}


/// <summary>
/// The settings a connection's tier is named by: the target under the adaptive policy, and under gamemd's
/// policy the rung the adaptive table would pick for the worst measured round trip at the desired rate.
/// </summary>
NetTiming::TimingSettings SessionClass::Network_Quality_Settings(void)
{
	if (NetworkTimingAdaptive || CommProtocol != COMM_PROTOCOL_MULTI_E_COMP) {
		return(NetTiming::TimingSettings{FrameSendRate, MaxAhead});
	}
	NetTiming::TimingCensus const census = NetworkTimingReports.Inspect(Frame >= 0 ? static_cast<unsigned int>(Frame) : 0u);
	return(NetTiming::Select_Timing_Settings(census.WorstRoundTrip,
		static_cast<unsigned int>(std::clamp(DesiredFrameRate, 1, 60)), false));
}


/// <summary>Rebases adaptive policy state when deterministic timing authority changes.</summary>
void SessionClass::Prepare_Network_Timing_Master(int master_id, unsigned int frame)
{
	if (master_id == NetworkTimingPolicyOwner) {
		return;
	}
	if (NetworkTimingPolicyOwner >= 0 && master_id >= 0) {
		NetworkTimingPolicy.Reset_From(Network_Timing_Target(), frame);
	}
	NetworkTimingPolicyOwner = master_id;
}


/// <summary>Reconciles a legacy response-time update with adaptive state.</summary>
void SessionClass::Apply_Network_Response_Time(unsigned int max_ahead, unsigned int event_frame)
{
	PendingNetworkTiming.reset();
	MaxAhead = max_ahead;
	MaxMaxAhead = std::max(MaxMaxAhead, static_cast<int>(MaxAhead));
	if (CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
		NetworkTimingPolicy.Reset_From({FrameSendRate, MaxAhead}, event_frame);
	}
}


/// <summary>Applies a timing increase and stages a decrease until the old horizon drains.</summary>
NetTiming::ScheduleResult SessionClass::Schedule_Network_Timing(NetTiming::TimingSettings settings, unsigned int desired_frame_rate, unsigned int event_frame)
{
	if (desired_frame_rate == 0 || desired_frame_rate > 60 || !NetTiming::Timing_Settings_Are_Valid(settings)) {
		return(NetTiming::ScheduleResult::Rejected);
	}

	NetTiming::TimingSettings const current{FrameSendRate, MaxAhead};
	if (!NetTiming::Timing_Transition_Source_Is_Valid(current)) {
		return(NetTiming::ScheduleResult::Rejected);
	}

	if (PendingNetworkTiming && settings == PendingNetworkTiming->Timing.Plan.Settings) {
		PendingNetworkTiming->DesiredFrameRate = desired_frame_rate;
		if (PendingNetworkTiming->Timing.Activated) {
			DesiredFrameRate = desired_frame_rate;
		}
		return(NetTiming::ScheduleResult::Staged);
	}

	std::optional<NetTiming::StagedTimingUpdate> const staged = NetTiming::Stage_Timing_Update(current, settings, event_frame);
	if (!staged) {
		return(NetTiming::ScheduleResult::Rejected);
	}
	if (staged->Deferred) {
		NetworkTimingTransition transition;
		transition.Timing.Plan = *staged;
		transition.DesiredFrameRate = desired_frame_rate;
		if (staged->ActivationFrame == event_frame) {
			std::optional<std::uint32_t> const first_send_boundary = NetTiming::Next_Send_Boundary(event_frame, settings.FrameSendRate);
			if (!first_send_boundary) {
				return(NetTiming::ScheduleResult::Rejected);
			}
			transition.Timing.Activated = true;
			transition.Timing.LastStepFrame = *first_send_boundary;
			DesiredFrameRate = desired_frame_rate;
			FrameSendRate = settings.FrameSendRate;
			MaxAhead = staged->InitialMaxAhead;
			MaxMaxAhead = std::max(MaxMaxAhead, static_cast<int>(MaxAhead));
			PendingNetworkTiming = transition;
			return(NetTiming::ScheduleResult::Applied);
		}
		PendingNetworkTiming = transition;
		return(NetTiming::ScheduleResult::Staged);
	}

	PendingNetworkTiming.reset();
	DesiredFrameRate = desired_frame_rate;
	FrameSendRate = settings.FrameSendRate;
	MaxAhead = settings.MaxAhead;
	MaxMaxAhead = std::max(MaxMaxAhead, static_cast<int>(MaxAhead));
	return(NetTiming::ScheduleResult::Applied);
}


/// <summary>Advances a deterministic drain/catch-up timing transition.</summary>
bool SessionClass::Advance_Network_Timing(unsigned int frame)
{
	if (!PendingNetworkTiming) {
		return(false);
	}

	NetworkTimingTransition & transition = *PendingNetworkTiming;
	bool const was_activated = transition.Timing.Activated;
	std::optional<NetTiming::TimingTransitionAdvance> const advance = NetTiming::Advance_Timing_Transition(
		transition.Timing, {FrameSendRate, MaxAhead}, frame);
	if (!advance || !advance->Changed) {
		return(false);
	}

	if (!was_activated && transition.Timing.Activated) {
		DesiredFrameRate = transition.DesiredFrameRate;
	}
	FrameSendRate = advance->Settings.FrameSendRate;
	MaxAhead = advance->Settings.MaxAhead;
	MaxMaxAhead = std::max(MaxMaxAhead, static_cast<int>(MaxAhead));
	if (advance->Complete) {
		PendingNetworkTiming.reset();
	}
	return(true);
}


/***************************************************************************
 * SessionClass::Read_MultiPlayer_Settings -- reads settings INI           *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   02/14/1995 BR : Created.                                              *
 *=========================================================================*/
void SessionClass::Read_MultiPlayer_Settings(void)
{
	char buf[128];          // buffer for parsing INI entry

	Rule->Do_HouseTypes(*RuleINI);

	// Get the player's last-used Handle
	ConfigINI.Get_String("MultiPlayer", "Handle", Fetch_String(TXT_NONAME), Handle, sizeof(Handle));

	// Get the player's last-used Color
	PrefColor = ConfigINI.Get_Int("MultiPlayer", "Color", 0);

	// A saved free color is kept only if it still carries the custom flag, and is then clamped as a packed color is.
	unsigned int const saved_custom = (unsigned int)ConfigINI.Get_Int("MultiPlayer", "CustomColor", 0);
	PrefCustomColor = Player_Color_Is_Custom(saved_custom) ? Player_Color_Pack(Player_Color_Unpack(saved_custom)) : 0;

	if (!Session.IsWDT) {
		int previous = House;
		House = (int)ConfigINI.Get_HousesType("MultiPlayer", "Side", (HousesType)House);
		if (Spawn_House_Waypoint((HousesType)House, HouseTypes.Count()) != -1) {
			House = previous;
		}
	}

	TrapCheckHeap = ConfigINI.Get_Int("MultiPlayer", "CheckHeap", 0);

	// Read special recording playback values, to help find sync bugs
	if (Session.Play) {
		TrapFrame = ConfigINI.Get_Int("SyncBug", "Frame", 0x7fffffff);

		ConfigINI.Get_String("SyncBug", "Type", "NONE", buf, 80);

		if (!stricmp(buf,"AIRCRAFT"))
			TrapObjType = RTTI_AIRCRAFT;
		else if (!stricmp(buf,"ANIM"))
			TrapObjType = RTTI_ANIM;
		else if (!stricmp(buf,"BUILDING"))
			TrapObjType = RTTI_BUILDING;
		else if (!stricmp(buf,"BULLET"))
			TrapObjType = RTTI_BULLET;
		else if (!stricmp(buf,"INFANTRY"))
			TrapObjType = RTTI_INFANTRY;
		else if (!stricmp(buf,"UNIT"))
			TrapObjType = RTTI_UNIT;
		else {
			TrapObjType = RTTI_NONE;
		}

		ConfigINI.Get_String("SyncBug", "Coord", "0", buf, 80);
		int x;
		int y;
		int z;
		sscanf(buf,"%d,%d,%d", &x, &y, &z);
		int target = ConfigINI.Get_Int("SyncBug", "Target", -1);
		TrapTarget.Decode(target);

		ConfigINI.Get_String("SyncBug", "Cell", "0,0", buf, 80);
		sscanf(buf, "%d,%d", &x, &y);
		Cell cell(x, y);
		if (cell != CELL_NONE) {
			TrapCell = &(Map[cell]);
		}

		TrapPrintCRC = ConfigINI.Get_Int("SyncBug", "PrintCRC", 0x7fffffff);
	}
}


/// <summary>
/// Writes the session settings out to a log file.
/// This routine is used when a sync bug or some other multiplayer failure is being
/// recorded, so that the game options and the players' network addresses are captured
/// alongside it.
/// </summary>
/// <param name="out">The file to write the report to.</param>
bool SessionClass::Log_To_File(FILE *out)
{
	int i;

	if (Session.Options.ScenarioIndex < 0) {
		fprintf(out, "BOGUS scenario index!?!\n");
		Session.Options.ScenarioIndex = 0;
	}

	fprintf(out, "Scenario = %s\n", Session.Scenarios[Session.Options.ScenarioIndex]->Description());
	fprintf(out, "Handle = %s\n", Handle);

	for (i = 0; i < NumPlayers; i++) {
		fprintf(out, "Player Addr[%d] = %s\n", i, Session.Players[i]->Address.As_String());
	}
	fprintf(out, "\n");

	fprintf(out, "Address = %s\n\n", Session.HostAddress.As_String());
	fprintf(out,"MaxAhead = %d\n", MaxAhead);
	fprintf(out,"ConnTimeout = %d\n", ConnTimeout);
	fprintf(out,"ReconnectTimeout = %d\n", ReconnectTimeout);
	fprintf(out,"LoadGame = %d\n", LoadGame);
	fprintf(out,"PrefColor = %d\n", PrefColor);
	fprintf(out,"ColorIdx = %d\n", ColorIdx);
	fprintf(out,"PrefCustomColor = %08X\n", PrefCustomColor);
	fprintf(out,"CustomColor = %08X\n", CustomColor);
	fprintf(out,"House = %d\n", House);
	fprintf(out,"NumPlayers = %d\n", NumPlayers);
	fprintf(out,"Options.Bases = %d\n", Options.Bases);
	fprintf(out,"Options.Credits = %d\n", Options.Credits);
	fprintf(out,"Options.BridgeDestruction = %d\n", Options.BridgeDestruction);
	fprintf(out,"Options.Goodies = %d\n", Options.Goodies);
	fprintf(out,"Options.Ghosts = %d\n", Options.Ghosts);
	fprintf(out,"Options.UnitCount = %d\n", Options.UnitCount);
	fprintf(out,"Options.AIPlayers = %d\n", Options.AIPlayers);
	fprintf(out,"Options.AIDifficulty = %d\n", Options.AIDifficulty);
	fprintf(out,"Options.ComputerAI = %s\n", Options.ComputerAI.Describe().c_str());
	fprintf(out,"Options.CoachMode = %d\n", Options.CoachMode);
	fprintf(out,"Options.AITakeover = %d\n", Options.AITakeover);
	fprintf(out,"Options.BuildOffAlly = %d\n", Options.BuildOffAlly);
	fprintf(out,"Options.AutoDeployMCV = %d\n", Options.AutoDeployMCV);
	fprintf(out,"Options.AttackNeutralUnits = %d\n", Options.AttackNeutralUnits);
	fprintf(out,"Options.ScrapMetal = %d\n", Options.ScrapMetal);
	fprintf(out,"ObiWan = %d\n", ObiWan);

	if (Session.Type == GAME_IPX) {
		fprintf(out, "Type = IPX\n");
	} else if (Session.Type == GAME_INTERNET) {
		fprintf(out, "Type = INTERNET\n");
	} else {
		fprintf(out, "Type = !!Unknown!!\n");
	}

	return(true);
}


/***************************************************************************
 * SessionClass::Write_MultiPlayer_Settings -- writes settings INI         *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   02/14/1995 BR : Created.                                              *
 *=========================================================================*/
void SessionClass::Write_MultiPlayer_Settings(void)
{
	{
		// Save the player's last-used Handle & Color
		ConfigINI.Put_Int("MultiPlayer", "Color", (int)PrefColor);
		ConfigINI.Put_Int("MultiPlayer", "CustomColor", (int)PrefCustomColor);
		ConfigINI.Put_HousesType("MultiPlayer", "Side", (HousesType)House);
		ConfigINI.Put_String("MultiPlayer", "Handle", Handle);

		// Write the INI data out to a file.
		ConfigINI.Save_Replacing(DeploymentConfig.SettingsFile.c_str(), false);
	}
}


/// <summary>
/// Mounts a map pack's archive, so the files it holds open like any other game file. A pack
/// already mounted is left as it is, and every pack stays mounted until shutdown.
/// </summary>
/// <param name="filename">The pack's file name, without a directory.</param>
static void Mount_Map_Pack(char const * filename)
{
	for (int index = 0; index < MapsMixLocal.Count(); index++) {
		char name[_MAX_FNAME];
		char ext[_MAX_EXT];
		_splitpath(MapsMixLocal[index]->Filename, NULL, NULL, name, ext);
		if (stricmp((std::string(name) + ext).c_str(), filename) == 0) {
			return;
		}
	}

	MapsMixLocal.Add(new MFCD(filename, &FastKey));
}


/// <summary>
/// Mounts every map pack in the searched folders, except the reserved mission pack, so that a
/// scenario inside one can be read by name. The skirmish list mounts them too, and a pack
/// already mounted is left as it is.
/// </summary>
void Mount_Map_Packs(void)
{
	for (std::string const & pack : Search_Files("*.YRO")) {
		if (stricmp(pack.c_str(), RESERVED_MAP_PACK) != 0) {
			Mount_Map_Pack(pack.c_str());
		}
	}
}


std::string Map_Name_Key(char const * description)
{
	std::string key;
	int depth = 0;
	for (char const * c = description; *c != '\0'; c++) {
		if (*c == '(') {
			depth++;
		} else if (*c == ')' && depth > 0) {
			depth--;
		} else if (depth == 0 && *c != ' ') {
			key += (char)std::tolower((unsigned char)*c);
		}
	}
	return(key);
}


// What the list needs from a loose map file. The digest and the game mode are read from .YRM and .MPR files only.
struct LooseMapInfo {
	bool IsMultiplayer = false;
	bool IsOfficial = false;
	std::string Name;
	std::string Digest;
	std::string GameMode;
};


// The answers Loose_Map_Info and User_Map_Info found in earlier runs, kept in a file in the player's folder so that a list of
// hundreds of loose maps is not read again at every start. A line holds the file's name, size and time of last
// change, the two flags and the map's name, with tabs between them, and for a .YRM or .MPR file its digest and
// game mode after them; a file that changed is read again.
static char const * const MAP_INFO_FILE = "mapinfo.cache";

struct KeptMapInfo {
	long long Size = 0;
	long long Changed = 0;
	LooseMapInfo Info;
};

static std::map<std::string, KeptMapInfo> KeptMapInfos;
static bool KeptMapInfosRead = false;
static bool KeptMapInfosChanged = false;


static std::string Map_Info_File_Path(void)
{
	char const * const user = CDFileClass::User_Path();
	return(user != NULL ? std::string(user) + MAP_INFO_FILE : std::string());
}


static void Read_Kept_Map_Infos(void)
{
	if (KeptMapInfosRead) {
		return;
	}
	KeptMapInfosRead = true;
	std::string const path = Map_Info_File_Path();
	if (path.empty()) {
		return;
	}
	std::ifstream in(path);
	std::string line;
	while (std::getline(in, line)) {
		std::vector<std::string> fields;
		std::size_t start = 0;
		for (std::size_t tab = line.find('\t'); tab != std::string::npos; tab = line.find('\t', start)) {
			fields.push_back(line.substr(start, tab - start));
			start = tab + 1;
		}
		fields.push_back(line.substr(start));
		if (fields.size() != 6 && fields.size() != 8) {
			continue;
		}
		KeptMapInfo kept;
		kept.Size = std::atoll(fields[1].c_str());
		kept.Changed = std::atoll(fields[2].c_str());
		kept.Info.IsMultiplayer = fields[3] == "1";
		kept.Info.IsOfficial = fields[4] == "1";
		kept.Info.Name = fields[5];
		if (fields.size() == 8) {
			kept.Info.Digest = fields[6];
			kept.Info.GameMode = fields[7];
		}
		KeptMapInfos[fields[0]] = kept;
	}
}


// Writes the kept answers back when a map was read that the file did not hold.
static void Write_Kept_Map_Infos(void)
{
	if (!KeptMapInfosChanged) {
		return;
	}
	KeptMapInfosChanged = false;
	std::string const path = Map_Info_File_Path();
	if (path.empty()) {
		return;
	}
	std::ofstream out(path, std::ios::trunc);
	for (auto const & entry : KeptMapInfos) {
		out << entry.first << '\t' << entry.second.Size << '\t' << entry.second.Changed << '\t' << (entry.second.Info.IsMultiplayer ? 1 : 0) << '\t'
			<< (entry.second.Info.IsOfficial ? 1 : 0) << '\t' << entry.second.Info.Name;
		if (!entry.second.Info.Digest.empty()) {
			out << '\t' << entry.second.Info.Digest << '\t' << entry.second.Info.GameMode;
		}
		out << '\n';
	}
}


// The size of a file on disk and the time it last changed, by which a kept answer is known to be still true. False for
// a file that is not on disk.
static bool Disk_File_Stamp(char const * path, long long & size, long long & changed)
{
	std::error_code failed;
	std::filesystem::path const on_disk(path);
	std::uintmax_t const bytes = std::filesystem::file_size(on_disk, failed);
	if (failed) {
		return(false);
	}
	auto const time = std::filesystem::last_write_time(on_disk, failed);
	if (failed) {
		return(false);
	}
	size = (long long)bytes;
	changed = (long long)time.time_since_epoch().count();
	return(true);
}


// The lines of an INI text that belong to one of the sections named, with the section lines.
static std::string Sections_Of(std::string_view text, std::initializer_list<char const *> names)
{
	std::string kept;
	bool keeping = false;
	text.remove_prefix(UTF8::BOM_Length(text));
	while (!text.empty()) {
		std::size_t const end = std::min(text.find('\n'), text.size() - 1) + 1;
		std::string_view const line = text.substr(0, end);
		text.remove_prefix(end);
		std::size_t start = 0;
		while (start < line.size() && (unsigned char)line[start] <= ' ') {
			start++;
		}
		std::size_t const close = line.find(']', start);
		if (start < line.size() && line[start] == '[' && close != std::string_view::npos) {
			std::string const section(line.substr(start + 1, close - start - 1));
			keeping = std::any_of(names.begin(), names.end(), [&](char const * name) {return(stricmp(section.c_str(), name) == 0);});
		}
		if (keeping) {
			kept += line;
		}
	}
	return(kept);
}


// The name a map gives itself for the list, which stands before the one in its Basic section.
static std::string Multiplay_Description(INIClass const & ini)
{
	char description[256];
	ini.Get_String("Multiplay", "Description", "", description, sizeof(description));
	return(description);
}


// Reads the name the list shows for a loose .YRM or .MPR file, its digest, official flag and game mode. The answer is kept in
// the player's folder for as long as the file does not change. A map that includes another file is read every time,
// since the other file can change without it.
static LooseMapInfo User_Map_Info(std::string const & file_name)
{
	CCFileClass file(file_name.c_str());
	long long size = 0;
	long long changed = 0;
	bool const on_disk = Disk_File_Stamp(file.File_Name(), size, changed);
	Read_Kept_Map_Infos();
	auto const kept = KeptMapInfos.find(file_name);
	if (on_disk && kept != KeptMapInfos.end() && kept->second.Size == size && kept->second.Changed == changed && !kept->second.Info.Digest.empty()) {
		return(kept->second.Info);
	}

	// The terrain of a map is most of its lines and none of what is asked here, so only these sections are parsed.
	std::vector<unsigned char> bytes;
	Read_File_Bytes(file, bytes);
	std::string_view const text(reinterpret_cast<char const *>(bytes.data()), bytes.size());
	std::string sections = Sections_Of(text, { "Basic", "Multiplay", "Digest", "#include" });
	BufferStraw straw(sections.data(), (int)sections.size());
	INIClass ini;
	ini.Load(straw, false);

	LooseMapInfo info;
	char name[64];
	char digest[32];
	char mode[128];
	ini.Get_String("Basic", "Name", "No Name", name, sizeof(name));
	ini.Get_String("Digest", "1", NO_DIGEST, digest, sizeof(digest));
	std::string const description = Multiplay_Description(ini);
	info.Name = description.empty() ? name : description;
	info.Digest = digest;
	info.IsOfficial = ini.Get_Bool("Basic", "Official", false);
	ini.Get_String("Basic", "GameMode", "", mode, sizeof(mode));
	info.GameMode = mode;

	bool const includes = !Sections_Of(sections, { "#include" }).empty();
	if (on_disk && !includes && !info.Digest.empty() && (info.Name + info.Digest + info.GameMode).find('\t') == std::string::npos) {
		KeptMapInfos[file_name] = KeptMapInfo{ size, changed, info };
		KeptMapInfosChanged = true;
	}
	return(info);
}


// Reads a loose .MAP file's Basic section, from the start of the file or, when the section is not there, from the
// whole file; the answer is kept for the rest of the session, and in the player's folder for the next ones.
static LooseMapInfo const & Loose_Map_Info(std::string const & file_name)
{
	static std::map<std::string, LooseMapInfo> cache;
	auto found = cache.find(file_name);
	if (found != cache.end()) {
		return(found->second);
	}

	LooseMapInfo & info = cache[file_name];
	CCFileClass file(file_name.c_str());

	// The file on disk is known by its size and the time it last changed.
	long long size = -1;
	long long changed = 0;
	Disk_File_Stamp(file.File_Name(), size, changed);
	Read_Kept_Map_Infos();
	if (size >= 0) {
		auto const kept = KeptMapInfos.find(file_name);
		if (kept != KeptMapInfos.end() && kept->second.Size == size && kept->second.Changed == changed) {
			info = kept->second.Info;
			return(info);
		}
	}

	static std::vector<char> head(MAP_HEAD_BYTES + 1);
	int length = 0;
	if (file.Open()) {
		length = file.Read(head.data(), MAP_HEAD_BYTES);
		file.Close();
	}
	if (length <= 0) {
		return(info);
	}
	head[length] = '\0';
	char const * text = head.data();
	char const * basic = strstr(text, "[Basic]");
	// A map editor can write the Basic section anywhere, as many Mental Omega co-op missions do, so a longer file is searched whole.
	std::vector<char> whole;
	if (basic == NULL && length == MAP_HEAD_BYTES && file.Open()) {
		whole.resize((std::size_t)file.Size() + 1);
		length = file.Read(whole.data(), (int)whole.size() - 1);
		file.Close();
		if (length > 0) {
			whole[length] = '\0';
			text = whole.data();
			basic = strstr(text, "[Basic]");
		}
	}
	if (basic == NULL) {
		return(info);
	}

	BufferStraw straw((void *)basic, std::min((int)(text + length - basic), 4096));
	CCINIClass section;
	section.Load(straw, false, false);
	info.IsMultiplayer = section.Get_Bool("Basic", "MultiplayerOnly", false);
	info.IsOfficial = section.Get_Bool("Basic", "Official", false);
	char name[128];
	section.Get_String("Basic", "Name", "No Name", name, sizeof(name));
	info.Name = name;
	if (size >= 0 && info.Name.find('\t') == std::string::npos) {
		KeptMapInfos[file_name] = KeptMapInfo{ size, changed, info };
		KeptMapInfosChanged = true;
	}
	return(info);
}


// Adds a mission from a packet file to the list. With a mod active, one whose description is a string table label
// that no entry resolves is dropped, which a mod uses to keep the packet from being empty while it lists its maps itself.
static void Add_Listed_Scenario(DynamicVectorClass<MultiMission *> & list, MultiMission * mission)
{
	if (!Active_Mods().empty() && mission->Is_Placeholder()) {
		DebugString("Scenario %s is a placeholder and is not listed\n", mission->Get_Filename());
		delete mission;
		return;
	}
	list.Add(mission);
}


// Adds a scenario for each MultiMaps entry of a packet, in entry order. Each one gets its
// player count when with_player_counts is set.
static void Add_Packet_Scenarios(DynamicVectorClass<MultiMission *> & scenarios, INIClass const & ini, bool with_player_counts)
{
	char name_buffer[64];
	int const count = ini.Entry_Count("MultiMaps");
	for (int index = 0; index < count; index++) {
		if (ini.Get_String("MultiMaps", ini.Get_Entry("MultiMaps", index), "", name_buffer, sizeof(name_buffer))) {
			MultiMission * mission = new MultiMission(ini, name_buffer);
			if (with_player_counts) {
				mission->Add_Player_Count();
			}
			Add_Listed_Scenario(scenarios, mission);
		}
	}
}


/***************************************************************************
 * SessionClass::Read_Scenario_Descriptions -- reads scen. descriptions    *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   02/14/1995 BR : Created.                                              *
 *   09/10/1996 JLB : Searches using different method.                     *
 *=========================================================================*/
void SessionClass::Read_Scenario_Descriptions(void)
{
	INIClass ini;
	char name_buffer[64];

	// Each listed map is looked for in every search folder, most of which do not hold it.
	FileProbeScope probes;
	std::set<std::string> loose_maps;
	std::set<std::string> found_maps;

	// Clear the scenario description lists
	for (int index = 0; index < Scenarios.Count(); index++) {
		delete Scenarios[index];
	}
	Scenarios.Clear();

	/*
	**	Fetch the main multiplayer scenario packet data.
	*/
	// The game's archives also hold MISSIONS.PKT, a Tiberian Sun list naming maps that are not shipped.
	CCFileClass file(MAIN_SCENARIO_PACKET);
	if (file.Is_Available()) {
		ini.Load(file);
		Add_Packet_Scenarios(Scenarios, ini, false);
//DebugString( "Found %i missions in Missions.pkt\n", count );
/*		//	ajw Copy file for viewing.
		CCFileClass fileCopy( "msns_pkt.txt" );
		file.Seek( 0, SEEK_SET );
		long lSize = file.Size();
		char * pData = new char[ lSize + 1 ];
		file.Read( pData, lSize );
		fileCopy.Write( pData, lSize );
		fileCopy.Close();
*/	}

	/*
	**	Fetch any scenario packet lists and apply them first.
	*/
	for (AddonType addon = ADDON_COUNT; addon > ADDON_BASE_GAME; --addon) {
		if (Addon_Enabled(addon) == true) {
			sprintf(name_buffer, "MULTI%02d.PKT", addon);
			file.Close();
			file.Set_Name(name_buffer);
			if (CCFileClass(name_buffer).Is_Available()) {
				ini.Clear();
				ini.Load(file);

				Add_Packet_Scenarios(Scenarios, ini, false);
			}
		}
	}

	for (std::string const & name : Search_Files("*.PKT")) {
		if (stricmp(name.c_str(), MAIN_SCENARIO_PACKET)) {
			file.Close();
			file.Set_Name(name.c_str());
			ini.Clear();
			ini.Load(file);

			Add_Packet_Scenarios(Scenarios, ini, false);
		}
	}

	// A map pack lists its maps in the packet named after the pack, which it holds with the maps.
	for (std::string const & pack : Search_Files("*.YRO")) {
		if (stricmp(pack.c_str(), RESERVED_MAP_PACK) == 0) {
			continue;
		}

		Mount_Map_Pack(pack.c_str());

		std::string const packet = pack.substr(0, pack.size() - 3) + "PKT";
		file.Close();
		file.Set_Name(packet.c_str());
		if (!file.Is_Available()) {
			DebugString("Map pack %s holds no %s\n", pack.c_str(), packet.c_str());
			continue;
		}

		ini.Clear();
		ini.Load(file);

		DebugString("Map pack %s lists %d maps\n", pack.c_str(), ini.Entry_Count("MultiMaps"));
		Add_Packet_Scenarios(Scenarios, ini, true);
	}

	ini.Clear();
	file.Close();


	// Yuri's Revenge lists only the loose .YRM maps; the .MPR maps after them are listed as Red
	// Alert 2 lists them.

	// Loose .MAP files are listed only with a mod active; Yuri's Revenge never lists them.
	bool const with_mod = !Active_Mods().empty();
	for (char const * pattern : {"*.YRM", "*.MPR", "*.MAP"}) {
		bool const plain = stricmp(pattern, "*.MAP") == 0;
		if (plain && !with_mod) {
			continue;
		}
		for (std::string const & file_name : Search_Files(pattern)) {
			// A loose .MAP file is a campaign mission unless its Basic section marks it multiplayer only,
			// as the maps a mod ships for skirmish do.
			if (plain) {
				LooseMapInfo const & info = Loose_Map_Info(file_name);
				if (info.IsMultiplayer) {
					DebugString("Loose map %s: %s\n", file_name.c_str(), info.Name.c_str());
					// The mod ships this map itself: the stock listing of the same map (a pack's or the packet's) gives way to it.
					std::string const key = Map_Name_Key(info.Name.c_str());
					for (int index = Scenarios.Count() - 1; index >= 0; index--) {
						MultiMission const * const listed = Scenarios[index];
						if (!loose_maps.contains(listed->Get_Filename()) && Map_Name_Key(listed->Description()) == key
							&& stricmp(listed->Description(), info.Name.c_str()) != 0 && stricmp(listed->Get_Filename(), file_name.c_str()) != 0) {
							DebugString("Scenario %s (%s) is left out: %s lists the same map\n", listed->Get_Filename(), listed->Description(), file_name.c_str());
							delete Scenarios[index];
							Scenarios.Delete_Index(index);
						}
					}
					// An empty digest makes a guest match the map on its name and size; a digest no file holds never would.
					Scenarios.Add(new MultiMission(file_name.c_str(), info.Name.c_str(), "", info.IsOfficial, false));
					loose_maps.insert(file_name);
				}
				continue;
			}

			LooseMapInfo const info = User_Map_Info(file_name);
			DebugString("Loose map %s: %s\n", file_name.c_str(), info.Name.c_str());
			MultiMission * const mission = new MultiMission(file_name.c_str(), info.Name.c_str(), info.Digest.c_str(), info.IsOfficial, false);
			if (Mod_Lobby().Is_Empty()) {
				mission->Set_Loose(info.GameMode.c_str());
			}
			Scenarios.Add(mission);
			found_maps.insert(file_name);
		}
	}

	ini.Clear();
	Write_Kept_Map_Infos();
	Stock_Lobby_Forget();

	// A mod that declares a lobby has its maps named in one format.
	if (!Mod_Lobby().Is_Empty()) {
		for (int index = 0; index < Scenarios.Count(); index++) {
			MultiMission * const mission = Scenarios[index];
			mission->Set_Description(Mod_Lobby_Map_Name(mission->Get_Filename(), mission->Description()).c_str());
		}
	}

	// A listed map whose file no archive or folder holds cannot be started; the log names each one. A loose
	// file listed above was found in a folder a moment before.
	for (int index = 0; index < Scenarios.Count(); index++) {
		char const * const name = Scenarios[index]->Get_Filename();
		if (stricmp(name, RANDOM_MAP_FILE_NAME) != 0 && !loose_maps.contains(name) && !found_maps.contains(name) && !CCFileClass(name).Is_Available()) {
			DebugString("Scenario %s (%s) is listed but its file is not found\n", name, Scenarios[index]->Description());
		}
	}
	Options.ScenarioIndex = 0;
}


/***************************************************************************
 * SessionClass::Free_Scenario_Descriptions -- frees scen. descriptions    *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   06/05/1995 BRR : Created.                                             *
 *=========================================================================*/
void SessionClass::Free_Scenario_Descriptions(void)
{
	//------------------------------------------------------------------------
	// Clear the scenario descriptions & filenames
	//------------------------------------------------------------------------
	for (int index = 0; index < Scenarios.Count(); index++) {
		delete Scenarios[index];
	}
	Scenarios.Clear();
//	Filenum.Clear();

}	/* end of Free_Scenario_Descriptions */


/***************************************************************************
 * SessionClass::Trap_Object -- searches for an object, for debugging      *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   06/02/1995 BRR : Created.                                             *
 *=========================================================================*/
void SessionClass::Trap_Object(void)
{
#ifdef TRAP_OBJECTS
	int i;

	//------------------------------------------------------------------------
	// Initialize
	//------------------------------------------------------------------------
	TrapObject.Ptr.All = NULL;

	//------------------------------------------------------------------------
	// Search for the object based upon its type, then its coordinate or
	// 'this' pointer value.
	//------------------------------------------------------------------------
	switch (TrapObjType) {
		case RTTI_AIRCRAFT:
			for (i = 0; i < Aircraft.Count(); i++) {
				if (Aircraft[i]->Coord == TrapCoord ||
					Aircraft[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Aircraft = Aircraft[i];
					break;
				}
			}
			break;

		case RTTI_ANIM:
			for (i = 0; i < Anims.Count(); i++) {
				if (Anims[i]->Coord == TrapCoord ||
					Anims[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Anim = Anims[i];
					break;
				}
			}
			break;

		case RTTI_BUILDING:
			for (i = 0; i < Buildings.Count(); i++) {
				if (Buildings[i]->Coord == TrapCoord ||
					Buildings[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Building = Buildings[i];
					break;
				}
			}
			break;

		case RTTI_BULLET:
			for (i = 0; i < Bullets.Count(); i++) {
				if (Bullets[i]->Coord == TrapCoord ||
					Bullets[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Bullet = Bullets[i];
					break;
				}
			}
			break;

		case RTTI_INFANTRY:
			for (i = 0; i < Infantry.Count(); i++) {
				if (Infantry[i]->Coord == TrapCoord ||
					Infantry[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Infantry = Infantry[i];
					break;
				}
			}
			break;

		case RTTI_UNIT:
			for (i = 0; i < Units.Count(); i++) {
				if (Units[i]->Coord == TrapCoord ||
					Units[i]->As_Target()==TrapTarget) {
					TrapObject.Ptr.Unit = Units[i];
					break;
				}
			}
			break;

		//.....................................................................
		// Last-ditch find-the-object-right-now-darnit loop
		//.....................................................................
		case RTTI_NONE:
			for (i = 0; i < Aircraft.Count(); i++) {
				if (Aircraft.Raw_Ptr(i)->Coord == TrapCoord ||
					Aircraft.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Aircraft = Aircraft.Raw_Ptr(i);
					TrapObjType = RTTI_AIRCRAFT;
					return;
				}
			}
			for (i = 0; i < Anims.Count(); i++) {
				if (Anims.Raw_Ptr(i)->Coord == TrapCoord ||
					Anims.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Anim = Anims.Raw_Ptr(i);
					TrapObjType = RTTI_ANIM;
					return;
				}
			}
			for (i = 0; i < Buildings.Count(); i++) {
				if (Buildings.Raw_Ptr(i)->Coord == TrapCoord ||
					Buildings.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Building = Buildings.Raw_Ptr(i);
					TrapObjType = RTTI_BUILDING;
					return;
				}
			}
			for (i = 0; i < Bullets.Count(); i++) {
				if (Bullets.Raw_Ptr(i)->Coord == TrapCoord ||
					Bullets.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Bullet = Bullets.Raw_Ptr(i);
					TrapObjType = RTTI_BULLET;
					return;
				}
			}
			for (i = 0; i < Infantry.Count(); i++) {
				if (Infantry.Raw_Ptr(i)->Coord == TrapCoord ||
					Infantry.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Infantry = Infantry.Raw_Ptr(i);
					TrapObjType = RTTI_INFANTRY;
					return;
				}
			}
			for (i = 0; i < Units.Count(); i++) {
				if (Units.Raw_Ptr(i)->Coord == TrapCoord ||
					Units.Raw_Ptr(i)->As_Target()==TrapTarget) {
					TrapObject.Ptr.Unit = Units.Raw_Ptr(i);
					TrapObjType = RTTI_UNIT;
					return;
				}
			}

		default:
			break;
	}
#endif
}


/// <summary>
/// Converts a multiplayer color choice into a color scheme.
/// This routine turns the color a player picked in the lobby into the scheme their units
/// are actually drawn with. A choice that is not one of the multiplayer colors is passed
/// back untouched.
/// </summary>
/// <param name="id">The multiplayer color the player has chosen.</param>
/// <returns>Returns with the color scheme to draw that player with.</returns>
int SessionClass::Color_Index_To_Scheme(int id)
{
	// Color -2 takes the table's ninth entry.
	static char const (&_table)[sizeof(PLAYER_COLOR_SCHEME_TABLE)] = PLAYER_COLOR_SCHEME_TABLE;

	if (id == -2) {
		int const observer = Lobby_Observer_Scheme();
		return(observer >= 0 ? observer : _table[8]);
	}
	// The list holds each color twice, for the plain palette and for the lit one (Phobos, its hook at 0x69A317).
	if (Colors_Count_The_List() && id >= 0 && id < Launch_Color_Count()) {
		return(id * 2 + 1);
	}
	int const listed = Lobby_Color_Scheme(id);
	if (listed >= 0) {
		return(listed);
	}
	if (id >= 0 && id < (int)sizeof(_table)) {
		return(_table[id]);
	}
	if (id >= (int)sizeof(_table) && id < Match_Color_Count()) {
		return(_table[id % (int)(sizeof(_table) - 1)]);
	}
	return(id);
}


/// <summary>
/// Finds the color scheme a player is drawn in.
/// A custom color has a scheme of its own, and any other player is drawn in the stock scheme of their color index.
/// </summary>
/// <param name="color">The color index of the player.</param>
/// <param name="custom">The packed custom color, or zero for a stock color.</param>
/// <returns>Returns with the index into the color scheme list.</returns>
int SessionClass::Scheme_For_Color(int color, unsigned int custom)
{
	if (Player_Color_Is_Custom(custom)) {
		return(Custom_Color_Scheme_Index(custom));
	}
	return(Color_Index_To_Scheme(color));
}


/// <summary>
/// The name shown for a player: its own, or "Player N" in a quick match, the same on every machine.
/// </summary>
/// <param name="house">The player's house, by its position in the heap.</param>
std::string SessionClass::Shown_Name(int house, char const * name) const
{
	if (!QuickMatch) {
		return(name != NULL ? name : "");
	}

	char shown[MPLAYER_NAME_MAX];
	std::snprintf(shown, sizeof(shown), Fetch_String(TXT_PLAYER_NUMBER), house + 1);
	return(shown);
}


std::string SessionClass::Shown_Name(HouseClass const * house) const
{
	if (Type != GAME_NORMAL && !QuickMatch && !house->IsHuman) {
		return(Shown_Computer_Name(house));
	}
	return(Shown_Name(house->HeapID, house->IniName));
}


// A computer player's own name, or its level when a room or a launch file gave it none.
static std::string Computer_Base_Name(HouseClass const * house)
{
	if (house->IniName == Fetch_String(TXT_COMPUTER)) {
		return(Computer_Difficulty_Name(Opposite_Difficulty(house->Difficulty)));
	}
	return(house->IniName.c_str());
}


/// <summary>
/// The name shown for a computer player of a match. Computers that share a name are numbered in house order, which is the same on
/// every machine: "Hard AI 1" and "Hard AI 2". Defeated ones keep their numbers.
/// </summary>
std::string SessionClass::Shown_Computer_Name(HouseClass const * house) const
{
	std::string const name = Computer_Base_Name(house);
	int number = 0;
	int sharing = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * const other = Houses[index];
		if (!other->IsHuman && !other->Class->IsMultiplayPassive && Computer_Base_Name(other) == name) {
			sharing++;
			if (index <= house->HeapID) {
				number++;
			}
		}
	}
	return(sharing > 1 && !house->Class->IsMultiplayPassive ? name + " " + std::to_string(number) : name);
}


/// <summary>
/// The name shown for a seat before the houses exist, matching its house's later name.
/// </summary>
std::string SessionClass::Shown_Seat_Name(NodeNameType const * node) const
{
	// Assign_Houses makes the human houses first, lowest color first, and no two share a color.
	int house = 0;
	for (int index = 0; index < Players.Count(); index++) {
		if (Players[index]->Player.Color < node->Player.Color) {
			house++;
		}
	}

	return(Shown_Name(house, node->Name));
}


/***************************************************************************
 * SessionClass::Compute_Unique_ID -- computes unique local ID number      *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/07/1995 BRR : Created.                                             *
 *=========================================================================*/
unsigned int SessionClass::Compute_Unique_ID(void)
{
//	time_t tm;
	unsigned int id;
//	struct diskfree_t dtable;
	char *path;
	unsigned i;

	//------------------------------------------------------------------------
	// Start with the seconds since Jan 1, 1970 (system local time)
	//------------------------------------------------------------------------
//	time(&tm);
//	id = (unsigned long)tm;
	id = timeGetTime();

	//------------------------------------------------------------------------
	// Now add in the free space on the hard drive
	//------------------------------------------------------------------------
	unsigned int space_available = Disk_Space_Available();
	Add_CRC(&id, space_available);

	//------------------------------------------------------------------------
	// Add in every byte in the user's path environment variable
	//------------------------------------------------------------------------
	path = getenv("PATH");
	if (path) {
		for (i = 0; i < strlen(path); i++) {
			Add_CRC(&id, (unsigned int)path[i]);
		}
	}

	return(id);
}	// end of Compute_Unique_ID


/// <summary>
/// Constructs a mission from an entry in the mission list.
/// The description, player limits and disc list come out of the section named, while the
/// digest is fetched from the tail of the map file so that the other players' copies can be
/// checked against it. A map that cannot be located is still listed, merely without a
/// digest to its name.
/// </summary>
/// <param name="ini">The INI database that holds the mission list.</param>
/// <param name="name">Name of the section that describes this mission.</param>
MultiMission::MultiMission(INIClass const & ini, char const * name)
{
	char buffer[128];
	char *token;

	assert(name != NULL);

	ScenarioDescription[0] = '\0';
	Digest[0] = '\0';
	Set_Digest(NULL);
	IsOfficial = true;
	IsPlaceholder = false;
	MinPlayers = 2;
	MaxPlayers = 4;

	if (name != NULL) {

		strcpy(Filename, name);
		strcat(Filename, ".MAP");

		// DescriptionText is shown as written. Description names a string table label, and a value
		// no label matches is shown as written.
		char description[128];
		if (ini.Is_Present(name, "DescriptionText")) {
			ini.Get_String(name, "DescriptionText", "", description, sizeof(description));
			UTF8::Copy(ScenarioDescription, sizeof(ScenarioDescription), description);
		} else {
			ini.Get_String(name, "Description", "", description, sizeof(description));
			std::string const text = StringTable.Find_UTF8(description);
			UTF8::Copy(ScenarioDescription, sizeof(ScenarioDescription), text.empty() ? description : text.c_str());

			// A label is one word, a prefix and a name around a colon, as in NAME:DUMMY.
			if (text.empty() && description[0] != '\0') {
				char const * colon = strchr(description, ':');
				IsPlaceholder = colon != NULL && colon != description && colon[1] != '\0' && strpbrk(description, " \t") == NULL;
			}
		}

		MinPlayers = ini.Get_Int(name, "MinPlayers", MinPlayers);
		MaxPlayers = ini.Get_Int(name, "MaxPlayers", MaxPlayers);
		ini.Get_String(name, "GameMode", "", buffer, sizeof(buffer));
		GameModes = buffer;

		CCFileClass file(Filename);

		if (!file.Is_Available()) {
			DebugString("Unable to locate scenario %s - No digest info will be loaded\n", Filename);
		}else{
			if (!file.Open()) {
				return;
			}
			char digestbuf[128];

			file.Seek(-((int)sizeof(digestbuf) - 28), SEEK_END);
			memset(digestbuf, 0, sizeof(digestbuf));
			file.Read(digestbuf, sizeof(digestbuf) - 28);
			file.Close();

			char *digest = strstr(digestbuf, "[Digest]");

			if (digest != NULL) {
				CCINIClass mapini;
				BufferStraw straw(digestbuf, sizeof(digestbuf) - 28);
				mapini.Load(straw, false, false);
				mapini.Get_String("Digest", "1", NULL, digestbuf, sizeof(digestbuf));
				Set_Digest(digestbuf);
			}
		}
	}
}


/// <summary>
/// Constructs a mission from a map file found on disk.
/// The map itself is consulted for a better description and for the player limits.
/// </summary>
/// <param name="filename">The map file this mission is played from.</param>
/// <param name="description">The description to show in the scenario list.</param>
/// <param name="digest">The digest the other players' copies are checked against.</param>
/// <param name="official">Is this one of the missions that shipped with the game?</param>
/// <param name="read_file">Should the map be read for its own description? A caller that has the description passes false.</param>
MultiMission::MultiMission(char const * filename, char const * description, char const * digest, bool official, bool read_file)
{
	Set_Filename(filename);
	Set_Description(description);
	Set_Digest(digest);
	Set_Official(official);
	IsPlaceholder = false;
	MinPlayers = 2;
	MaxPlayers = 4;

	CCFileClass file(filename);

	if (read_file && file.Is_Available() == true) {
		char buffer[256];

		CCINIClass ccini;
		ccini.Load(file, false, false);
		ccini.Get_String( "Multiplay", "Description", "", buffer, sizeof(buffer));

		if (strlen(buffer) != 0) {
			Set_Description(buffer);
		}

		MinPlayers = ccini.Get_Int("Multiplay", "MinPlayers", MinPlayers);
		MaxPlayers = ccini.Get_Int("Multiplay", "MaxPlayers", MaxPlayers);
	}
}


bool MultiMission::Lists_Mode(char const * mode) const
{
	for (std::string const & listed : Split_List(GameModes, ',', TRIM_SPACE_TAB, true)) {
		if (stricmp(listed.c_str(), mode) == 0) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Sets the description of this mission.
/// This is the text the player is shown in the scenario list, so a mission that arrives
/// without one is given a placeholder rather than an empty line.
/// </summary>
/// <param name="description">The description to record, or NULL if the mission has none.</param>
void MultiMission::Set_Description(char const * description)
{
	if (description != NULL) {
		UTF8::Copy(ScenarioDescription, sizeof(ScenarioDescription), description);
	} else {
		strcpy(ScenarioDescription, "No Description");
	}
}


/// <summary>
/// Sets the map filename for this mission.
/// </summary>
/// <param name="filename">The filename to record, or NULL if the mission has none.</param>
void MultiMission::Set_Filename(char const * filename)
{
	if (filename != NULL) {
		strncpy(Filename, filename, ARRAY_SIZE(Filename));
		Filename[ARRAY_SIZE(Filename) - 1] = '\0';
	} else {
		strcpy(Filename, "No File Name");
	}
}


/// <summary>
/// Sets the digest for this mission.
/// The digest is what the other players' copies of the map are checked against, so a
/// mission that arrives without one is given a placeholder rather than a blank.
/// </summary>
/// <param name="digest">The digest to record, or NULL if the mission has none.</param>
void MultiMission::Set_Digest(char const * digest)
{
	if (digest != NULL) {
		strncpy(Digest, digest, ARRAY_SIZE(Digest));
		Digest[ARRAY_SIZE(Digest) - 1] = '\0';
	} else {
		strcpy(Digest, NO_DIGEST);
	}
}


/// <summary>
/// Sets whether this is an official mission.
/// </summary>
/// <param name="official">Is this one of the missions that shipped with the game?</param>
void MultiMission::Set_Official(bool official)
{
	IsOfficial = official;
}


/// <summary>
/// Appends the mission's player limits to its description, as " (2-4)", or as " (2)" when
/// both limits are the same. Whatever does not fit the description is cut.
/// </summary>
void MultiMission::Add_Player_Count(void)
{
	char text[DESCRIP_MAX + 16];
	if (MinPlayers == MaxPlayers) {
		snprintf(text, sizeof(text), "%s (%d)", ScenarioDescription, MinPlayers);
	} else {
		snprintf(text, sizeof(text), "%s (%d-%d)", ScenarioDescription, MinPlayers, MaxPlayers);
	}
	Set_Description(text);
}


/// <summary>
/// Updates the scenario loading progress and reports it to the other players.
/// The local gauge only ever moves forward, and a random map is allowed half of it since
/// generating the map is only half of the job. In a multiplayer game the new figure is sent
/// out so the other machines can see how far behind we are.
/// </summary>
/// <param name="percent">How much of the load has been completed, as a percentage.</param>
void SessionClass::Update_Progress(int percent)
{
	if (Debug_Map) return;

	int new_percent = percent;
	if (Scen->IsRandom) {
		new_percent = new_percent / 2;
	}

	if (Progress.Get_Current_Progress(0) * 100.0 < new_percent) {
		Progress.Set_Progress_Percent(0, new_percent);
	}

	if ( Players.Count() == 1 ) return;

	// Nobody else loads the match of a replay, so every bar shows this machine's progress.
	if (Replay_Is_Playing()) {
		for (int index = 1; index < Players.Count(); index++) {
			Progress.Set_Progress_Percent(index, 100.0 * Progress.Get_Current_Progress(0));
		}
		Call_Back();
		return;
	}

	CDTimerClass<SystemTimerClass> timer = 4 * TIMER_SECOND;

	switch (Type) {
		case GAME_IPX:
		case GAME_INTERNET: {
				GlobalPacketType prog_packet;
				memset((void *)&prog_packet, 0, sizeof(prog_packet));

				prog_packet.Command = NET_PROGRESS_REPORT;
				// A receiver refuses a report outside the range, which a bar past full would send.
				prog_packet.Progress.Percent = std::clamp(int(100.0 * Progress.Get_Current_Progress(0)), 0, 100);

				if (prog_packet.Progress.Percent < 99.95) {
					Ipx.Send_Global_Message(&prog_packet, sizeof(prog_packet), 0, NULL);
				}else{
					for (int p=1 ; p<Session.Players.Count() ; p++) {
						Ipx.Send_Global_Message(&prog_packet, sizeof(prog_packet), 1, &Session.Players[p]->Address);
					}
				}

				Call_Back();

				while (Ipx.Global_Num_Send() > 5 && timer > 0) {
					Sleep(20);
					Windows_Message_Handler();
					Call_Back();
				}
			}
			break;

		default:
			break;
	}

	Call_Back();
}


/// <summary>
/// Sets up the fixed alliances for a clan game.
/// Westwood Online hands down the two squad rosters, and this routine allies the players
/// within each squad and then fixes the alliances so that nobody can change sides for the
/// rest of the match. An ordinary game is left to sort out its own alliances.
/// </summary>
void SessionClass::Init_Fixed_Alliances(void)
{
	HouseClass *hptr;
	int i;
	int j;

	SquadAlliances = false;

	if (Type != GAME_INTERNET) {
		return;
	}

	Scen->Special.IsAllianceFixed = false;

	char * names1 = WestwoodOnline_Clan1_Players;
	char * names2 = WestwoodOnline_Clan2_Players;

	DebugString("Squad 1 = %s\n", names1);
	DebugString("Squad 2 = %s\n", names2);

	if (strlen(names1) == 0 || strlen(names2) == 0) {
		return;
	}

	DynamicVectorClass<HouseClass *> squad1;
	DynamicVectorClass<HouseClass *> squad2;

	char * buffer = new char [std::max(strlen(names1), strlen(names2)) + 32];

	strcpy(buffer, names1);
	char * token = strtok(buffer, ",");

	while (token != NULL && *token != '\0') {
		for (i = 0; i < Houses.Count(); i++) {
			hptr = Houses[i];
			if (hptr->IsHuman && (_stricmp(hptr->IniName, token) == 0)) {
				squad1.Add(hptr);
			}
		}
		token = strtok(NULL, ",");
	}

	strcpy(buffer, names2);
	token = strtok(buffer, ",");

	while (token != NULL && *token != '\0') {
		for (i = 0; i < Houses.Count(); i++) {
			hptr = Houses[i];
			if (hptr->IsHuman && (_stricmp(hptr->IniName, token) == 0)) {
				squad2.Add(hptr);
			}
		}
		token = strtok(NULL, ",");
	}

	if (squad1.Count() > 1) {
		for (i = 0; i<squad1.Count(); i++) {
			for (j = 0; j < squad1.Count(); j++) {
				if (squad1[i]->HeapID != squad1[j]->HeapID) {
					squad1[i]->Make_Ally(squad1[j]);
				}
			}
		}
	}

	if (squad2.Count() > 1) {
		for (i = 0; i<squad2.Count(); i++) {
			for (j = 0; j < squad2.Count(); j++) {
				if (squad2[i]->HeapID != squad2[j]->HeapID) {
					squad2[i]->Make_Ally(squad2[j]);
				}
			}
		}
	}

	delete [] buffer;

	SquadAlliances = true;
	Scen->Special.IsAllianceFixed = true;
}


/// <summary>
/// Clears the computer seats, the multiplayer mode and the options that the stock lobbies neither offer nor send, so
/// that a match does not take them from the last one this program played. Call it before the menus or a launch file set
/// up a match. The options a lobby shows are kept.
/// </summary>
void SessionClass::Forget_Last_Match(void)
{
	Clear_Vector(&Computers);
	Options.Reset_Unoffered();
	if (OwnSwitches.has_value()) {
		Options.AlliesAllowed = OwnSwitches->AlliesAllowed;
		Options.Bases = OwnSwitches->Bases;
		OwnSwitches.reset();
	}
	MPMode_Clear_Current();
}


void SessionClass::Keep_Own_Switches(void)
{
	if (!OwnSwitches.has_value()) {
		OwnSwitches = OwnSwitchesType{Options.AlliesAllowed != 0, Options.Bases != 0};
	}
}


void SessionClass::Set_Mission_Options(void)
{
	Options.SWAllowed = true;
	Options.BuildOffAlly = Rule->IsMPBuildOffAlly;
	Options.Bases = Rule->IsMPBasesOn;
	::Options.Give_Back_Game_Speed();
}


void GameOptionsType::Reset_Unoffered(void)
{
	CoachMode = false;
	AITakeover = true;
	AutoDeployMCV = false;
	AttackNeutralUnits = false;
	ScrapMetal = false;
	ParallelPaths = false;
	LobbyChoice.clear();
}


/// <summary>
/// Saves the game options to a save game.
/// </summary>
/// <returns>bool; Were the options written successfully?</returns>
bool GameOptionsType::Save(SaveStreamClass & stream)
{

	Serialize(stream);
	return(!stream.Was_Error());
}


/// <summary>
/// Loads the game options from a save game.
/// The scenario index is invalidated on the way in, since the saved game brings its own
/// scenario with it.
/// </summary>
/// <returns>bool; Were the options read back successfully?</returns>
bool GameOptionsType::Load(SaveStreamClass & stream)
{

	stream.Set_Context("GameOptionsType");
	Serialize(stream);
	ScenarioIndex = -1;
	return(!stream.Was_Error());
}


/// <summary>
/// Lists the members the game options carry.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void GameOptionsType::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(ScenarioIndex);
	stream.Serialize(Bases);
	stream.Serialize(Credits);
	stream.Serialize(BridgeDestruction);
	stream.Serialize(Goodies);
	stream.Serialize(ShortGame);
	stream.Serialize(GameSpeed);
	stream.Serialize(CrapEngineers);
	stream.Serialize(Ghosts);
	stream.Serialize(UnitCount);
	stream.Serialize(AIPlayers);
	stream.Serialize(AIDifficulty);
	stream.Serialize(AlliesAllowed);
	stream.Serialize(HarvTruce);
	stream.Serialize(CTF);
	stream.Serialize(FogOfWar);
	stream.Serialize(MCVRedeploy);
	stream.Serialize(CoachMode);
	stream.Serialize(AITakeover);
	stream.Serialize(BuildOffAlly);
	stream.Serialize(AutoDeployMCV);
	stream.Serialize(AttackNeutralUnits);
	stream.Serialize(ScrapMetal);
	stream.Serialize(ParallelPaths);
	stream.Serialize(SWAllowed);
	stream.Serialize(ScenarioDescription);
	stream.Serialize(LobbyChoice);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(ComputerAI.All);
		ComputerAI.All = Computer_AI_From_Number(static_cast<int>(ComputerAI.All));
		stream.Serialize(ComputerAI.Seats);
		stream.Serialize(ComputerAI.Styles);
	} else {
		ComputerAI = ComputerAIChoiceType();
	}
}

/************************** end of session.cpp *****************************/
