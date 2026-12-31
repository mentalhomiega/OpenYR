/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the replay file: what a recording keeps and returns, how a crashed or damaged file is
// read, and which differences between a recording and the running game refuse a replay.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "replayfile.h"
#include "testscratch.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


ReplayFile::HeaderType Sample_Header(void)
{
	ReplayFile::HeaderType header;
	header.Version = 0x010203;
	header.Commit = "0123abcd";
	header.Modified = true;
	header.Architecture = "x86";
	header.Map = "XMP29U2.MAP";
	header.MapCrc = 0xD268FEC1u;
	header.RulesCrc = 0xFB02517Eu;
	header.ArtCrc = 0x30F9704Bu;
	header.AiCrc = 0x9493423Eu;
	header.Mods = "none";
	header.Seed = 0xFFFFFFFEu;
	header.GameSpeed = 1;
	header.HashInterval = 30;
	header.LocalHouse = -1;
	header.MapTitle = "Dustbowl";
	header.Recorded = 1790000000u;
	header.Players = {{"Tester", false, false, 0, 3, 5, 0x2u}, {"Hard AI", true}, {"Eve", false, true, 2, 0, -1, 0}};
	header.SpawnIni = "[Settings]\r\nScenario=XMP29U2.MAP\r\nSeed=1\r\n";
	header.Match = ReplayFile::MatchType::LAN;
	header.File = "XMP29U2-20261222-101010.rep";
	for (int index = 0; index < 5000; index++) {
		header.MapBytes.push_back(static_cast<std::uint8_t>(index % 7));
	}
	return(header);
}


std::vector<std::uint8_t> Read_File(char const * path)
{
	std::vector<std::uint8_t> bytes;
	std::FILE * file = std::fopen(path, "rb");
	if (file == nullptr) {
		return(bytes);
	}
	int c = 0;
	while ((c = std::fgetc(file)) != EOF) {
		bytes.push_back(static_cast<std::uint8_t>(c));
	}
	std::fclose(file);
	return(bytes);
}


std::string Temp_Path(void)
{
	return(TestScratch::File("replayfile-contract.rep").string());
}


// Writes a recording of two events and two hashes, with an end record when asked.
void Write_Sample(std::string const & path, bool finish, ReplayFile::ResultType result = ReplayFile::ResultType::WON)
{
	ReplayFile::WriterClass writer;
	Check(writer.Open(path.c_str(), Sample_Header()), "a recording opens its file");

	ReplayFile::EventType place;
	place.Frame = 300;
	place.Type = 10;
	place.EventFrame = 299;
	place.House = 2;
	place.Data = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
	writer.Add_Event(place);

	ReplayFile::HashType hash;
	hash.Frame = 300;
	hash.State = 0xAABBCCDDu;
	hash.Targets = 0x11223344u;
	writer.Add_Hash(hash);

	ReplayFile::EventType text;
	text.Frame = 301;
	text.Type = 44;
	text.EventFrame = 301;
	text.House = 0;
	text.Data = {0, 0x68, 0x69};
	writer.Add_Event(text);

	ReplayFile::TimingType timing;
	timing.Frame = 301;
	timing.FrameSendRate = 4;
	timing.MaxAhead = 300;
	timing.FrameRate = 60;
	writer.Add_Timing(timing);
	writer.Add_Out_Of_Sync(320, 0x4);

	hash.Frame = 330;
	hash.State = 5;
	hash.Targets = 6;
	writer.Add_Hash(hash);

	if (finish) {
		hash.Frame = 345;
		hash.State = 7;
		hash.Targets = 8;
		writer.Finish(hash, result);
	}
}

}


int main(void)
{
	std::string const path = Temp_Path();

	/*
	 * A finished recording reads back with every field it was given, in the order it was written.
	 */
	{
		Write_Sample(path, true);

		ReplayFile::ReplayType replay;
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK, "a finished recording loads");

		ReplayFile::HeaderType const sample = Sample_Header();
		ReplayFile::HeaderType const & got = replay.Header;
		Check(got.Version == sample.Version && got.Commit == sample.Commit && got.Modified && got.Architecture == "x86",
			"the build identity is kept");
		Check(got.Map == sample.Map && got.MapCrc == sample.MapCrc && got.RulesCrc == sample.RulesCrc
			&& got.ArtCrc == sample.ArtCrc && got.AiCrc == sample.AiCrc && got.Mods == "none", "the map and data identity is kept");
		Check(got.Seed == 0xFFFFFFFEu && got.GameSpeed == 1 && got.HashInterval == 30 && got.LocalHouse == -1,
			"the seed, speed, hash interval and house are kept, negative values included");
		Check(got.SpawnIni == sample.SpawnIni, "the launch file text is kept with its line breaks");
		Check(got.MapTitle == "Dustbowl" && got.Recorded == 1790000000u, "the map title and the recording time are kept");
		Check(got.Players.size() == 3 && got.Players[0].Name == "Tester" && !got.Players[0].IsComputer
			&& got.Players[1].Name == "Hard AI" && got.Players[1].IsComputer && !got.Players[1].IsSpectator && got.Players[2].IsSpectator,
			"the seats are kept with their names and kinds");
		Check(got.Players.size() == 3 && got.Players[0].House == 0 && got.Players[0].Country == 3 && got.Players[0].Color == 5
			&& got.Players[0].Allies == 2 && got.Players[1].Country == -1 && got.Players[2].Color == -1, "a seat keeps its house, country, color and allies");
		Check(got.Match == ReplayFile::MatchType::LAN && got.File == sample.File, "the kind of match and the file's own name are kept");
		Check(got.MapBytes == sample.MapBytes && got.MapSize == 5000, "the map in the file comes back as it was");
		Check(Read_File(path.c_str()).size() < 1500, "the map is kept packed");

		// Finishing after the last hash writes one more hash for the last frame.
		Check(replay.Events.size() == 2 && replay.EventCount == 2 && replay.Hashes.size() == 3 && replay.LastFrame == 345, "each event and hash is read");
		Check(replay.Timings.size() == 1 && replay.Timings[0].Frame == 301 && replay.Timings[0].BeforeEvent == 2 && replay.Timings[0].FrameSendRate == 4
			&& replay.Timings[0].MaxAhead == 300 && replay.Timings[0].FrameRate == 60, "a change of the network timing keeps its place among the events");
		Check(replay.OutOfSyncFrame == 320 && replay.OutOfSyncHouses == 4, "the frame the match was found out of sync on is kept");
		Check(!replay.IsKept, "a new recording is not marked to keep");

		ReplayFile::ReplayType summary;
		Check(ReplayFile::Load(path.c_str(), summary, ReplayFile::DetailType::SUMMARY) == ReplayFile::LoadResult::OK && summary.Events.empty()
			&& summary.Hashes.empty() && summary.Header.MapBytes.empty() && summary.Header.MapSize == 5000 && summary.EventCount == 2
			&& summary.LastFrame == 345 && summary.IsComplete && summary.Result == ReplayFile::ResultType::WON && summary.OutOfSyncFrame == 320
			&& summary.Header.Players.size() == 3, "a summary has everything but the records and the map");

		Check(ReplayFile::Set_Kept(path.c_str(), true) && ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && replay.IsKept
			&& replay.Events.size() == 2 && replay.IsComplete, "the kept mark is written into the file and changes nothing else");
		Check(ReplayFile::Set_Kept(path.c_str(), false) && ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && !replay.IsKept,
			"the mark can be taken off");
		Check(replay.Events[0].Frame == 300 && replay.Events[0].Type == 10 && replay.Events[0].EventFrame == 299
			&& replay.Events[0].House == 2 && replay.Events[0].Data.size() == 12 && replay.Events[0].Data[11] == 12,
			"an event keeps its frame, type, own frame, house and payload");
		Check(replay.Events[1].Frame == 301 && replay.Events[1].Data.size() == 3 && replay.Events[1].Data[1] == 0x68,
			"events keep the order they ran in");
		Check(replay.Hashes[0].Frame == 300 && replay.Hashes[0].State == 0xAABBCCDDu && replay.Hashes[0].Targets == 0x11223344u,
			"a hash keeps both of its words");
		Check(replay.IsComplete && replay.End.Frame == 345 && replay.End.State == 7 && replay.End.Targets == 8,
			"the end record names the last frame and its hash");
		Check(replay.Result == ReplayFile::ResultType::WON, "the end record keeps the result");
	}

	/*
	 * A match that stopped inside a frame has events after its last whole frame, and its end names that frame. Frames,
	 * houses and payloads of every size survive the short number forms.
	 */
	{
		ReplayFile::WriterClass writer;
		writer.Open(path.c_str(), ReplayFile::HeaderType());
		ReplayFile::HashType hash;
		hash.Frame = 200000;
		writer.Add_Hash(hash);
		ReplayFile::EventType event;
		event.Frame = 200001;
		event.EventFrame = -5;
		event.House = -2;
		event.Data.assign(1000, 9);
		writer.Add_Event(event);
		event.EventFrame = 0x7FFFFFFF;
		event.House = 0x7FFFFFFF;
		event.Data.clear();
		writer.Add_Event(event);
		writer.Finish(hash);

		ReplayFile::ReplayType replay;
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && replay.IsComplete && replay.End.Frame == 200000
			&& replay.LastFrame == 200000 && replay.Hashes.size() == 1, "a match stopped inside a frame ends with the frame before it");
		Check(replay.Events.size() == 2 && replay.Events[0].Frame == 200001 && replay.Events[0].EventFrame == -5 && replay.Events[0].House == -2
			&& replay.Events[0].Data.size() == 1000 && replay.Events[1].EventFrame == 0x7FFFFFFF && replay.Events[1].House == 0x7FFFFFFF
			&& replay.Events[1].Data.empty(), "large and negative fields of an event survive");
	}

	/*
	 * A listener gets the same bytes as the file, and a replay grown from them block by block is the replay in the file.
	 */
	{
		std::vector<std::vector<std::uint8_t>> pieces;
		auto listen = [&pieces](std::vector<std::uint8_t> const & bytes) { pieces.push_back(bytes); };
		auto record = [&](char const * file) {
			ReplayFile::WriterClass writer;
			pieces.clear();
			bool const opened = writer.Open(file, Sample_Header(), listen);
			for (std::uint32_t frame = 1; frame <= 90; frame++) {
				ReplayFile::EventType event;
				event.Frame = frame;
				event.Data = {1, 2, 3};
				writer.Add_Event(event);
				if (frame % 30 == 0) {
					ReplayFile::HashType hash;
					hash.Frame = frame;
					hash.State = frame * 7;
					writer.Add_Hash(hash);
				}
			}
			ReplayFile::HashType end;
			end.Frame = 90;
			writer.Finish(end, ReplayFile::ResultType::WON);
			return(opened && !writer.Is_Open());
		};

		bool const recorded = record(path.c_str());
		std::vector<std::uint8_t> together;
		for (auto const & piece : pieces) {
			together.insert(together.end(), piece.begin(), piece.end());
		}
		Check(recorded && pieces.size() >= 5 && together == Read_File(path.c_str()), "a listener gets the bytes of the file");

		Check(record(nullptr) && pieces.size() >= 5, "a recording without a file reaches its listener");

		ReplayFile::ReplayType whole;
		ReplayFile::ReplayType grown;
		ReplayFile::Parse(together, whole);
		int decided = -1;
		std::vector<std::vector<std::uint8_t>> const records(pieces.begin() + 1, pieces.end());
		bool const appended = ReplayFile::Parse_Live_Header(pieces[0], grown) == ReplayFile::LoadResult::OK && ReplayFile::Live_End(grown) == -1
			&& ReplayFile::Append_Live({records[0]}, grown, decided) == ReplayFile::LoadResult::OK && ReplayFile::Live_End(grown) == 30
			&& ReplayFile::Append_Live({records.begin() + 1, records.end()}, grown, decided) == ReplayFile::LoadResult::OK && decided == -1;
		Check(appended && grown.IsComplete && grown.Events.size() == whole.Events.size() && grown.Hashes.size() == whole.Hashes.size()
			&& grown.LastFrame == whole.LastFrame && grown.Events.back().Frame == whole.Events.back().Frame
			&& grown.Hashes.back().State == whole.Hashes.back().State, "blocks added one by one make the whole replay");
		Check(ReplayFile::Append_Live({records[0]}, grown, decided) == ReplayFile::LoadResult::DAMAGED, "nothing may follow the closing record");

		ReplayFile::Parse_Live_Header(pieces[0], grown);
		std::vector<std::uint8_t> cut = records[0];
		cut.pop_back();
		Check(ReplayFile::Append_Live({cut}, grown, decided) == ReplayFile::LoadResult::DAMAGED, "a block that stops inside a record is damaged");

		// An empty piece stands where the match was decided, also when it comes with the first records.
		ReplayFile::Parse_Live_Header(pieces[0], grown);
		ReplayFile::Append_Live({records[0], {}, records[1]}, grown, decided);
		Check(decided == 30 && ReplayFile::Live_End(grown) == 60, "the frame a match was decided on is told");
		ReplayFile::Parse_Live_Header(pieces[0], grown);
		decided = -1;
		ReplayFile::Append_Live({{}, records[0]}, grown, decided);
		Check(decided == 0, "a match decided before anything arrived counts as decided at its start");

		// What another machine sends as the start of a match has to be one.
		Check(ReplayFile::Parse_Live_Header(together, grown) == ReplayFile::LoadResult::DAMAGED, "a live header with records behind it is refused");
		auto header_of = [&](ReplayFile::HeaderType const & header) {
			pieces.clear();
			ReplayFile::WriterClass().Open(nullptr, header, listen);
			return(ReplayFile::Parse_Live_Header(pieces[0], grown));
		};
		ReplayFile::HeaderType header = Sample_Header();
		Check(header_of(header) == ReplayFile::LoadResult::OK, "the header of a LAN match is taken");
		header.Match = ReplayFile::MatchType::SKIRMISH;
		Check(header_of(header) == ReplayFile::LoadResult::DAMAGED, "a skirmish is not, since its orders are not checked for whose units they move");
		header = Sample_Header();
		header.SpawnIni.clear();
		Check(header_of(header) == ReplayFile::LoadResult::DAMAGED, "nor is a match without its launch text");

		// Seven bytes make an event that takes far more in memory, and all events of a frame run in one pass.
		auto flood = [&](std::size_t count, std::uint8_t passed, std::vector<std::uint8_t> const & record) {
			std::vector<std::uint8_t> piece;
			for (std::size_t index = 0; index < count; index++) {
				piece.push_back(record[0]);
				piece.push_back(passed);
				piece.insert(piece.end(), record.begin() + 1, record.end());
			}
			grown = ReplayFile::ReplayType();
			return(ReplayFile::Append_Live({piece}, grown, decided));
		};
		std::vector<std::uint8_t> const event = {'E', 1, 0, 0, 0};
		std::vector<std::uint8_t> const timing = {'T', 1, 1, 1};
		Check(flood(ReplayFile::LIVE_FRAME_RECORD_LIMIT, 0, event) == ReplayFile::LoadResult::OK, "a frame may have many events");
		Check(flood(ReplayFile::LIVE_FRAME_RECORD_LIMIT + 1, 0, event) == ReplayFile::LoadResult::DAMAGED, "but not any number of them");
		Check(flood(ReplayFile::LIVE_RECORD_LIMIT, 1, event) == ReplayFile::LoadResult::OK, "a match may have very many events");
		Check(flood(ReplayFile::LIVE_RECORD_LIMIT + 1, 1, event) == ReplayFile::LoadResult::DAMAGED
			&& grown.Events.size() == ReplayFile::LIVE_RECORD_LIMIT, "but not any number of them either");
		Check(flood(ReplayFile::LIVE_FRAME_RECORD_LIMIT + 1, 0, timing) == ReplayFile::LoadResult::DAMAGED, "and the same goes for timings");
		Check(!ReplayFile::WriterClass().Open(nullptr, Sample_Header()), "a recording needs a file or a listener");
	}

#if defined(_WIN32)
	/*
	 * Nobody can read a recording while the match runs, and everybody can once it is closed.
	 */
	{
		ReplayFile::WriterClass writer;
		writer.Open(path.c_str(), Sample_Header());
		writer.Add_Hash(ReplayFile::HashType());
		ReplayFile::ReplayType replay;
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::CANNOT_OPEN, "a recording in progress cannot be opened");
		writer.Close();
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK, "a closed recording can");
	}
#endif

	/*
	 * The result is kept as written, and a recording that has none reads as unknown.
	 */
	{
		ReplayFile::ReplayType replay;
		Write_Sample(path, true, ReplayFile::ResultType::LOST);
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && replay.Result == ReplayFile::ResultType::LOST,
			"a lost match is read back as lost");
		Write_Sample(path, true, ReplayFile::ResultType::UNKNOWN);
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && replay.IsComplete
			&& replay.Result == ReplayFile::ResultType::UNKNOWN, "a match left before it was decided has no result");
		Write_Sample(path, false);
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK && replay.Result == ReplayFile::ResultType::UNKNOWN,
			"a recording with no end record has no result");
	}

	/*
	 * A recording that stopped without its end record is read as far as it goes and is not complete.
	 */
	{
		Write_Sample(path, false);

		ReplayFile::ReplayType replay;
		Check(ReplayFile::Load(path.c_str(), replay) == ReplayFile::LoadResult::OK, "a recording with no end record loads");
		Check(!replay.IsComplete && replay.Events.size() == 2 && replay.Hashes.size() == 2, "it is incomplete and keeps its records");

		// Cut the file in the middle of the last record.
		std::vector<std::uint8_t> bytes = Read_File(path.c_str());
		bytes.resize(bytes.size() - 5);
		ReplayFile::ReplayType cut;
		Check(ReplayFile::Parse(bytes, cut) == ReplayFile::LoadResult::OK, "a file cut inside a record loads");
		Check(cut.Events.size() == 2 && cut.Hashes.size() == 1, "the record that was cut is dropped and the others stay");
	}

	/*
	 * Files that are not replays, or that no reader here understands, are refused with a reason.
	 */
	{
		ReplayFile::ReplayType replay;
		Check(ReplayFile::Load("no\\such\\replay.rep", replay) == ReplayFile::LoadResult::CANNOT_OPEN, "a missing file cannot be opened");

		std::vector<std::uint8_t> text = {0x68, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x77, 0x6F, 0x72, 0x6C, 0x64, 0x21};
		Check(ReplayFile::Parse(text, replay) == ReplayFile::LoadResult::NOT_A_REPLAY, "other data is not a replay");
		Check(ReplayFile::Parse({}, replay) == ReplayFile::LoadResult::NOT_A_REPLAY, "an empty file is not a replay");

		Write_Sample(path, true);
		std::vector<std::uint8_t> bytes = Read_File(path.c_str());

		std::vector<std::uint8_t> other = bytes;
		other[8] = static_cast<std::uint8_t>(ReplayFile::REVISION + 1);
		Check(ReplayFile::Parse(other, replay) == ReplayFile::LoadResult::OTHER_REVISION, "another revision is refused");

		std::vector<std::uint8_t> older = bytes;
		older[8] = 2;
		Check(ReplayFile::Parse(older, replay) == ReplayFile::LoadResult::OTHER_REVISION, "a revision 2 replay is refused");

		std::vector<std::uint8_t> header_cut(bytes.begin(), bytes.begin() + 40);
		Check(ReplayFile::Parse(header_cut, replay) == ReplayFile::LoadResult::DAMAGED, "a file cut inside its header is damaged");

		std::vector<std::uint8_t> bad_tag = bytes;
		bad_tag.push_back(0x3F);
		Check(ReplayFile::Parse(bad_tag, replay) == ReplayFile::LoadResult::DAMAGED, "a record with an unknown tag is damaged");

		std::vector<std::uint8_t> after_end = bytes;
		after_end.push_back(0x45);
		Check(ReplayFile::Parse(after_end, replay) == ReplayFile::LoadResult::DAMAGED, "data after the end record is damaged");

		// A replay may come from anyone: a file cut anywhere, or with any byte changed, gives an answer and no crash.
		bool settled = true;
		for (std::size_t length = 0; length < bytes.size(); length++) {
			std::vector<std::uint8_t> const cut(bytes.begin(), bytes.begin() + length);
			ReplayFile::LoadResult const result = ReplayFile::Parse(cut, replay);
			settled = settled && !(result == ReplayFile::LoadResult::OK && replay.IsComplete);
		}
		Check(settled, "a file cut at any place is refused or read as unfinished");

		int refused = 0;
		for (std::size_t place = 13; place < bytes.size(); place++) {
			for (std::uint8_t change : {0x01, 0x80, 0xFF}) {
				std::vector<std::uint8_t> broken = bytes;
				broken[place] ^= change;
				refused += ReplayFile::Parse(broken, replay) != ReplayFile::LoadResult::OK ? 1 : 0;
			}
		}
		Check(refused > 0, "a file with a changed byte is read or refused without a crash");

		// A length field that claims more than the file holds takes no memory.
		std::vector<std::uint8_t> huge = bytes;
		huge[17] = huge[18] = huge[19] = huge[20] = 0xFF;
		Check(ReplayFile::Parse(huge, replay) == ReplayFile::LoadResult::DAMAGED, "a length past the end of the file is damaged");
	}

	/*
	 * A replay plays only on the build and data it was made with.
	 */
	{
		ReplayFile::HeaderType const recorded = Sample_Header();
		ReplayFile::HeaderType current = recorded;
		Check(ReplayFile::Find_Incompatibility(recorded, current).empty(), "the same build and data play the replay");

		current.Modified = false;
		Check(ReplayFile::Find_Incompatibility(recorded, current).empty(), "the modified flag does not refuse it");

		current = recorded;
		current.Architecture = "x64";
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("platform x86") != std::string::npos,
			"another platform refuses it, as the two platforms play different games");

		current = recorded;
		current.Commit = "feedf00d";
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("another version of OpenYR (build 0123abcd)") != std::string::npos,
			"another commit refuses it and names the build that made the replay");

		current = recorded;
		current.Version = 0x010204;
		Check(!ReplayFile::Find_Incompatibility(recorded, current).empty(), "another version refuses it");

		current = recorded;
		current.Map = "OTHER.MAP";
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("OTHER.MAP") != std::string::npos, "another map refuses it");

		current = recorded;
		current.MapCrc++;
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("map file") != std::string::npos, "a changed map file refuses it");

		current = recorded;
		current.RulesCrc++;
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("rules") != std::string::npos, "changed rules refuse it");

		current = recorded;
		current.ArtCrc++;
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("art") != std::string::npos, "changed art rules refuse it");

		current = recorded;
		current.AiCrc++;
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("AI") != std::string::npos, "changed AI rules refuse it");

		current = recorded;
		current.Mods = "extra=00000001";
		Check(ReplayFile::Find_Incompatibility(recorded, current).find("mods") != std::string::npos, "other mods refuse it");
	}

	std::remove(path.c_str());

	if (Failures != 0) {
		std::printf("%d check(s) failed\n", Failures);
		return(1);
	}
	std::printf("all checks passed\n");
	return(0);
}
