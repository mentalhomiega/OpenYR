/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "replayfile.h"
#include "diskfile.h"

#include <miniz/miniz.h>

#include <cstring>
#include <filesystem>
#include <utility>

#if defined(_WIN32)
#include <share.h>
#endif

#include "bytereader.h"
#include "hexformat.h"
#include "littleendian.h"


namespace ReplayFile {

namespace {

constexpr char MAGIC[8] = {'O', 'Y', 'R', 'R', 'E', 'P', 'L', 'Y'};

constexpr std::uint8_t TAG_EVENT = 'E';
constexpr std::uint8_t TAG_HASH = 'H';
constexpr std::uint8_t TAG_TIMING = 'T';
constexpr std::uint8_t TAG_OUT_OF_SYNC = 'X';
constexpr std::uint8_t TAG_END = 'Z';

// The kept mark is a byte of its own at a fixed place, so that it can be changed without writing the file again.
constexpr std::size_t KEPT_OFFSET = sizeof(MAGIC) + 4;

// Records are handed to the writing thread once this many bytes have gathered, or with the next state hash.
constexpr std::size_t GATHER_BYTES = 64 * 1024;


void Put_U8(std::vector<std::uint8_t> & out, std::uint8_t value)
{
	out.push_back(value);
}


void Put_I32(std::vector<std::uint8_t> & out, std::int32_t value)
{
	Put_U32_LE(out, static_cast<std::uint32_t>(value));
}


// Seven bits a byte, the lowest first, with the top bit set on every byte but the last.
void Put_Short(std::vector<std::uint8_t> & out, std::uint32_t value)
{
	while (value >= 0x80) {
		out.push_back(static_cast<std::uint8_t>(value | 0x80));
		value >>= 7;
	}
	out.push_back(static_cast<std::uint8_t>(value));
}


// A signed number as Put_Short writes it, with small negative numbers kept small.
void Put_Signed_Short(std::vector<std::uint8_t> & out, std::int32_t value)
{
	std::uint32_t const bits = static_cast<std::uint32_t>(value);
	Put_Short(out, (bits << 1) ^ (value < 0 ? 0xFFFFFFFFu : 0u));
}


/// <summary>
/// Writes the map as its length, the length it is packed to and the packed bytes.
/// </summary>
void Put_Packed(std::vector<std::uint8_t> & out, std::vector<std::uint8_t> const & bytes)
{
	mz_ulong length = mz_compressBound(static_cast<mz_ulong>(bytes.size()));
	std::vector<std::uint8_t> packed(length);
	if (bytes.empty() || bytes.size() > FIELD_LIMIT
		|| mz_compress(packed.data(), &length, bytes.data(), static_cast<mz_ulong>(bytes.size())) != MZ_OK) {
		Put_U32_LE(out, 0);
		return;
	}
	Put_U32_LE(out, static_cast<std::uint32_t>(bytes.size()));
	Put_U32_LE(out, static_cast<std::uint32_t>(length));
	out.insert(out.end(), packed.begin(), packed.begin() + length);
}


void Put_Header(std::vector<std::uint8_t> & out, HeaderType const & header)
{
	out.insert(out.end(), MAGIC, MAGIC + sizeof(MAGIC));
	Put_U32_LE(out, REVISION);
	Put_U8(out, 0);
	Put_U32_LE(out, header.Version);
	Put_Text_LE(out, header.Commit);
	Put_U8(out, header.Modified ? 1 : 0);
	Put_Text_LE(out, header.Architecture);
	Put_Text_LE(out, header.Map);
	Put_U32_LE(out, header.MapCrc);
	Put_U32_LE(out, header.RulesCrc);
	Put_U32_LE(out, header.ArtCrc);
	Put_U32_LE(out, header.AiCrc);
	Put_Text_LE(out, header.Mods);
	Put_U32_LE(out, header.Seed);
	Put_U32_LE(out, static_cast<std::uint32_t>(header.GameSpeed));
	Put_U32_LE(out, header.HashInterval);
	Put_U32_LE(out, static_cast<std::uint32_t>(header.LocalHouse));
	Put_Text_LE(out, header.SpawnIni);
	Put_Text_LE(out, header.MapTitle);
	Put_U32_LE(out, header.Recorded);
	Put_U32_LE(out, static_cast<std::uint32_t>(header.Players.size()));
	for (PlayerType const & player : header.Players) {
		Put_Text_LE(out, player.Name);
		Put_U8(out, player.IsComputer ? 1 : 0);
		Put_U8(out, player.IsSpectator ? 1 : 0);
		Put_I32(out, player.House);
		Put_I32(out, player.Country);
		Put_I32(out, player.Color);
		Put_U32_LE(out, player.Allies);
	}
	Put_U8(out, static_cast<std::uint8_t>(header.Match));
	Put_Text_LE(out, header.File);
	Put_Packed(out, header.MapBytes);
}


// The fields that only a replay has.
class ReaderClass : public ByteReaderClass
{
	public:

		explicit ReaderClass(std::vector<std::uint8_t> const & bytes) : ByteReaderClass(bytes, FIELD_LIMIT) {}

		bool Get_I32(std::int32_t & value)
		{
			std::uint32_t raw = 0;
			if (!Get_U32(raw)) {
				return(false);
			}
			value = static_cast<std::int32_t>(raw);
			return(true);
		}

		bool Get_Flag(bool & value)
		{
			std::uint8_t raw = 0;
			if (!Get_U8(raw)) {
				return(false);
			}
			value = raw != 0;
			return(true);
		}

		bool Get_Short(std::uint32_t & value)
		{
			value = 0;
			for (int shift = 0; shift < 35; shift += 7) {
				std::uint8_t part = 0;
				if (!Get_U8(part)) {
					return(false);
				}
				value |= static_cast<std::uint32_t>(part & 0x7F) << shift;
				if ((part & 0x80) == 0) {
					return(true);
				}
			}
			return(false);
		}

		bool Get_Signed_Short(std::int32_t & value)
		{
			std::uint32_t raw = 0;
			if (!Get_Short(raw)) {
				return(false);
			}
			value = static_cast<std::int32_t>((raw >> 1) ^ ((raw & 1) != 0 ? 0xFFFFFFFFu : 0u));
			return(true);
		}

		// Reads what Put_Packed wrote. A summary passes over the bytes.
		bool Get_Packed(std::vector<std::uint8_t> & out, std::uint32_t & size, bool unpack)
		{
			std::uint32_t length = 0;
			std::uint8_t const * start = nullptr;
			if (!Get_U32(size) || size > FIELD_LIMIT) {
				return(false);
			}
			if (size == 0) {
				return(true);
			}
			if (!Get_U32(length) || !Get_Range(length, start)) {
				return(false);
			}
			if (!unpack) {
				return(true);
			}
			out.resize(size);
			mz_ulong got = size;
			return(mz_uncompress(out.data(), &got, start, length) == MZ_OK && got == size);
		}

		bool Get_Magic(void)
		{
			std::uint8_t const * start = nullptr;
			return(Get_Range(sizeof(MAGIC), start) && std::memcmp(start, MAGIC, sizeof(MAGIC)) == 0);
		}
};


bool Get_Header(ReaderClass & reader, HeaderType & header, DetailType detail)
{
	std::uint8_t modified = 0;
	bool const read = reader.Get_U32(header.Version)
		&& reader.Get_Text(header.Commit)
		&& reader.Get_U8(modified)
		&& reader.Get_Text(header.Architecture)
		&& reader.Get_Text(header.Map)
		&& reader.Get_U32(header.MapCrc)
		&& reader.Get_U32(header.RulesCrc)
		&& reader.Get_U32(header.ArtCrc)
		&& reader.Get_U32(header.AiCrc)
		&& reader.Get_Text(header.Mods)
		&& reader.Get_U32(header.Seed)
		&& reader.Get_I32(header.GameSpeed)
		&& reader.Get_U32(header.HashInterval)
		&& reader.Get_I32(header.LocalHouse)
		&& reader.Get_Text(header.SpawnIni)
		&& reader.Get_Text(header.MapTitle)
		&& reader.Get_U32(header.Recorded);
	header.Modified = modified != 0;
	if (!read) {
		return(false);
	}

	std::uint32_t count = 0;
	if (!reader.Get_U32(count) || count > PLAYER_LIMIT) {
		return(false);
	}
	for (std::uint32_t index = 0; index < count; index++) {
		PlayerType player;
		if (!reader.Get_Text(player.Name) || !reader.Get_Flag(player.IsComputer) || !reader.Get_Flag(player.IsSpectator)
			|| !reader.Get_I32(player.House) || !reader.Get_I32(player.Country) || !reader.Get_I32(player.Color)
			|| !reader.Get_U32(player.Allies)) {
			return(false);
		}
		header.Players.push_back(std::move(player));
	}

	std::uint8_t match = 0;
	if (!reader.Get_U8(match) || match > static_cast<std::uint8_t>(MatchType::ONLINE)) {
		return(false);
	}
	header.Match = static_cast<MatchType>(match);
	return(reader.Get_Text(header.File) && reader.Get_Packed(header.MapBytes, header.MapSize, detail == DetailType::ALL));
}


// The words of a hash record. Its frame came with the tag.
bool Get_Hash(ReaderClass & reader, HashType & hash)
{
	return(reader.Get_U32(hash.State) && reader.Get_U32(hash.Targets));
}


bool Get_Event(ReaderClass & reader, EventType & event, DetailType detail)
{
	std::int32_t ahead = 0;
	std::uint32_t length = 0;
	std::uint8_t const * start = nullptr;
	if (!reader.Get_U8(event.Type) || !reader.Get_Signed_Short(ahead) || !reader.Get_Signed_Short(event.House)
		|| !reader.Get_Short(length) || !reader.Get_Range(length, start)) {
		return(false);
	}
	event.EventFrame = static_cast<std::int32_t>(event.Frame + static_cast<std::uint32_t>(ahead));
	if (detail == DetailType::ALL) {
		event.Data.assign(start, start + length);
	}
	return(true);
}


// Whether a live replay has as many records of one kind as it may have, together or on the frame.
template<class RecordType>
bool Is_Full(std::vector<RecordType> const & records, std::uint32_t frame)
{
	std::size_t const count = records.size();
	return(count >= LIVE_RECORD_LIMIT || (count >= LIVE_FRAME_RECORD_LIMIT && records[count - LIVE_FRAME_RECORD_LIMIT].Frame == frame));
}


/// <summary>
/// Reads records to the end of the bytes and adds them to the replay. Bytes that stop inside a record leave cut set, and the
/// records before it are kept. A live replay, which another machine sends as it likes, is refused once it has more records
/// than a match can have.
/// </summary>
LoadResult Get_Records(ReaderClass & reader, ReplayType & replay, DetailType detail, bool is_live, bool & cut)
{
	bool const all = detail == DetailType::ALL;
	while (!reader.At_End()) {
		std::uint8_t tag = 0;
		std::uint32_t passed = 0;
		cut = true;
		reader.Get_U8(tag);
		if (tag != TAG_EVENT && tag != TAG_HASH && tag != TAG_TIMING && tag != TAG_OUT_OF_SYNC && tag != TAG_END) {
			return(LoadResult::DAMAGED);
		}
		if (!reader.Get_Short(passed)) {
			break;
		}

		// The end can lie before the last record: a match that stopped inside a frame ends with the frame before it.
		std::uint32_t const frame = tag == TAG_END ? replay.LastFrame - passed : replay.LastFrame + passed;
		if (tag == TAG_END ? frame > replay.LastFrame : frame < replay.LastFrame) {
			return(LoadResult::DAMAGED);
		}

		if (tag == TAG_EVENT) {
			EventType event;
			event.Frame = frame;
			if (!Get_Event(reader, event, detail)) {
				break;
			}
			replay.EventCount++;
			if (is_live && Is_Full(replay.Events, frame)) {
				return(LoadResult::DAMAGED);
			}
			if (all) {
				replay.Events.push_back(std::move(event));
			}
		} else if (tag == TAG_HASH) {
			HashType hash;
			hash.Frame = frame;
			if (!Get_Hash(reader, hash)) {
				break;
			}
			if (is_live && Is_Full(replay.Hashes, frame)) {
				return(LoadResult::DAMAGED);
			}
			if (all) {
				replay.Hashes.push_back(hash);
			}
		} else if (tag == TAG_TIMING) {
			TimingType timing;
			timing.Frame = frame;
			timing.BeforeEvent = replay.EventCount;
			if (!reader.Get_Short(timing.FrameSendRate) || !reader.Get_Short(timing.MaxAhead) || !reader.Get_Short(timing.FrameRate)) {
				break;
			}
			if (is_live && Is_Full(replay.Timings, frame)) {
				return(LoadResult::DAMAGED);
			}
			if (all) {
				replay.Timings.push_back(timing);
			}
		} else if (tag == TAG_OUT_OF_SYNC) {
			std::uint32_t houses = 0;
			if (!reader.Get_U32(houses)) {
				break;
			}
			if (replay.OutOfSyncFrame == 0) {
				replay.OutOfSyncFrame = frame;
				replay.OutOfSyncHouses = houses;
			}
		} else {
			std::uint8_t result = 0;
			replay.End.Frame = frame;
			if (!Get_Hash(reader, replay.End) || !reader.Get_U8(result)) {
				replay.End = HashType();
				break;
			}
			replay.Result = result == static_cast<std::uint8_t>(ResultType::WON) ? ResultType::WON
				: result == static_cast<std::uint8_t>(ResultType::LOST) ? ResultType::LOST : ResultType::UNKNOWN;
			replay.IsComplete = true;
			if (!reader.At_End()) {
				return(LoadResult::DAMAGED);
			}
		}
		replay.LastFrame = frame;
		cut = false;
	}

	return(LoadResult::OK);
}


std::string Or_None(std::string const & text)
{
	return(text.empty() ? std::string("none") : text);
}


std::string Difference(char const * what, std::string const & recorded, std::string const & current)
{
	return(std::string("The replay was made with ") + what + " " + Or_None(recorded)
		+ ", and this game has " + Or_None(current) + ".");
}

}


/// <summary>
/// Reads everything before the first record.
/// </summary>
static LoadResult Get_Start(ReaderClass & reader, ReplayType & replay, DetailType detail)
{
	if (!reader.Get_Magic()) {
		return(LoadResult::NOT_A_REPLAY);
	}

	std::uint32_t revision = 0;
	if (!reader.Get_U32(revision)) {
		return(LoadResult::DAMAGED);
	}
	if (revision != REVISION) {
		return(LoadResult::OTHER_REVISION);
	}
	if (!reader.Get_Flag(replay.IsKept) || !Get_Header(reader, replay.Header, detail)) {
		return(LoadResult::DAMAGED);
	}
	return(LoadResult::OK);
}


/// <summary>
/// Reads a replay from its bytes. A recording that stops between records, as one does when the
/// game crashed, loads as far as it goes and is not complete.
/// </summary>
LoadResult Parse(std::vector<std::uint8_t> const & bytes, ReplayType & replay, DetailType detail)
{
	replay = ReplayType();

	ReaderClass reader(bytes);
	LoadResult const start = Get_Start(reader, replay, detail);
	if (start != LoadResult::OK) {
		return(start);
	}
	bool cut = false;
	return(Get_Records(reader, replay, detail, false, cut));
}


LoadResult Parse_Live_Header(std::vector<std::uint8_t> const & bytes, ReplayType & replay)
{
	replay = ReplayType();

	ReaderClass reader(bytes);
	LoadResult const start = Get_Start(reader, replay, DetailType::ALL);
	if (start != LoadResult::OK) {
		return(start);
	}
	// The orders of a skirmish are not checked for whose units they move, as those of a network match are.
	bool const is_match = replay.Header.Match != MatchType::SKIRMISH && !replay.Header.SpawnIni.empty();
	return(is_match && reader.At_End() ? LoadResult::OK : LoadResult::DAMAGED);
}


LoadResult Append_Live(std::vector<std::vector<std::uint8_t>> const & pieces, ReplayType & replay, int & decided_frame)
{
	for (std::vector<std::uint8_t> const & piece : pieces) {
		if (piece.empty()) {
			// Decided before anything could be watched, it is watched from the start.
			decided_frame = std::max(Live_End(replay), 0);
			continue;
		}
		if (replay.IsComplete) {
			return(LoadResult::DAMAGED);
		}
		ReaderClass reader(piece);
		bool cut = false;
		LoadResult const result = Get_Records(reader, replay, DetailType::ALL, true, cut);
		if (cut || result != LoadResult::OK) {
			return(LoadResult::DAMAGED);
		}
	}
	return(LoadResult::OK);
}


int Live_End(ReplayType const & replay)
{
	if (replay.IsComplete) {
		return(static_cast<int>(replay.End.Frame));
	}
	return(replay.Hashes.empty() ? -1 : static_cast<int>(replay.Hashes.back().Frame));
}


LoadResult Load(char const * path, ReplayType & replay, DetailType detail)
{
	replay = ReplayType();

	std::error_code error;
	std::uintmax_t const size = std::filesystem::file_size(path, error);
	if (error) {
		return(LoadResult::CANNOT_OPEN);
	}
	if (size > FILE_LIMIT) {
		return(LoadResult::DAMAGED);
	}

	std::string text;
	if (!Read_Disk_File(path, text)) {
		return(LoadResult::CANNOT_OPEN);
	}

	return(Parse(std::vector<std::uint8_t>(text.begin(), text.end()), replay, detail));
}


bool Set_Kept(char const * path, bool kept)
{
	std::FILE * const file = std::fopen(path, "r+b");
	if (file == nullptr) {
		return(false);
	}

	std::uint8_t start[KEPT_OFFSET] = {};
	std::vector<std::uint8_t> expected(MAGIC, MAGIC + sizeof(MAGIC));
	Put_U32_LE(expected, REVISION);
	bool done = std::fread(start, 1, sizeof(start), file) == sizeof(start) && std::memcmp(start, expected.data(), sizeof(start)) == 0
		&& std::fseek(file, static_cast<long>(KEPT_OFFSET), SEEK_SET) == 0 && std::fputc(kept ? 1 : 0, file) != EOF;
	return(std::fclose(file) == 0 && done);
}


char const * Load_Result_Text(LoadResult result)
{
	switch (result) {
		case LoadResult::OK:
			return("The replay was read.");
		case LoadResult::CANNOT_OPEN:
			return("The replay file could not be opened.");
		case LoadResult::NOT_A_REPLAY:
			return("The file is not a replay.");
		case LoadResult::OTHER_REVISION:
			return("The replay is from another version of OpenYR and plays only in that version.");
		case LoadResult::DAMAGED:
			return("The replay file is damaged.");
	}
	return("");
}


std::string Find_Incompatibility(HeaderType const & recorded, HeaderType const & current)
{
	if (recorded.Version != current.Version || recorded.Commit != current.Commit) {
		return("The replay is from another version of OpenYR (build " + Or_None(recorded.Commit) + ") and plays only in that version.");
	}
	if (recorded.Architecture != current.Architecture) {
		return(Difference("the platform", recorded.Architecture, current.Architecture));
	}
	if (recorded.Map != current.Map) {
		return(Difference("the map", recorded.Map, current.Map));
	}
	if (recorded.MapCrc != current.MapCrc) {
		return(Difference("a map file with checksum", Hex_Text(recorded.MapCrc, 8, true), Hex_Text(current.MapCrc, 8, true)));
	}
	if (recorded.RulesCrc != current.RulesCrc) {
		return(Difference("rules with checksum", Hex_Text(recorded.RulesCrc, 8, true), Hex_Text(current.RulesCrc, 8, true)));
	}
	if (recorded.ArtCrc != current.ArtCrc) {
		return(Difference("art rules with checksum", Hex_Text(recorded.ArtCrc, 8, true), Hex_Text(current.ArtCrc, 8, true)));
	}
	if (recorded.AiCrc != current.AiCrc) {
		return(Difference("AI rules with checksum", Hex_Text(recorded.AiCrc, 8, true), Hex_Text(current.AiCrc, 8, true)));
	}
	if (recorded.Mods != current.Mods) {
		return(Difference("the mods", recorded.Mods, current.Mods));
	}
	return(std::string());
}


WriterClass::~WriterClass(void)
{
	Close();
}


/// <summary>
/// Creates the file, writes the header to it and starts the thread that writes the records. The listener gets the header
/// before this returns.
/// </summary>
/// <returns>bool; Is there a file or a listener ready for records?</returns>
bool WriterClass::Open(char const * path, HeaderType const & header, ListenerType listener)
{
	Close();

	std::vector<std::uint8_t> bytes;
	Put_Header(bytes, header);
	if (path != nullptr && !Open_File(path, bytes) && !listener) {
		return(false);
	}
	if (path == nullptr && !listener) {
		return(false);
	}

	LastFrame = 0;
	Listener = std::move(listener);
	if (Listener) {
		Listener(bytes);
	}
	IsOpen = true;
	return(true);
}


bool WriterClass::Open_File(char const * path, std::vector<std::uint8_t> const & header)
{
#if defined(_WIN32)
	// The records name what every player does, so a second copy of the game must not read them during the match.
	File = _fsopen(path, "wb", _SH_DENYRW);
#else
	File = std::fopen(path, "wb");
#endif
	if (File == nullptr) {
		return(false);
	}

	if (std::fwrite(header.data(), 1, header.size(), File) != header.size() || std::fflush(File) != 0) {
		std::fclose(File);
		File = nullptr;
		return(false);
	}

	IsClosing = false;
	Thread = std::thread([this]() { Write_Loop(); });
	return(true);
}


/// <summary>
/// Writes what was handed over until the file is closed. After a failed write the rest is dropped.
/// </summary>
void WriterClass::Write_Loop(void)
{
	bool failed = false;
	while (true) {
		std::vector<std::uint8_t> bytes;
		{
			std::unique_lock<std::mutex> guard(Lock);
			Wake.wait(guard, [this]() { return(IsClosing || !Waiting.empty()); });
			if (Waiting.empty()) {
				return;
			}
			bytes.swap(Waiting);
		}
		if (!failed) {
			failed = std::fwrite(bytes.data(), 1, bytes.size(), File) != bytes.size() || std::fflush(File) != 0;
		}
	}
}


void WriterClass::Send(void)
{
	if (Gathered.empty()) {
		return;
	}
	if (Listener) {
		Listener(Gathered);
	}
	if (File != nullptr) {
		{
			std::lock_guard<std::mutex> guard(Lock);
			Waiting.insert(Waiting.end(), Gathered.begin(), Gathered.end());
		}
		Wake.notify_one();
	}
	Gathered.clear();
}


void WriterClass::Begin_Record(std::uint8_t tag, std::uint32_t frame)
{
	if (Gathered.size() >= GATHER_BYTES) {
		Send();
	}
	Put_U8(Gathered, tag);
	Put_Short(Gathered, frame - LastFrame);
	LastFrame = frame;
}


void WriterClass::Add_Event(EventType const & event)
{
	if (!IsOpen) {
		return;
	}
	Begin_Record(TAG_EVENT, event.Frame);
	Put_U8(Gathered, event.Type);
	Put_Signed_Short(Gathered, static_cast<std::int32_t>(static_cast<std::uint32_t>(event.EventFrame) - event.Frame));
	Put_Signed_Short(Gathered, event.House);
	Put_Short(Gathered, static_cast<std::uint32_t>(event.Data.size()));
	Gathered.insert(Gathered.end(), event.Data.begin(), event.Data.end());
}


/// <summary>
/// Appends a state hash and has the file written up to it, so that a crash loses at most the frames since the last hash.
/// </summary>
void WriterClass::Add_Hash(HashType const & hash)
{
	if (!IsOpen) {
		return;
	}
	Begin_Record(TAG_HASH, hash.Frame);
	Put_U32_LE(Gathered, hash.State);
	Put_U32_LE(Gathered, hash.Targets);
	Send();
}


void WriterClass::Add_Timing(TimingType const & timing)
{
	if (!IsOpen) {
		return;
	}
	Begin_Record(TAG_TIMING, timing.Frame);
	Put_Short(Gathered, timing.FrameSendRate);
	Put_Short(Gathered, timing.MaxAhead);
	Put_Short(Gathered, timing.FrameRate);
}


void WriterClass::Add_Out_Of_Sync(std::uint32_t frame, std::uint32_t houses)
{
	if (!IsOpen) {
		return;
	}
	Begin_Record(TAG_OUT_OF_SYNC, frame);
	Put_U32_LE(Gathered, houses);
	Send();
}


/// <summary>
/// Writes the end record, which names the last whole frame played and the result, and closes the file.
/// </summary>
void WriterClass::Finish(HashType const & end, ResultType result)
{
	if (!IsOpen) {
		return;
	}
	// Counted back from the last record. A match that ran on past its last record gets one more hash first.
	if (end.Frame > LastFrame) {
		Add_Hash(end);
	}
	Put_U8(Gathered, TAG_END);
	Put_Short(Gathered, LastFrame - end.Frame);
	Put_U32_LE(Gathered, end.State);
	Put_U32_LE(Gathered, end.Targets);
	Put_U8(Gathered, static_cast<std::uint8_t>(result));
	Close();
}


/// <summary>
/// Waits until everything is written and closes the file.
/// </summary>
void WriterClass::Close(void)
{
	if (!IsOpen) {
		return;
	}
	Send();
	Listener = nullptr;
	IsOpen = false;
	if (File == nullptr) {
		return;
	}
	{
		std::lock_guard<std::mutex> guard(Lock);
		IsClosing = true;
	}
	Wake.notify_one();
	if (Thread.joinable()) {
		Thread.join();
	}
	std::fclose(File);
	File = nullptr;
}

}
