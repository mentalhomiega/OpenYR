/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "always.h"

#include "collectedsave.h"
#include "replay.h"

#include "replayfile.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "autotest.h"
#include "beacon.h"
#include "ccfile.h"
#include "conquer.h"
#include "data.h"
#include "crc.h"
#include "dbgprint.h"
#include "event.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "init.h"
#include "language/language.h"
#include "mapgen.h"
#include "matchtime.h"
#include "mixfile.h"
#include "modsync.h"
#include "mods.h"
#include "monotonic.h"
#include "mouse.h"
#include "msgbox.h"
#include "netsemantic.h"
#include "nettiming.h"
#include "opents_build.h"
#include "planning.h"
#include "playerdisplay.h"
#include "replaylist.h"
#include "replaysnaps.h"
#include "rules.h"
#include "saveload.h"
#include "scenario.h"
#include "session.h"
#include "spawner.h"
#include "statehash.h"
#include "strutil.h"
#include "tactical.h"
#include "techno.h"
#include "tracker.h"
#include "watchlive.h"
#include "watchstats.h"
#include "watchtable.h"
#include "watchview.h"

#include <algorithm>
#include <any>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>


namespace {

bool RecordingEnabled = false;
std::string RecordingName;

// What the launch reader handed over for the game about to start.
std::string LaunchText;
std::optional<ReplayFile::MatchType> LaunchMatch;

ReplayFile::WriterClass Writer;
bool IsRecording = false;
std::uint32_t HashInterval = ReplayFile::DEFAULT_HASH_INTERVAL;
ReplayFile::HashType LastHash;
bool AtExitRegistered = false;

// The file being recorded or recorded last, and whether its name is one the recording made up.
std::string RecordingPath;
bool IsNamedByRecorder = false;

// Whether a frame of this recording has ended, and the network timing the file has so far.
bool HasFrame = false;
ReplayFile::TimingType LastTiming;

ReplayFile::ResultType MatchResult = ReplayFile::ResultType::UNKNOWN;

bool IsRequested = false;
bool IsPlaying = false;
bool IsPaused = false;
bool IsFast = false;
std::string PlaybackFault;
ReplayFile::ReplayType Playback;
unsigned int OrdersIgnored = 0;
bool VerdictGiven = false;

// How far the playback has come in the recording. A snapshot holds a copy, so a frame that plays again is not counted twice.
struct PlaceType
{
	std::size_t NextEvent = 0;
	std::size_t NextHash = 0;
	std::size_t NextTiming = 0;
	std::set<int> DepartedShown;
	unsigned int HashesChecked = 0;
	unsigned int HashMismatches = 0;
	int FirstMismatchFrame = -1;
	unsigned int EventsRun = 0;
	unsigned int EventsSkipped = 0;
	int LastFrameRun = -1;
};

PlaceType Place;

// A match in progress that arrives from its host while it is watched. LivePort is set until the host was asked.
std::string LiveHost;
std::uint16_t LivePort = 0;

// The name the spectator goes by, or empty for the player's own.
std::string LiveName;
bool IsLive = false;
WatchLiveState LiveState = WatchLiveState::OPEN;
int DecidedFrame = -1;
bool IsStarved = false;
bool IsCatchingUp = false;

// The match time of each frame, with the changes of the frame rate that are known so far.
MatchTimeClass MatchTime;
std::size_t NextTimedEvent = 0;
std::size_t NextTimedTiming = 0;

// The frame the watcher skips to and the one the skip began on, or -1. The pause it interrupts stays in IsPaused.
int SkipTarget = -1;
int SkipBegin = -1;
std::int64_t SkipClock = 0;

// What goes with a saved state of the match: the values of the playback and of the match that a saved game does not hold.
struct BesideType
{
	PlaceType Place;
	SimStateHash Hash = {};
	int FrameSendRate = 0;
	int MaxAhead = 0;
	int DesiredFrameRate = 0;
	int GameSpeed = 0;
	std::any Counts;
	std::vector<BeaconClass> Beacons;
};

// Where the watcher of a recording can go back to. The match can also start again, from Start and the options it had.
ReplaySnapshotsClass<BesideType> Snapshots;

// The state that is being collected during the rest of a frame, and how that goes.
struct PendingSnapshotType
{
	CollectedSave Save;
	BesideType Beside;
	int Slices = 0;
	std::int64_t Longest = 0;
	std::int64_t Total = 0;
};
std::optional<PendingSnapshotType> PendingSnapshot;

// The time of a slice, in nanoseconds. A part that has begun is always finished, so a slice ends a little later.
constexpr std::int64_t SNAPSHOT_SLICE = 3000000;

// How long collecting the last one took, all slices together, and the most a frame lasts longer for the next one.
std::int64_t SnapshotTime = 0;
constexpr std::int64_t SNAPSHOT_FRAME_EXTRA = 100000000;

BesideType Start;
GameOptionsType StartOptions;

// A jump waits for the next pass of the main loop, where no frame is under way.
bool IsJumpWaiting = false;
bool IsRestartWanted = false;

// The last frame that has run, the first recorded hash that differs in a run from the start, and whether this run began from a snapshot.
int FurthestFrame = 0;
std::size_t FirstTrueMismatch = SIZE_MAX;
bool IsFromSnapshot = false;

// A snapshot ahead of the frame played is used only when it saves at least this many frames; fewer run faster than a load.
constexpr int FRAMES_WORTH_A_LOAD = 900;

std::vector<ReplayMarkType> Marks;

// How many times a scripted run goes on after the end of the recording.
int EndsToPass = 0;

// A spectator with nothing left to show waits for this many seconds of the match, and one further behind than the
// host's delay by CATCH_UP_SECONDS runs without the frame limit until CAUGHT_UP_SECONDS are left.
constexpr int REFILL_SECONDS = 2;
constexpr int CATCH_UP_SECONDS = 10;
constexpr int CAUGHT_UP_SECONDS = 4;

// Mismatches beyond this many are counted and not described, and so are events that cannot be restored.
constexpr unsigned int MISMATCHES_LOGGED = 3;

// Whether the match that is recorded has stayed in step with the other machines.
bool IsInSync = true;


/// <summary>
/// Whether an event is part of a recorded match. The others steer the network or a menu of one machine: the timing they
/// bring about is recorded as it takes effect, and the rest changes nothing in the match.
/// </summary>
bool Is_Match_Event(unsigned char type)
{
	switch (type) {
		case EventClass::EMPTY:
		case EventClass::OPTIONS:
		case EventClass::FRAMESYNC:
		case EventClass::MESSAGE:
		case EventClass::RESPONSE_TIME:
		case EventClass::FRAMEINFO:
		case EventClass::SAVEGAME:
		case EventClass::ADDPLAYER:
		case EventClass::TIMING:
		case EventClass::PROCESS_TIME:
		case EventClass::PAGEUSER:
		case EventClass::LATENCYFUDGE:
		case EventClass::NETWORK_REPORT:
			return(false);

		default:
			return(type < EventClass::LAST_EVENT);
	}
}


/// <summary>
/// Names the file of a new recording: the map and the local time, unless a name was asked for.
/// </summary>
std::string Recording_Path(void)
{
	if (!RecordingName.empty()) {
		return(RecordingName.find_first_of("\\/") != std::string::npos ? RecordingName : Replay_Name(RecordingName.c_str()));
	}

	std::string map = Scen->ScenarioName;
	std::string::size_type const dot = Extension_Start(map);
	if (dot != std::string::npos) {
		map.erase(dot);
	}

	SYSTEMTIME now;
	GetLocalTime(&now);
	char stamp[32];
	std::snprintf(stamp, sizeof(stamp), "-%04u%02u%02u-%02u%02u%02u.rep", now.wYear, now.wMonth, now.wDay,
		now.wHour, now.wMinute, now.wSecond);

	return(Replay_Name((map + stamp).c_str()));
}


/// <summary>The bytes of the scenario file of that name: from the replay in play when it holds them, else as the game finds them.</summary>
std::vector<std::uint8_t> Map_Bytes(char const * name)
{
	if (std::vector<std::uint8_t> const * held = Replay_Map(name)) {
		return(*held);
	}
	std::vector<std::uint8_t> bytes;
	CCFileClass file(name);
	Read_File_Bytes(file, bytes);
	return(bytes);
}


/// <summary>Checksum of a scenario file's bytes, or 0 when there are none.</summary>
std::uint32_t Map_Checksum(std::vector<std::uint8_t> const & bytes)
{
	if (bytes.empty()) {
		return(0);
	}
	CRCEngine crc;
	crc(bytes.data(), static_cast<int>(bytes.size()));
	return(static_cast<std::uint32_t>(crc()));
}


/// <summary>
/// Whether everybody with the same game and mods has the scenario file: it lies in one of their archives or in a mod's
/// folder. A map pack a player added does not count.
/// </summary>
bool Map_Comes_With_Game(char const * name)
{
	CCFileClass file(name);
	std::string const path = file.File_Name();

	MixFileClass * archive = NULL;
	if (MixFileClass::Offset(path.c_str(), NULL, &archive)) {
		return(archive != NULL && !Ends_With_No_Case(archive->Filename, ".YRO"));
	}
	for (ModClass const & mod : Active_Mods()) {
		if (Starts_With_No_Case(path, mod.Folder)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>Describes the build and data running now, in the terms a replay header uses.</summary>
ReplayFile::HeaderType Current_Identity(void)
{
	ReplayFile::HeaderType header;
	header.Version = OPENTS_VERSION_PACKED;
	header.Commit = OPENTS_COMMIT;
	header.Modified = OPENTS_COMMIT_DIRTY != 0;
	header.Architecture = OPENTS_ARCH;
	header.Map = Scen->ScenarioName;
	header.MapCrc = Map_Checksum(Map_Bytes(Scen->ScenarioName));
	header.RulesCrc = static_cast<std::uint32_t>(RulesClass::Get_Rule_Unique_ID());
	header.ArtCrc = static_cast<std::uint32_t>(RulesClass::Get_Art_Unique_ID());
	header.AiCrc = static_cast<std::uint32_t>(RulesClass::Get_AI_Unique_ID());
	header.Mods = ModSync::Encode(ModSync::Describe_Active());
	header.Seed = static_cast<std::uint32_t>(Seed);
	header.GameSpeed = Options.GameSpeed;
	header.LocalHouse = PlayerPtr != NULL ? PlayerPtr->HeapID : -1;
	return(header);
}


/// <summary>
/// Adds the map's title, the time, the seats as the match started with them, and the map itself when others may not have it.
/// </summary>
void Describe_Match(ReplayFile::HeaderType & header)
{
	header.MapTitle = Session.Options.ScenarioDescription;
	header.Recorded = static_cast<std::uint32_t>(std::time(nullptr));

	std::vector<NodeNameType const *> nodes;
	for (int index = 0; index < Session.Players.Count(); index++) {
		nodes.push_back(Session.Players[index]);
	}
	for (int index = 0; index < Session.Computers.Count(); index++) {
		nodes.push_back(Session.Computers[index]);
	}

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & house = *Houses[index];
		if (house.Class->IsMultiplayPassive) {
			continue;
		}
		ReplayFile::PlayerType player;
		player.Name = house.IniName.c_str();
		player.IsComputer = !house.IsHuman;
		player.IsSpectator = house.IsObserver;
		player.House = house.HeapID;
		player.Country = house.Class->House;
		for (NodeNameType const * node : nodes) {
			if (node->Player.ID == house.HeapID) {
				player.Color = node->Player.Color;
			}
		}
		for (int other = 0; other < Houses.Count() && other < 32; other++) {
			if (other != index && house.Is_Ally(Houses[other])) {
				player.Allies |= 1u << other;
			}
		}
		header.Players.push_back(player);
	}

	if (!Map_Comes_With_Game(Scen->ScenarioName)) {
		header.MapBytes = Map_Bytes(Scen->ScenarioName);
	}
}


bool Is_Network_Match(ReplayFile::MatchType match)
{
	return(match != ReplayFile::MatchType::SKIRMISH);
}


/// <summary>
/// Records the network timing when it is not the one the file has: a house's grace period reads the look-ahead, and
/// playback runs at the match's frame rate.
/// </summary>
void Note_Timing(void)
{
	if (Session.Type != GAME_IPX && Session.Type != GAME_INTERNET) {
		return;
	}
	ReplayFile::TimingType timing;
	timing.Frame = static_cast<std::uint32_t>(Frame);
	timing.FrameSendRate = static_cast<std::uint32_t>(Session.FrameSendRate);
	timing.MaxAhead = static_cast<std::uint32_t>(Session.MaxAhead);
	timing.FrameRate = static_cast<std::uint32_t>(Session.DesiredFrameRate);
	if (timing.FrameSendRate != LastTiming.FrameSendRate || timing.MaxAhead != LastTiming.MaxAhead
		|| timing.FrameRate != LastTiming.FrameRate) {
		Writer.Add_Timing(timing);
		LastTiming = timing;
	}
}


/// <summary>
/// Tells the player why a replay cannot be played. An unattended run has nobody to press OK, so
/// its log line is the report, and it ends with a failure code.
/// </summary>
bool Refuse(std::string const & fault)
{
	DebugString("REPLAY refused: %s\n", fault.c_str());
	if (AutoTest_Active() && !Spawner_Is_Menu_Replay()) {
		std::exit(2);
	}
	WWMessageBox().Process(fault.c_str(), TXT_OK);
	return(false);
}


void Hash_Now(ReplayFile::HashType & hash)
{
	SimStateHash const current = Compute_Sim_State_Hash();
	hash.Frame = static_cast<std::uint32_t>(Frame);
	hash.State = current.State;
	hash.Targets = current.Targets;
}


/// <param name="index">The hash's place in the recording. The closing one comes after the others.</param>
void Compare_Hash(ReplayFile::HashType const & expected, ReplayFile::HashType const & actual, std::size_t index)
{
	Place.HashesChecked++;
	if (expected.State == actual.State && expected.Targets == actual.Targets) {
		return;
	}

	// The snapshot this run began from may have gone another way than the match. Only a run from the start can tell.
	if (!IsFromSnapshot) {
		FirstTrueMismatch = std::min(FirstTrueMismatch, index);
	} else if (index < FirstTrueMismatch) {
		IsRestartWanted = true;
	}

	Place.HashMismatches++;
	if (Place.FirstMismatchFrame < 0) {
		Place.FirstMismatchFrame = static_cast<int>(expected.Frame);
	}
	if (Place.HashMismatches <= MISMATCHES_LOGGED) {
		DebugString("REPLAY mismatch frame %u: state %08X expected %08X, targets %08X expected %08X\n",
			expected.Frame, actual.State, expected.State, actual.Targets, expected.Targets);
	}
}


void Finish_Recording(void)
{
	if (!IsRecording) {
		return;
	}
	IsRecording = false;

	// A match that ended before its first frame leaves nothing to watch.
	if (!HasFrame) {
		std::error_code error;
		Writer.Close();
		Watch_Live_Finish(IsInSync, false);
		std::filesystem::remove(std::filesystem::path(RecordingPath), error);
		RecordingPath.clear();
		return;
	}

	Writer.Finish(LastHash, MatchResult);
	Watch_Live_Finish(IsInSync, MatchResult != ReplayFile::ResultType::UNKNOWN);
	if (RecordingPath.empty()) {
		return;
	}
	std::error_code error;
	DebugString("REPLAY recorded to frame %u, %s, %u bytes\n", LastHash.Frame,
		MatchResult == ReplayFile::ResultType::WON ? "won" : MatchResult == ReplayFile::ResultType::LOST ? "lost" : "no result",
		static_cast<unsigned int>(std::filesystem::file_size(std::filesystem::path(RecordingPath), error)));

	if (IsNamedByRecorder) {
		for (std::string const & name : ReplayList::Prune(Replay_Name(""))) {
			DebugString("REPLAY deleted %s to make room\n", name.c_str());
		}
	}
}


/// <summary>
/// Whether the match goes on from the last frame recorded. A loaded save moves it to another frame, and the recording ends
/// before that.
/// </summary>
bool Recording_Goes_On(void)
{
	if (!IsRecording) {
		return(false);
	}
	std::uint32_t const frame = static_cast<std::uint32_t>(Frame);
	if (HasFrame && frame != LastHash.Frame && frame != LastHash.Frame + 1) {
		DebugString("REPLAY recording ends: the match went from frame %u to %u\n", LastHash.Frame, frame);
		Finish_Recording();
		return(false);
	}
	return(true);
}


/// <summary>The last frame of the replay in play, as far as it is known.</summary>
int Playback_End(void)
{
	if (IsLive) {
		return(ReplayFile::Live_End(Playback));
	}
	return(static_cast<int>(Playback.IsComplete ? Playback.End.Frame : Playback.LastFrame));
}


/// <summary>
/// The last frame a skip may stop on: the one after the end of the recording, so that the last frame runs too. A match that is
/// still arriving keeps as much in hand as a spectator who caught up with it has.
/// </summary>
int Skip_Limit(void)
{
	int const reserve = IsLive && LiveState == WatchLiveState::OPEN && DecidedFrame < 0 ? CAUGHT_UP_SECONDS * std::clamp(Session.DesiredFrameRate, 1, 60) : 0;
	return(Playback_End() + 1 - reserve);
}


void End_Skip(char const * how)
{
	if (SkipTarget < 0) {
		return;
	}
	DebugString("REPLAY skip %s at frame %d of %d, %d frames in %.2f seconds, now %s\n", how, Frame, SkipTarget, Frame - SkipBegin,
		(Monotonic_Nanoseconds() - SkipClock) / 1e9, IsPaused ? "paused" : "playing");
	SkipTarget = -1;
	SkipBegin = -1;
	IsJumpWaiting = false;
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}


// Only a recording is there from its start; a match watched live keeps no snapshots.
bool Can_Go_Back(void)
{
	return(IsPlaying && GameActive && !IsLive);
}


/// <summary>Skips to that frame, or as far as the recording goes. A frame that has passed is reached from a snapshot before it.</summary>
/// <returns>Why it cannot, or an empty string.</returns>
std::string Skip_To_Frame(int frame)
{
	int const target = std::min(std::max(frame, 0), Skip_Limit());
	if (target == Frame || (target < Frame && !Can_Go_Back())) {
		return(Frame == 0 && target == 0 ? "This is the start of the match." : frame < Frame ? "That time has passed." : "Nothing more of the match is here yet.");
	}
	auto const * const snapshot = Snapshots.Newest_At(target);
	IsJumpWaiting = target < Frame || (snapshot != nullptr && snapshot->Frame - Frame >= FRAMES_WORTH_A_LOAD);
	if (SkipTarget < 0 || IsJumpWaiting) {
		SkipBegin = Frame;
		SkipClock = Monotonic_Nanoseconds();
	}
	SkipTarget = target;
	DebugString("REPLAY skip from frame %d to %d, %s to %s\n", Frame, SkipTarget, Watch_Clock_Text(Replay_Match_Seconds()).c_str(),
		Watch_Clock_Text(static_cast<int>(MatchTime.Seconds_At(SkipTarget))).c_str());
	return(std::string());
}


/// <summary>
/// Logs the outcome of a playback once. A playback that stopped before the last recorded frame,
/// or one that never reached a hash, does not count as a match.
/// </summary>
void Give_Verdict(void)
{
	if (!IsPlaying || VerdictGiven) {
		return;
	}
	VerdictGiven = true;

	bool const reached_end = Place.LastFrameRun >= Playback_End();
	bool const matched = Place.HashMismatches == 0 && Place.HashesChecked > 0 && reached_end;
	DebugString("REPLAY result: %s frames %d events %u hashes %u mismatches %u first mismatch frame %d ignored orders %u%s\n",
		matched ? "MATCH" : "MISMATCH", Place.LastFrameRun, Place.EventsRun, Place.HashesChecked, Place.HashMismatches, Place.FirstMismatchFrame, OrdersIgnored,
		reached_end ? "" : " (stopped before the recorded end)");
	if (Playback.OutOfSyncFrame != 0) {
		DebugString("REPLAY this recording's match was found out of sync at frame %u, houses %08X differed from house %d\n",
			Playback.OutOfSyncFrame, Playback.OutOfSyncHouses, Playback.Header.LocalHouse);
	}
}


/// <summary>Ends a playback that has nothing left to show. The view stays until the watcher leaves.</summary>
void End_Playback(void)
{
	End_Skip("ended with the recording");
	Give_Verdict();
	if (AutoTest_Active() && EndsToPass-- <= 0) {
		std::exit(Place.HashMismatches == 0 ? 0 : 1);
	}
	if (IsLive && LiveState != WatchLiveState::COMPLETE) {
		Post_Player_Message(LiveState == WatchLiveState::LOST ? "The connection to the host was lost."
			: LiveState == WatchLiveState::DAMAGED ? "The host sent something this game cannot read."
			: LiveState == WatchLiveState::REMOVED ? "The host removed you from this match."
			: "The host stopped sending the match.", TICKS_PER_SECOND * 10);
	}
	IsPaused = true;
}


void Register_At_Exit(void)
{
	if (!AtExitRegistered) {
		AtExitRegistered = true;
		std::atexit(Replay_Finish);
	}
}


void Start_Playback(void)
{
	IsPlaying = true;
	IsPaused = false;
	IsFast = false;
	Place = PlaceType();
	OrdersIgnored = 0;
	VerdictGiven = false;
	SkipTarget = -1;
	SkipBegin = -1;
	IsJumpWaiting = false;
	IsRestartWanted = false;
	Snapshots.Begin(Playback_End());
	FurthestFrame = 0;
	FirstTrueMismatch = SIZE_MAX;
	IsFromSnapshot = false;
	Register_At_Exit();
}


/// <summary>Copies the part of an event that a replay keeps.</summary>
bool Capture_Event(EventClass const & event, ReplayFile::EventType & out)
{
	if (event.Type >= EventClass::LAST_EVENT) {
		return(false);
	}

	if (event.Type == EventClass::BEACON_TEXT) {
		char const * text = static_cast<char const *>(event.Data.Variable.Pointer);
		if (text == NULL || event.Data.Variable.Size > ReplayFile::FIELD_LIMIT) {
			return(false);
		}
		out.Data.assign(text, text + event.Data.Variable.Size);
	} else if (EventClass::Has_Variable_Payload(event.Type)) {
		return(false);
	} else {
		unsigned char const * bytes = reinterpret_cast<unsigned char const *>(&event.Data);
		// tests/eventpayload repeats this length rule; keep the two in step.
		out.Data.assign(bytes, bytes + EventClass::Fixed_Length(event.Type));
	}

	out.Type = event.Type;
	out.EventFrame = event.Frame;
	out.House = event.ID;
	out.Frame = static_cast<std::uint32_t>(Frame);
	return(true);
}


/// <summary>Builds the event a recording kept. The executing copy owns a text payload.</summary>
bool Restore_Event(ReplayFile::EventType const & saved, EventClass & event)
{
	if (!Is_Match_Event(saved.Type)) {
		return(false);
	}

	std::memset(&event, 0, sizeof(event));
	event.Type = saved.Type;
	event.Frame = saved.EventFrame;
	event.ID = saved.House;
	event.IsExecuted = false;

	if (saved.Type == EventClass::BEACON_TEXT) {
		char * text = new char[saved.Data.size()];
		std::memcpy(text, saved.Data.data(), saved.Data.size());
		event.Data.Variable.Pointer = text;
		event.Data.Variable.Size = static_cast<unsigned int>(saved.Data.size());
		return(true);
	}

	if (EventClass::Has_Variable_Payload(saved.Type) || saved.Data.size() != EventClass::EventLength[saved.Type]
		|| saved.Data.size() > sizeof(event.Data)) {
		return(false);
	}
	std::memcpy(&event.Data, saved.Data.data(), saved.Data.size());
	return(true);
}


/// <summary>How long a frame lasts in nanoseconds at the game speed, or in a network match at the frame rate.</summary>
double Frame_Length(int game_speed, int frame_rate)
{
	NetTiming::FramePeriod period = Is_Network_Match(Playback.Header.Match) ? NetTiming::Frame_Period_For_Rate(std::clamp(frame_rate, 1, 60))
		: NetTiming::Solo_Frame_Period(game_speed, false, Options.ClassicGameSpeeds);
	// The fastest classic speed has no limit, and so no time of its own.
	if (period.Nanoseconds <= 0) {
		period = NetTiming::Frame_Period_For_Rate(NetTiming::Game_Speed_Frame_Rate(0));
	}
	return(static_cast<double>(period.Nanoseconds) / period.Frames);
}


void Start_Match_Time(void)
{
	NextTimedEvent = 0;
	NextTimedTiming = 0;
	MatchTime.Start(Frame_Length(Options.GameSpeed, Session.DesiredFrameRate));
}


/// <summary>Takes in the changes of the frame rate that the recording holds so far. Each holds from the next frame on.</summary>
void Extend_Match_Time(void)
{
	if (Is_Network_Match(Playback.Header.Match)) {
		for (; NextTimedTiming < Playback.Timings.size(); NextTimedTiming++) {
			ReplayFile::TimingType const & timing = Playback.Timings[NextTimedTiming];
			MatchTime.Change(static_cast<int>(timing.Frame) + 1, Frame_Length(0, static_cast<int>(timing.FrameRate)));
		}
		return;
	}
	for (; NextTimedEvent < Playback.Events.size(); NextTimedEvent++) {
		ReplayFile::EventType const & saved = Playback.Events[NextTimedEvent];
		EventClass event;
		if (saved.Type == EventClass::GAMESPEED && Restore_Event(saved, event) && NetSemantic::Game_Speed_Is_Valid(event.Data.General.Value)) {
			MatchTime.Change(static_cast<int>(saved.Frame) + 1, Frame_Length(event.Data.General.Value, 0));
		}
	}
}


/// <summary>
/// Puts the recorded network timing in force that was recorded before the next event, up to this frame.
/// </summary>
void Apply_Timings(void)
{
	while (Place.NextTiming < Playback.Timings.size() && Playback.Timings[Place.NextTiming].BeforeEvent <= Place.NextEvent
		&& Playback.Timings[Place.NextTiming].Frame <= static_cast<std::uint32_t>(Frame)) {
		ReplayFile::TimingType const & timing = Playback.Timings[Place.NextTiming++];
		Session.FrameSendRate = std::clamp<int>(static_cast<int>(timing.FrameSendRate), 1, 1000);
		Session.MaxAhead = std::clamp<int>(static_cast<int>(timing.MaxAhead), 1, 1000);
		Session.DesiredFrameRate = std::clamp<int>(static_cast<int>(timing.FrameRate), 1, 60);
	}
}


/// <summary>
/// Says that a player left the match, as the connection's end does in the match itself. Every player who stays reports it,
/// and one line is enough.
/// </summary>
void Show_Departure(EventClass const & event)
{
	int const index = event.Data.General.Value;
	if (event.Type != EventClass::REMOVEPLAYER || index < 0 || index >= Houses.Count() || Houses[index] == NULL
		|| !Houses[index]->IsHuman || !Place.DepartedShown.insert(index).second) {
		return;
	}
	char text[128];
	std::snprintf(text, sizeof(text), Fetch_String(TXT_LEFT_GAME), Session.Shown_Name(Houses[index]).c_str());
	Session.Messages.Add_Message(NULL, 0, text, House_Display_Scheme(Houses[index]),
		TextPrintType(TPF_6PT_GRAD | TPF_FULLSHADOW | TPF_USE_GRAD_PAL), static_cast<int>(Rule->MessageDelay * TICKS_PER_MINUTE));
	Map.Flag_To_Redraw();
}


/// <summary>
/// The moments the recording itself names: when a person left the match, and when the players' games were found to differ.
/// </summary>
void Collect_Marks(void)
{
	Marks.clear();
	std::set<int> gone;
	for (ReplayFile::EventType const & saved : Playback.Events) {
		EventClass event;
		if (saved.Type != EventClass::REMOVEPLAYER || !Restore_Event(saved, event) || !gone.insert(event.Data.General.Value).second) {
			continue;
		}
		for (ReplayFile::PlayerType const & player : Playback.Header.Players) {
			if (player.House == event.Data.General.Value && !player.IsComputer) {
				Marks.push_back({static_cast<int>(MatchTime.Seconds_At(static_cast<int>(saved.Frame))), player.Name + " left"});
			}
		}
	}
	if (Playback.OutOfSyncFrame != 0) {
		Marks.push_back({static_cast<int>(MatchTime.Seconds_At(static_cast<int>(Playback.OutOfSyncFrame))), "Out of sync"});
	}
}


BesideType Collect_Beside(void)
{
	BesideType beside;
	beside.Place = Place;
	beside.Hash = Compute_Sim_State_Hash();
	beside.FrameSendRate = Session.FrameSendRate;
	beside.MaxAhead = Session.MaxAhead;
	beside.DesiredFrameRate = Session.DesiredFrameRate;
	beside.GameSpeed = Options.GameSpeed;
	beside.Counts = Watch_Stats_Copy();
	beside.Beacons = Beacons.Copy();
	return(beside);
}


/// <returns>bool; Is the match now in the state the values were collected in?</returns>
bool Put_Back_Beside(BesideType const & beside)
{
	Place = beside.Place;
	Session.FrameSendRate = beside.FrameSendRate;
	Session.MaxAhead = beside.MaxAhead;
	Session.DesiredFrameRate = beside.DesiredFrameRate;
	Options.Play_Match_At(beside.GameSpeed);
	Watch_Stats_Put_Back(beside.Counts);
	Beacons.Put_Back(beside.Beacons);
	SimStateHash const hash = Compute_Sim_State_Hash();
	return(hash.State == beside.Hash.State && hash.Targets == beside.Hash.Targets);
}


bool Is_Snapshot_Due(void)
{
	return(Can_Go_Back() && SpecialDialog == SDLG_NONE && !IsRestartWanted && !IsJumpWaiting && !VerdictGiven && Frame <= Playback_End() && Snapshots.Is_Due(Frame));
}


// Collects parts of the pending snapshot until that time, but at least one.
void Collect_Snapshot(std::chrono::steady_clock::time_point until)
{
	std::int64_t const begin = Monotonic_Nanoseconds();
	Collect_Save_Until(PendingSnapshot->Save, until);
	std::int64_t const spent = Monotonic_Nanoseconds() - begin;
	PendingSnapshot->Slices++;
	PendingSnapshot->Longest = std::max(PendingSnapshot->Longest, spent);
	PendingSnapshot->Total += spent;
}


void Begin_Snapshot(void)
{
	std::int64_t const begin = Monotonic_Nanoseconds();
	PendingSnapshot.emplace();
	Begin_Save(PendingSnapshot->Save, "Replay");
	PendingSnapshot->Beside = Collect_Beside();
	PendingSnapshot->Slices = 1;
	PendingSnapshot->Total = PendingSnapshot->Longest = Monotonic_Nanoseconds() - begin;
}


// Collects what is left of the pending snapshot and keeps it.
void Finish_Snapshot(void)
{
	std::int64_t rest = 0;
	if (!PendingSnapshot->Save.Parts.Is_Collected()) {
		rest = PendingSnapshot->Total;
		Collect_Snapshot(std::chrono::steady_clock::time_point::max());
		rest = PendingSnapshot->Total - rest;
	}
	SnapshotTime = PendingSnapshot->Total;
	if (PendingSnapshot->Save.Parts.Collect(0)) {
		std::size_t const size = PendingSnapshot->Save.Parts.Size();
		Snapshots.Add_Unfinished(Frame, [save = std::move(PendingSnapshot->Save)]() mutable {return(save.Finish());}, std::move(PendingSnapshot->Beside));
		DebugString("REPLAY snapshot of frame %d in %d slices of up to %.1f ms, together %.1f ms, the last %.1f ms after the wait, %.1f MB, now %u with %.1f MB packed, one in %d frames\n",
			Frame, PendingSnapshot->Slices, PendingSnapshot->Longest / 1e6, PendingSnapshot->Total / 1e6, rest / 1e6,
			size / 1048576.0, static_cast<unsigned int>(Snapshots.Count()), Snapshots.Bytes() / 1048576.0, Snapshots.Frames_Between());
	}
	PendingSnapshot.reset();
}


// Leaves nothing selected. The watcher may have clicked while the state was collected, so its list and the marks of its objects can
// differ, and Unselect_All needs them to agree.
void Forget_Selection(void)
{
	CurrentObject.Clear();
	for (int index = 0; index < Technos.Count(); index++) {
		Technos[index]->IsSelected = false;
	}
	Unselect_All();
}


/// <returns>bool; Does the match stand at the frame of the last snapshot at or before that frame?</returns>
bool Restore_Snapshot(int frame)
{
	auto const * const snapshot = Snapshots.Newest_At(frame);
	if (snapshot == nullptr) {
		return(false);
	}
	SaveFileClass state;
	bool whole = state.Unpack(snapshot->Image.get()) == SaveFileClass::RESULT_OK;
	if (whole) {
		whole = Restore_Save_File(state) && Put_Back_Beside(snapshot->Extra);
		Forget_Selection();
	}
	if (!whole) {
		DebugString("REPLAY the snapshot of frame %d cannot be used\n", snapshot->Frame);
		Snapshots.Drop_From(snapshot->Frame);
	}
	return(whole);
}


/// <summary>Reads the scenario again and stands at its first frame, as at the beginning of the playback.</summary>
bool Restart_Match(void)
{
	Session.Options = StartOptions;
	Options.Play_Match_At(Start.GameSpeed);
	// The match that is taken down draws random numbers, so it has to be gone before the generator gets its seed.
	Clear_Scenario();
	Init_Random();
	if (!Start_Scenario(Scen->ScenarioName, false, CAMPAIGN_NONE)) {
		return(false);
	}
	Load_Forget_Unplayable();
	if (!Put_Back_Beside(Start)) {
		DebugString("REPLAY the match did not start again in the state it started in\n");
	}
	return(true);
}


/// <summary>
/// Puts the match at a frame before the target of the skip, from where it runs on to the target. The watcher keeps the place they
/// look at, the zoom, the player whose view they have and an open radar.
/// </summary>
void Make_Jump(void)
{
	std::int64_t const begin = Monotonic_Nanoseconds();
	int const from = Frame;
	int const watched = Watched_House() != NULL ? Watched_House()->HeapID : -1;
	Point2D const view = TacticalMap->Get_Tactical_Position();
	bool const had_radar = Map.Is_Radar_Tactical();
	if (Scen->IsInputLocked) {
		Unlock_Scenario_Input();
	}

	// The end of the recording paused the playback, not the watcher.
	if (VerdictGiven) {
		VerdictGiven = false;
		IsPaused = false;
	}
	PlayerWins = false;
	PlayerLoses = false;

	IsJumpWaiting = false;
	// A snapshot that cannot be used is dropped, so the second try takes the one before it.
	IsFromSnapshot = !IsRestartWanted && (Restore_Snapshot(SkipTarget) || Restore_Snapshot(SkipTarget));
	IsRestartWanted = false;
	if (!IsFromSnapshot && !Restart_Match()) {
		DebugString("REPLAY the match cannot start again\n");
		SkipTarget = -1;
		GameActive = false;
		return;
	}

	if (Scen->IsInputLocked) {
		Scen->IsInputLocked = false;
		Lock_Scenario_Input();
	}
	SkipBegin = Frame;
	Watch_Set_View(watched >= 0 && watched < Houses.Count() ? Houses[watched] : NULL);
	TacticalMap->Set_Tactical_Position(view);
	if (had_radar) {
		Map.Show_Map_Now();
	}
	DebugString("REPLAY jump from frame %d to the %s of frame %d in %.1f ms\n", from, IsFromSnapshot ? "snapshot" : "start", Frame, (Monotonic_Nanoseconds() - begin) / 1e6);
}


/// <summary>Keeps the snapshots of a recording coming, and makes the jump that waits. Called between two frames.</summary>
void Serve_Snapshots(void)
{
	if (!Can_Go_Back() || SpecialDialog != SDLG_NONE) {
		return;
	}
	if (IsRestartWanted) {
		DebugString("REPLAY frame %d differs after a jump back, so the match starts again\n", Frame);
		Snapshots.Begin(Playback_End());
		if (SkipTarget < 0) {
			SkipClock = Monotonic_Nanoseconds();
		}
		SkipTarget = std::max(Frame, SkipTarget);
		IsJumpWaiting = true;
	}
	if (IsJumpWaiting) {
		Make_Jump();
	}
	// The first one, and any that was due while the frame had no end to wait for.
	if (Is_Snapshot_Due()) {
		Begin_Snapshot();
		Finish_Snapshot();
	}
}

}


/// <summary>
/// Begins to take a snapshot when one is due. The frame has run and is counted, and the match stands still until the next one. The
/// objects that wait for their deletion go first, as they are not part of the state.
/// </summary>
/// <param name="left">The time the loop has to wait for the end of the frame, in nanoseconds.</param>
/// <returns>How much longer the frame should last, so that the slices and the draws between them fit in.</returns>
std::int64_t Replay_Begin_Snapshot(std::int64_t left)
{
	if (!Is_Snapshot_Due()) {
		return(0);
	}
	Process_Deferred_Deletion();
	Begin_Snapshot();
	return(std::clamp<std::int64_t>(SnapshotTime * 2 - left, 0, SNAPSHOT_FRAME_EXTRA));
}


/// <summary>
/// Goes on with the snapshot for a moment while the loop waits for the end of the frame. The match does not move in that time, so
/// the parts are all of one moment.
/// </summary>
void Replay_Collect_Snapshot(std::int64_t end)
{
	if (!PendingSnapshot || PendingSnapshot->Save.Parts.Is_Collected()) {
		return;
	}
	std::int64_t const time = std::min(SNAPSHOT_SLICE, end - Monotonic_Nanoseconds());
	if (time > 0) {
		Collect_Snapshot(std::chrono::steady_clock::now() + std::chrono::nanoseconds(time));
	}
}


/// <summary>Takes what is left of the snapshot at once, before the match moves on.</summary>
void Replay_Finish_Snapshot(void)
{
	if (PendingSnapshot) {
		Finish_Snapshot();
	}
}


void Replay_Set_Recording(bool enabled, char const * name)
{
	RecordingEnabled = enabled;
	RecordingName = (enabled && name != nullptr) ? name : "";
}


/// <summary>
/// Reads the replay a launch asked to play. A replay that cannot be read leaves the fault for the
/// launch to report.
/// </summary>
void Replay_Request_Playback(char const * path)
{
	std::string full = path;
	if (full.find_first_of("\\/") == std::string::npos) {
		full = Replay_Name(path);
	}

	IsRequested = true;
	IsPlaying = false;
	IsLive = false;
	LivePort = 0;
	PlaybackFault.clear();

	// The map a replay holds can name files too, such as the image of a unit.
	CDFileClass::Keep_In_Game_Folders(true);

	ReplayFile::LoadResult const result = ReplayFile::Load(full.c_str(), Playback);
	if (result != ReplayFile::LoadResult::OK) {
		PlaybackFault = std::string(ReplayFile::Load_Result_Text(result)) + " " + full;
		return;
	}
	if (Playback.Header.SpawnIni.empty()) {
		PlaybackFault = "The replay does not hold a launch file. " + full;
		return;
	}
	if (!CDFileClass::Is_In_Game_Folders(Playback.Header.Map.c_str())) {
		PlaybackFault = Replay_Foreign_Map_Text(Playback.Header.Map);
		return;
	}

	Start_Playback();
	DebugString("REPLAY playing %s: %u events, %u hashes, %s\n", full.c_str(), static_cast<unsigned int>(Playback.Events.size()),
		static_cast<unsigned int>(Playback.Hashes.size()), Playback.IsComplete ? "complete" : "not finished");
}


void Replay_Request_Live(std::string const & host, std::uint16_t port, std::string const & name)
{
	IsRequested = true;
	IsPlaying = false;
	IsLive = false;
	LiveHost = host;
	LivePort = port;
	LiveName = name;
	PlaybackFault.clear();

	// The host may be anybody, and its replay names files.
	CDFileClass::Keep_In_Game_Folders(true);
}


bool Replay_Is_Recording_Enabled(void)
{
	return(RecordingEnabled);
}


bool Replay_Is_Playing(void)
{
	return(IsPlaying);
}


bool Replay_Is_Requested(void)
{
	return(IsRequested);
}


bool Replay_Launch_Text(std::string & text, std::string & fault)
{
	if (LivePort != 0) {
		std::uint16_t const port = std::exchange(LivePort, std::uint16_t(0));
		Playback = ReplayFile::ReplayType();
		DecidedFrame = -1;
		if (!Watch_Live_Connect(LiveHost, port, !LiveName.empty() ? LiveName : Session.Handle, Playback, DecidedFrame, fault)) {
			return(false);
		}
		fault = Replay_Playability(Playback.Header);
		if (!fault.empty()) {
			Watch_Live_Leave();
			return(false);
		}
		Start_Playback();
		IsLive = true;
		LiveState = WatchLiveState::OPEN;
		IsStarved = false;
		IsCatchingUp = false;
	}
	if (!PlaybackFault.empty()) {
		fault = PlaybackFault;
		return(false);
	}
	text = Playback.Header.SpawnIni;
	return(true);
}


int Replay_Seed(void)
{
	return(static_cast<int>(Playback.Header.Seed));
}


std::string Replay_Foreign_Map_Text(std::string const & map)
{
	return("The replay names a map outside the game's folders: " + map);
}


/// <summary>
/// Judges a recording against this game before any match is started: the build, the map file and the
/// mods. The rules, art and AI checksums can be judged only once the match has loaded, where playback
/// judges them again.
/// </summary>
/// <returns>The reason the recording cannot be played, or an empty string.</returns>
std::string Replay_Playability(ReplayFile::HeaderType const & recorded)
{
	ReplayFile::HeaderType current = recorded;
	current.Version = OPENTS_VERSION_PACKED;
	current.Commit = OPENTS_COMMIT;
	current.Architecture = OPENTS_ARCH;
	current.Mods = ModSync::Encode(ModSync::Describe_Active());
	if (!CDFileClass::Is_In_Game_Folders(recorded.Map.c_str())) {
		return(Replay_Foreign_Map_Text(recorded.Map));
	}
	if (recorded.MapSize == 0) {
		current.MapCrc = Map_Checksum(Map_Bytes(recorded.Map.c_str()));
		if (current.MapCrc == 0) {
			return("The map " + recorded.Map + " is not on this machine.");
		}
	}
	return(ReplayFile::Find_Incompatibility(recorded, current));
}


void Replay_Note_Launch(std::string const & text, std::optional<ReplayFile::MatchType> match)
{
	LaunchText = text;
	LaunchMatch = match;
}


/// <summary>
/// Describes a match the menus started, while the session still has everybody it was set up for. A launch file's match was
/// noted when the file was read.
/// </summary>
void Replay_Note_Menu_Match(void)
{
	if (Spawner_Is_Active()) {
		return;
	}
	LaunchText.clear();
	LaunchMatch.reset();
	if ((RecordingEnabled || Watch_Live_Wanted()) && (Session.Type == GAME_SKIRMISH || Session.Type == GAME_IPX)) {
		LaunchText = Spawner_Describe_Session();
		LaunchMatch = Session.Type == GAME_IPX ? ReplayFile::MatchType::LAN : ReplayFile::MatchType::SKIRMISH;
	}
}


ReplayFile::MatchType Replay_Match(void)
{
	return(Playback.Header.Match);
}


std::vector<std::uint8_t> const * Replay_Map(char const * name)
{
	if (!IsPlaying || Playback.Header.MapBytes.empty() || !Equals_No_Case(name, Playback.Header.Map)) {
		return(NULL);
	}
	return(&Playback.Header.MapBytes);
}


/// <summary>
/// Starts the recording of the match about to be played, or checks the match about to be replayed.
/// </summary>
/// <returns>bool; false when the replay cannot be played and the game must not start.</returns>
bool Replay_Begin(void)
{
	if (IsPlaying) {
		ReplayFile::HeaderType const current = Current_Identity();
		DebugString("REPLAY identity build %s map %s mapcrc %08X rules %08X art %08X ai %08X seed %08X house %d\n",
			current.Commit.c_str(), current.Map.c_str(), current.MapCrc, current.RulesCrc, current.ArtCrc, current.AiCrc,
			current.Seed, current.LocalHouse);

		std::string fault = ReplayFile::Find_Incompatibility(Playback.Header, current);
		if (fault.empty() && current.Seed != Playback.Header.Seed) {
			fault = "The match did not start from the replay's random seed.";
		}
		if (fault.empty() && current.LocalHouse != Playback.Header.LocalHouse) {
			fault = "The match seats the player in another house than the replay does.";
		}
		if (!fault.empty()) {
			IsPlaying = false;
			bool const from_menu = Spawner_Is_Menu_Replay();
			Refuse(fault);

			// Ending the game here lets the menus take over; any other launch has nowhere to go back to.
			if (from_menu) {
				GameActive = false;
				return(true);
			}
			return(false);
		}
		IsPaused = false;
		IsFast = false;
		Start_Match_Time();
		Extend_Match_Time();
		Start = Collect_Beside();
		StartOptions = Session.Options;
		Collect_Marks();
		return(true);
	}

	bool const serve = Watch_Live_Wanted();
	if (!RecordingEnabled && !serve) {
		return(true);
	}

	if (!LaunchMatch || LaunchText.empty() || Session.LoadGame) {
		DebugString("REPLAY not recording: only a skirmish or a multiplayer match can be recorded\n");
		if (RecordingEnabled) {
			Post_Player_Message("Replay not recorded: only skirmish and multiplayer are.", TICKS_PER_SECOND * 5);
		}
		return(true);
	}

	RecordingPath = RecordingEnabled ? Recording_Path() : std::string();
	IsNamedByRecorder = RecordingEnabled && RecordingName.empty();

	ReplayFile::HeaderType header = Current_Identity();
	header.HashInterval = HashInterval;
	header.SpawnIni = LaunchText;
	header.Match = *LaunchMatch;
	header.File = IsNamedByRecorder ? std::string(Base_Name(RecordingPath)) : std::string();
	Describe_Match(header);
	MatchResult = ReplayFile::ResultType::UNKNOWN;
	IsInSync = true;

	ReplayFile::WriterClass::ListenerType listener = serve ? Watch_Live_Open() : nullptr;
	if (serve && !listener) {
		Post_Player_Message("Late spectators cannot join: the network port is in use.", TICKS_PER_SECOND * 5);
	}
	bool const opened = Writer.Open(RecordingEnabled ? RecordingPath.c_str() : nullptr, header, std::move(listener));
	if (RecordingEnabled && !Writer.Has_File()) {
		DebugString("REPLAY not recording: %s cannot be written\n", RecordingPath.c_str());
		Post_Player_Message("Replay not recorded: its folder cannot be written.", TICKS_PER_SECOND * 5);
		RecordingPath.clear();
	}
	if (!opened) {
		return(true);
	}

	IsRecording = true;
	HasFrame = false;
	LastHash = ReplayFile::HashType();
	LastTiming = ReplayFile::TimingType();
	Register_At_Exit();
	DebugString("REPLAY recording to %s (map %s, seed %08X, mapcrc %08X, rules %08X, art %08X, ai %08X, match kind %d, map bytes %u)\n",
		RecordingPath.empty() ? "spectators only" : RecordingPath.c_str(), header.Map.c_str(), header.Seed, header.MapCrc, header.RulesCrc, header.ArtCrc, header.AiCrc,
		static_cast<int>(header.Match), static_cast<unsigned int>(header.MapBytes.size()));
	if (!Spawner_Is_Active()) {
		for (std::string const & line : Split_Parts(LaunchText, '\n')) {
			DebugString("REPLAY launch text: %s\n", line.c_str());
		}
	}
	return(true);
}


/// <summary>
/// Runs what the watcher may still do, the options menu and leaving, and drops every other order waiting to go out, so that
/// the watcher's input has no effect on the replayed match.
/// </summary>
void Replay_Serve_Watcher(void)
{
	while (!OutList.empty()) {
		EventClass event = OutList.front();
		OutList.pop_front();
		if (event.Type == EventClass::OPTIONS || event.Type == EventClass::EXIT) {
			event.Execute();
			IsPaused = IsPaused && event.Type != EventClass::EXIT;
			continue;
		}
		OrdersIgnored++;
		if (event.Type == EventClass::BEACON_TEXT) {
			delete [] static_cast<char *>(event.Data.Variable.Pointer);
		}
	}
}


/// <summary>
/// Runs a frame's recorded events in the order they ran in, in place of the orders of this machine, and checks the frame.
/// </summary>
void Replay_Run_Frame(void)
{
	Replay_Serve_Watcher();

	while (Place.NextEvent < Playback.Events.size() && Playback.Events[Place.NextEvent].Frame <= static_cast<std::uint32_t>(Frame)) {
		Apply_Timings();
		EventClass event;
		if (Restore_Event(Playback.Events[Place.NextEvent], event)) {
			Show_Departure(event);
			event.Execute();
			Place.EventsRun++;
		} else if (++Place.EventsSkipped <= MISMATCHES_LOGGED) {
			DebugString("REPLAY skipped an event of type %u at frame %u that it cannot restore\n",
				static_cast<unsigned int>(Playback.Events[Place.NextEvent].Type), Playback.Events[Place.NextEvent].Frame);
		}
		Place.NextEvent++;
	}
	Apply_Timings();
	Planning_Flush_Frame_Cue();

	Replay_Frame_End();
}


void Replay_Note_Executed(EventClass const & event)
{
	if (!Is_Match_Event(event.Type) || !Recording_Goes_On()) {
		return;
	}
	Note_Timing();

	ReplayFile::EventType saved;
	if (Capture_Event(event, saved)) {
		Writer.Add_Event(saved);
	} else {
		DebugString("REPLAY cannot keep an event of type %u run at frame %d\n", static_cast<unsigned int>(event.Type), Frame);
	}
}


void Replay_Frame_End(void)
{
	// A match that was stopped inside the frame ends with the frame before it.
	if (!GameActive) {
		return;
	}

	if (Recording_Goes_On()) {
		Note_Timing();
		Hash_Now(LastHash);
		HasFrame = true;
		if (HashInterval > 0 && (static_cast<std::uint32_t>(Frame) % HashInterval) == 0) {
			Writer.Add_Hash(LastHash);
		}
		return;
	}

	if (!IsPlaying) {
		return;
	}

	Place.LastFrameRun = Frame;
	FurthestFrame = std::max(FurthestFrame, Frame);

	ReplayFile::HashType actual;
	bool computed = false;
	while (Place.NextHash < Playback.Hashes.size() && Playback.Hashes[Place.NextHash].Frame <= static_cast<std::uint32_t>(Frame)) {
		if (Playback.Hashes[Place.NextHash].Frame == static_cast<std::uint32_t>(Frame)) {
			if (!computed) {
				Hash_Now(actual);
				computed = true;
			}
			Compare_Hash(Playback.Hashes[Place.NextHash], actual, Place.NextHash);
		}
		Place.NextHash++;
	}

	bool const at_end = !IsLive || LiveState != WatchLiveState::OPEN;
	if (at_end && Frame >= Playback_End() && !VerdictGiven) {
		if (Playback.IsComplete && Frame == Playback_End()) {
			if (!computed) {
				Hash_Now(actual);
			}
			Compare_Hash(Playback.End, actual, Playback.Hashes.size());
		}
		if (!IsRestartWanted) {
			End_Playback();
		}
	}
}


/// <summary>
/// Ends a skip that has reached its frame, takes in what the host of a live match sent and settles how the view keeps up with
/// it. Called once per pass of the main loop, also while the view is paused.
/// </summary>
/// <returns>bool; false when the next frame has not arrived.</returns>
bool Replay_Serve_Playback(void)
{
	Serve_Snapshots();
	if (Replay_Is_Skipping() && Frame >= SkipTarget && !IsJumpWaiting) {
		End_Skip("done");
	}
	if (!IsPlaying || !IsLive || VerdictGiven) {
		return(true);
	}

	if (LiveState == WatchLiveState::OPEN) {
		LiveState = Watch_Live_Take(Playback, DecidedFrame);
		Extend_Match_Time();
		if (LiveState != WatchLiveState::OPEN) {
			DebugString("WATCH the stream ended at frame %d, state %d\n", Playback_End(), static_cast<int>(LiveState));
		}
	}

	int const rate = std::clamp(Session.DesiredFrameRate, 1, 60);
	int const ready = Playback_End() - Frame + 1;

	if (LiveState != WatchLiveState::OPEN) {
		IsStarved = false;
		if (ready <= 0) {
			IsCatchingUp = false;
			End_Playback();
			return(false);
		}
	} else if (ready <= 0) {
		IsStarved = true;
	} else if (ready >= REFILL_SECONDS * rate) {
		IsStarved = false;
	}

	// The end of a decided match arrives in one piece and is watched at its own speed.
	int const behind = (DecidedFrame >= 0 ? DecidedFrame : Playback_End()) - Frame;
	IsCatchingUp = behind > (IsCatchingUp ? CAUGHT_UP_SECONDS : CATCH_UP_SECONDS) * rate;
	return(!IsStarved);
}


bool Replay_Is_Catching_Up(void)
{
	return(Replay_Is_Skipping() || (IsPlaying && IsCatchingUp && !IsPaused));
}


/// <summary>
/// Notes in the recording that the match was found out of sync, with a bit for each house whose game differed.
/// </summary>
void Replay_Note_Out_Of_Sync(unsigned int houses)
{
	IsInSync = false;
	if (IsRecording) {
		Writer.Add_Out_Of_Sync(static_cast<std::uint32_t>(Frame), houses);
	}
}


std::string Replay_Last_Recording(void)
{
	return(IsRecording ? std::string() : RecordingPath);
}


void Replay_Finish(void)
{
	Finish_Recording();
	Watch_Live_Hand_Over();
	Give_Verdict();
}


void Replay_Note_Game_Over(bool won)
{
	if (IsRecording && !PlayerPtr->IsObserver) {
		MatchResult = won ? ReplayFile::ResultType::WON : ReplayFile::ResultType::LOST;
	}

	// No frame runs after this, and the score screen can stay up for long.
	Finish_Recording();
}


/// <summary>
/// Drops a replay that has ended or been refused. The verdict was given before this, and the
/// request is gone, so a game started afterwards is not played from a replay.
/// </summary>
void Replay_Release(void)
{
	Watch_Live_Leave();
	IsRequested = false;
	IsPlaying = false;
	IsPaused = false;
	IsFast = false;
	IsLive = false;
	IsCatchingUp = false;
	SkipTarget = -1;
	SkipBegin = -1;
	IsJumpWaiting = false;
	IsRestartWanted = false;
	Snapshots.Begin(0);
	LivePort = 0;
	PlaybackFault.clear();
	Playback = ReplayFile::ReplayType();
	CDFileClass::Keep_In_Game_Folders(false);
}


void Replay_Toggle_Pause(void)
{
	if (Replay_Is_Skipping()) {
		IsPaused = true;
		End_Skip("stopped");
	} else if (IsPlaying) {
		IsPaused = !IsPaused;
	}
}


void Replay_Toggle_Fast(void)
{
	if (IsPlaying) {
		IsFast = !IsFast;
	}
}


bool Replay_Is_Paused(void)
{
	return(IsPlaying && IsPaused && !Replay_Is_Skipping());
}


bool Replay_Is_Fast(void)
{
	return(IsPlaying && IsFast);
}


int Replay_Match_Seconds(void)
{
	return(static_cast<int>(MatchTime.Seconds_At(Frame)));
}


int Replay_End_Seconds(void)
{
	return(static_cast<int>(MatchTime.Seconds_At(Playback_End())));
}


bool Replay_Is_Live(void)
{
	return(IsPlaying && IsLive);
}


bool Replay_Can_Skip(void)
{
	return(IsPlaying && GameActive && !VerdictGiven);
}


bool Replay_Can_Go_Back(void)
{
	return(Can_Go_Back());
}


bool Replay_Is_Held_At_End(void)
{
	return(Can_Go_Back() && VerdictGiven && IsPaused);
}


int Replay_Furthest_Seconds(void)
{
	return(static_cast<int>(MatchTime.Seconds_At(std::max(FurthestFrame, Frame))));
}


int Replay_Skip_Target_Seconds(void)
{
	return(Replay_Is_Skipping() ? static_cast<int>(MatchTime.Seconds_At(SkipTarget)) : -1);
}


std::vector<ReplayMarkType> const & Replay_Marks(void)
{
	return(Marks);
}


bool Replay_Is_Jump_Waiting(void)
{
	return(IsJumpWaiting);
}


void Replay_Forget_Snapshots(void)
{
	Snapshots.Begin(Playback_End());
}


void Replay_Pass_Ends(int count)
{
	EndsToPass = count;
}


bool Replay_Is_Skipping(void)
{
	return(IsPlaying && SkipTarget >= 0);
}


std::string Replay_Skip_Ahead(int seconds)
{
	if (!Replay_Can_Skip() && (seconds > 0 || !Can_Go_Back())) {
		return("The replay has ended.");
	}
	return(Skip_To_Frame(MatchTime.Frame_At(std::max(MatchTime.Seconds_At(SkipTarget >= 0 ? SkipTarget : Frame) + seconds, 0.0))));
}


std::string Replay_Skip_To(int seconds)
{
	int const frame = MatchTime.Frame_At(seconds);
	if (!Can_Go_Back()) {
		return(!Replay_Can_Skip() ? "The replay has ended." : frame <= Frame ? "That time has passed." : Skip_To_Frame(frame));
	}
	return(VerdictGiven && frame >= Playback_End() ? "The replay has ended." : Skip_To_Frame(frame));
}


void Replay_Cancel_Skip(void)
{
	End_Skip("cancelled");
}


/// <summary>
/// The label for the view: the frame played of the frames recorded, unless the match is still arriving, and whether
/// playback is paused, fast, waiting for the host or past the end of the recording. While the watcher skips it tells how far
/// that has come instead.
/// </summary>
std::string Replay_Label_Text(void)
{
	if (!IsPlaying) {
		return(std::string());
	}
	if (Replay_Is_Skipping()) {
		long long const done = IsJumpWaiting ? 0 : Frame - SkipBegin;
		// The spectator interface has the time reached on the clock beside the label.
		return((Spectator_View_On() ? "Skip to " : "Skipping " + Watch_Clock_Text(Replay_Match_Seconds()) + " to ")
			+ Watch_Clock_Text(static_cast<int>(MatchTime.Seconds_At(SkipTarget))) + " - " + std::to_string(done * 100 / std::max(SkipTarget - SkipBegin, 1)) + "%");
	}

	std::string label = IsLive ? "Watching" : "Replay";
	if (!IsLive) {
		char numbers[48];
		std::snprintf(numbers, sizeof(numbers), " %d / %d", std::max(Frame, 0), Playback_End());
		label += numbers;
	}
	if (VerdictGiven) {
		label += " - ended";
	} else if (IsPaused) {
		label += " - paused";
	} else if (IsStarved) {
		label += " - waiting";
	} else if (IsCatchingUp) {
		label += " - catching up";
	} else if (IsFast) {
		label += " - fast";
	}
	return(label);
}
