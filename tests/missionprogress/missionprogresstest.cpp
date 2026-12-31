// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors

// The mission progress record: the INI reader and writer that keeps it, and the won missions with the hardest difficulty each was
// won on. Files go in a scratch folder of this run.

#include "testscratch.h"
#include "ui/uimissionprogress.h"
#include "ui/uiuserfile.h"

#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{

int Failures = 0;

void Expect(bool ok, char const * what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		Failures++;
	}
}

void Put_File(std::filesystem::path const & path, std::string const & text)
{
	std::ofstream(path, std::ios::binary) << text;
}

std::string Get_File(std::filesystem::path const & path)
{
	std::ifstream in(path, std::ios::binary);
	return(std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()));
}


void Test_File_Format(std::filesystem::path const & folder)
{
	UIUserFileClass file;
	Expect(file.Parse("; a note\r\n[Format]\r\nVersion = 1\r\n\r\n[Won]\r\n1=all01umd.map\r\n"), "an INI file with comments and CRLF parses");
	Expect(file.Find("format", "VERSION") != nullptr && *file.Find("format", "VERSION") == "1", "names match without regard to case");
	Expect(file.Find("Won", "2") == nullptr, "a key that is not there is not found");

	UIUserFileClass bad;
	Expect(!bad.Parse("Version=1\n"), "a key before any section is damage");
	Expect(!bad.Parse("[Won\n1=a\n"), "a section that is not closed is damage");
	Expect(!bad.Parse("[Won]\njust text\n"), "a line with no equals sign is damage");
	Expect(!bad.Parse("[Won]\n=1\n"), "a key with no name is damage");
	Expect(bad.Sections.empty(), "a file that does not parse is left empty");

	UIUserFileClass again;
	Expect(again.Parse(file.Write()) && again.Write() == file.Write(), "written text reads back the same");

	long long count = 0;
	Expect(UI_User_File_Parse_Count("12", count) && count == 12, "a count reads");
	Expect(!UI_User_File_Parse_Count("-1", count) && !UI_User_File_Parse_Count("1x", count) && !UI_User_File_Parse_Count("", count)
		&& !UI_User_File_Parse_Count(" 1", count) && !UI_User_File_Parse_Count("99999999999999999999", count), "a count with a sign, letters, spaces or no room is refused");

	std::string const path = (folder / "Record.ini").string();
	UIUserFileClass read;
	Expect(UI_User_File_Read(path, read) == UIUserFileRead::MISSING, "a file that is not there is missing");
	Expect(UI_User_File_Write(path, file) && UI_User_File_Read(path, read) == UIUserFileRead::OK, "a written file reads back");
	Expect(!std::filesystem::exists(path + ".tmp"), "the temporary file is gone after a write");
	Put_File(path, "[Won]\nnonsense\n");
	Expect(UI_User_File_Read(path, read) == UIUserFileRead::DAMAGED, "a damaged file is reported");

	std::string const first = UI_User_File_Set_Aside(path);
	Expect(first == path + ".damaged" && std::filesystem::exists(first) && !std::filesystem::exists(path), "a damaged file is moved to a .damaged name");
	Put_File(path, "[Won]\nmore nonsense\n");
	std::string const second = UI_User_File_Set_Aside(path);
	Expect(second == path + ".damaged2" && Get_File(first) == "[Won]\nnonsense\n", "a second damaged file takes the next name and the first stays");

	Put_File(path, "settings without a section\n");
	std::string const third = UI_User_File_Keep_Unreadable(path);
	Expect(third == path + ".damaged3" && Get_File(third) == "settings without a section\n", "a file its reader found nothing in is kept under another name");
	Put_File(path, "");
	Expect(UI_User_File_Keep_Unreadable(path).empty() && std::filesystem::exists(path), "an empty file stays, as it holds nothing to keep");
	std::filesystem::remove(path);
	Expect(UI_User_File_Keep_Unreadable(path).empty(), "a missing file is not set aside");
}


void Test_Progress(std::filesystem::path const & folder)
{
	// What the first version wrote: the format line and the won maps, nothing else.
	UIUserFileClass old;
	Expect(old.Parse("[Format]\nVersion=1\n\n[Won]\n1=all01umd.map\n2=sov02umd.map\n"), "an old progress file parses");
	UIMissionProgressClass progress;
	Expect(progress.Load(old) && progress.Count() == 2, "an old progress file loads");
	Expect(progress.Is_Won("ALL01UMD.MAP") && progress.Level("all01umd.map") == UIMissionProgressClass::LEVEL_UNKNOWN,
		"an old file's missions are won with no difficulty");

	Expect(progress.Note_Won("all01umd.map", 0), "a level raises an unknown one");
	Expect(progress.Note_Won("ALL01UMD.MAP", 2) && progress.Level("all01umd.map") == 2, "a harder win replaces an easier one");
	Expect(!progress.Note_Won("all01umd.map", 0) && progress.Level("all01umd.map") == 2, "an easier win later keeps the harder level");
	Expect(!progress.Note_Won("all01umd.map", UIMissionProgressClass::LEVEL_UNKNOWN) && progress.Level("all01umd.map") == 2, "a win with no level keeps the level");
	Expect(progress.Note_Won("new.map", 1) && progress.Is_Won("new.map") && progress.Level("new.map") == 1, "a new win is recorded with its level");
	Expect(!progress.Is_Won("other.map"), "a map not won is not won");
	Expect(!progress.Note_Won("", 1), "a win with no map is passed over");

	std::string const path = (folder / "MissionProgress.ini").string();
	Expect(UI_User_File_Write(path, progress.Save()), "the record is written");
	UIMissionProgressClass loaded;
	std::string aside;
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Count() == 3, "the record loads again");
	Expect(loaded.Level("all01umd.map") == 2 && loaded.Level("new.map") == 1 && loaded.Level("sov02umd.map") == UIMissionProgressClass::LEVEL_UNKNOWN,
		"the levels survive the file");
	Expect(Get_File(path).find("[Won]") != std::string::npos, "the Won list stays for an older game to read");

	progress.Clear();
	Expect(progress.Count() == 0 && !progress.Is_Won("new.map"), "clearing forgets the missions");
	Expect(UI_User_File_Write(path, progress.Save()) && UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Count() == 0,
		"a cleared record is written and loads empty");

	Put_File(path, "[Won]\n1=a.map\n[Difficulty]\na.map=hard\n");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::SET_ASIDE && loaded.Count() == 0, "a level that is no number sets the file aside");
	Expect(std::filesystem::exists(aside) && !std::filesystem::exists(path), "the damaged progress file is kept under another name");
	Put_File(path, "[Won]\n1=a.map\n[Difficulty]\na.map=40\n");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::SET_ASIDE, "a level beyond the highest sets the file aside");
	Put_File(path, "garbage with no sections\n");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::SET_ASIDE, "text that is no INI file sets the file aside");
	Expect(UI_User_File_Load_Record((folder / "None.ini").string(), loaded, aside) == UIUserFileLoad::MISSING, "a missing file is not damage");
}


// A mission pack's win is kept under the pack's folder name before the map, so two packs' maps of one name do not share a star,
// and a file written before packs keeps its plain keys.
void Test_Pack_Keys(std::filesystem::path const & folder)
{
	UIMissionProgressClass progress;
	Expect(progress.Note_Won("PackA/mission01.map", 1), "a pack's win is recorded");
	Expect(progress.Is_Won("packa/MISSION01.MAP") && !progress.Is_Won("PackB/mission01.map") && !progress.Is_Won("mission01.map"),
		"the same map name in another pack, or in the main game, is not won");
	Expect(progress.Note_Won("mission01.map", 2) && progress.Level("PackA/mission01.map") == 1 && progress.Level("mission01.map") == 2,
		"the main game's win keeps its own level");

	std::string const path = (folder / "PackProgress.ini").string();
	Expect(UI_User_File_Write(path, progress.Save()), "a record with pack keys is written");
	UIMissionProgressClass loaded;
	std::string aside;
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Count() == 2 && loaded.Level("packa/mission01.map") == 1
		&& loaded.Level("mission01.map") == 2, "pack keys survive the file");

	UIMissionProgressClass odd;
	odd.Note_Won("A=B/one.map", 1);
	odd.Note_Won("A=B/two.map", 2);
	odd.Note_Won("[New] Pack/one.map", 0);
	odd.Note_Won("#1/one.map", 2);
	Expect(UI_User_File_Write(path, odd.Save()), "a record with odd folder names is written");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Count() == 4 && loaded.Level("A=B/one.map") == 1
		&& loaded.Level("A=B/two.map") == 2 && loaded.Level("[New] Pack/one.map") == 0 && loaded.Level("#1/one.map") == 2, "a folder name with = or [ keeps the file readable");

	Put_File(path, "[Format]\nVersion=2\n[Won]\n1=a=b/one.map\n2=all01umd.map\n[Difficulty]\na=b/one.map=2\nall01umd.map=1\n");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Is_Won("A=B/one.map") && loaded.Level("all01umd.map") == 1,
		"a file of Beta 37 with such a folder keeps its wins");

	Put_File(path, "[Format]\nVersion=2\n[Won]\n1=all01umd.map\n[Difficulty]\nall01umd.map=2\n");
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK && loaded.Level("ALL01UMD.MAP") == 2 && !loaded.Is_Won("PackA/all01umd.map"),
		"a file from before packs loads, and its wins stay the main game's");
}

}


int main()
{
	std::filesystem::path const folder = TestScratch::Folder("missionprogress");
	Test_File_Format(folder);
	Test_Progress(folder);
	Test_Pack_Keys(folder);
	std::error_code ignored;
	std::filesystem::remove_all(folder, ignored);

	std::printf(Failures == 0 ? "missionprogress: all passed\n" : "missionprogress: %d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
