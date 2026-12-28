/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the list of replays: the files it picks up, their order, what each row carries and how a file that
// is not a replay is listed.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "replayfile.h"
#include "replaylist.h"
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


void Write_Replay(std::string const & path, std::uint32_t recorded, char const * title, ReplayFile::ResultType result, bool finish)
{
	ReplayFile::HeaderType header;
	header.Version = 1;
	header.Commit = "abc";
	header.Map = "XMP29U2.MAP";
	header.MapTitle = title;
	header.Recorded = recorded;
	header.GameSpeed = 1;
	header.Players = {{"Tester", false}, {"Hard AI", true}, {"Easy AI", true}};
	header.SpawnIni = "[Settings]\n";

	ReplayFile::WriterClass writer;
	writer.Open(path.c_str(), header);

	ReplayFile::HashType hash;
	hash.Frame = 30;
	writer.Add_Hash(hash);
	if (finish) {
		hash.Frame = 3599;
		writer.Finish(hash, result);
	} else {
		writer.Close();
	}
}


// Writes a recording that named its own file, unless it was renamed afterwards.
void Write_Named(std::filesystem::path const & folder, char const * name, std::uint32_t recorded, char const * now = nullptr)
{
	ReplayFile::HeaderType header;
	header.File = name;
	header.Recorded = recorded;
	header.SpawnIni = std::string(1000, 'x');

	ReplayFile::WriterClass writer;
	writer.Open((folder / (now != nullptr ? now : name)).string().c_str(), header);
	writer.Finish(ReplayFile::HashType());
}


void Check_Prune(std::filesystem::path const & folder)
{
	std::filesystem::create_directories(folder);
	Write_Named(folder, "a.rep", 100);
	Write_Named(folder, "b.rep", 200);
	Write_Named(folder, "c.rep", 300);
	Write_Named(folder, "d.rep", 400);
	Write_Named(folder, "e.rep", 50, "final.rep");
	Write_Named(folder, "f.rep", 60);
	Check(ReplayFile::Set_Kept((folder / "f.rep").string().c_str(), true), "a recording takes the kept mark");
	{
		std::ofstream(folder / "old.rep", std::ios::binary) << "OYRREPLY" << std::string("\2\0\0\0", 4);
	}
	Check(!ReplayFile::Set_Kept((folder / "old.rep").string().c_str(), true), "a replay of another revision takes no mark");

	Check(ReplayList::Prune(folder.string(), 10, 1000000).empty(), "nothing is deleted while there is room");
	std::vector<std::string> const deleted = ReplayList::Prune(folder.string(), 2, 1000000);
	Check(deleted.size() == 2 && deleted[0] == "b.rep" && deleted[1] == "a.rep", "the oldest recordings go first");
	Check(std::filesystem::exists(folder / "c.rep") && std::filesystem::exists(folder / "d.rep"), "the newest recordings stay");
	Check(std::filesystem::exists(folder / "final.rep"), "a renamed recording is never deleted");
	Check(std::filesystem::exists(folder / "f.rep"), "a recording marked to keep is never deleted");
	Check(std::filesystem::exists(folder / "old.rep"), "a file this build cannot read is never deleted");

	std::vector<std::string> const large = ReplayList::Prune(folder.string(), 10, 100);
	Check(large.size() == 1 && large[0] == "c.rep" && std::filesystem::exists(folder / "d.rep"),
		"too many bytes delete the older recordings, and the newest stays whatever its size");
	Check(ReplayFile::Set_Kept((folder / "f.rep").string().c_str(), false) && ReplayList::Prune(folder.string(), 1, 1000000).size() == 1
		&& !std::filesystem::exists(folder / "f.rep"), "a recording whose mark was taken off can be deleted");
}

}


int main(void)
{
	std::filesystem::path const folder = TestScratch::Folder("replaylist");

	Write_Replay((folder / "older.rep").string(), 4000000000u, "Dustbowl", ReplayFile::ResultType::LOST, true);
	Write_Replay((folder / "newer.REP").string(), 4000003600u, "The Alamo (2)", ReplayFile::ResultType::WON, true);
	Write_Replay((folder / "crashed.rep").string(), 4000001800u, "Hills", ReplayFile::ResultType::UNKNOWN, false);
	{
		std::ofstream junk(folder / "junk.rep", std::ios::binary);
		junk << "this is not a replay";
		std::ofstream other(folder / "notes.txt");
		other << "not listed";
	}

	std::vector<ReplayList::EntryType> const entries = ReplayList::Scan(folder.string());
	Check(entries.size() == 4, "every .rep file is listed and no other file");
	Check(entries.size() == 4 && entries[0].File == "newer.REP" && entries[1].File == "crashed.rep" && entries[2].File == "older.rep",
		"recordings are listed newest first, whatever the case of the extension");
	Check(entries.size() == 4 && entries[0].Header.MapTitle == "The Alamo (2)" && entries[0].Result == ReplayFile::ResultType::WON
		&& entries[0].IsComplete && entries[0].Frames == 3599, "a finished recording lists its title, result and length");
	Check(entries.size() == 4 && !entries[1].IsComplete && entries[1].Frames == 30 && entries[1].Result == ReplayFile::ResultType::UNKNOWN,
		"a recording with no end reaches the frame of its last hash");
	Check(entries.size() == 4 && entries[2].Result == ReplayFile::ResultType::LOST, "a lost match lists as lost");
	Check(entries.size() == 4 && entries[3].File == "junk.rep" && entries[3].Load == ReplayFile::LoadResult::NOT_A_REPLAY,
		"a file that is not a replay is listed last with its reason");

	Check(ReplayList::Scan((folder / "missing").string()).empty(), "a folder that is not there lists nothing");

	Check(entries.size() == 4 && ReplayList::Describe_Players(entries[0].Header) == "Tester vs Hard AI, Easy AI", "the seats name the people, then the computers");
	ReplayFile::HeaderType shared = entries[0].Header;
	shared.Players = {{"Tester", false}, {"Classic", true}, {"Improved", true}, {"Classic", true}};
	Check(ReplayList::Describe_Players(shared) == "Tester vs Classic 1, Improved, Classic 2", "computers that share a name are numbered");
	ReplayFile::HeaderType alone;
	alone.Players = {{"Solo", false}};
	Check(ReplayList::Describe_Players(alone) == "Solo", "a game with no computer lists the person alone");

	ReplayFile::HeaderType people;
	people.Players = {{"Ann", false}, {"Eve", false, true}, {"Bob", false}};
	Check(ReplayList::Describe_Players(people) == "Ann, Bob", "a match of people lists them without the spectators");

	Check_Prune(folder / "prune");

	Check(ReplayList::Format_Length(0) == "0:00" && ReplayList::Format_Length(59) == "0:59" && ReplayList::Format_Length(754) == "12:34"
		&& ReplayList::Format_Length(3600) == "1:00:00" && ReplayList::Format_Length(3725) == "1:02:05", "lengths read as m:ss and h:mm:ss");
	Check(ReplayList::Format_Date(0).empty() && ReplayList::Format_Date(1790000000u).size() == 16, "a date is 16 characters, and none for zero");

	std::filesystem::remove_all(folder);

	if (Failures != 0) {
		std::printf("%d check(s) failed\n", Failures);
		return(1);
	}
	std::printf("all checks passed\n");
	return(0);
}
