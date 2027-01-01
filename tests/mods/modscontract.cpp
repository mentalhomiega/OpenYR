/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises mod folders without the engine or any game data: the mod list, where a mod's
// folder is, what its mod.ini names, where its files are found, how its overlays are read
// over a database, and the choice the Mods screen offers. Every file this uses is one the
// harness makes itself.

#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

#include "cdfile.h"
#include "deploymentconfig.h"
#include "gamedirs.h"
#include "ini.h"
#include "mods.h"
#include "rawfile.h"

namespace {

int Failures = 0;

std::string Root;
char OriginalDirectory[MAX_PATH];


void Check(bool condition, char const * what)
{
	std::printf("%-70s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


void Check_Text(std::string const & actual, std::string const & expected, char const * what)
{
	Check(actual == expected, what);

	if (actual != expected) {
		std::printf("    got [%s]\n    expected [%s]\n", actual.c_str(), expected.c_str());
	}
}


void Check_List(std::vector<std::string> const & actual, std::vector<std::string> const & expected, char const * what)
{
	bool same = actual.size() == expected.size();

	for (unsigned int index = 0; same && index < actual.size(); index++) {
		same = actual[index] == expected[index];
	}

	Check(same, what);

	if (!same) {
		std::printf("    got:");
		for (std::string const & entry : actual) {
			std::printf(" [%s]", entry.c_str());
		}
		std::printf("\n    expected:");
		for (std::string const & entry : expected) {
			std::printf(" [%s]", entry.c_str());
		}
		std::printf("\n");
	}
}


// The file object keeps the name pointer it is handed rather than copying it, so the string
// it points into has to outlive it.
void Write_File(std::string const & path, char const * contents)
{
	RawFileClass file(path.c_str());

	file.Open(FileClass::WRITE);
	file.Write(contents, (int)strlen(contents));
	file.Close();
}


void Make_Directory(std::string const & path)
{
	CreateDirectory(path.c_str(), NULL);
}


std::string Found_Name(char const * name)
{
	CDFileClass file(name);
	return(file.File_Name());
}


void Reset(void)
{
	Clear_Mods();
	CDFileClass::Clear_Search_Drives();
	Set_Data_Directory("");
	Set_User_Directory("");
	SetCurrentDirectory(Root.c_str());
}


void Test_Parsing(void)
{
	Check_List(Parse_Mod_List("First,Second"), {"First", "Second"}, "a plain list keeps its order");
	Check_List(Parse_Mod_List("  First ,\tSecond  "), {"First", "Second"}, "surrounding whitespace is dropped");
	Check_List(Parse_Mod_List("First,,Second,"), {"First", "Second"}, "an empty entry is passed over");
	Check_List(Parse_Mod_List("   "), {}, "a list of whitespace names no mod");
	Check_List(Parse_Mod_List(""), {}, "an empty list names no mod");
	Check_List(Parse_Mod_List(NULL), {}, "no list at all names no mod");
	Check_List(Parse_Mod_List("D:\\Mods\\Big Mod"), {"D:\\Mods\\Big Mod"}, "a path with spaces is one entry");
}


void Test_Folder_Names(void)
{
	Check_Text(Mod_Folder_Name("Test", ""), "Mods\\Test\\", "a name is a folder in Mods beside the game");
	Check_Text(Mod_Folder_Name("Test", "D:\\Data\\"), "D:\\Data\\Mods\\Test\\", "or in Mods in the data directory");
	Check_Text(Mod_Folder_Name(" Test ", "D:\\Data\\"), "D:\\Data\\Mods\\Test\\", "the whitespace around a name is dropped");
	Check_Text(Mod_Folder_Name("Pack\\Test", "D:\\Data\\"), "D:\\Data\\Mods\\Pack\\Test\\", "a relative path is inside Mods too");
	Check_Text(Mod_Folder_Name("C:\\Elsewhere\\Test", "D:\\Data\\"), "C:\\Elsewhere\\Test\\", "a path with a drive is used as written");
	Check_Text(Mod_Folder_Name("C:\\Elsewhere\\Test\\", "D:\\Data\\"), "C:\\Elsewhere\\Test\\", "a separator already written is kept");
	Check_Text(Mod_Folder_Name("\\\\server\\share\\Test", "D:\\Data\\"), "\\\\server\\share\\Test\\", "a network path is used as written");
}


/*
 * The data directory holds a file of every name, the first mod and the second override some
 * of them, and the current directory holds one more copy of the shared name.
 */
void Make_Tree(void)
{
	std::string const data = Root + "\\Data\\";
	Make_Directory(Root + "\\Data");
	Make_Directory(Root + "\\Data\\Mods");
	Make_Directory(Root + "\\Data\\Mods\\First");
	Make_Directory(Root + "\\Data\\Mods\\Third");
	Make_Directory(Root + "\\Elsewhere");
	Make_Directory(Root + "\\Elsewhere\\Second");

	Write_File(data + "SHARED.TXT", "data");
	Write_File(data + "DATAONLY.TXT", "data");
	Write_File(data + "BASE.INI", "[MTNK]\nCost=700\nStrength=300\n");
	Write_File(data + "MISSING.INI", "[MTNK]\nCost=1\n");
	Write_File(Root + "\\SHARED.TXT", "current");

	std::string const first = data + "Mods\\First\\";
	Write_File(first + "mod.ini", "[Mod]\nName=First Mod\nDescription=Changes the tank.\nRules=rules.ini\nArt= art.ini \n[Files]\nRules=RULESFIRST.INI\nSound=SOUNDFIRST.INI\n[Archives]\nExpandPrefix=EXPANDFI, EXPANDMD\n");
	Write_File(first + "rules.ini", "[MTNK]\nCost=1234\n[InfantryTypes]\n900=NEWGI\n");
	Write_File(first + "art.ini", "[NEWGI]\nSequence=NEWGISequence\n");
	Write_File(first + "SHARED.TXT", "first");
	Write_File(first + "FIRSTONLY.TXT", "first");

	std::string const second = Root + "\\Elsewhere\\Second\\";
	Write_File(second + "SHARED.TXT", "second");
	Write_File(second + "SECONDONLY.TXT", "second");

	// Names an overlay it does not have, which the data directory does.
	std::string const third = data + "Mods\\Third\\";
	Write_File(third + "mod.ini", "[Mod]\nRules=MISSING.INI\n[Files]\nRules=RULESTHIRD.INI\n");

	// Listed by no test, and sorted ahead of the others without regard to case.
	Make_Directory(Root + "\\Data\\Mods\\alpha");
	Write_File(data + "Mods\\NOTES.TXT", "not a mod");
}


void Start_Mods(void)
{
	Reset();
	Set_Data_Directory((Root + "\\Data").c_str());
	Apply_Game_Directories();
	Init_Search_Folders(".");

	Add_Command_Line_Mod((Root + "\\Elsewhere\\Second").c_str());
	Add_Command_Line_Mod("Third");
	Init_Mods("First, Absent, First");
}


void Test_Manifests(void)
{
	Start_Mods();

	std::vector<ModClass> const & mods = Active_Mods();
	Check(mods.size() == 3, "a missing folder is skipped and a repeated one counted once");
	if (mods.size() != 3) {
		return;
	}

	std::string const first = Root + "\\Data\\Mods\\First\\";
	Check_Text(mods[0].Folder, first, "the list's mods come first");
	Check_Text(mods[0].Name, "First Mod", "mod.ini names the mod");
	Check_Text(mods[0].Description, "Changes the tank.", "and describes it");
	Check_Text(mods[0].RulesFile, first + "rules.ini", "a rules overlay is inside the mod's folder");
	Check_Text(mods[0].ArtFile, first + "art.ini", "an art overlay too, with its whitespace dropped");
	Check(mods[0].AIFile.empty(), "an overlay mod.ini does not name is empty");

	Check_Text(mods[1].Folder, Root + "\\Elsewhere\\Second\\", "the command line's mods follow, in order");
	Check_Text(mods[1].Name, "Second", "without mod.ini a mod is named after its folder");
	Check(mods[1].RulesFile.empty() && mods[1].ArtFile.empty() && mods[1].AIFile.empty(), "and has no overlays");
	Check_Text(mods[2].Name, "Third", "a command line name is a folder in Mods too");

	Check_Text(Active_Mod_List(), "First, Second, Third", "a save lists the mods by their folders' own names");
}


void Test_Search_Order(void)
{
	Start_Mods();

	std::string const first = Root + "\\Data\\Mods\\First\\";
	std::string const second = Root + "\\Elsewhere\\Second\\";

	Check_Text(Found_Name("SHARED.TXT"), second + "SHARED.TXT", "the last mod holding a name supplies it");
	Check_Text(Found_Name("FIRSTONLY.TXT"), first + "FIRSTONLY.TXT", "an earlier mod supplies what later ones lack");
	Check_Text(Found_Name("DATAONLY.TXT"), Root + "\\Data\\DATAONLY.TXT", "the data directory supplies what no mod holds");

	Check_List(Search_Files("*.TXT"), {"DATAONLY.TXT", "FIRSTONLY.TXT", "SECONDONLY.TXT", "SHARED.TXT"},
		"a scan covers the mods' folders");

	// The current directory holds SHARED.TXT too.
	Reset();
	Init_Search_Folders(".");
	Check_Text(Found_Name("SHARED.TXT"), "SHARED.TXT", "without mods the current directory supplies the shared name");

	Start_Mods();
	Check_Text(Found_Name("SHARED.TXT"), second + "SHARED.TXT", "with mods a mod's copy is found ahead of it");

	CDFileClass named((Root + "\\Data\\SHARED.TXT").c_str());
	Check_Text(named.File_Name(), Root + "\\Data\\SHARED.TXT", "a name with its own directory is left as given");
}


void Test_Mod_Files(void)
{
	Start_Mods();

	DeploymentConfigClass config;
	Apply_Mod_Files(config);

	Check_Text(config.RulesFile, "RULESTHIRD.INI", "the last mod naming a file supplies it");
	Check_Text(config.SoundFile, "SOUNDFIRST.INI", "an earlier mod's file name stands when later mods do not name one");
	Check_Text(config.ArtFile, "ARTMD.INI", "a file no mod names keeps the deployment's");
	Check_Text(config.ExpandPrefixes, "EXPANDFI, EXPANDMD", "a mod's archive prefixes replace the deployment's");
	Check_Text(config.CachePrefixes, "ECACHE", "archive prefixes no mod names keep the deployment's");

	Reset();
	DeploymentConfigClass plain;
	Apply_Mod_Files(plain);
	Check_Text(plain.RulesFile, "RULESMD.INI", "without mods the deployment's file names stand");
}


void Test_Overlays(void)
{
	Start_Mods();

	INIClass rules;
	std::string const base = Root + "\\Data\\BASE.INI";
	RawFileClass file(base.c_str());
	rules.Load(file, false);

	Load_Mod_Overlays(ModOverlayType::RULES, rules);

	Check(rules.Get_Int("MTNK", "Cost", 0) == 1234, "an overlay's value replaces the base value");
	Check(rules.Get_Int("MTNK", "Strength", 0) == 300, "a key the overlay leaves out keeps the base value");
	Check_Text(rules.Get_String("InfantryTypes", "900"), "NEWGI", "an overlay adds new entries");
	Check(rules.Get_Int("MTNK", "Cost", 0) != 1, "an overlay a mod lacks is not read from another directory");

	INIClass art;
	Load_Mod_Overlays(ModOverlayType::ART, art);
	Check_Text(art.Get_String("NEWGI", "Sequence"), "NEWGISequence", "the art overlay is read into the art database");

	INIClass ai;
	Load_Mod_Overlays(ModOverlayType::AI, ai);
	Check(ai.Section_Count() == 0, "with no AI overlay the AI database is untouched");
}


void Test_Finding(void)
{
	Reset();

	std::string const mods = Root + "\\Data\\Mods\\";
	std::vector<ModClass> const found = Find_Mods(Root + "\\Data\\");
	std::vector<std::string> folders;
	for (ModClass const & mod : found) {
		folders.push_back(mod.Folder);
	}
	Check_List(folders, {mods + "alpha\\", mods + "First\\", mods + "Third\\"}, "every folder in Mods is found, by name regardless of case");

	if (found.size() == 3) {
		Check_Text(found[0].Name, "alpha", "a found mod without mod.ini takes its folder's name");
		Check_Text(found[1].Name, "First Mod", "a found mod takes the name mod.ini gives");
		Check_Text(found[1].Description, "Changes the tank.", "and its description");
		Check_Text(found[1].RulesFile, mods + "First\\rules.ini", "and its overlays");
	}

	Check(Find_Mods(Root + "\\Elsewhere\\").empty(), "a data directory without a Mods folder has no mods");

	ModClass const absent = Read_Mod(mods + "Absent\\");
	Check(absent.Name == "Absent" && absent.Description.empty() && absent.RulesFile.empty(), "a missing folder reads as its own name and nothing else");
}


std::vector<std::string> Choice_Names(ModChoiceClass const & choice)
{
	std::vector<std::string> names;
	for (ModChoiceType const & mod : choice.Mods()) {
		names.push_back(mod.Name);
	}
	return(names);
}


int Id_Of(ModChoiceClass const & choice, char const * name)
{
	for (ModChoiceType const & mod : choice.Mods()) {
		if (mod.Name == name) {
			return(mod.Id);
		}
	}
	return(0);
}


void Test_Choices(void)
{
	Reset();
	Set_Data_Directory((Root + "\\Data").c_str());
	Apply_Game_Directories();
	Add_Command_Line_Mod((Root + "\\Elsewhere\\Second").c_str());
	Add_Command_Line_Mod("Third");
	Add_Command_Line_Mod("third");

	ModChoiceClass choice = Mod_Choices("First, Absent, first", Data_Directory());

	Check_List(Choice_Names(choice), {"First Mod", "Absent", "Second", "Third", "alpha"}, "the list's mods come first, then the command line's, then the rest");

	int const first = Id_Of(choice, "First Mod");
	int const absent = Id_Of(choice, "Absent");
	int const second = Id_Of(choice, "Second");
	int const third = Id_Of(choice, "Third");
	int const alpha = Id_Of(choice, "alpha");

	ModChoiceType const * mod = choice.Find(absent);
	Check(mod != nullptr && mod->Listed && !mod->Found, "a listed mod whose folder is missing is offered as not found");
	mod = choice.Find(second);
	Check(mod != nullptr && ModChoiceClass::Is_On(*mod) && ModChoiceClass::Is_Locked(*mod), "a mod only the command line names is on and locked");
	Check(choice.Place(first) == 1 && choice.Place(absent) == 0 && choice.Place(second) == 2 && choice.Place(third) == 3 && choice.Place(alpha) == 0,
		"the places count only the mods the game reads");
	Check_Text(choice.List(), "First,Absent", "the list keeps its mods as written, less the repeat");
	Check(!choice.Is_Changed(), "an untouched choice is unchanged");

	Check(!choice.Can_Toggle(second) && !choice.Toggle(second), "a command line mod cannot be turned off");
	Check(choice.Toggle(alpha), "a found mod can be turned on");
	Check_List(Choice_Names(choice), {"First Mod", "Absent", "alpha", "Second", "Third"}, "and joins the end of the list");
	Check_Text(choice.List(), "First,Absent,alpha", "under its folder's name");
	Check(choice.Place(alpha) == 2 && choice.Place(second) == 3, "ahead of the command line's mods");
	Check(choice.Is_Changed(), "which changes the choice");

	Check(choice.Move(alpha, -1), "a listed mod moves up");
	Check_Text(choice.List(), "First,alpha,Absent", "by one place");
	Check(!choice.Can_Move(first, -1) && !choice.Can_Move(absent, 1), "the first cannot move up nor the last down");
	Check(!choice.Can_Move(second, -1) && !choice.Move(third, -1), "and a mod the list does not hold cannot move");

	Check(choice.Toggle(first), "a listed mod can be turned off");
	Check_List(Choice_Names(choice), {"alpha", "Absent", "Second", "Third", "First Mod"}, "and goes back among the mods that are off");
	Check_Text(choice.List(), "alpha,Absent", "and leaves the list");

	Check(choice.Toggle(first) && choice.Toggle(alpha), "turning mods on and off again");
	Check_Text(choice.List(), "Absent,First", "puts each one turned on at the end");
	Check(choice.Move(absent, 1) && choice.List() == "First,Absent", "so moving them back");
	Check(!choice.Is_Changed(), "returns the choice to unchanged");
}


void Test_Choice_Rules(void)
{
	ModChoiceType one;
	one.Entry = "One";
	one.Folder = "D:\\Data\\Mods\\One\\";
	one.Name = "One";

	ModChoiceType two;
	two.Entry = "Two";
	two.Folder = "D:\\Data\\Mods\\Two\\";
	two.Name = "Two";

	ModChoiceType comma;
	comma.Entry = "A,B";
	comma.Folder = "D:\\Data\\Mods\\A,B\\";
	comma.Name = "A,B";

	ModChoiceType path = two;
	path.Entry = "d:/data/mods/two";
	path.Folder = "d:/data/mods/two/";

	ModChoiceClass choice({one, path}, {one}, {comma, one, two});

	Check_List(Choice_Names(choice), {"One", "Two", "A,B"}, "a folder written in another case or with other separators is one mod");
	Check_Text(choice.List(), "One,d:/data/mods/two", "a listed path is kept as written");

	int const first = choice.Mods()[0].Id;
	Check(choice.Toggle(first), "a listed mod the command line also names can leave the list");
	ModChoiceType const * mod = choice.Find(first);
	Check(mod != nullptr && ModChoiceClass::Is_On(*mod) && ModChoiceClass::Is_Locked(*mod), "and stays on as the command line's");
	Check_Text(choice.List(), "d:/data/mods/two", "while the list leaves it out");

	int const odd = choice.Mods().back().Id;
	Check(!choice.Can_Toggle(odd) && !choice.Toggle(odd), "a folder whose name Mods= cannot hold cannot be turned on");

	Check(ModChoiceClass::Is_Listable("Mod") && ModChoiceClass::Is_Listable("D:\\My Mods\\One"), "a plain name or a path can be listed");
	Check(!ModChoiceClass::Is_Listable("A;B") && !ModChoiceClass::Is_Listable(" A") && !ModChoiceClass::Is_Listable("A ") && !ModChoiceClass::Is_Listable(""),
		"a semicolon, an outer space or an empty name cannot");

	ModChoiceClass grown({two}, {}, {one, two});
	int const before = grown.Mods()[0].Id;
	Check(grown.Toggle(grown.Mods()[1].Id), "an unsaved change is made");
	ModChoiceType renamed = two;
	renamed.Name = "Two again";
	grown.Add_Found({comma, one, renamed});
	Check_List(Choice_Names(grown), {"Two again", "One", "A,B"}, "a folder found later joins the mods that are off, and a known one takes its new name");
	Check(grown.Mods()[0].Id == before && grown.Mods()[2].Id != before && grown.Is_Changed(), "the mods keep their numbers and the change stays unsaved");

	ModChoiceClass empty;
	Check(empty.Mods().empty() && empty.List().empty() && !empty.Is_Changed() && !empty.Toggle(1), "an empty choice offers nothing");
}


void Test_Player_Mod_List(void)
{
	INIClass settings;
	Check(!Has_Mod_List(settings), "settings without Mods= have no player list");
	Check_Text(Configured_Mod_List(settings, "Shipped,Other"), "Shipped,Other", "so the deployment's list stands");

	Put_Mod_List(settings, "Mine, D:\\Mods\\Other");
	Check(Has_Mod_List(settings), "a written list is present");
	Check_Text(Configured_Mod_List(settings, "Shipped"), "Mine, D:\\Mods\\Other", "and replaces the deployment's list");
	Check(settings.Is_Present("Options", "Mods"), "under Mods= in [Options]");

	Put_Mod_List(settings, "");
	Check(Has_Mod_List(settings) && Parse_Mod_List(Configured_Mod_List(settings, "Shipped").c_str()).empty(), "an empty choice stays present and names no mod, so it overrides the deployment");

	Clear_Mod_List(settings);
	Check_Text(Configured_Mod_List(settings, "Shipped"), "Shipped", "clearing the key brings the deployment's list back");
	Check_Text(Configured_Mod_List(settings, NULL), "", "no deployment list is no mod");

	// The list goes through a file as the settings do, beside keys that must survive.
	std::string const path = Root + "\\PLAYER.INI";
	Write_File(path, "[Video]\nFullscreen=no\n[Options]\nGameSpeed=3\n");
	{
		INIClass player;
		RawFileClass in(path.c_str());
		player.Load(in, true);
		Put_Mod_List(player, "");
		RawFileClass out(path.c_str());
		out.Open(FileClass::WRITE);
		player.Save(out);
		out.Close();
	}
	{
		INIClass player;
		RawFileClass in(path.c_str());
		player.Load(in, true);
		Check(Has_Mod_List(player) && Parse_Mod_List(Configured_Mod_List(player, "Shipped").c_str()).empty(), "an empty choice is still there after the file is read again");
		Check(player.Get_Int("Options", "GameSpeed", 0) == 3 && !player.Get_Bool("Video", "Fullscreen", true), "and the other settings are kept");
	}
	DeleteFile(path.c_str());

	// Startup installs the list the settings pick, with the command line's mods after it.
	Reset();
	Set_Data_Directory((Root + "\\Data").c_str());
	Apply_Game_Directories();
	Init_Search_Folders(".");
	Add_Command_Line_Mod("Third");
	INIClass chosen;
	Put_Mod_List(chosen, "Third,First");
	Init_Mods(Configured_Mod_List(chosen, "First,Third").c_str());
	Check_Text(Active_Mod_List(), "Third, First", "the player's list decides the mods read, the command line's mod keeping its first place");
	Reset();
}


void Test_Install_Folder(void)
{
	Reset();
	std::string const data = Root + "\\Data\\";
	Make_Directory(Root + "\\Mods");
	Make_Directory(Root + "\\Mods\\First");
	Make_Directory(Root + "\\Mods\\Fresh");
	Write_File(Root + "\\Mods\\First\\mod.ini", "[Mod]\nName=Install First\n");

	Check_Text(Mod_Folder_Name("First", data), "Mods\\First\\", "a mod in the game's own Mods folder is read from there");
	Check_Text(Mod_Folder_Name("first", data), "Mods\\first\\", "whatever the case of the name");
	Check_Text(Mod_Folder_Name("Third", data), data + "Mods\\Third\\", "a mod only in the data directory's Mods folder is read from there");
	Check_Text(Mod_Folder_Name("Nowhere", data), data + "Mods\\Nowhere\\", "a mod in neither place is named in the data directory");
	Check_Text(Mod_Folder_Name("Nowhere", ""), "Mods\\Nowhere\\", "or beside the game when there is no data directory");

	std::vector<std::string> folders;
	for (ModClass const & mod : Find_Mods(data)) {
		folders.push_back(Mod_Folder_Own_Name(mod.Folder) + "=" + mod.Name);
	}
	Check_List(folders, {"alpha=alpha", "First=Install First", "Fresh=Fresh", "Third=Third"}, "both Mods folders are listed and a name in both is the game's own folder's");

	Set_Data_Directory((Root + "\\Data").c_str());
	Apply_Game_Directories();
	Init_Mods("First, Third");
	Check(Active_Mods().size() == 2 && Active_Mods()[0].Name == "Install First" && Active_Mods()[0].Folder == "Mods\\First\\", "a mod in both places starts from the game's own folder");
	Check(Active_Mods().size() == 2 && Active_Mods()[1].Folder == data + "Mods\\Third\\", "and one only in the data directory still starts");

	char command[MAX_PATH + 32];
	std::snprintf(command, sizeof(command), "cmd /c rd /s /q \"%s\\Mods\"", Root.c_str());
	system(command);
}


void Test_Map_Folders(void)
{
	Reset();
	Make_Directory(Root + "\\Mods");
	Make_Directory(Root + "\\Mods\\Mapped");
	Make_Directory(Root + "\\Mods\\Mapped\\MapsMO");
	Make_Directory(Root + "\\Mods\\Mapped\\MapsMO\\Standard");
	Write_File(Root + "\\Mods\\Mapped\\mod.ini", "[Mod]\nName=Mapped\n[Lobby]\nMaps=Maps.ini\n");
	Write_File(Root + "\\Mods\\Mapped\\Maps.ini", "[MultiMaps]\n0=MapsMO\\Standard\\below\n1=MapsMO\\Standard\\both\n2=MapsMO\\Absent\\gone\n");
	Write_File(Root + "\\Mods\\Mapped\\MapsMO\\Standard\\below.map", "below");
	Write_File(Root + "\\Mods\\Mapped\\MapsMO\\Standard\\both.map", "below");
	Write_File(Root + "\\Mods\\Mapped\\both.map", "top");
	Init_Mods("Mapped");

	Check(CDFileClass("below.map").Is_Available(), "a map in a folder the map list names is found by its name");
	Check(!CDFileClass("gone.map").Is_Available(), "a listed map with no file stays missing");
	Check_Text(CDFileClass("both.map").File_Name(), "Mods\\Mapped\\both.map", "a map at the top of the mod folder is found first");
	Check_List(Search_Files("*.map"), {"below.map", "both.map"}, "and a scan lists each map once");
	Check(CDFileClass::Priority_Path(1) != NULL && CDFileClass::Priority_Path(2) == NULL, "a folder the mod lacks is not searched");
}


std::vector<std::string> Pack_Names(void)
{
	std::vector<std::string> names;
	for (ModClass const & pack : Installed_Mission_Packs()) {
		names.push_back(pack.Name);
	}
	return(names);
}


std::vector<std::string> Active_Names(void)
{
	std::vector<std::string> names;
	for (ModClass const & mod : Active_Mods()) {
		names.push_back(mod.Name);
	}
	return(names);
}


void Test_Mission_Packs(void)
{
	Reset();
	std::string const mods = Root + "\\Packs\\Mods\\";
	Make_Directory(Root + "\\Packs");
	Make_Directory(Root + "\\Packs\\Mods");
	for (char const * name : {"Conv", "Own", "Own2", "Plain", "Other", "Bare"}) {
		Make_Directory(mods + name);
		Write_File(mods + name + "\\same.map", name);
	}
	Write_File(mods + "Conv\\mod.ini", "[Mod]\nName=Conv\nType=total\n");
	Write_File(mods + "Own\\mod.ini", "[Mod]\nName=Own\nType=missions\nFor=Conv\n[Files]\nRules=RULESOWN.INI\n");
	Write_File(mods + "Own2\\mod.ini", "[Mod]\nName=Own2\nType=missions\nFor=conv\n");
	Write_File(mods + "Plain\\mod.ini", "[Mod]\nName=Plain\nType=missions\n");
	Write_File(mods + "Other\\mod.ini", "[Mod]\nName=Other\nType=missions\nFor=Elsewhere\n");
	Write_File(mods + "Bare\\mod.ini", "[Mod]\nName=Bare\n");
	Set_Data_Directory((Root + "\\Packs").c_str());

	Init_Mods("Conv, Own2");
	Apply_Mod_Kinds({});
	Check_List(Pack_Names(), {"Own2", "Own"}, "a total conversion offers the packs made for it, those of the list first");
	Check_List(Active_Names(), {"Conv"}, "no pack is a mod in force outside its missions");
	Check_Text(Found_Name("same.map"), mods + "Conv\\same.map", "and its folder is not searched");
	Check_Text(Active_Mod_List(), "Conv", "and a save does not name it");

	std::string const own = mods + "Own\\";
	std::string const own2 = mods + "Own2\\";
	Use_Mission_Pack(own);
	Check_List(Active_Names(), {"Conv", "Own"}, "a pack in use is the last mod in force");
	Check_Text(Found_Name("same.map"), own + "same.map", "and its folder is searched first");
	DeploymentConfigClass config;
	Apply_Mod_Files(config);
	Check_Text(config.RulesFile, "RULESOWN.INI", "and its file names count");
	Use_Mission_Pack(own2);
	Check_List(Active_Names(), {"Conv", "Own2"}, "another pack takes its place");
	Check_Text(Found_Name("same.map"), own2 + "same.map", "with its own files");
	Check_Text(Mod_List_Without_Packs("Conv, Own, own2, Gone"), "Conv, Gone", "a list of a save is compared without the installed packs");
	Use_Mission_Pack("");
	Check_List(Active_Names(), {"Conv"}, "no pack leaves the mods as they were");
	Check_Text(Found_Name("same.map"), mods + "Conv\\same.map", "and the search as well");

	Reset();
	Set_Data_Directory((Root + "\\Packs").c_str());
	Init_Mods("");
	Apply_Mod_Kinds({{"Bare", ModKindType::MISSIONS, ""}});
	Check_List(Pack_Names(), {"Bare", "Plain"}, "Yuri's Revenge offers the packs without a For, one the data file knows too");

	Reset();
	Set_Data_Directory((Root + "\\Packs").c_str());
	Init_Mods("Other");
	Apply_Mod_Kinds({});
	Check_List(Pack_Names(), {"Other", "Plain"}, "a pack the list names is offered whatever it is for");
}


void Test_No_Mods(void)
{
	Reset();
	Init_Mods("");

	Check(Active_Mods().empty(), "an empty list makes no mod active");
	Check(CDFileClass::Priority_Path(0) == NULL, "and adds no folder to the search");
	Check_Text(Active_Mod_List(), "", "and a save lists no mods");
}


bool Make_Root(void)
{
	char temp[MAX_PATH];
	if (GetTempPath(sizeof(temp), temp) == 0) {
		return(false);
	}

	char name[MAX_PATH];
	std::snprintf(name, sizeof(name), "%sopents-mods-%lu", temp, GetCurrentProcessId());
	Root = name;

	Make_Directory(Root);

	return(SetCurrentDirectory(Root.c_str()) != 0);
}


void Remove_Root(void)
{
	SetCurrentDirectory(OriginalDirectory);

	// The tree is shallow and entirely this harness's own, so it is removed by name.
	char command[MAX_PATH + 32];
	std::snprintf(command, sizeof(command), "cmd /c rd /s /q \"%s\"", Root.c_str());
	system(command);
}

}


ModChoiceType Kind_Mod(char const * name, ModKindType kind = ModKindType::ORDINARY, char const * parent = "")
{
	ModChoiceType mod;
	mod.Entry = name;
	mod.Folder = std::string("D:\\Data\\Mods\\") + name + "\\";
	mod.Name = name;
	mod.Kind = kind;
	mod.Declared = true;
	mod.For = parent;
	return(mod);
}


ModChoiceClass Kind_Choice(std::vector<ModChoiceType> const & listed, std::vector<ModChoiceType> const & found)
{
	return(ModChoiceClass(listed, {}, found));
}


// The listed mods as the list names them.
std::string Listed_Names(ModChoiceClass const & choice)
{
	return(choice.List());
}


void Test_Kinds(void)
{
	Check(Mod_Kind_From_Text("total") == ModKindType::TOTAL && Mod_Kind_From_Text(" Submod ") == ModKindType::SUBMOD && Mod_Kind_From_Text("MISSIONS") == ModKindType::MISSIONS, "the kind words are read whatever the case and spacing");
	Check(Mod_Kind_From_Text("totals") == ModKindType::ORDINARY && Mod_Kind_From_Text("total conversion") == ModKindType::ORDINARY && Mod_Kind_From_Text("") == ModKindType::ORDINARY && Mod_Kind_From_Text("mission pack") == ModKindType::ORDINARY, "any other word, as in a list that is not ours, is an ordinary mod");
	Check(std::string(Mod_Kind_Word(ModKindType::SUBMOD)) == "submod" && std::string(Mod_Kind_Label(ModKindType::MISSIONS)) == "Mission pack" && std::string(Mod_Kind_Label(ModKindType::ORDINARY)).empty(), "each kind has its word and its label");
	Check(Mod_Folder_Own_Name("D:\\Data\\Mods\\Name\\") == "Name" && Mod_Folder_Own_Name("Mods/Name") == "Name" && Mod_Folder_Own_Name("\\\\").empty(), "a folder's own name is its last part");

	// What mod.ini says is read, and only a submod or mission pack keeps a For.
	std::string const kinds = Root + "\\Kinds\\";
	Make_Directory(Root + "\\Kinds");
	for (char const * name : {"Tc", "Sub", "Pack", "Odd", "None"}) {
		Make_Directory(kinds + name);
	}
	Write_File(kinds + "Tc\\mod.ini", "[Mod]\nType=total\nFor=Whatever\n");
	Write_File(kinds + "Sub\\mod.ini", "[Mod]\nType=Submod\nFor= Tc \n");
	Write_File(kinds + "Pack\\mod.ini", "[Mod]\nType=missions\n");
	Write_File(kinds + "Odd\\mod.ini", "[Mod]\nType=bonus\nFor=Tc\n");
	Write_File(kinds + "None\\mod.ini", "[Mod]\nName=None\n");
	ModClass const tc = Read_Mod(kinds + "Tc\\");
	ModClass const sub = Read_Mod(kinds + "Sub\\");
	ModClass const pack = Read_Mod(kinds + "Pack\\");
	ModClass const odd = Read_Mod(kinds + "Odd\\");
	ModClass const none = Read_Mod(kinds + "None\\");
	Check(tc.Kind == ModKindType::TOTAL && tc.For.empty() && tc.Declared, "a total conversion's mod.ini names its kind and keeps no For");
	Check(sub.Kind == ModKindType::SUBMOD && sub.For == "Tc" && pack.Kind == ModKindType::MISSIONS && pack.For.empty(), "a submod and a mission pack read their For");
	Check(odd.Kind == ModKindType::ORDINARY && odd.Declared && odd.For.empty(), "an unknown Type is an ordinary mod that mod.ini has settled");
	Check(none.Kind == ModKindType::ORDINARY && !none.Declared, "a mod.ini with no Type leaves the kind to the data file");

	// The data file supplies the kind of a mod whose mod.ini names none, and mod.ini wins where it does.
	ModChoiceType plain = Kind_Mod("Gedo");
	plain.Declared = false;
	ModChoiceType declared = Kind_Mod("Mo", ModKindType::ORDINARY);
	ModChoiceClass data = Kind_Choice({}, {plain, declared, Kind_Mod("Other")});
	data.Apply_Kinds({{"gedo", ModKindType::SUBMOD, "Mo"}, {"MO", ModKindType::TOTAL, ""}, {"Other", ModKindType::TOTAL, ""}});
	int const gedo_id = Id_Of(data, "Gedo");
	int const mo_id = Id_Of(data, "Mo");
	Check(data.Find(gedo_id)->Kind == ModKindType::SUBMOD && data.Find(gedo_id)->For == "Mo", "a mod without a Type takes the data file's kind and parent");
	Check(data.Find(mo_id)->Kind == ModKindType::ORDINARY && data.Find(Id_Of(data, "Other"))->Kind == ModKindType::ORDINARY, "a mod whose mod.ini names a kind keeps it over the data file");
}


void Test_Kind_Rules(void)
{
	ModChoiceType const mo = Kind_Mod("MO", ModKindType::TOTAL);
	ModChoiceType const pp = Kind_Mod("PP", ModKindType::TOTAL);
	ModChoiceType const gedo = Kind_Mod("Gedo", ModKindType::SUBMOD, "MO");
	ModChoiceType const gedo2 = Kind_Mod("Gedo2", ModKindType::SUBMOD, "MO");
	ModChoiceType const ppsub = Kind_Mod("PPSub", ModKindType::SUBMOD, "PP");
	ModChoiceType const apra = Kind_Mod("APRA", ModKindType::MISSIONS, "MO");
	ModChoiceType const apra2 = Kind_Mod("Pack2", ModKindType::MISSIONS, "MO");
	ModChoiceType const yrpack = Kind_Mod("YRPack", ModKindType::MISSIONS);
	ModChoiceType const orphan = Kind_Mod("Orphan", ModKindType::SUBMOD, "Nowhere");
	ModChoiceType const tech = Kind_Mod("Tech");
	ModChoiceType const tools = Kind_Mod("Tools");
	std::vector<ModChoiceType> const all = {tools, tech, orphan, yrpack, apra2, apra, ppsub, gedo2, gedo, pp, mo};

	// Choosing a total conversion turns the other one off with what belongs to it.
	ModChoiceClass choice = Kind_Choice({pp, ppsub, tech}, all);
	Check(choice.Role(*choice.Find(Id_Of(choice, "PPSub"))) == ModKindType::SUBMOD && choice.Main_Game() != nullptr && choice.Main_Game()->Name == "PP", "the total conversion that is on is the main game");
	ModToggleType plan = choice.Plan_Toggle(Id_Of(choice, "MO"));
	Check(plan.Allowed && plan.Off.size() == 2 && plan.On.empty(), "choosing a total conversion turns off the other and its submod");
	Check(choice.Toggle(Id_Of(choice, "MO")) && choice.List() == "MO,Tech", "and leaves it as the one main game, with the ordinary mod after it");

	// A submod brings its game on, the other game and its add-ons go off, and the order follows the rules.
	choice = Kind_Choice({pp, ppsub, tech}, all);
	plan = choice.Plan_Toggle(Id_Of(choice, "Gedo"));
	Check(plan.Allowed && plan.On.size() == 1 && plan.Off.size() == 2, "a submod turns its game on and the other game and its add-ons off");
	Check(choice.Toggle(Id_Of(choice, "Gedo")) && choice.List() == "MO,Gedo,Tech", "so the list reads the game, the submod, then the ordinary mods");
	Check(choice.Toggle(Id_Of(choice, "APRA")) && choice.List() == "MO,APRA,Gedo,Tech", "a mission pack of the game goes between the game and its submods");
	Check(choice.Toggle(Id_Of(choice, "Pack2")) && choice.List() == "MO,APRA,Pack2,Gedo,Tech", "mission packs of one game combine");
	Check(choice.Toggle(Id_Of(choice, "Gedo2")) && choice.List() == "MO,APRA,Pack2,Gedo,Gedo2,Tech", "and so do submods, in the order they were turned on");

	// Move works within a group only.
	Check(!choice.Can_Move(Id_Of(choice, "MO"), 1) && !choice.Can_Move(Id_Of(choice, "Tech"), -1) && !choice.Can_Move(Id_Of(choice, "Tech"), 1), "a total conversion and a lone ordinary mod do not move");
	Check(choice.Can_Move(Id_Of(choice, "Gedo2"), -1) && !choice.Can_Move(Id_Of(choice, "Gedo2"), 1) && !choice.Can_Move(Id_Of(choice, "Gedo"), -1), "a submod moves among the submods");
	Check(choice.Move(Id_Of(choice, "Gedo2"), -1) && choice.List() == "MO,APRA,Pack2,Gedo2,Gedo,Tech", "a submod moves above another");
	Check(choice.Move(Id_Of(choice, "Pack2"), -1) && choice.List() == "MO,Pack2,APRA,Gedo2,Gedo,Tech", "a mission pack moves among the packs");

	// Turning the game off takes its add-ons, and a mod of another game does not stay.
	plan = choice.Plan_Toggle(Id_Of(choice, "MO"));
	Check(plan.Allowed && plan.Off.size() == 4, "turning a game off turns its packs and submods off");
	Check(choice.Toggle(Id_Of(choice, "MO")) && choice.List() == "Tech", "which leaves the ordinary mod");

	// Yuri's Revenge: no total conversion, and the packs for it.
	Check(!choice.Plan_Yuri().Allowed && choice.Main_Game() == nullptr, "with no total conversion on, Yuri's Revenge is chosen already");
	Check(choice.Toggle(Id_Of(choice, "YRPack")) && choice.List() == "YRPack,Tech", "a mission pack with no For goes on Yuri's Revenge");
	Check(choice.Toggle(Id_Of(choice, "PP")) && choice.List() == "PP,Tech", "choosing a total conversion turns the packs for Yuri's Revenge off");
	Check(choice.Plan_Yuri().Allowed && choice.Choose_Yuri() && choice.List() == "Tech", "choosing Yuri's Revenge turns the total conversion off");

	// A game that is not installed cannot be turned on, and the plan says what it needs.
	plan = choice.Plan_Toggle(Id_Of(choice, "Orphan"));
	Check(!plan.Allowed && plan.Needs == "Nowhere" && !choice.Toggle(Id_Of(choice, "Orphan")), "a submod whose game is not installed cannot be turned on");
	ModChoiceClass without = Kind_Choice({}, {gedo, tech});
	Check(!without.Can_Toggle(Id_Of(without, "Gedo")) && without.Plan_Toggle(Id_Of(without, "Gedo")).Needs == "MO", "and it names the game it needs");
	Check(without.Toggle(Id_Of(without, "Tech")) && without.List() == "Tech", "an ordinary mod is no trouble");

	// A submod that names no mod, itself, an ordinary mod or a submod goes on nothing: it is an ordinary mod.
	ModChoiceType alone = Kind_Mod("Alone", ModKindType::SUBMOD);
	ModChoiceType self = Kind_Mod("Self", ModKindType::SUBMOD, "self");
	ModChoiceType onordinary = Kind_Mod("OnTech", ModKindType::SUBMOD, "Tech");
	ModChoiceType onsub = Kind_Mod("OnSub", ModKindType::SUBMOD, "Gedo");
	ModChoiceType loop_a = Kind_Mod("LoopA", ModKindType::SUBMOD, "LoopB");
	ModChoiceType loop_b = Kind_Mod("LoopB", ModKindType::SUBMOD, "LoopA");
	ModChoiceClass odd = Kind_Choice({}, {alone, self, onordinary, onsub, loop_a, loop_b, gedo, mo, tech});
	for (char const * name : {"Alone", "Self", "OnTech", "OnSub", "LoopA", "LoopB"}) {
		Check(odd.Role(*odd.Find(Id_Of(odd, name))) == ModKindType::ORDINARY, "a submod with no usable parent counts as an ordinary mod");
	}
	Check(odd.Toggle(Id_Of(odd, "LoopA")) && odd.Toggle(Id_Of(odd, "LoopB")) && odd.List() == "LoopA,LoopB", "so references in a circle cannot trap it");
	ModChoiceType selfpack = Kind_Mod("SelfPack", ModKindType::MISSIONS, "SelfPack");
	ModChoiceClass selfonly = Kind_Choice({}, {selfpack});
	Check(selfonly.Role(*selfonly.Find(1)) == ModKindType::MISSIONS && selfonly.Parent_Of(*selfonly.Find(1)) == nullptr && selfonly.Needs_Folder(*selfonly.Find(1)).empty(), "a mission pack that names itself goes on Yuri's Revenge");
	ModChoiceType totalfor = Kind_Mod("TotalFor", ModKindType::TOTAL, "MO");
	Check(Kind_Choice({}, {totalfor, mo}).Role(totalfor) == ModKindType::TOTAL, "a total conversion's For does nothing");
}


void Test_Kind_Command_Line(void)
{
	ModChoiceType const mo = Kind_Mod("MO", ModKindType::TOTAL);
	ModChoiceType const pp = Kind_Mod("PP", ModKindType::TOTAL);
	ModChoiceType const gedo = Kind_Mod("Gedo", ModKindType::SUBMOD, "MO");
	ModChoiceClass choice({}, {mo}, {mo, pp, gedo});

	Check(choice.Main_Game() != nullptr && choice.Main_Game()->Name == "MO", "a total conversion the command line names is the main game");
	ModToggleType const plan = choice.Plan_Toggle(Id_Of(choice, "PP"));
	Check(!plan.Allowed && plan.Locked == Id_Of(choice, "MO") && !choice.Toggle(Id_Of(choice, "PP")), "another cannot be chosen: it would turn the command line's off");
	Check(choice.Toggle(Id_Of(choice, "Gedo")) && choice.List() == "Gedo", "a submod of it needs nothing turned on");
	Check(!choice.Plan_Yuri().Allowed && choice.Plan_Yuri().Locked == Id_Of(choice, "MO"), "Yuri's Revenge cannot be chosen either");
}


void Test_Kind_Broken_Lists(void)
{
	ModChoiceType const mo = Kind_Mod("MO", ModKindType::TOTAL);
	ModChoiceType const pp = Kind_Mod("PP", ModKindType::TOTAL);
	ModChoiceType const gedo = Kind_Mod("Gedo", ModKindType::SUBMOD, "MO");
	ModChoiceType const pack1 = Kind_Mod("Pack1", ModKindType::MISSIONS, "MO");
	ModChoiceType const yrpack = Kind_Mod("YRPack", ModKindType::MISSIONS);
	ModChoiceType const tech = Kind_Mod("Tech");
	std::vector<ModChoiceType> const all = {tech, yrpack, pack1, gedo, pp, mo};

	// Two total conversions, a submod without its game, a submod before its game.
	ModChoiceClass choice = Kind_Choice({gedo, tech, mo, pp, yrpack}, all);
	Check(choice.List() == "Gedo,Tech,MO,PP,YRPack" && !choice.Is_Changed(), "a list that breaks the rules is shown as written");
	Check(choice.Rule_Note(Id_Of(choice, "Gedo")) == "Wrong order", "a submod read before its game says so");
	Check(choice.Rule_Note(Id_Of(choice, "PP")) == "Two main games" && choice.Rule_Note(Id_Of(choice, "MO")) == "Two main games", "two main games are both noted");
	Check(choice.Rule_Note(Id_Of(choice, "YRPack")) == "Yuri's Revenge only" && choice.Rule_Note(Id_Of(choice, "Tech")).empty(), "a pack for Yuri's Revenge with a total conversion on is noted, an ordinary mod is not");

	// A mission pack that names a rules file says so while it is on; an ordinary mod that does is not noted.
	ModChoiceType rules_pack = Kind_Mod("RulesPack", ModKindType::MISSIONS, "MO");
	rules_pack.ChangesRules = true;
	ModChoiceType rules_tech = Kind_Mod("RulesTech");
	rules_tech.ChangesRules = true;
	ModChoiceClass rules = Kind_Choice({mo, rules_pack, rules_tech, pack1}, {mo, rules_pack, rules_tech, pack1});
	Check(rules.Rule_Note(Id_Of(rules, "RulesPack")) == "Changes rules" && rules.Rule_Note(Id_Of(rules, "Pack1")).empty()
		&& rules.Rule_Note(Id_Of(rules, "RulesTech")).empty(), "an active mission pack that changes the rules says so");

	Check(choice.Toggle(Id_Of(choice, "Tech")) && choice.List() == "MO,PP,YRPack,Gedo", "the first change rewrites the list in the rules' order");

	ModChoiceClass missing = Kind_Choice({gedo, tech}, {gedo, tech});
	Check(missing.Rule_Note(Id_Of(missing, "Gedo")) == "Needs MO" && !missing.Is_Changed() && missing.List() == "Gedo,Tech", "a submod listed without its game is noted and the list is kept");
	Check(missing.Toggle(Id_Of(missing, "Gedo")) && missing.List() == "Tech", "and can be turned off");

	// The same game on twice in the list counts once, and an empty or unknown parent is no crash.
	ModChoiceClass twice = Kind_Choice({mo, gedo, mo}, all);
	Check(twice.List() == "MO,Gedo", "a mod listed twice is one mod");
	Check(twice.Rule_Note(Id_Of(twice, "Gedo")).empty() && twice.Rule_Note(9999).empty(), "a list in order has no notes");

	// The untrusted list: kinds and parents come from text we do not control.
	ModChoiceType bare_tech = tech;
	ModChoiceType bare_gedo = gedo;
	ModChoiceType bare_mo = mo;
	bare_tech.Declared = bare_gedo.Declared = bare_mo.Declared = false;
	ModChoiceClass untrusted = Kind_Choice({}, {bare_tech, bare_gedo, bare_mo});
	untrusted.Apply_Kinds({{"Gedo", ModKindType::SUBMOD, "Gedo"}, {"Tech", ModKindType::SUBMOD, "Gedo"}, {"", ModKindType::TOTAL, ""}, {"MO", Mod_Kind_From_Text("TOTAL!"), "Tech"}});
	Check(untrusted.Find(Id_Of(untrusted, "Gedo"))->Kind == ModKindType::SUBMOD && untrusted.Role(*untrusted.Find(Id_Of(untrusted, "Gedo"))) == ModKindType::ORDINARY && untrusted.Toggle(Id_Of(untrusted, "Gedo")) && untrusted.List() == "Gedo", "a mod list naming a mod as its own parent leaves it an ordinary mod");
}


int main(void)
{
	GetCurrentDirectory(sizeof(OriginalDirectory), OriginalDirectory);

	if (!Make_Root()) {
		std::printf("could not create the working directory\n");
		return(1);
	}

	std::printf("Working in %s\n\n", Root.c_str());

	Make_Tree();

	Test_Parsing();
	Test_Folder_Names();
	Test_Manifests();
	Test_Search_Order();
	Test_Mod_Files();
	Test_Overlays();
	Test_Finding();
	Test_Choices();
	Test_Choice_Rules();
	Test_Kinds();
	Test_Kind_Rules();
	Test_Kind_Command_Line();
	Test_Kind_Broken_Lists();
	Test_Player_Mod_List();
	Test_Install_Folder();
	Test_Map_Folders();
	Test_Mission_Packs();
	Test_No_Mods();

	Reset();
	Remove_Root();

	std::printf("\n%s\n", Failures == 0 ? "All checks passed." : "There were failures.");
	return(Failures == 0 ? 0 : 1);
}
