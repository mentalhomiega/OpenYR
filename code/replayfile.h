/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/*
 * The file a replay is kept in. It starts with a header that names the build, the data and the
 * match the recording was made with, and goes on with one record for each executed event and one
 * for each state hash. All numbers are little-endian, whatever the machine.
 *
 *   magic "OYRREPLY", revision, the kept mark, header fields, then records until the end of the file
 *
 * A record is a one-byte tag, the frames since the record before it, and its fields: E for an event,
 * H for a state hash, T for the network timing in force from there on, X for the frame the match was
 * found out of sync on, and Z for the end of the recording, which also names the result the player
 * had. A recording that ended with a crash has no Z record and is still read as far as it goes.
 *
 * A replay can come from anyone, so every length is checked against the bytes that are there.
 *
 * The file module knows nothing of the engine. The event payload is the bytes the engine chose to
 * store, and the reader returns them untouched.
 */
namespace ReplayFile
{
	// Bump when a field is added, removed or reordered. A reader refuses any other revision.
	constexpr std::uint32_t REVISION = 3;

	// Frames between two state hash records.
	constexpr std::uint32_t DEFAULT_HASH_INTERVAL = 30;

	// A payload or text field longer than this marks a damaged file.
	constexpr std::uint32_t FIELD_LIMIT = 16u * 1024u * 1024u;

	// A file longer than this is not read.
	constexpr std::uint64_t FILE_LIMIT = 256u * 1024u * 1024u;

	// A header that lists more seats than this is damaged.
	constexpr std::uint32_t PLAYER_LIMIT = 64;

	// What kind of match was recorded. Playback runs the match as the same kind, without a network.
	enum class MatchType : std::uint8_t
	{
		SKIRMISH = 0,
		LAN = 1,
		ONLINE = 2,
	};

	// One seat of the match as the game seated it when the match started, in house order.
	struct PlayerType
	{
		std::string Name;
		bool IsComputer = false;
		bool IsSpectator = false;
		std::int32_t House = -1;
		std::int32_t Country = -1;
		std::int32_t Color = -1;

		// One bit for each house this one was allied with.
		std::uint32_t Allies = 0;
	};

	// How the recording player's match ended. A recording that was left before the game was decided,
	// or that ended with a crash, has no result.
	enum class ResultType : std::uint8_t
	{
		UNKNOWN = 0,
		WON = 1,
		LOST = 2,
	};

	struct HeaderType
	{
		// The build that made the recording: its packed version, commit, whether the tree had
		// uncommitted changes, and the architecture.
		std::uint32_t Version = 0;
		std::string Commit;
		bool Modified = false;
		std::string Architecture;

		// The scenario file the match was played on, and checksums of it and of the rules, art and
		// AI files in force.
		std::string Map;
		std::uint32_t MapCrc = 0;
		std::uint32_t RulesCrc = 0;
		std::uint32_t ArtCrc = 0;
		std::uint32_t AiCrc = 0;

		// The mods in force, as a mod signature.
		std::string Mods;

		// The scenario's random seed, the game speed setting, the frames between hash records and
		// the house the recording player controlled.
		std::uint32_t Seed = 0;
		std::int32_t GameSpeed = 0;
		std::uint32_t HashInterval = DEFAULT_HASH_INTERVAL;
		std::int32_t LocalHouse = 0;

		// The launch file text that starts the same match.
		std::string SpawnIni;

		// What a list of recordings shows: the map's title, the seconds since 1970 the recording
		// started, and the seats in house order. Playback does not read them.
		std::string MapTitle;
		std::uint32_t Recorded = 0;
		std::vector<PlayerType> Players;

		MatchType Match = MatchType::SKIRMISH;

		// The name the recording gave its file. A file that has another name now was renamed by the player.
		std::string File;

		// The scenario file itself, when the match was played on a map that does not come with the game or
		// a mod; else empty.
		std::vector<std::uint8_t> MapBytes;

		// The length of that file. The reader sets it, also in a summary; the writer takes it from MapBytes.
		std::uint32_t MapSize = 0;
	};

	// One executed event. Frame is the frame it ran on, EventFrame the frame the event itself
	// carried. Data is the event's payload as the engine stored it.
	struct EventType
	{
		std::uint32_t Frame = 0;
		std::uint8_t Type = 0;
		std::int32_t EventFrame = 0;
		std::int32_t House = 0;
		std::vector<std::uint8_t> Data;
	};

	struct HashType
	{
		std::uint32_t Frame = 0;
		std::uint32_t State = 0;
		std::uint32_t Targets = 0;
	};

	// The network timing in force from this point of the recording. BeforeEvent is the number of events
	// that were recorded before it.
	struct TimingType
	{
		std::uint32_t Frame = 0;
		std::uint32_t BeforeEvent = 0;
		std::uint32_t FrameSendRate = 0;
		std::uint32_t MaxAhead = 0;
		std::uint32_t FrameRate = 0;
	};

	struct ReplayType
	{
		HeaderType Header;
		std::vector<EventType> Events;
		std::vector<HashType> Hashes;
		std::vector<TimingType> Timings;

		// The player marked the recording, so that it is never deleted to make room.
		bool IsKept = false;

		// The number of events and the frame of the last record, which a summary has too.
		std::uint32_t EventCount = 0;
		std::uint32_t LastFrame = 0;

		// The frame the match was found out of sync on, and a bit for each house that differed; zero when it never was.
		std::uint32_t OutOfSyncFrame = 0;
		std::uint32_t OutOfSyncHouses = 0;

		// Present only when the recording ended normally. End.Frame is the last frame played, which is
		// the length of the match in frames.
		bool IsComplete = false;
		HashType End;
		ResultType Result = ResultType::UNKNOWN;
	};

	enum class LoadResult
	{
		OK,
		CANNOT_OPEN,
		NOT_A_REPLAY,
		OTHER_REVISION,
		DAMAGED,
	};

	// A summary has everything but the events, the hashes, the timings and the map.
	enum class DetailType
	{
		ALL,
		SUMMARY,
	};

	LoadResult Parse(std::vector<std::uint8_t> const & bytes, ReplayType & replay, DetailType detail = DetailType::ALL);

	// The most events, hashes or timings a replay that arrives live may have of each kind, together and on one frame.
	constexpr std::size_t LIVE_RECORD_LIMIT = 1000000;
	constexpr std::size_t LIVE_FRAME_RECORD_LIMIT = 20000;

	// Reads the header that a WriterClass handed to its listener on another machine. DAMAGED when anything follows it, and for
	// what no match against people has: no launch text, or the kind of a skirmish.
	LoadResult Parse_Live_Header(std::vector<std::uint8_t> const & bytes, ReplayType & replay);

	// Adds the blocks of whole records that came after the header, in order. An empty one stands where the match was decided,
	// and sets decided_frame to the last frame that could run before it. DAMAGED for bytes that are no whole records of this
	// format, for any after the closing record, and for more records than the limits.
	LoadResult Append_Live(std::vector<std::vector<std::uint8_t>> const & pieces, ReplayType & replay, int & decided_frame);

	// The last frame of a replay that is still arriving which has everything it needs to run, or -1.
	int Live_End(ReplayType const & replay);

	LoadResult Load(char const * path, ReplayType & replay, DetailType detail = DetailType::ALL);
	char const * Load_Result_Text(LoadResult result);

	// Sets or clears the kept mark of a replay in its file. Returns false, with the file unchanged, for a file that is no
	// replay of this revision or cannot be written.
	bool Set_Kept(char const * path, bool kept);

	/*
	 * Names the first difference between the build and data a recording was made with and the ones
	 * running now, or returns an empty string when the recording can be played. The architecture
	 * and the modified flag do not refuse a replay.
	 */
	std::string Find_Incompatibility(HeaderType const & recorded, HeaderType const & current);

	// Appends records to a file as a match is played. A thread of its own writes the file, so adding a record never
	// waits on the disk, and nothing else can open the file until it is closed.
	class WriterClass
	{
		public:

			// Gets the bytes of the file on the caller's thread as they are handed over: first the header alone, then blocks of
			// whole records.
			using ListenerType = std::function<void(std::vector<std::uint8_t> const &)>;

			WriterClass(void) = default;
			WriterClass(WriterClass const &) = delete;
			WriterClass & operator=(WriterClass const &) = delete;
			~WriterClass(void);

			// Without a path the records go to the listener alone.
			bool Open(char const * path, HeaderType const & header, ListenerType listener = nullptr);
			bool Is_Open(void) const { return(IsOpen); }
			bool Has_File(void) const { return(File != nullptr); }
			void Add_Event(EventType const & event);
			void Add_Hash(HashType const & hash);

			// BeforeEvent is not read: the record's place in the file says it.
			void Add_Timing(TimingType const & timing);
			void Add_Out_Of_Sync(std::uint32_t frame, std::uint32_t houses);
			void Finish(HashType const & end, ResultType result = ResultType::UNKNOWN);
			void Close(void);

		private:

			bool Open_File(char const * path, std::vector<std::uint8_t> const & header);
			void Begin_Record(std::uint8_t tag, std::uint32_t frame);
			void Send(void);
			void Write_Loop(void);

			bool IsOpen = false;
			ListenerType Listener;

			// Touched by the writing thread alone while it runs.
			std::FILE * File = nullptr;

			// Records not handed to the thread yet.
			std::vector<std::uint8_t> Gathered;
			std::uint32_t LastFrame = 0;

			std::thread Thread;
			std::mutex Lock;
			std::condition_variable Wake;
			std::vector<std::uint8_t> Waiting;		// Guarded by Lock.
			bool IsClosing = false;					// Guarded by Lock.
	};
}
