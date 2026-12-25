/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a mod's lobby declarations are read, resolved into launch keys and overlays, and merged into a map,
// from declaration text written for this test. No game data is read.

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "ini.h"
#include "lobbymodes.h"
#include "stocklobby.h"
#include "xstraw.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


char const * const MAPS =
	"\xEF\xBB\xBF; the modes and maps of a made-up mod\n"
	"[GameModes]\n"
	"0=Skirmish\n"
	"1=Walls Only \n"
	"2=Team Play\n"
	"3=Skirmish\n"
	"\n"
	"[Skirmish]\n"
	"CustomIniPath=INI\\Skirmish.ini\n"
	"[Walls Only]\n"
	"UIName=Only Walls\n"
	"ForcedOptions=WallsForced\n"
	"[WallsForced]\n"
	"chkAlpha=false\n"
	"cmbBeta=2\n"
	"chkGamma=true\n"
	"cmbSpeed=true\n"
	"chkHidden=1\n"
	"[Walls OnlyForcedSpawnIniOptions]\n"
	"GameMode=4\n"
	"Credits=999\n"
	"[Team Play]\n"
	"MapCodeIniName=Teams.ini\n"
	"MultiplayerOnly=true\n"
	"HumanPlayersOnly=yes\n"
	"\n"
	"[MultiMaps]\n"
	"0\t=\tMaps\\Test\\alpha\n"
	"1=Maps\\Test\\Beta ; a comment\n"
	"2=Maps\\Test\\missing\n"
	"[Maps\\Test\\alpha]\n"
	"Description=(2) Alpha\n"
	"GameModes=Skirmish,Walls Only\n"
	"ForcedOptions=mapForced\n"
	"ForcedSpawnIniOptions=mapSpawn\n"
	"Credits=500\n"
	"[Maps\\Test\\Beta]\n"
	"GameModes=Team Play\n"
	"[mapForced]\n"
	"cmbBeta=1\n"
	"[mapSpawn]\n"
	"GameSpeed=2\n";


char const * const OPTIONS =
	"[SkirmishLobby]\n"
	"CheckBoxes=chkAlpha,chkGamma,chkHidden\n"
	"DropDowns=cmbBeta,cmbSpeed\n"
	"[MultiplayerGameLobby]\n"
	"CheckBoxes=chkAlpha\n"
	"[ForcedSpawnIniOptions]\n"
	"FogOfWar=No\n"
	"Credits=1\n"
	"[MPColors]\n"
	"Teal=0,168,168,0\n"
	"Aqua=0, 255, 255, 2 ; bright\n"
	"Odd=300,5,7\n"
	"Short=1,2\n"
	"[RandomSelectors]\n"
	"Any Pair=0, 2\n"
	"No Members=\n"
	"Not Numbers=x,y\n"
	"[chkAlpha]\n"
	"Text=Alpha Rule\n"
	"ToolTip=Tip A\n"
	"Checked=True\n"
	"SpawnIniOption=AlphaKey\n"
	"CustomIniPath=INI\\Game Options\\Alpha.ini\n"
	"[chkGamma]\n"
	"OptionName=Gamma\n"
	"SpawnIniOption=GammaKey\n"
	"Reversed=yes\n"
	"CustomIniPath=INI\\Game Options\\Gamma.ini\n"
	"EnabledSpawnIniValue=On\n"
	"DisabledSpawnIniValue=Off\n"
	"[chkHidden]\n"
	"SpawnIniOption=HiddenKey\n"
	"Visible=0\n"
	"[cmbBeta]\n"
	"OptionName=Beta Level\n"
	"Items=INI\\Game Options\\B0.ini,INI\\Game Options\\B1.ini,INI\\Game Options\\B2.ini\n"
	"ItemLabels=Low,,High\n"
	"DataWriteMode=MapCode\n"
	"DefaultIndex=0\n"
	"[cmbSpeed]\n"
	"OptionName=Speed\n"
	"Items=6 Fast,5,4\n"
	"DataWriteMode=Index\n"
	"DefaultIndex=1\n"
	"SpawnIniOption=GameSpeed\n";


std::string Keys_Text(std::vector<LobbyKeyValueType> const & keys)
{
	std::string text;
	for (LobbyKeyValueType const & key : keys) {
		text += key.Key + "=" + key.Value + ";";
	}
	return(text);
}


std::string List_Text(std::vector<std::string> const & list)
{
	std::string text;
	for (std::string const & entry : list) {
		text += entry + ";";
	}
	return(text);
}


void Load_Map(INIClass & ini, char const * text)
{
	BufferStraw straw(text, (int)std::strlen(text));
	ini.Load(straw);
}

}


// The mode list as Mental Omega's client file writes it: a name with a blank after it, a name with a slash, and modes that
// have no section of their own.
char const * const CLIENT_MAPS =
	"[GameModes]\n"
	"0=Standard\n"
	"1=Mission Hard\n"
	"2=Co-Op MO2.0 Easy\n"
	"3=Defend/Survival \n"
	"[Standard]\n"
	"[Mission Hard]\n"
	"UIName=Campaign COOP\n"
	"HumanPlayersOnly=true\n"
	"[MultiMaps]\n"
	"0=MapsMO/Standard/actionreaction\n"
	"1=MapsMO/MO2.0/A1-Dead Gardens\n"
	"[MapsMO/Standard/actionreaction]\n"
	"Description=(2) Action Reaction\n"
	"GameModes=Standard\n"
	"[MapsMO/MO2.0/A1-Dead Gardens]\n"
	"Description=Allied 01: Dead Gardens\n"
	"GameModes=Mission Hard\n";


LobbyDeclarationsClass Client_Declarations(void)
{
	LobbyIniClass maps;
	LobbyIniClass options;
	maps.Parse(CLIENT_MAPS);
	LobbyDeclarationsClass lobby;
	lobby.Read(maps, options, "SkirmishLobby");
	// The mod folder holds the map code of two of the four modes.
	lobby.Check_Map_Codes([](std::string const & path) {
		return(path.find("Standard.ini") != std::string::npos || path.find("Mission Hard.ini") != std::string::npos);
	});
	return(lobby);
}


void Check_Mode_List_From_Client_Data(void)
{
	LobbyDeclarationsClass const lobby = Client_Declarations();
	Check(lobby.Modes.size() == 4, "the client's mode list gives four modes");
	Check(lobby.Modes[3].Name == "Defend/Survival", "a mode's name is trimmed and keeps its slash");
	Check(lobby.Modes[1].UIName == "Campaign COOP" && lobby.Modes[1].HumanPlayersOnly, "a mode section's UI name and human-only flag are read");
	Check(lobby.Modes[2].UIName == "Co-Op MO2.0 Easy", "a mode with no section is listed under its name");
	Check(lobby.Map_In_Mode("actionreaction.map", 0) && !lobby.Map_In_Mode("actionreaction.map", 1), "a declared map is offered only in its modes");
	Check(lobby.Map_In_Mode("A1-Dead Gardens.map", 1) && !lobby.Map_In_Mode("A1-Dead Gardens.map", 0), "the mode picks the maps by their declaration");
	Check(!lobby.Map_In_Mode("undeclared.map", 0), "a map no declaration names is offered in no mode without CustomMapModes");
}


// Gedo's list names "Co-Op MO2.0 Easy" while its maps and section say "Co-Op MO2Easy", and "Defend/Survival" names its
// overlay through CustomIniPath only.
char const * const GEDO_MAPS =
	"[GameModes]\n"
	"0=Standard\n"
	"1=Co-Op MO2.0 Easy\n"
	"2=Defend/Survival\n"
	"[Standard]\n"
	"[Co-Op MO2Easy]\n"
	"UIName=Co-Op MO2.0 Easy\n"
	"CustomIniPath=INI/Co-Op Hard.ini\n"
	"[Defend/Survival]\n"
	"UIName=Survival\n"
	"CustomIniPath=INI/Defend.ini\n"
	"[MultiMaps]\n"
	"0=MapsMO/MO2.0/A1-Dead Gardens\n"
	"1=MapsMO/Standard/alpha\n"
	"[MapsMO/MO2.0/A1-Dead Gardens]\n"
	"Description=Allied 01: Dead Gardens\n"
	"GameModes=Co-Op MO2Easy\n"
	"[MapsMO/Standard/alpha]\n"
	"GameModes=Standard,Defend/Survival\n";


LobbyDeclarationsClass Gedo_Declarations(bool legacy_paths)
{
	LobbyIniClass maps;
	LobbyIniClass options;
	maps.Parse(GEDO_MAPS);
	LobbyDeclarationsClass lobby;
	lobby.Read(maps, options, "SkirmishLobby");
	lobby.Drop_Duplicate_Modes();
	lobby.Check_Map_Codes([](std::string const & path) {
		return(path.find("Standard.ini") != std::string::npos || path.find("Co-Op Hard.ini") != std::string::npos
			|| path.find("Defend.ini") != std::string::npos);
	}, legacy_paths);
	return(lobby);
}


void Check_Map_Named_Modes(void)
{
	LobbyDeclarationsClass const lobby = Gedo_Declarations(true);
	int const coop = lobby.Find_Mode("Co-Op MO2Easy");
	Check(coop >= 0 && lobby.Modes[coop].UIName == "Co-Op MO2.0 Easy", "a mode only a map names is made from its own section");
	Check(lobby.Find_Mode("Co-Op MO2.0 Easy") < 0, "the same mode listed under its display name is dropped");
	Check(coop >= 0 && lobby.Map_In_Mode("A1-Dead Gardens.map", coop), "the maps that name the mode are offered in it");
	Check(lobby.Mode_Is_Playable(coop), "the mode takes the overlay its CustomIniPath names when its own file is missing");
	int const defend = lobby.Find_Mode("Defend/Survival");
	Check(defend >= 0 && lobby.Mode_Is_Playable(defend) && lobby.Modes[defend].MapCode.find("Defend.ini") != std::string::npos,
		"a listed mode takes its CustomIniPath file too");

	LobbyDeclarationsClass const strict = Gedo_Declarations(false);
	Check(!strict.Mode_Is_Playable(strict.Find_Mode("Defend/Survival")), "with legacy paths off the mode stays unavailable");
}


void Check_Missing_Map_Code(void)
{
	LobbyDeclarationsClass const lobby = Client_Declarations();
	Check(lobby.Mode_Is_Playable(0) && lobby.Mode_Is_Playable(1), "modes whose map code file is there can be played");
	Check(!lobby.Mode_Is_Playable(2) && !lobby.Mode_Is_Playable(3), "modes whose map code file is missing cannot");
	Check(lobby.Modes[2].Problem.find("Co-Op MO2.0 Easy.ini") != std::string::npos, "the reason names the missing file");
	Check(lobby.Playable_Mode(2) == 0 && lobby.Playable_Mode(1) == 1, "an unplayable wanted mode gives way to the first playable one");

	LobbyDeclarationsClass none = lobby;
	none.Check_Map_Codes([](std::string const &) { return(false); });
	Check(none.Playable_Mode(0) == -1, "no mode is playable when no map code file is there");
}


void Check_Missing_Map_Files(void)
{
	// Only alpha.map is on hand: the Co-Op mode's one map is missing, and Defend/Survival keeps alpha.
	LobbyDeclarationsClass lobby = Gedo_Declarations(true);
	lobby.Check_Map_Files([](std::string const & file) { return(file == "alpha.map"); });
	Check(lobby.Maps[0].Missing && !lobby.Maps[1].Missing, "only the map without a file is marked");
	int const coop = lobby.Find_Mode("Co-Op MO2Easy");
	Check(!lobby.Mode_Is_Playable(coop) && lobby.Modes[coop].Problem.find("maps") != std::string::npos,
		"a mode whose maps are all missing cannot be played, and says so");
	Check(lobby.Mode_Is_Playable(lobby.Find_Mode("Defend/Survival")) && lobby.Mode_Is_Playable(lobby.Find_Mode("Standard")),
		"a mode with a map on hand, or one no map names, stays playable");
	Check(lobby.Modes[lobby.Find_Mode("Defend/Survival")].FellBack, "the mode that used CustomIniPath says so");

	std::vector<std::string> const lines = lobby.Availability_Lines(false);
	Check(lines.size() == 2, "one line for the disabled mode and one for the missing map");
	Check(lines.size() == 2 && lines[0].find("Co-Op MO2Easy is disabled") != std::string::npos, "the mode line says disabled");
	Check(lines.size() == 2 && lines[1].find("a1-dead gardens.map is hidden") != std::string::npos, "the map line names the file");
	Check(lobby.Availability_Lines(true)[0].find("is hidden") != std::string::npos, "a hiding mod's mode line says hidden");

	lobby.Drop_Unplayable_Modes();
	Check(lobby.Find_Mode("Co-Op MO2Easy") < 0 && lobby.Find_Mode("Standard") >= 0, "hiding removes only the unplayable modes");

	LobbyDeclarationsClass strict = Gedo_Declarations(false);
	strict.Check_Map_Files([](std::string const &) { return(true); });
	Check(strict.Availability_Lines(false).size() == 2, "a mode missing its map code file is listed in the log with its file");

	LobbyChoiceType choice;
	choice.Mode = "Standard";
	Check(lobby.Overlays(choice, "alpha.map").size() == lobby.Overlays(choice, "alpha.map", false).size() + 1,
		"GlobalCode.ini can be left out of the required files");
}


void Check_Network_Line(void)
{
	LobbyDeclarationsClass const lobby = Client_Declarations();
	LobbyChoiceType choice;
	choice.Mode = "Mission Hard";
	std::string const text = lobby.Network_Text(choice);
	Check(text.size() < 400, "the LAN line is short enough for the options packet");

	LobbyChoiceType read;
	using ReadType = LobbyDeclarationsClass::NetworkReadType;
	Check(lobby.Network_Read(text, read) == ReadType::OK && read.Mode == "Mission Hard", "a LAN line reads back as the host's choice");

	choice.Mode = "Co-Op MO2.0 Easy";
	Check(lobby.Network_Read(lobby.Network_Text(choice), read) == ReadType::UNPLAYABLE, "a LAN line for a mode whose file is missing here is unplayable");
	choice.Mode = "Standard";
	Check(lobby.Network_Read("Lzzzz", read) == ReadType::MALFORMED, "a short line is malformed");
	std::string why;
	Check(lobby.Network_Read(lobby.Network_Text(choice) + "x", read, &why) == ReadType::UNKNOWN_MODE && why.find("'Standardx'") != std::string::npos,
		"a mode that is not declared is refused and named");

	// The earlier line, with a signature and one digit per option, is still read when the declarations are the same.
	std::string old = "L" + std::string(8, '0') + "|" + lobby.Choice_Digits(choice) + "|" + choice.Mode;
	Check(lobby.Network_Read(old, read) == ReadType::SIGNATURE, "an earlier line from other declarations is refused");
	char sig[16];
	std::snprintf(sig, sizeof(sig), "%08x", lobby.Signature());
	old = "L" + std::string(sig) + "|" + lobby.Choice_Digits(choice) + "|" + choice.Mode;
	Check(lobby.Network_Read(old, read) == ReadType::OK && read.Mode == "Standard", "an earlier line from equal declarations is still read");
}


// A host and a guest whose files differ: the choice goes by name, so only what the host chose has to exist on both.
void Check_Differing_Declarations(void)
{
	LobbyDeclarationsClass host = Client_Declarations();
	for (char const * name : {"chkAlpha", "cmbSpeed", "chkGamma"}) {
		LobbyOptionType option;
		option.Name = name;
		if (name[0] == 'c') {
			option.Kind = LobbyOptionKind::LIST;
			option.Items = {"a", "b", "c", "d"};
		}
		host.Options.push_back(option);
	}
	Check(!host.Options.empty() && host.Modes.size() > 1, "the test declarations have modes and options");
	LobbyChoiceType choice;
	choice.Mode = "Standard";
	for (LobbyOptionType const & option : host.Options) {
		choice.Set(option.Name, option.Value_Count() - 1);
	}
	std::string const tokens = host.Choice_Tokens(choice);

	LobbyChoiceType read;
	Check(host.Choice_From_Tokens("Standard", tokens, read).empty() && read.Values.size() == choice.Values.size(), "equal declarations read the whole choice");

	// The guest declares more modes and options than the host.
	LobbyDeclarationsClass richer = host;
	LobbyModeType extra = host.Modes[0];
	extra.Name = "Extra Mode";
	richer.Modes.push_back(extra);
	LobbyOptionType option = host.Options[0];
	option.Name = "chkExtraOption";
	richer.Options.push_back(option);
	Check(richer.Signature() != host.Signature(), "the guest's declarations differ");
	Check(richer.Choice_From_Tokens("Standard", tokens, read).empty() && read.Values.size() == choice.Values.size() && read.Value_Of("chkExtraOption", -1) == -1,
		"a guest with extra modes and options reads the choice, and the extra option keeps its default");
	LobbyChoiceType bare;
	bare.Mode = "Standard";
	Check(host.Choice_Tokens(bare).size() == host.Options.size() * 5, "the host sends a token for every declared option, set or not");
	LobbyDeclarationsClass keyed = richer;
	keyed.Options.back().LaunchKey = "ExtraKey";
	std::string const keyedWhy = keyed.Choice_From_Tokens("Standard", tokens, read);
	Check(keyedWhy.find("'chkExtraOption'") != std::string::npos, "a guest option that writes a launch key and is not the host's is refused and named");

	// The guest lacks the host's mode.
	LobbyDeclarationsClass fewerModes = host;
	fewerModes.Modes.erase(fewerModes.Modes.begin() + host.Find_Mode("Standard"));
	std::string why = fewerModes.Choice_From_Tokens("Standard", tokens, read);
	Check(why.find("'Standard'") != std::string::npos, "a guest that lacks the host's mode is told its name");

	// The guest lacks an option the host set.
	LobbyDeclarationsClass fewerOptions = host;
	fewerOptions.Options.pop_back();
	why = fewerOptions.Choice_From_Tokens("Standard", tokens, read);
	Check(!why.empty() && why.find("missing") != std::string::npos, "a guest that lacks an option the host set refuses");

	// The guest's option has fewer values than the host's choice.
	LobbyDeclarationsClass narrower = host;
	for (LobbyOptionType & each : narrower.Options) {
		if (each.Value_Count() > 2) {
			each.Items.resize(2);
			why = narrower.Choice_From_Tokens("Standard", tokens, read);
			Check(why.find("'" + each.Name + "'") != std::string::npos, "a value out of range is refused and the option named");
			break;
		}
	}

	// Over a line, a differing guest reads it by name.
	Check(richer.Network_Read(host.Network_Text(choice), read) == LobbyDeclarationsClass::NetworkReadType::OK, "a LAN line is read by a guest with other declarations");
}


void Check_Map_Names(void)
{
	Check(Lobby_Map_Name("(2) Action Reaction", "", "a.map") == "Action Reaction", "a player count prefix is dropped");
	Check(Lobby_Map_Name("(2-4)  Moon  Base ", "", "a.map") == "Moon Base", "a ranged prefix and extra blanks are dropped");
	Check(Lobby_Map_Name("", "[8] Eight", "a.map") == "Eight", "the map's own name is used without a declaration");
	Check(Lobby_Map_Name("Allied 01: Dead Gardens", "Dead Gardens", "a.map") == "Allied 01: Dead Gardens", "the declaration wins over the map's own name");
	Check(Lobby_Map_Name("", "\xE9\x9A\x8F\xE6\x9C\xBA", "Alaman.map") == "Alaman", "a name the font cannot draw gives way to the file name");
	LobbyIniClass listed;
	listed.Parse("[MultiMaps]\n0=MapsMO\\Standard\\alpha\n1=mapsmo/standard/beta\n2=MapsMO\\Cooperative\\coop_one\n3=loose\n4=..\\outside\\map\n5=C:\\maps\\map\n6=\\rooted\\map\n7=\n");
	std::vector<std::string> const folders = Lobby_Map_Folders(listed);
	Check(folders.size() == 2 && folders[0] == "MapsMO/Standard/" && folders[1] == "MapsMO/Cooperative/", "each map folder is listed once, and none outside the mod folder");
	Check(Lobby_Map_Folders(LobbyIniClass()).empty(), "a list without maps names no folder");

	Check(Lobby_Map_Name("", "", "MapsMO/Standard/BloodFeudTwo.map") == "Blood Feud Two", "the file name is read as words");
	Check(Lobby_Map_Name("", "No Name", "MapsMO/a_hill_to_die_on.map") == "A Hill To Die On", "a placeholder name gives way to a cleaned file name");
	Check(Lobby_Map_Name("", "<none>", "Moon_Walk.map") == "Moon Walk", "<none> is a placeholder");
	Check(Lobby_Map_Name("(4) DEAD GARDENS", "", "a.map") == "Dead Gardens", "a name in capitals gets capitals on its words only");
	Check(Lobby_Map_Name("(4) a little moonwalk", "", "a.map") == "A Little Moonwalk", "a name in lower case gets capitals on its words");
	Check(Lobby_Map_Name("(2) A little Moonwalk", "", "a.map") == "A little Moonwalk", "a name with mixed case is a person's and stays");
	Check(Lobby_Map_Name("", "USA", "a.map") == "USA", "a short name in capitals stays");
	Check(Lobby_Map_Name("", "No Name", "BloodFeudTwo.map", false) == "No Name", "TidyMapNames=no keeps the map's own name");
	Check(Lobby_Map_Name("", "", "a_hill.map", false) == "a hill", "TidyMapNames=no keeps the file name as words");
}


// A co-op and a challenge mode, and a map that fixes the computer seats, as the CnCNet client's files write them.
void Check_Co_Op_Layout()
{
	LobbyIniClass maps;
	maps.Parse(
		"[GameModes]\n"
		"0=Open\n"
		"1=Co-Op Hard\n"
		"2=Challenge Easy\n"
		"3=Locked\n"
		"[Co-Op Hard]\n"
		"CoopDifficultyLevel=0\n"
		"HumanPlayersOnly=true\n"
		"MultiplayerOnly=true\n"
		"[Challenge Easy]\n"
		"CoopDifficultyLevel=2\n"
		"[Locked]\n"
		"ForceNoTeams=true\n"
		"ForceRandomStartLocations=yes\n"
		"[MultiMaps]\n"
		"0=Maps\\Coop\\duo\n"
		"1=Maps\\Std\\plain\n"
		"2=Maps\\Coop\\solo\n"
		"[Maps\\Coop\\duo]\n"
		"GameModes=Co-Op Hard,Challenge Easy\n"
		"IsCoopMission=true\n"
		"MinPlayers=2\n"
		"DisallowedPlayerSides=1,2,3\n"
		"DisallowedPlayerColors=0,1,3\n"
		"EnemyHouse0=4,1,2 ; Confederation, Red\n"
		"EnemyHouse1=4,7,3\n"
		"EnemyHouse3=9,9,9\n"
		"AllyHouse0=2,3,4\n"
		"AllyHouse1=1,5,6\n"
		"[Maps\\Coop\\solo]\n"
		"GameModes=Challenge Easy\n"
		"IsCoopMission=true\n"
		"[Maps\\Std\\plain]\n"
		"MinPlayers=2\n"
		"GameModes=Open,Locked\n");
	LobbyDeclarationsClass lobby;
	lobby.Read(maps, LobbyIniClass(), "SkirmishLobby");

	LobbyLayoutType const hard = lobby.Layout(lobby.Find_Mode("Co-Op Hard"), "duo.map");
	Check(hard.Coop && hard.HumansOnly && hard.Difficulty == 0, "a co-op map in a co-op mode fixes the seats and takes its difficulty");
	Check(hard.Enemies.size() == 2 && hard.Enemies[0].Side == 4 && hard.Enemies[0].Color == 1 && hard.Enemies[0].Start == 2
		&& hard.Enemies[1].Color == 7 && hard.Enemies[1].Start == 3, "the computer seats are the map's EnemyHouse entries, ending at the first gap");
	Check(hard.Side_Allowed(0) && !hard.Side_Allowed(2) && hard.Side_Allowed(4) && !hard.Side_Allowed(-1), "barred countries are refused, and random with them");
	Check(hard.Color_Allowed(2) && !hard.Color_Allowed(1), "barred colors are refused");
	Check(hard.Start_Reserved(2) && hard.Start_Reserved(3) && !hard.Start_Reserved(0), "a computer seat reserves its start");
	Check(hard.Allies.size() == 2 && hard.Allies[0].Side == 2 && hard.Allies[1].Start == 6, "the people's computer seats are the map's AllyHouse entries");
	Check(hard.Computers().size() == 4 && hard.Computers()[0].Side == 2 && hard.Computers()[2].Side == 4, "the allies come before the enemies in the seat list");
	Check(hard.Start_Reserved(4) && hard.Start_Reserved(6), "an allied computer seat reserves its start too");
	Check(hard.MinPeople == 2 && !hard.People_Problem(1).empty() && hard.People_Problem(2).empty() && hard.People_Problem(3).empty(),
		"a co-op map needs as many people as its MinPlayers");
	Check(lobby.Layout(lobby.Find_Mode("Challenge Easy"), "solo.map").People_Problem(1).empty(), "a map that names no MinPlayers can be started by one person");
	Check(lobby.Layout(lobby.Find_Mode("Open"), "plain.map").People_Problem(1).empty(), "MinPlayers of an ordinary map holds nobody back, since computer players can fill it");
	Check(lobby.Layout(lobby.Find_Mode("Challenge Easy"), "duo.map").Difficulty == 2, "another mode sets another difficulty");
	Check(!lobby.Layout(lobby.Find_Mode("Open"), "duo.map").Coop, "a map in a mode that does not list it fixes no seats");
	Check(!lobby.Layout(lobby.Find_Mode("Open"), "plain.map").Coop && !lobby.Layout(lobby.Find_Mode("Open"), "plain.map").NoTeams,
		"an ordinary map fixes none");

	LobbyLayoutType const locked = lobby.Layout(lobby.Find_Mode("Locked"), "plain.map");
	Check(!locked.Coop && locked.NoTeams && locked.RandomStarts, "a mode's team and start locks hold on an ordinary map");
	Check(!locked.Team_Allowed(1) && locked.Team_Allowed(-1) && locked.Settled_Team(1, {}) == -1, "a mode without teams takes a person's team away");
	Check(!locked.Start_Allowed(0) && locked.Start_Allowed(-1), "a mode with random starts lets nobody choose one");
	Check(hard.Start_Allowed(0) && !hard.Start_Allowed(2), "a person may choose any start a computer seat does not hold");
	Check(locked.Side_Allowed(-1) && locked.Side_Allowed(3), "an ordinary map bars nothing");
	Check(hard.EnemiesAllied, "the computer seats are allies unless the mod says otherwise");
	lobby.CoopEnemiesAllied = false;
	Check(!lobby.Layout(lobby.Find_Mode("Co-Op Hard"), "duo.map").EnemiesAllied, "the mod's CoopEnemiesAllied key turns that off");
	lobby.CoopMinPlayers = false;
	Check(lobby.Layout(lobby.Find_Mode("Co-Op Hard"), "duo.map").People_Problem(1).empty(), "the mod's CoopMinPlayers key lets one person start a co-op map");
}


// The game's own modes as declarations: which are offered, which maps each takes, and what each asks of the teams.
static void Check_Stock_Modes(void)
{
	auto const mode = [](int index, MPModeKind kind, char const * label, char const * rules, char const * filter, bool random, bool allies, bool must) {
		MPModeType type;
		type.Index = index;
		type.Kind = kind;
		type.Name = label;
		type.Tip = std::string("STT:") + label;
		type.RulesOverride = rules;
		type.MapFilter = filter;
		type.RandomMapsAllowed = random;
		type.AlliesAllowed = allies;
		type.MustAlly = must;
		return(type);
	};
	std::vector<MPModeType> const modes = {
		mode(1, MPModeKind::Battle, "GUI:Battle", "battle.ini", "standard", true, true, false),
		mode(2, MPModeKind::FreeForAll, "GUI:FreeForAll", "ffa.ini", "standard", true, false, false),
		mode(3, MPModeKind::Cooperative, "GUI:Cooperative", "coop.ini", "cooperative", false, true, false),
		mode(4, MPModeKind::Unholy, "GUI:UnholyAlliance", "unholy.ini", "standard", false, true, false),
		mode(5, MPModeKind::ManBattle, "GUI:Megawealth", "missing.ini", "megawealth", false, true, false),
		mode(9, MPModeKind::Battle, "GUI:TeamGame", "team.ini", "teamgame", false, true, true),
	};
	std::vector<StockMapType> const maps = {
		{"PLAIN.MAP", "", false},
		{"Both.MAP", "Standard, teamgame ", false},
		{"RICH.MAP", "megawealth", false},
		{"COOP.MAP", "cooperative ", false},
		{"own.yrm", "somethingelse", true},
		{"ownrich.yrm", "megawealth", true},
	};
	LobbyDeclarationsClass const lobby = Stock_Lobby_Build(modes, maps, "RandMap.Sed",
		[](std::string const & label) { return(label == "GUI:FreeForAll" ? std::string("Jeder gegen jeden") : label); },
		[](std::string const & file) { return(file != "missing.ini"); });

	Check(lobby.Stock && lobby.Modes.size() == 5 && lobby.Find_Mode("Cooperative") < 0, "stock modes are offered without Cooperative");
	int const battle = lobby.Find_Mode("Battle");
	int const free_for_all = lobby.Find_Mode("FreeForAll");
	int const unholy = lobby.Find_Mode("UnholyAlliance");
	int const rich = lobby.Find_Mode("Megawealth");
	int const team = lobby.Find_Mode("TeamGame");
	Check(battle == 0, "the first stock mode is Battle");
	Check(lobby.Modes[free_for_all].UIName == "Jeder gegen jeden", "a stock mode shows the string table's name and keeps its own");
	Check(lobby.Mode_Is_Playable(battle) && !lobby.Mode_Is_Playable(rich), "a stock mode without its rules file cannot be picked");

	Check(lobby.Map_In_Mode("plain.map", battle) && lobby.Map_In_Mode("plain.map", unholy) && !lobby.Map_In_Mode("plain.map", team), "a map with no list is a standard map");
	Check(lobby.Map_In_Mode("both.map", battle) && lobby.Map_In_Mode("both.map", team) && !lobby.Map_In_Mode("both.map", rich), "a map is offered in the modes it lists");
	Check(lobby.Map_In_Mode("rich.map", rich) && !lobby.Map_In_Mode("rich.map", battle), "a mode's own copy of a map is offered in that mode alone");
	Check(!lobby.Map_In_Mode("coop.map", battle) && !lobby.Map_In_Mode("coop.map", team), "a cooperative map is offered in no mode");
	Check(lobby.Map_In_Mode("own.yrm", battle) && !lobby.Map_In_Mode("ownrich.yrm", battle) && lobby.Map_In_Mode("ownrich.yrm", rich), "a map file with a list no mode knows is a standard map");
	Check(lobby.Map_In_Mode("randmap.sed", battle) && lobby.Map_In_Mode("RandMap.Sed", free_for_all) && !lobby.Map_In_Mode("RandMap.Sed", unholy), "a random map is offered where the mode's flag is set");

	LobbyLayoutType const open = lobby.Layout(battle, "plain.map");
	LobbyLayoutType const alone = lobby.Layout(free_for_all, "plain.map");
	LobbyLayoutType const allied = lobby.Layout(team, "both.map");
	Check(open.Settled_Team(-1, {}) == -1 && open.Settled_Team(2, {}) == 2 && !open.NoTeams, "Battle leaves the teams alone");
	Check(alone.NoTeams && alone.Settled_Team(2, {}) == -1, "Free For All takes the teams away");
	Check(allied.Settled_Team(-1, {}) == 0 && allied.Settled_Team(-1, {0}) == 1 && allied.Settled_Team(-1, {0, 1}) == 0 && allied.Settled_Team(3, {0}) == 3,
		"Team Alliance gives everyone a team");
	Check(lobby.Layout(unholy, "plain.map").ForceBases && !open.ForceBases, "Unholy Alliance is played with bases");

	std::vector<LobbyKeyValueType> const keys = lobby.Launch_Keys(LobbyChoiceType::From_Text("TeamGame"), "both.map");
	Check(keys.size() == 1 && keys[0].Key == "GameMode" && keys[0].Value == "9", "a stock mode writes its GameMode number");
}


int main(void)
{
	LobbyIniClass maps;
	maps.Parse(MAPS);
	LobbyIniClass options;
	options.Parse(OPTIONS);

	LobbyDeclarationsClass decl;
	Check(decl.Read(maps, options, "SkirmishLobby"), "declarations with modes read as present");

	// The text reader: a byte order mark, comments, tabs around '=' and a repeated name.
	Check(maps.Find("GAMEMODES") != nullptr, "section names match without regard to case");
	Check(maps.Get("MultiMaps", "0") == "Maps\\Test\\alpha", "tabs around '=' are trimmed");
	Check(maps.Get("MultiMaps", "1") == "Maps\\Test\\Beta", "a comment after a value is dropped");

	// Modes: a repeated name is listed once, the UI name and map code fall back to the mode name.
	Check(decl.Modes.size() == 3, "three modes, the repeated one listed once");
	Check(decl.Modes[1].Name == "Walls Only" && decl.Modes[1].UIName == "Only Walls", "a mode's name is trimmed and UIName read");
	Check(decl.Modes[0].MapCode == "INI\\Map Code\\Skirmish.ini", "a mode's map code is its name in INI\\Map Code, not CustomIniPath");
	Check(decl.Modes[2].MapCode == "INI\\Map Code\\Teams.ini", "MapCodeIniName names the mode's map code");
	Check(decl.Modes[2].MultiplayerOnly && decl.Modes[2].HumanPlayersOnly, "MultiplayerOnly and HumanPlayersOnly are read");
	Check(Keys_Text(decl.Modes[1].ForcedLaunch) == "GameMode=4;Credits=999;", "a mode's <name>ForcedSpawnIniOptions are read in order");

	// Random country selectors: a name with at least one country number is kept, with its numbers in order.
	Check(decl.Selectors.size() == 1 && decl.Selectors[0].Name == "Any Pair" && decl.Selectors[0].Sides == std::vector<int>({0, 2}),
		"a random selector with countries is read, and one with none is left out");

	// [MPColors]: a color needs a name and three numbers; the fourth is its place in the game's list, else its place here.
	Check(decl.Colors.size() == 3 && decl.Colors[0].Name == "Teal" && decl.Colors[0].Green == 168 && decl.Colors[0].Index == 0
		&& decl.Colors[1].Name == "Aqua" && decl.Colors[1].Blue == 255 && decl.Colors[1].Index == 2, "the mod's colors are read with their swatches and indexes");
	Check(decl.Colors[2].Name == "Odd" && decl.Colors[2].Red == 255 && decl.Colors[2].Index == 2, "a swatch value is held to a byte and a missing index counts from the list");

	// Options: check boxes first, then drop-downs, each in its list's order.
	Check(decl.Options.size() == 5, "the lobby section lists five options");
	Check(decl.Find_Option("chkAlpha") == 0 && decl.Find_Option("cmbSpeed") == 4, "check boxes come before drop-downs");
	Check(decl.Options[0].Label == "Alpha Rule" && decl.Options[0].Tip == "Tip A" && decl.Options[0].Default == 1, "a check box's text, tip and default");
	Check(decl.Options[1].Label == "Gamma" && decl.Options[1].Reversed, "OptionName labels a check box without Text; Reversed is read");
	Check(!decl.Options[2].Shown && decl.Options[2].Label == "chkHidden", "Visible=0 hides an option");
	Check(decl.Options[3].Labels[0] == "Low" && decl.Options[3].Labels[1] == "INI\\Game Options\\B1.ini", "an empty item label shows the item");
	Check(decl.Options[3].WriteMode == LobbyWriteMode::MAPCODE && decl.Options[4].WriteMode == LobbyWriteMode::INDEX, "DataWriteMode is read");
	Check(decl.Options[4].Default == 1, "DefaultIndex is a drop-down's default");

	// Maps: a [MultiMaps] entry with no section of its own is skipped.
	Check(decl.Maps.size() == 2, "two maps; the one with no section is skipped");
	Check(decl.Maps[1].File == "beta.map", "a map's file is its last path part, lower case, with .map");
	Check(decl.Find_Map("C:\\Games\\ALPHA.MAP") == 0, "a map on hand is matched by file name alone");
	Check(decl.Map_In_Mode("alpha.map", decl.Find_Mode("walls only")), "a map is offered in the modes it lists");
	Check(!decl.Map_In_Mode("beta.map", decl.Find_Mode("Walls Only")), "a map is not offered in other modes");
	Check(!decl.Map_In_Mode("other.map", 0), "an undeclared map is offered in no mode by default");
	decl.CustomMapModes = {"skirmish"};
	Check(decl.Map_In_Mode("other.map", 0) && !decl.Map_In_Mode("other.map", 1), "CustomMapModes offers undeclared maps in the modes it names");

	// Forced options: the mode's apply, then the map's over them. A number forces only a drop-down.
	LobbyChoiceType choice;
	choice.Mode = "Walls Only";
	choice.Set("chkAlpha", 1);
	choice.Set("cmbSpeed", 2);
	std::vector<LobbyResolvedType> resolved = decl.Resolve(choice, "alpha.map");
	Check(resolved[0].Value == 0 && resolved[0].Forced && resolved[0].ForcedBy == "Only Walls", "the mode forces a check box off and names itself");
	Check(resolved[3].Value == 1 && resolved[3].Forced && resolved[3].ForcedBy.empty(), "the map's forced value wins over the mode's");
	Check(resolved[4].Value == 2 && !resolved[4].Forced, "true does not force a drop-down");
	Check(resolved[2].Value == 0 && !resolved[2].Forced, "a number does not force a check box");
	resolved = decl.Resolve(choice, "beta.map");
	Check(resolved[3].Value == 2, "without the map, the mode's drop-down value holds");
	Check(choice.Value_Of("chkAlpha", -1) == 1, "forcing leaves the person's own choice in place");

	// Launch keys: the options in order, then the lobby's forced keys, the mode's and the map's.
	LobbyChoiceType plain;
	plain.Mode = "Skirmish";
	plain.Set("chkGamma", 1);
	Check(Keys_Text(decl.Launch_Keys(plain, "other.map")) == "AlphaKey=True;GammaKey=Off;HiddenKey=False;GameSpeed=1;FogOfWar=No;Credits=1;",
		"check boxes write True/False, reversed and custom values; Index writes the item");
	Check(Keys_Text(decl.Launch_Keys(choice, "alpha.map")) == "AlphaKey=False;GammaKey=Off;HiddenKey=False;GameSpeed=2;FogOfWar=No;Credits=500;GameMode=4;",
		"a later key keeps the first place and takes the last value");

	// Overlays: the mode's map code, GlobalCode.ini, the check boxes, then the drop-downs.
	plain.Set("chkGamma", 0);
	Check(List_Text(decl.Overlays(plain, "other.map")) ==
		"INI\\Map Code\\Skirmish.ini;INI\\Map Code\\GlobalCode.ini;INI\\Game Options\\Alpha.ini;INI\\Game Options\\Gamma.ini;INI\\Game Options\\B0.ini;",
		"a reversed check box applies its overlay when cleared");
	Check(List_Text(decl.Overlays(choice, "alpha.map")) == "INI\\Map Code\\Walls Only.ini;INI\\Map Code\\GlobalCode.ini;INI\\Game Options\\B1.ini;",
		"forced values decide the overlays");

	// The choice's text form for settings and saves.
	LobbyChoiceType const back = LobbyChoiceType::From_Text(choice.To_Text());
	Check(back.Mode == "Walls Only" && back.Value_Of("chkAlpha", -1) == 1 && back.Value_Of("cmbSpeed", -1) == 2, "a choice reads back from its text");
	Check(LobbyChoiceType::From_Text("Skirmish|junk|x=y|cmbBeta=2").Values.size() == 1, "malformed parts of a choice's text are skipped");
	Check(LobbyChoiceType::From_Text("").Is_Empty(), "empty text is no choice");

	// A room sends the choice as a mode name and one character per option, and reads it back against its own declarations.
	std::string const digits = decl.Choice_Digits(choice);
	Check(digits.size() == decl.Options.size(), "a choice has one character per declared option");
	Check(digits[decl.Find_Option("chkAlpha")] == '1' && digits[decl.Find_Option("cmbSpeed")] == '2' && digits[decl.Find_Option("chkGamma")] == '.',
		"a value the person set is a digit and the rest are dots");
	LobbyChoiceType received;
	Check(decl.Choice_From_Digits("walls only", digits, received) && received.Mode == "Walls Only" && received.Value_Of("cmbSpeed", -1) == 2
		&& received.Value_Of("chkGamma", -1) == -1, "the digits read back as the choice, with the mode named as the declaration names it");
	Check(!decl.Choice_From_Digits("No Such Mode", digits, received) && !decl.Choice_From_Digits("Walls Only", "11", received),
		"a mode the files lack or digits that do not match the options are refused");
	unsigned int const signature = decl.Signature();
	LobbyDeclarationsClass fewer = decl;
	fewer.Options.pop_back();
	Check(signature == decl.Signature() && signature != fewer.Signature(), "the signature follows the declared options and is stable");
	LobbyDeclarationsClass renamed = decl;
	renamed.Modes[0].Name = "Renamed";
	Check(signature != renamed.Signature(), "the signature follows the mode names");

	// The room's lobby section lists its own options.
	LobbyDeclarationsClass room;
	Check(room.Read(maps, options, "MultiplayerGameLobby") && room.Options.size() == 1 && room.Options[0].Name == "chkAlpha",
		"the room reads the options its own lobby section lists");

	// Labels in a script the interface font cannot draw, as in Mental Omega's own client, give way to the declared names.
	LobbyIniClass chinese_maps;
	chinese_maps.Parse("[GameModes]\n0=Standard\n[Standard]\nUIName=" "\xE5\xB8\xB8\xE8\xA7\x84" "\n");
	LobbyIniClass chinese_options;
	chinese_options.Parse("[SkirmishLobby]\nCheckBoxes=chkShortGame\nDropDowns=cmbOreGrowth\n"
		"[chkShortGame]\nText=" "\xE7\x9F\xAD" "\nToolTip=" "\xE7\x9F\xAD" "\n"
		"[cmbOreGrowth]\nOptionName=" "\xE7\x9F\xAD" "\nItems=INI\\Game Options\\OreStandard.ini,INI\\Game Options\\OreDouble.ini\n"
		"ItemLabels=" "\xE7\x9F\xAD" ",Double\n");
	LobbyDeclarationsClass chinese;
	chinese.Read(chinese_maps, chinese_options, "SkirmishLobby");
	Check(chinese.Modes[0].UIName == "Standard", "a mode named in Chinese shows its section name");
	Check(chinese.Options[0].Label == "Short Game" && chinese.Options[0].Tip.empty(), "a check box labelled in Chinese shows its name as words and loses its tip");
	Check(chinese.Options[1].Label == "Ore Growth" && chinese.Options[1].Labels[0] == "Ore Standard" && chinese.Options[1].Labels[1] == "Double",
		"a drop-down's label and an item's label in Chinese show their names as words, and a Latin one stays");

	// A game with no declarations has none.
	LobbyDeclarationsClass none;
	Check(!none.Read(LobbyIniClass(), LobbyIniClass(), "SkirmishLobby") && none.Is_Empty(), "no files, no declarations");

	// Map code merges into the map: object swaps and removals, entries replaced or removed, and the mode's include.
	char const * const map_text =
		"[Basic]\nName=Test\n"
		"[Header]\nNumberStartingPoints=2\n"
		"[Structures]\n"
		"0=Neutral,CAPAD,256,1,1,64,None,1\n"
		"1=Neutral,CAOLD,256,2,2,64,None,1\n"
		"2=Americans,GAPOWR,256,3,3,64,None,1\n"
		"[Terrain]\n100=TREE01\n101=TREE02\n"
		"[GAPOWR]\nTechLevel=1\nPower=100\n";
	LobbyIniClass code;
	code.Parse(
		"[ReplaceMapStructures]\nCAPAD=\nCAOLD=CANEW\n"
		"[ReplaceMapTerrain]\nTREE01=TREE05\n"
		"[GAPOWR]\nTechLevel=11\n"
		"[Header]\nNumberStartingPoints=\n"
		"[GameModeIncludes]\nWalls Only=INI\\extra.ini\n");
	LobbyIniLoader const loader = [](std::string const & path, LobbyIniClass & ini) {
		if (path != "INI\\extra.ini") {
			return(false);
		}
		ini.Parse("[GAPOWR]\nPower=5\n");
		return(true);
	};

	INIClass map;
	Load_Map(map, map_text);
	Lobby_Apply_Map_Code(map, code, "Walls Only", loader);
	Check(!map.Is_Present("Structures", "0"), "an empty ReplaceMap value removes the object");
	Check(map.Get_String("Structures", "1") == "Neutral,CANEW,256,2,2,64,None,1", "a ReplaceMap value swaps the object's type");
	Check(map.Get_String("Structures", "2") == "Americans,GAPOWR,256,3,3,64,None,1", "other objects stay");
	Check(map.Get_String("Terrain", "100") == "TREE05" && map.Get_String("Terrain", "101") == "TREE02", "terrain is swapped by its value");
	Check(map.Get_Int("GAPOWR", "TechLevel") == 11, "an overlay entry replaces the map's");
	Check(!map.Is_Present("Header", "NumberStartingPoints"), "an empty overlay value removes the map's entry");
	Check(map.Get_Int("GAPOWR", "Power") == 5, "the mode's include applies after the file");
	Check(!map.Section_Present("GameModeIncludes") && !map.Section_Present("ReplaceMapStructures"), "the control sections stay out of the map");

	INIClass other;
	Load_Map(other, map_text);
	Lobby_Apply_Map_Code(other, code, "Skirmish", loader);
	Check(other.Get_Int("GAPOWR", "Power") == 100, "another mode's include is not applied");

	Check_Mode_List_From_Client_Data();
	Check_Missing_Map_Code();
	Check_Missing_Map_Files();
	Check_Map_Named_Modes();
	Check_Network_Line();
	Check_Differing_Declarations();
	Check_Map_Names();
	Check_Co_Op_Layout();
	Check_Stock_Modes();

	std::printf("%s\n", Failures == 0 ? "all checks passed" : "CHECKS FAILED");
	return(Failures == 0 ? 0 : 1);
}
