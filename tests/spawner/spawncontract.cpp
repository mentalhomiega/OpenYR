/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the launch file the CnCNet client writes, with no engine and no game data: unwritten
// keys, seat order, the reader's silent repairs, and the values two machines must agree on.

#include <cstdio>
#include <cstring>
#include <string>

#include "ini.h"
#include "playercolor.h"
#include "spawnerconfig.h"
#include "xstraw.h"

namespace {

using LaunchType = SpawnerConfigClass::LaunchType;
using OccupancyType = SpawnerConfigClass::OccupancyType;

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-64s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


// What the client writes to resume a saved campaign. It names almost nothing: the saved game
// carries the houses, the options and the kind of game they were played as.
char const _Resume[] =
	"[Settings]\n"
	"Scenario=spawnmap.ini\n"
	"SaveGameName=SAVEGAME.001\n"
	"LoadSaveGame=Yes\n"
	"SidebarHack=True\n"
	"CustomLoadScreen=Resources/l600s01.pcx\n"
	"Firestorm=No\n"
	"GameSpeed=1\n";


// What the client writes to start a campaign mission. It names no player and no color, since
// the map says who is playing.
char const _Campaign[] =
	"[Settings]\n"
	"Scenario=spawnmap.ini\n"
	"CampaignID=-1\n"
	"GameSpeed=1\n"
	"Firestorm=False\n"
	"CustomLoadScreen=Resources/l600s01.pcx\n"
	"IsSinglePlayer=Yes\n"
	"SidebarHack=True\n"
	"Side=0\n"
	"BuildOffAlly=False\n"
	"DifficultyModeHuman=0\n"
	"DifficultyModeComputer=2\n";


// What the client writes to start a game against computer players. The player is described
// in the settings, and the computer players are named by position.
char const _Skirmish[] =
	"[Settings]\n"
	"Scenario=spawnmap.ini\n"
	"Name=Commander\n"
	"Side=1\n"
	"Color=4\n"
	"Port=1234\n"
	"AIPlayers=2\n"
	"Credits=5000\n"
	"ShortGame=Yes\n"
	"Protocol=0\n"
	"NextSkirmishAutoSaveId=5\n"
	"\n"
	"[HouseColors]\n"
	"Multi2=2\n"
	"Multi3=7\n"
	"\n"
	"[HouseCountries]\n"
	"Multi2=0\n"
	"Multi3=1\n"
	"\n"
	"[HouseHandicaps]\n"
	"Multi2=2\n"
	"Multi3=0\n"
	"\n"
	"[SpawnLocations]\n"
	"Multi1=3\n"
	"Multi2=99\n"
	"Multi3=-2\n"
	"\n"
	"[Multi1_Alliances]\n"
	"HouseAllyOne=1\n";


// What the client writes for a game against other machines. The player who wrote it holds the
// higher color, so the sort puts that seat second.
char const _Network[] =
	"[Settings]\n"
	"Scenario=spawnmap.ini\n"
	"Name=Second\n"
	"Side=1\n"
	"Color=5\n"
	"Port=50000\n"
	"Host=No\n"
	"\n"
	"[Other1]\n"
	"Name=First\n"
	"Side=0\n"
	"Color=1\n"
	"Ip=10.0.0.7\n"
	"Port=50001\n"
	"\n"
	"[Tunnel]\n"
	"Ip=88.99.11.22\n"
	"Port=50010\n"
	"\n"
	"[IsSpectator]\n"
	"Multi1=Yes\n"
	"\n"
	"[Multi2_Alliances]\n"
	"HouseAllyOne=0\n";


SpawnerConfigClass Read(char const * text, int length)
{
	INIClass ini;
	BufferStraw straw(text, length);
	ini.Load(straw);

	SpawnerConfigClass config;
	config.Read_INI(ini);
	return(config);
}


bool Judge(char const * text, int length, int countries, int colors, std::string & fault)
{
	SpawnerConfigClass config = Read(text, length);
	fault.clear();
	return(config.Is_Playable(countries, colors, fault));
}

}


int main(void)
{
	/*
	 * A file naming nothing at all still describes a playable game, because every key the
	 * client leaves out has a settled meaning.
	 */
	{
		char const empty[] = "[Settings]\n";
		SpawnerConfigClass config = Read(empty, sizeof(empty) - 1);

		Check(config.Bases && config.Credits == 10000 && config.MCVRedeploy,
			"the unwritten keys keep the meaning clients expect");
		Check(config.TunnelId == 0 && config.ListenPort == 1234,
			"one absent port names no tunnel and still listens");
		Check(config.ScenarioName == "spawnmap.ini",
			"the scenario a client always writes is also the default");
		Check(config.NextCampaignAutoSave == 0 && config.NextSkirmishAutoSave == 0,
			"the first automatic save is numbered from zero");
		Check(config.AutoSaveInterval == 0, "an unwritten interval saves nothing automatically");
		Check(config.ConnTimeout == 3600 && config.ReconnectTimeout == 2400,
			"the unwritten waits are the ones every spawner has kept");
		Check(config.AutoSurrender, "a departing player surrenders unless the file says otherwise");
		Check(!config.BuildOffAlly, "nobody builds off an ally unless the file asks for it");
		Check(!config.AutoDeployMCV, "a starting base unit waits to be deployed by hand");
		Check(!config.AttackNeutralUnits, "a target scan passes over a neutral house unasked");

		bool any = false;
		for (bool flag : config.GlobalFlags) {
			any = any || flag;
		}
		Check(!any, "no scenario flag is set unasked");
	}

	/*
	 * A client writes the interval only when it wants automatic saves, in frames, and hands
	 * back -1 for a loaded save that was not one; the ring is what starts that over.
	 */
	{
		char const off[] =
			"[Settings]\n"
			"AutoSaveGame=0\n"
			"NextSPAutoSaveId=-1\n";
		SpawnerConfigClass config = Read(off, sizeof(off) - 1);

		Check(config.AutoSaveInterval == 0, "an interval of zero saves nothing automatically");
		Check(config.NextCampaignAutoSave == -2, "a loaded save that was no autosave is handed on as read");

		char const on[] =
			"[Settings]\n"
			"AutoSaveGame=10800\n";
		config = Read(on, sizeof(on) - 1);

		Check(config.AutoSaveInterval == 10800, "the interval is read in frames as written");

		char const client[] =
			"[Settings]\n"
			"AutoSaveInterval=7200\n";
		config = Read(client, sizeof(client) - 1);

		Check(config.AutoSaveInterval == 7200, "the client's AutoSaveInterval is read as the interval");

		char const both[] =
			"[Settings]\n"
			"AutoSaveInterval=7200\n"
			"AutoSaveGame=10800\n";
		config = Read(both, sizeof(both) - 1);

		Check(config.AutoSaveInterval == 10800, "AutoSaveGame wins when both keys are written");
		Check(config.AutoSaveKeep == 0, "a client's match keeps every timed save");

		char const kept[] =
			"[Settings]\n"
			"AutoSaveKeep=5\n";
		Check(Read(kept, sizeof(kept) - 1).AutoSaveKeep == 5, "the number of timed saves to keep is read");
	}

	/*
	 * The waits are written in ticks, and a value the game cannot wait for is brought within
	 * the bounds rather than refusing a match that is otherwise playable.
	 */
	{
		char const written[] =
			"[Settings]\n"
			"ConnTimeout=1800\n"
			"ReconnectTimeout=1400\n";
		SpawnerConfigClass config = Read(written, sizeof(written) - 1);

		Check(config.ConnTimeout == 1800 && config.ReconnectTimeout == 1400,
			"a wait within the bounds is taken in ticks as written");

		char const low[] =
			"[Settings]\n"
			"ConnTimeout=1\n"
			"ReconnectTimeout=-5\n";
		config = Read(low, sizeof(low) - 1);

		Check(config.ConnTimeout == SpawnerConfigClass::TIMEOUT_MIN &&
			config.ReconnectTimeout == SpawnerConfigClass::TIMEOUT_MIN,
			"a wait shorter than the game can honor is raised to the floor");

		char const high[] =
			"[Settings]\n"
			"ConnTimeout=999999\n"
			"ReconnectTimeout=999999\n";
		config = Read(high, sizeof(high) - 1);

		Check(config.ConnTimeout == SpawnerConfigClass::TIMEOUT_MAX &&
			config.ReconnectTimeout == SpawnerConfigClass::TIMEOUT_MAX,
			"a wait longer than the game will hold is lowered to the ceiling");
	}

	/*
	 * Only TimingPolicy=Adaptive selects the rung table. Each machine reads its own choice, so the
	 * choice stays out of the identity.
	 */
	{
		char const adaptive[] =
			"[Settings]\n"
			"TimingPolicy=Adaptive\n";
		char const gamemd[] =
			"[Settings]\n"
			"TimingPolicy=GameMD\n";
		SpawnerConfigClass const adaptive_config = Read(adaptive, sizeof(adaptive) - 1);
		SpawnerConfigClass const gamemd_config = Read(gamemd, sizeof(gamemd) - 1);

		Check(adaptive_config.AdaptiveTiming, "TimingPolicy=Adaptive selects the adaptive rung table");
		Check(!gamemd_config.AdaptiveTiming, "TimingPolicy=GameMD keeps gamemd's timing");
		Check(adaptive_config.Session_Identity_CRC() == gamemd_config.Session_Identity_CRC(),
			"the timing policy is left out of the session identity");
	}

	/*
	 * PeerCheck is each machine's own, so it stays out of the identity and is not reported as unread.
	 */
	{
		char const warn[] =
			"[Settings]\n"
			"PeerCheck=Warn\n";
		char const none[] =
			"[Settings]\n"
			"PeerCheck=Off\n";
		SpawnerConfigClass const warn_config = Read(warn, sizeof(warn) - 1);
		SpawnerConfigClass const none_config = Read(none, sizeof(none) - 1);

		Check(warn_config.PeerCheck == "Warn", "PeerCheck is read");
		Check(none_config.PeerCheck == "Off", "PeerCheck keeps the text the file gives");
		Check(warn_config.Session_Identity_CRC() == none_config.Session_Identity_CRC(), "the peer check is left out of the session identity");
	}

	/*
	 * A departing player's base is destroyed unless the file asks for the computer to take it.
	 */
	{
		char const off[] =
			"[Settings]\n"
			"AutoSurrender=No\n";
		SpawnerConfigClass config = Read(off, sizeof(off) - 1);

		Check(!config.AutoSurrender, "the computer takes the seat when the file says so");

		char const spelled[] =
			"[Settings]\n"
			"AutoSurrender=False\n";
		config = Read(spelled, sizeof(spelled) - 1);

		Check(!config.AutoSurrender, "a forced option is read whichever way it spells no");
	}

	/*
	 * Building next to an ally's base is asked for by the file alone.
	 */
	{
		char const on[] =
			"[Settings]\n"
			"BuildOffAlly=Yes\n";
		SpawnerConfigClass config = Read(on, sizeof(on) - 1);

		Check(config.BuildOffAlly, "an ally's base anchors a placement when the file says so");

		char const spelled[] =
			"[Settings]\n"
			"BuildOffAlly=True\n";
		config = Read(spelled, sizeof(spelled) - 1);

		Check(config.BuildOffAlly, "the option is read whichever way it spells yes");
	}

	/*
	 * Deploying the starting base unit is asked for by the file alone.
	 */
	{
		char const on[] =
			"[Settings]\n"
			"AutoDeployMCV=Yes\n";
		SpawnerConfigClass config = Read(on, sizeof(on) - 1);

		Check(config.AutoDeployMCV, "the base unit deploys itself when the file says so");

		char const spelled[] =
			"[Settings]\n"
			"AutoDeployMCV=True\n";
		config = Read(spelled, sizeof(spelled) - 1);

		Check(config.AutoDeployMCV, "the option is read whichever way it spells yes");
	}

	/*
	 * Acquiring a neutral house's objects is asked for by the file alone.
	 */
	{
		char const on[] =
			"[Settings]\n"
			"AttackNeutralUnits=Yes\n";
		SpawnerConfigClass config = Read(on, sizeof(on) - 1);

		Check(config.AttackNeutralUnits, "a neutral house is scanned when the file says so");

		char const spelled[] =
			"[Settings]\n"
			"AttackNeutralUnits=True\n";
		config = Read(spelled, sizeof(spelled) - 1);

		Check(config.AttackNeutralUnits, "the option is read whichever way it spells yes");
	}

	/*
	 * Resuming a saved game asks for almost nothing; the save answers for the rest, so the
	 * reading alone decides the kind of launch.
	 */
	{
		SpawnerConfigClass config = Read(_Resume, sizeof(_Resume) - 1);

		Check(config.Launch_Type() == LaunchType::Resume, "resuming a save is what the file asks for");
		Check(config.SaveGameName == "SAVEGAME.001", "the saved game is named");
		Check(!config.Firestorm, "the expansion is left out when the file says so");
	}

	/*
	 * A saved game is opened by name in the game's own folder, so a name written with a path
	 * is reduced to the name without ceremony.
	 */
	{
		char const traversal[] =
			"[Settings]\n"
			"LoadSaveGame=Yes\n"
			"SaveGameName=..\\..\\Windows\\SAVEGAME.001\n";
		SpawnerConfigClass config = Read(traversal, sizeof(traversal) - 1);

		Check(config.SaveGameName == "SAVEGAME.001", "only the name of the saved game is read");

		char const forward[] =
			"[Settings]\n"
			"SaveGameName=saves/deep/SAVEGAME.002\n";
		config = Read(forward, sizeof(forward) - 1);

		Check(config.SaveGameName == "SAVEGAME.002", "a forward slash hides nothing either");

		char const drive[] =
			"[Settings]\n"
			"SaveGameName=C:SAVEGAME.003\n";
		config = Read(drive, sizeof(drive) - 1);

		Check(config.SaveGameName == "SAVEGAME.003", "a drive letter is not part of the name");
	}

	/*
	 * A campaign takes its houses from the map, so a file naming no player is complete.
	 */
	{
		SpawnerConfigClass config = Read(_Campaign, sizeof(_Campaign) - 1);

		Check(config.Launch_Type() == LaunchType::Campaign, "a single player game is a campaign");
		Check(config.CampaignDifficulty == 0 && config.CampaignCDifficulty == 2,
			"the two difficulties are read apart");
		Check(config.CampaignID == -1, "a mission outside any campaign says so");
	}

	/*
	 * The seats end up in the order the houses are created in, which is what everything
	 * naming a seat by position afterwards means.
	 */
	{
		SpawnerConfigClass config = Read(_Skirmish, sizeof(_Skirmish) - 1);

		Check(config.Launch_Type() == LaunchType::Skirmish, "one player and computers is a skirmish");
		Check(config.HumanCount == 1 && config.LocalSlot == 0, "the only player holds the first seat");
		Check(config.Slots[0].Occupancy == OccupancyType::Human &&
			config.Slots[0].Name == "Commander" &&
			config.Slots[0].Color == 4 && config.Slots[0].Country == 1,
			"the player is read from the settings themselves");
		Check(config.Slots[1].Occupancy == OccupancyType::Computer && config.Slots[1].Color == 2 &&
			config.Slots[1].Country == 0 && config.Slots[1].Handicap == 2,
			"a seat no section claimed is a computer player named by position");
		Check(config.Slots[2].Occupancy == OccupancyType::Computer && config.Slots[2].Color == 7,
			"the second computer player follows the first");
		Check(config.Slots[3].Occupancy == OccupancyType::Empty, "no more seats are filled than are asked for");
		Check(config.Slots[0].StartingPosition == 3, "a start position is read for the seat that asked");
		Check(config.Slots[1].StartingPosition == -1,
			"a start position the map cannot hold becomes the game's own choice");
		Check(config.Slots[2].StartingPosition == -1,
			"a position below the game's own choice is that choice");
		Check(config.Slots[0].Alliances[0] == 1, "an alliance is read as the seat it names");
		Check(config.NextSkirmishAutoSave == 4, "a client's save numbering is shifted to the game's");
	}

	/*
	 * The player who wrote the file is not always the first house, and the game has to know
	 * which seat is his once the sorting is done.
	 */
	{
		SpawnerConfigClass config = Read(_Network, sizeof(_Network) - 1);

		Check(config.HumanCount == 2, "a written section is what makes a seat a player");
		Check(config.Slots[0].Name == "First" && config.Slots[1].Name == "Second",
			"the players are sorted into the order their houses are created in");
		Check(config.LocalSlot == 1, "this machine knows which of the seats is its own");
		Check(!config.Humans_Need_Wide_Colors(), "two people on the stock colors need no wider palette");
		config.Slots[0].Color = 9;
		Check(config.Humans_Need_Wide_Colors(), "a person on a color past the stock eight needs all sixteen");
		Check(config.Slots[0].Address == "10.0.0.7" && config.Slots[0].Port == 50001,
			"the other machine is read with the address it answers on");
		Check(config.TunnelId == 50000 && config.ListenPort == 50000,
			"one written port both listens and names this machine to a tunnel");
		Check(config.TunnelAddress == "88.99.11.22" && config.TunnelPort == 50010,
			"the tunnel is read from its own section");
		Check(config.Launch_Type() == LaunchType::Multiplayer,
			"two players is a game against another machine");
		Check(config.Slots[0].IsSpectator && !config.Slots[1].IsSpectator,
			"a watcher is named by the seat order the houses take");
		Check(config.Slots[1].Alliances[0] == 0,
			"an alliance section names the sorted seat too");
	}

	/*
	 * Every machine writes its own file with itself first, so a color tie must be broken by what
	 * the seats say rather than by file order.
	 */
	{
		char const view_a[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=3\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		char const view_b[] =
			"[Settings]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Ip=10.0.0.8\n"
			"Port=50001\n";

		SpawnerConfigClass a = Read(view_a, sizeof(view_a) - 1);
		SpawnerConfigClass b = Read(view_b, sizeof(view_b) - 1);
		Check(a.Slots[0].Name == "Alpha" && b.Slots[0].Name == "Alpha",
			"a color tie seats the match identically on every machine");
		Check(a.LocalSlot == 0 && b.LocalSlot == 1,
			"each machine still knows which of the tied seats is its own");
		Check(a.Session_Identity_CRC() == b.Session_Identity_CRC(),
			"the tied match carries one identity on both machines");
	}

	/*
	 * Two machines handed the same match agree on its identity, and a difference in what
	 * either of them merely displays cannot move it.
	 */
	{
		SpawnerConfigClass one = Read(_Skirmish, sizeof(_Skirmish) - 1);
		SpawnerConfigClass two = Read(_Skirmish, sizeof(_Skirmish) - 1);

		Check(one.Session_Identity_CRC() == two.Session_Identity_CRC(),
			"the same match is given the same identity twice");

		two.MapName = "A Map By Another Name";
		two.DifficultyName = "Gentle";
		two.SkipScoreScreen = !two.SkipScoreScreen;
		two.QuickMatch = !two.QuickMatch;
		two.CustomLoadScreen = "Resources/l600s02.pcx";
		two.Slots[0].Name = "Somebody Else";
		Check(one.Session_Identity_CRC() == two.Session_Identity_CRC(),
			"what a player is shown is left out of the identity");

		two.Credits = one.Credits + 1;
		Check(one.Session_Identity_CRC() != two.Session_Identity_CRC(),
			"a value the match is played by moves the identity");

		SpawnerConfigClass three = Read(_Skirmish, sizeof(_Skirmish) - 1);
		three.Slots[1].Country = one.Slots[1].Country + 1;
		Check(one.Session_Identity_CRC() != three.Session_Identity_CRC(),
			"a computer player's country moves the identity");

		SpawnerConfigClass four = Read(_Skirmish, sizeof(_Skirmish) - 1);
		four.GlobalFlags[49] = !four.GlobalFlags[49];
		Check(one.Session_Identity_CRC() != four.Session_Identity_CRC(),
			"a scenario flag moves the identity");

		SpawnerConfigClass surrender = Read(_Skirmish, sizeof(_Skirmish) - 1);
		surrender.AutoSurrender = !surrender.AutoSurrender;
		Check(one.Session_Identity_CRC() != surrender.Session_Identity_CRC(),
			"what becomes of a departing player's base moves the identity");

		SpawnerConfigClass ally = Read(_Skirmish, sizeof(_Skirmish) - 1);
		ally.BuildOffAlly = !ally.BuildOffAlly;
		Check(one.Session_Identity_CRC() != ally.Session_Identity_CRC(),
			"building next to an ally moves the identity");

		SpawnerConfigClass ai = Read(_Skirmish, sizeof(_Skirmish) - 1);
		Check(!ai.ComputerAI.has_value() && ai.Write_INI().find("ComputerAI") == std::string::npos,
			"a file that does not name the Computer AI leaves it unset, and none is written");
		ai.ComputerAI = ComputerAIType::CLASSIC;
		Check(one.Session_Identity_CRC() == ai.Session_Identity_CRC(), "naming the Classic Computer AI keeps the identity");
		ai.ComputerAI = ComputerAIType::IMPROVED;
		Check(one.Session_Identity_CRC() != ai.Session_Identity_CRC(), "the Improved Computer AI moves the identity");
		std::string const written = ai.Write_INI();
		Check(Read(written.c_str(), static_cast<int>(written.size())).ComputerAI == ComputerAIType::IMPROVED,
			"the Computer AI written to a launch file is the one read back");
		static char const mixed[] = "[Settings]\nName=A\nSide=0\nColor=0\nAIPlayers=3\nComputerAI=Improved\n\n[HouseComputerAI]\nMulti1=Improved\nMulti3=Classic\nMulti4=Later\n";
		SpawnerConfigClass const seats = Read(mixed, sizeof(mixed) - 1);
		ComputerAIChoiceType const choice = seats.Computer_AI_Choice(ComputerAIType::CLASSIC);
		Check(choice.Describe() == "Improved, computer 2 Classic, computer 3 Classic", "a computer seat's own Computer AI is read by file position");
		std::string const rewritten = seats.Write_INI();
		SpawnerConfigClass const again = Read(rewritten.c_str(), static_cast<int>(rewritten.size()));
		Check(again.Computer_AI_Choice(ComputerAIType::CLASSIC) == choice && again.Session_Identity_CRC() == seats.Session_Identity_CRC(),
			"the seats' Computer AI written to a launch file is the one read back");
		static char const styled[] = "[Settings]\nName=A\nSide=0\nColor=0\nAIPlayers=4\nComputerAI=Advanced\n\n[HouseComputerAI]\nMulti3=Classic\n\n"
			"[HouseComputerStyle]\nMulti1=Raider\nMulti2=Rusher\nMulti3=Raider\nMulti4=Random\nMulti5=Later\n";
		SpawnerConfigClass const styles = Read(styled, sizeof(styled) - 1);
		Check(styles.Computer_AI_Choice(ComputerAIType::CLASSIC).Describe() == "Advanced, computer 1 Advanced Rusher, computer 2 Classic, computer 3 Advanced Random",
			"a computer seat's playing style is read by file position, for the advanced AI only");
		std::string const styled_again = styles.Write_INI();
		SpawnerConfigClass const styles_read = Read(styled_again.c_str(), static_cast<int>(styled_again.size()));
		Check(styles_read.Computer_AI_Choice(ComputerAIType::CLASSIC) == styles.Computer_AI_Choice(ComputerAIType::CLASSIC)
			&& styles_read.Session_Identity_CRC() == styles.Session_Identity_CRC(), "the styles written to a launch file are the ones read back");
		Check(rewritten.find("HouseComputerStyle") == std::string::npos, "a file without styles gets no section for them");
		Check(one.Computer_AI_Choice(ComputerAIType::IMPROVED).All == ComputerAIType::IMPROVED, "a file that names none plays the rules' Computer AI");
		static char const later[] = "[Settings]\nComputerAI=Later\n";
		Check(Read(later, sizeof(later) - 1).ComputerAI == ComputerAIType::CLASSIC, "a Computer AI of a later build plays Classic");

		SpawnerConfigClass deploy = Read(_Skirmish, sizeof(_Skirmish) - 1);
		deploy.AutoDeployMCV = !deploy.AutoDeployMCV;
		Check(one.Session_Identity_CRC() != deploy.Session_Identity_CRC(),
			"deploying the starting base unit moves the identity");

		SpawnerConfigClass neutrals = Read(_Skirmish, sizeof(_Skirmish) - 1);
		neutrals.AttackNeutralUnits = !neutrals.AttackNeutralUnits;
		Check(one.Session_Identity_CRC() != neutrals.Session_Identity_CRC(),
			"scanning a neutral house moves the identity");

		SpawnerConfigClass waits = Read(_Skirmish, sizeof(_Skirmish) - 1);
		waits.ConnTimeout = one.ConnTimeout + 60;
		waits.ReconnectTimeout = one.ReconnectTimeout + 60;
		Check(one.Session_Identity_CRC() == waits.Session_Identity_CRC(),
			"how long a machine waits is its own, so it is left out of the identity");

		SpawnerConfigClass ten = Read(_Skirmish, sizeof(_Skirmish) - 1);
		ten.CoachMode = !ten.CoachMode;
		Check(one.Session_Identity_CRC() != ten.Session_Identity_CRC(),
			"coach mode moves the identity");

		SpawnerConfigClass eleven = Read(_Skirmish, sizeof(_Skirmish) - 1);
		eleven.PlayMoviesInMultiplayer = !eleven.PlayMoviesInMultiplayer;
		Check(one.Session_Identity_CRC() != eleven.Session_Identity_CRC(),
			"whether movies play moves the identity");

		/*
		 * A resume is a match of its own: the saved game decides everything the fields above
		 * would otherwise have decided, so which save is being resumed is part of the identity.
		 */
		SpawnerConfigClass five = Read(_Skirmish, sizeof(_Skirmish) - 1);
		five.LoadSaveGame = !five.LoadSaveGame;
		Check(one.Session_Identity_CRC() != five.Session_Identity_CRC(),
			"resuming a save rather than starting one moves the identity");

		SpawnerConfigClass six = Read(_Resume, sizeof(_Resume) - 1);
		SpawnerConfigClass seven = Read(_Resume, sizeof(_Resume) - 1);
		seven.SaveGameName = "SAVEGAME.002";
		Check(six.Session_Identity_CRC() != seven.Session_Identity_CRC(),
			"resuming another saved game moves the identity");

		/*
		 * Where the machines reach one another carries the match rather than shaping it, and each
		 * machine writes its own view, so it is left out as well.
		 */
		SpawnerConfigClass eight = Read(_Network, sizeof(_Network) - 1);
		SpawnerConfigClass nine = Read(_Network, sizeof(_Network) - 1);
		nine.TunnelAddress = "203.0.113.9";
		nine.TunnelPort = 50010;
		nine.ListenPort = 60000;
		nine.Slots[0].Address = "10.0.0.8";
		nine.Slots[0].Port = 50003;
		Check(eight.Session_Identity_CRC() == nine.Session_Identity_CRC(),
			"where the machines reach one another is left out of the identity");
	}

	/*
	 * The timing the machines keep is the game's own, and a key the game does not know is
	 * passed over, so neither can move a match's identity.
	 */
	{
		char const plain[] =
			"[Settings]\n"
			"Credits=7000\n"
			"Seed=42\n";
		char const noisy[] =
			"[Settings]\n"
			"Credits=7000\n"
			"Seed=42\n"
			"Protocol=0\n"
			"FrameSendRate=2\n"
			"PreCalcMaxAhead=1\n"
			"MaxLatencyLevel=2\n"
			"SomeFutureClientKey=1\n";

		SpawnerConfigClass a = Read(plain, sizeof(plain) - 1);
		SpawnerConfigClass b = Read(noisy, sizeof(noisy) - 1);
		Check(a.Session_Identity_CRC() == b.Session_Identity_CRC(),
			"the client's default timing keys and unknown keys cannot move a match's identity");
		Check(!b.TimingChoice.Is_Set() && b.Protocol == 2, "the client's defaults (send period 2, protocol 0) are no choice");

		char const seven[] = "[Settings]\nFrameSendRate=7\nProtocol=2\n";
		Check(!Read(seven, sizeof(seven) - 1).TimingChoice.Is_Set(), "the client's default send period 7 is no choice");
	}

	/*
	 * A host's send period, look-ahead and protocol are shared by the machines, so they are part of
	 * the identity once chosen: machines that start with different ones would stall each other.
	 */
	{
		char const plain[] = "[Settings]\nCredits=7000\n";
		char const period[] = "[Settings]\nCredits=7000\nFrameSendRate=4\n";
		char const ahead[] = "[Settings]\nCredits=7000\nMaxAhead=40\n";
		char const literal[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=2\nMaxAhead=30\nProtocol=0\n";
		char const literal_default[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=7\n";
		char const out_of_range[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=11\nMaxAhead=3\nProtocol=1\n";
		char const unchosen_protocol[] = "[Settings]\nCredits=7000\nProtocol=0\n";

		SpawnerConfigClass const base = Read(plain, sizeof(plain) - 1);
		SpawnerConfigClass const a = Read(period, sizeof(period) - 1);
		SpawnerConfigClass const b = Read(ahead, sizeof(ahead) - 1);
		SpawnerConfigClass const c = Read(literal, sizeof(literal) - 1);
		SpawnerConfigClass const d = Read(literal_default, sizeof(literal_default) - 1);
		SpawnerConfigClass const e = Read(out_of_range, sizeof(out_of_range) - 1);
		SpawnerConfigClass const f = Read(unchosen_protocol, sizeof(unchosen_protocol) - 1);

		Check(a.TimingChoice.FrameSendRate == 4 && a.TimingChoice.MaxAhead == 0, "a send period other than the client's defaults is a choice");
		Check(b.TimingChoice.FrameSendRate == 0 && b.TimingChoice.MaxAhead == 40, "a look-ahead is a choice");
		Check(c.TimingChoice.FrameSendRate == 2 && c.TimingChoice.MaxAhead == 30 && c.Protocol == 0, "HostTiming=yes takes every value literally");
		Check(d.TimingChoice.FrameSendRate == 7, "HostTiming=yes takes the client's default send period as a choice");
		Check(!e.TimingChoice.Is_Set() && e.Protocol == 2, "values out of range are no choice");
		Check(f.Protocol == 2, "a protocol the host did not choose is not read");
		Check(a.Session_Identity_CRC() != base.Session_Identity_CRC(), "a chosen send period moves the identity");
		Check(b.Session_Identity_CRC() != base.Session_Identity_CRC(), "a chosen look-ahead moves the identity");
		Check(c.Session_Identity_CRC() != base.Session_Identity_CRC() && c.Session_Identity_CRC() != a.Session_Identity_CRC(),
			"a chosen protocol moves the identity");
		Check(e.Session_Identity_CRC() == base.Session_Identity_CRC(), "values out of range leave the identity alone");
	}

	/*
	 * The built-in CnCNet lobby's measured look-ahead and its start estimate are shared, so they are part of the
	 * identity when set. A chosen look-ahead or protocol 0 turns the measured look-ahead off.
	 */
	{
		char const period[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nProtocol=2\n";
		char const measured[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nProtocol=2\nMeasuredMaxAhead=yes\nStartRoundTrip=80\n";
		char const other_estimate[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nProtocol=2\nMeasuredMaxAhead=yes\nStartRoundTrip=120\n";
		char const with_ahead[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nMaxAhead=30\nMeasuredMaxAhead=yes\nStartRoundTrip=80\n";
		char const protocol_zero[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nProtocol=0\nMeasuredMaxAhead=yes\n";
		char const estimate_alone[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nProtocol=2\nStartRoundTrip=80\n";
		char const far[] = "[Settings]\nCredits=7000\nHostTiming=yes\nFrameSendRate=3\nMeasuredMaxAhead=yes\nStartRoundTrip=90000\n";

		SpawnerConfigClass const a = Read(period, sizeof(period) - 1);
		SpawnerConfigClass const b = Read(measured, sizeof(measured) - 1);
		SpawnerConfigClass const c = Read(other_estimate, sizeof(other_estimate) - 1);
		SpawnerConfigClass const d = Read(with_ahead, sizeof(with_ahead) - 1);
		SpawnerConfigClass const e = Read(protocol_zero, sizeof(protocol_zero) - 1);
		SpawnerConfigClass const f = Read(estimate_alone, sizeof(estimate_alone) - 1);
		SpawnerConfigClass const g = Read(far, sizeof(far) - 1);

		Check(!a.MeasuredMaxAhead && a.StartRoundTrip == 0, "a send period alone keeps gamemd's look-ahead");
		Check(b.MeasuredMaxAhead && b.StartRoundTrip == 80, "MeasuredMaxAhead=yes reads with its start estimate");
		Check(!d.MeasuredMaxAhead && d.StartRoundTrip == 0, "a chosen look-ahead turns the measured look-ahead off");
		Check(!e.MeasuredMaxAhead, "protocol 0 turns the measured look-ahead off");
		Check(!f.MeasuredMaxAhead && f.StartRoundTrip == 0, "a start estimate alone is not read");
		Check(g.MeasuredMaxAhead && g.StartRoundTrip == 5000, "a start estimate is held to 5000 ms");
		Check(a.Session_Identity_CRC() == f.Session_Identity_CRC(), "a start estimate alone leaves the identity alone");
		Check(a.Session_Identity_CRC() != b.Session_Identity_CRC(), "the measured look-ahead moves the identity");
		Check(b.Session_Identity_CRC() != c.Session_Identity_CRC(), "another start estimate moves the identity");
	}

	/*
	 * The scenario flags are named by their number, and a load screen position is taken
	 * whole or not at all.
	 */
	{
		char const flags[] =
			"[Settings]\n"
			"CustomLoadScreenPos=317,401\n"
			"\n"
			"[GlobalFlags]\n"
			"GlobalFlag0=yes\n"
			"GlobalFlag49=yes\n";
		SpawnerConfigClass config = Read(flags, sizeof(flags) - 1);

		Check(config.GlobalFlags[0] && config.GlobalFlags[49],
			"a scenario flag is read by its number");

		bool between = false;
		for (int index = 1; index < 49; index++) {
			between = between || config.GlobalFlags[index];
		}
		Check(!between, "no flag is set by a neighbor's spelling");
		Check(config.CustomLoadScreenX == 317 && config.CustomLoadScreenY == 401,
			"the load screen position is read whole");

		char const malformed[] =
			"[Settings]\n"
			"CustomLoadScreenPos=oops\n";
		config = Read(malformed, sizeof(malformed) - 1);

		Check(config.CustomLoadScreenX == 0 && config.CustomLoadScreenY == 0,
			"a position the reader cannot make sense of is no position");

		char const half[] =
			"[Settings]\n"
			"CustomLoadScreenPos=12\n";
		config = Read(half, sizeof(half) - 1);

		Check(config.CustomLoadScreenX == 0 && config.CustomLoadScreenY == 0,
			"half a position is no position either");
	}

	/*
	 * What a player is shown is taken as the client wrote it, and an unwritten key leaves the
	 * game showing what it would have shown by itself.
	 */
	{
		char const shown[] =
			"[Settings]\n"
			"SkipScoreScreen=Yes\n"
			"CustomLoadScreen=Resources/l600s01.pcx\n"
			"DifficultyName=Gentle\n"
			"QuickMatch=Yes\n";
		SpawnerConfigClass config = Read(shown, sizeof(shown) - 1);

		Check(config.SkipScoreScreen, "a match may ask that its score screen be passed over");
		Check(config.CustomLoadScreen == "Resources/l600s01.pcx",
			"the load screen is named exactly as the client wrote it");
		Check(config.DifficultyName == "Gentle",
			"a campaign may be played under a difficulty name of its own");
		Check(config.QuickMatch, "a match may ask that its players be shown by number");

		char const silent[] = "[Settings]\n";
		config = Read(silent, sizeof(silent) - 1);

		Check(!config.SkipScoreScreen, "an unwritten key still shows the score screen");
		Check(!config.QuickMatch, "and still shows each player by name");
		Check(config.CustomLoadScreen.empty() && config.DifficultyName.empty(),
			"the game's own load screen and difficulty names stand unasked");
	}

	/*
	 * Reading a launch file cannot fail, so whether what it describes can be played is
	 * judged separately, against the tables the game has loaded by the time it launches.
	 */
	{
		std::string fault;

		Check(Judge(_Skirmish, sizeof(_Skirmish) - 1, 2, 8, fault),
			"a match the loaded rules can hold is played");

		char const crowded[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=16\n";
		Check(!Judge(crowded, sizeof(crowded) - 1, 2, 8, fault) &&
			fault.find("16") != std::string::npos && fault.find("15") != std::string::npos,
			"more computer players than seats names both counts");

		char const large[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=15\n";
		Check(Judge(large, sizeof(large) - 1, 2, 8, fault),
			"a match of one person and fifteen computer players is played");

		char const negative[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=-1\n";
		Check(!Judge(negative, sizeof(negative) - 1, 2, 8, fault),
			"fewer than no computer players is refused");

		char const nameless_country[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Color=0\n";
		Check(!Judge(nameless_country, sizeof(nameless_country) - 1, 2, 8, fault),
			"a person's country is never the game's to draw");

		char const nameless_color[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n";
		Check(!Judge(nameless_color, sizeof(nameless_color) - 1, 2, 8, fault),
			"a person's color is never the game's to draw either");

		char const drawn_computer[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=1\n"
			"\n"
			"[HouseColors]\n"
			"Multi2=-1\n"
			"\n"
			"[HouseCountries]\n"
			"Multi2=-1\n";
		Check(Judge(drawn_computer, sizeof(drawn_computer) - 1, 2, 8, fault),
			"a computer seat may leave its country and color to the game");

		char const past_countries[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=2\n"
			"Color=0\n";
		Check(!Judge(past_countries, sizeof(past_countries) - 1, 2, 8, fault),
			"a country the rules did not declare is refused");

		char const past_colors[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=8\n";
		Check(!Judge(past_colors, sizeof(past_colors) - 1, 2, 8, fault),
			"a color the game has no scheme for is refused");

		char const shared_color[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=3\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(!Judge(shared_color, sizeof(shared_color) - 1, 2, 8, fault),
			"two people of one color are refused against other machines");

		char const shared_with_computer[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=3\n"
			"AIPlayers=1\n"
			"\n"
			"[HouseColors]\n"
			"Multi2=3\n";
		Check(Judge(shared_with_computer, sizeof(shared_with_computer) - 1, 2, 8, fault),
			"a computer player may take the color its opponent plays");

		char const past_difficulty[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=1\n"
			"\n"
			"[HouseHandicaps]\n"
			"Multi2=7\n";
		Check(!Judge(past_difficulty, sizeof(past_difficulty) - 1, 2, 8, fault),
			"a difficulty naming none is refused");

		char const easy_difficulty[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=1\n"
			"\n"
			"[HouseHandicaps]\n"
			"Multi2=6\n";
		Check(Judge(easy_difficulty, sizeof(easy_difficulty) - 1, 2, 8, fault),
			"a difficulty easier than the game holds is played, not refused");

		Check(SpawnerConfigClass::Playable_Handicap(-1) == -1 && SpawnerConfigClass::Playable_Handicap(0) == 0 &&
			SpawnerConfigClass::Playable_Handicap(2) == 2 && SpawnerConfigClass::Playable_Handicap(3) == 2 &&
			SpawnerConfigClass::Playable_Handicap(6) == 2,
			"an easier opponent than the game has comes to the easiest opponent it has");

		char const two_machines[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(Judge(two_machines, sizeof(two_machines) - 1, 2, 8, fault),
			"a match against another machine with everybody named is played");

		char const nameless_machine[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(!Judge(nameless_machine, sizeof(nameless_machine) - 1, 2, 8, fault),
			"a person the file leaves unnamed is refused against other machines");

		char const one_name[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=alpha\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(!Judge(one_name, sizeof(one_name) - 1, 2, 8, fault) &&
			fault.find("1") != std::string::npos && fault.find("2") != std::string::npos,
			"two people under one name are refused however either is spelled");

		char const alone[] =
			"[Settings]\n"
			"Side=0\n"
			"Color=0\n";
		Check(Judge(alone, sizeof(alone) - 1, 2, 8, fault),
			"somebody playing alone need not be named");

		char const nobody[] =
			"[GlobalFlags]\n"
			"GlobalFlag0=yes\n";
		Check(!Judge(nobody, sizeof(nobody) - 1, 2, 8, fault),
			"a file seating nobody at this machine is refused");

		char const past_ai_difficulty[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIDifficulty=7\n";
		Check(!Judge(past_ai_difficulty, sizeof(past_ai_difficulty) - 1, 2, 8, fault),
			"a computer difficulty the game does not have is refused");

		char const unreachable[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n";
		Check(!Judge(unreachable, sizeof(unreachable) - 1, 2, 8, fault),
			"a machine the file gives no port is refused");

		char const nowhere[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.\n"
			"Port=50002\n";
		Check(!Judge(nowhere, sizeof(nowhere) - 1, 2, 8, fault),
			"an address naming no machine is refused");

		char const tunnelled[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50002\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=50010\n";
		Check(Judge(tunnelled, sizeof(tunnelled) - 1, 2, 8, fault),
			"a tunnelled machine is named by its number rather than an address");

		char const client_tunnel[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=-14\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=0.0.0.0\n"
			"Port=-3695\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=50000\n";
		Check(Judge(client_tunnel, sizeof(client_tunnel) - 1, 2, 8, fault),
			"the client's negative tunnel numbers are accepted");

		char const zero_tunnel_number[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=-14\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=0\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=50000\n";
		Check(!Judge(zero_tunnel_number, sizeof(zero_tunnel_number) - 1, 2, 8, fault),
			"a seat the tunnel knows as zero is refused");

		char const portless_tunnel[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=-14\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=50000\n";
		Check(!Judge(portless_tunnel, sizeof(portless_tunnel) - 1, 2, 8, fault),
			"a seat the tunnel is given no number for is refused");

		/*
		 * A client that runs the tunnel beside the game points the match at the loopback
		 * address, so that is an address like any other.
		 */
		char const bridged[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=48000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=47999\n"
			"\n"
			"[Tunnel]\n"
			"Ip=127.0.0.1\n"
			"Port=48000\n";
		Check(Judge(bridged, sizeof(bridged) - 1, 2, 8, fault),
			"a tunnel beside the game is reached like any other");

		char const strange_tunnel[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50002\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11\n"
			"Port=50010\n";
		Check(!Judge(strange_tunnel, sizeof(strange_tunnel) - 1, 2, 8, fault),
			"a tunnel at an address naming no machine is refused");

		char const wide_tunnel_port[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50002\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=65536\n";
		Check(!Judge(wide_tunnel_port, sizeof(wide_tunnel_port) - 1, 2, 8, fault),
			"a tunnel port too wide to carry is refused rather than cut down");

		char const wide_tunnel_number[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=70000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50002\n"
			"\n"
			"[Tunnel]\n"
			"Ip=88.99.11.22\n"
			"Port=50010\n";
		Check(!Judge(wide_tunnel_number, sizeof(wide_tunnel_number) - 1, 2, 8, fault),
			"a tunnel number too wide to carry is refused rather than cut down");

		char const wide_listen_port[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=70000\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(!Judge(wide_listen_port, sizeof(wide_listen_port) - 1, 2, 8, fault),
			"a listening port too wide to bind is refused rather than cut down");

		char const one_kept_name[] =
			"[Settings]\n"
			"Name=CommanderAlphaOmegaCommanderAlphaOmegaCommanderAlphaOmegaCommanX\n"
			"Side=0\n"
			"Color=3\n"
			"\n"
			"[Other1]\n"
			"Name=CommanderAlphaOmegaCommanderAlphaOmegaCommanderAlphaOmegaCommanY\n"
			"Side=1\n"
			"Color=5\n"
			"Ip=10.0.0.9\n"
			"Port=50002\n";
		Check(!Judge(one_kept_name, sizeof(one_kept_name) - 1, 2, 8, fault),
			"two names the game keeps as one are refused");

		char const unheld_ally[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"\n"
			"[Multi1_Alliances]\n"
			"HouseAllyOne=5\n";
		Check(!Judge(unheld_ally, sizeof(unheld_ally) - 1, 2, 8, fault),
			"an alliance with a seat nobody occupies is refused");

		char const past_seats[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"\n"
			"[Multi1_Alliances]\n"
			"HouseAllyOne=8\n";
		Check(!Judge(past_seats, sizeof(past_seats) - 1, 2, 8, fault),
			"an alliance with a seat the match does not hold is refused");

		char const watcher[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"AIPlayers=1\n"
			"\n"
			"[IsSpectator]\n"
			"Multi1=Yes\n";
		Check(Judge(watcher, sizeof(watcher) - 1, 2, 8, fault),
			"a seat that watches a computer match is accepted");

		Check(Judge(_Network, sizeof(_Network) - 1, 2, 8, fault),
			"a seat that watches another machine play is accepted");

		char const watchers_alone[] =
			"[Settings]\n"
			"Name=Commander\n"
			"Side=0\n"
			"Color=0\n"
			"\n"
			"[IsSpectator]\n"
			"Multi1=Yes\n";
		Check(!Judge(watchers_alone, sizeof(watchers_alone) - 1, 2, 8, fault),
			"a match of watchers alone is refused");

		Check(!Judge(_Skirmish, sizeof(_Skirmish) - 1, 0, 8, fault),
			"a match is refused rather than read against countries the rules never declared");
	}

	/*
	 * A direct match binds the address its file names. Left unset, it binds every address, and a
	 * value that is not a dotted IPv4 address refuses the launch.
	 */
	{
		char const bound[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50003\n"
			"BindAddress=127.0.0.1\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=4\n"
			"Ip=127.0.0.1\n"
			"Port=50004\n";
		char const unbound[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50003\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=4\n"
			"Ip=127.0.0.1\n"
			"Port=50004\n";
		char const named[] =
			"[Settings]\n"
			"Name=Alpha\n"
			"Side=0\n"
			"Color=3\n"
			"Port=50003\n"
			"BindAddress=localhost\n"
			"\n"
			"[Other1]\n"
			"Name=Bravo\n"
			"Side=1\n"
			"Color=4\n"
			"Ip=127.0.0.1\n"
			"Port=50004\n";

		std::string reason;
		SpawnerConfigClass bound_config = Read(bound, sizeof(bound) - 1);
		Check(bound_config.BindAddress == "127.0.0.1",
			"the listening socket binds the address the file names");
		Check(Judge(bound, sizeof(bound) - 1, 2, 8, reason),
			"a bind address written as dotted IPv4 is accepted");
		Check(Read(unbound, sizeof(unbound) - 1).BindAddress.empty(),
			"without BindAddress the listening socket binds every address");
		Check(Judge(unbound, sizeof(unbound) - 1, 2, 8, reason),
			"a file without BindAddress is accepted");
		Check(!Judge(named, sizeof(named) - 1, 2, 8, reason) && reason.find("binds to") != std::string::npos,
			"a bind address that is not dotted IPv4 is refused");
	}

	/*
	 * The client writes IsSpectator in each person's own section, as well as in [IsSpectator].
	 * Either one makes that person a watcher.
	 */
	{
		char const own_section[] =
			"[Settings]\n"
			"Name=Second\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50000\n"
			"IsSpectator=Yes\n"
			"\n"
			"[Other1]\n"
			"Name=First\n"
			"Side=0\n"
			"Color=1\n"
			"Ip=10.0.0.7\n"
			"Port=50001\n"
			"IsSpectator=No\n";
		SpawnerConfigClass own = Read(own_section, sizeof(own_section) - 1);
		Check(own.LocalSlot == 1 && own.Slots[1].IsSpectator && !own.Slots[0].IsSpectator,
			"a person's own IsSpectator=yes makes that seat a watcher");

		char const other_watches[] =
			"[Settings]\n"
			"Name=Second\n"
			"Side=1\n"
			"Color=5\n"
			"Port=50000\n"
			"\n"
			"[Other1]\n"
			"Name=First\n"
			"Side=0\n"
			"Color=1\n"
			"Ip=10.0.0.7\n"
			"Port=50001\n"
			"IsSpectator=Yes\n";
		SpawnerConfigClass other = Read(other_watches, sizeof(other_watches) - 1);
		Check(other.Slots[0].IsSpectator && !other.Slots[1].IsSpectator,
			"another person's IsSpectator=yes makes that seat a watcher");
	}

	/*
	 * SyncLog turns on the per-frame check value log. It is a debugging aid, so it must not
	 * change the session identity two machines compare.
	 */
	{
		char const unset[] = "[Settings]\n";
		char const off[] = "[Settings]\nSyncLog=no\n";
		char const on[] = "[Settings]\nSyncLog=yes\n";
		char const one[] = "[Settings]\nSyncLog=1\n";

		Check(!Read(unset, sizeof(unset) - 1).SyncLog, "the sync log is off unless the file asks for it");
		Check(!Read(off, sizeof(off) - 1).SyncLog, "SyncLog=no leaves the sync log off");
		Check(Read(on, sizeof(on) - 1).SyncLog, "SyncLog=yes turns the sync log on");
		Check(Read(one, sizeof(one) - 1).SyncLog, "SyncLog=1 turns the sync log on");
		// Both files name the local player, because a section with any key seats one.
		char const named[] = "[Settings]\nName=Commander\nSide=0\nColor=0\n";
		char const named_synced[] = "[Settings]\nName=Commander\nSide=0\nColor=0\nSyncLog=yes\n";
		Check(Read(named, sizeof(named) - 1).Session_Identity_CRC() ==
			Read(named_synced, sizeof(named_synced) - 1).Session_Identity_CRC(),
			"the sync log does not change the session identity");
	}

	/*
	 * GameMode names a mode by its MPModesMD.ini index. Battle, index 1, plays unless the file
	 * names another, and the index is part of the session identity.
	 */
	{
		char const unset[] = "[Settings]\n";
		char const unholy[] = "[Settings]\nGameMode=4\n";

		Check(Read(unset, sizeof(unset) - 1).GameMode == 1, "the match plays Battle unless the file names a mode");
		Check(Read(unholy, sizeof(unholy) - 1).GameMode == 4, "GameMode names the mode by its MPModesMD.ini index");
		Check(Read(unset, sizeof(unset) - 1).Session_Identity_CRC() !=
			Read(unholy, sizeof(unholy) - 1).Session_Identity_CRC(),
			"a different mode is a different session identity");
	}

	/*
	 * The client writes Superweapons=False, while the spawner's key is SuperWeapons. gamemd
	 * matches the key without regard to case, so the flag is off.
	 */
	{
		char const lower[] = "[Settings]\nSuperweapons=False\n";
		char const upper[] = "[Settings]\nSUPERWEAPONS=no\n";
		char const absent[] = "[Settings]\n";

		Check(!Read(lower, sizeof(lower) - 1).SuperWeapons, "Superweapons=False switches the superweapons off");
		Check(!Read(upper, sizeof(upper) - 1).SuperWeapons, "the key and the value match without regard to case");
		Check(Read(absent, sizeof(absent) - 1).SuperWeapons, "superweapons stay on when the file does not name them");
	}

	/*
	 * A seat's ColorRGB entry is a free color. A value that is not three numbers from 0 to 255 leaves
	 * the seat on its stock color, and a dark value is raised to the minimum.
	 */
	{
		char const good[] = "[Settings]\nName=Alpha\nSide=0\nColor=3\nColorRGB=40,160,255\n";
		char const dark[] = "[Settings]\nName=Alpha\nSide=0\nColor=3\nColorRGB=0,0,0\n";
		char const bad[] = "[Settings]\nName=Alpha\nSide=0\nColor=3\nColorRGB=40,160\n";
		char const high[] = "[Settings]\nName=Alpha\nSide=0\nColor=3\nColorRGB=40,160,256\n";
		char const none[] = "[Settings]\nName=Alpha\nSide=0\nColor=3\n";

		SpawnerConfigClass const free = Read(good, sizeof(good) - 1);
		Check(free.Slots[0].Color == 3 && free.Slots[0].CustomColor != 0, "a ColorRGB entry gives the seat a free color, and Color still picks the seat");
		Check(Player_Color_Is_Custom(free.Slots[0].CustomColor) && Player_Color_Unpack(free.Slots[0].CustomColor).Get_Value() == 255,
			"the free color is the packed RGB of the entry");
		SpawnerConfigClass const floor = Read(dark, sizeof(dark) - 1);
		Check(Player_Color_Unpack(floor.Slots[0].CustomColor).Get_Value() == PLAYER_COLOR_MIN_VALUE, "a dark free color is raised to the minimum value");
		Check(Read(bad, sizeof(bad) - 1).Slots[0].CustomColor == 0 && Read(high, sizeof(high) - 1).Slots[0].CustomColor == 0,
			"a ColorRGB entry that is not three values from 0 to 255 is ignored");
		Check(Read(none, sizeof(none) - 1).Slots[0].CustomColor == 0, "a seat without ColorRGB keeps the stock color");
	}

	/*
	 * A reading written back out is read as the same match: the session identity covers every value the
	 * course of the match depends on, and the names and the free color come back too. A skirmish started
	 * from the menus is replayed this way.
	 */
	{
		std::string const text = Read(_Skirmish, sizeof(_Skirmish) - 1).Write_INI();
		SpawnerConfigClass const first = Read(_Skirmish, sizeof(_Skirmish) - 1);
		SpawnerConfigClass const second = Read(text.c_str(), (int)text.size());
		Check(first.Session_Identity_CRC() == second.Session_Identity_CRC(), "a skirmish written out is the same match when read again");
		Check(second.Slots[0].Name == "Commander" && second.HumanCount == 1 && second.LocalSlot == 0, "the person's seat keeps its name");
		Check(second.Slots[1].StartingPosition == first.Slots[1].StartingPosition && second.Slots[2].Handicap == first.Slots[2].Handicap,
			"the computers keep their start positions and difficulties");

		SpawnerConfigClass built;
		built.ScenarioName = "XMP29U2.MAP";
		built.MapName = "The Alamo (2)";
		built.Credits = 7500;
		built.GameSpeed = 2;
		built.TechLevel = 6;
		built.AIPlayers = 2;
		built.AIDifficulty = 2;
		built.Seed = 123456;
		built.AINamesByDifficulty = true;
		built.ComputerAINames = true;
		built.HumanCount = 1;
		built.Slots[0].Occupancy = OccupancyType::Human;
		built.Slots[0].Name = "Tester";
		built.Slots[0].Country = 3;
		built.Slots[0].Color = 2;
		built.Slots[0].CustomColor = Player_Color_From_RGB(RGBClass(40, 160, 255));
		built.Slots[0].StartingPosition = 1;
		built.Slots[0].Alliances[0] = 2;
		built.Slots[1].Occupancy = OccupancyType::Computer;
		built.Slots[1].Country = -1;
		built.Slots[1].Color = 4;
		built.Slots[1].Handicap = 0;
		built.Slots[1].StartingPosition = -1;
		built.Slots[2].Occupancy = OccupancyType::Computer;
		built.Slots[2].Country = 5;
		built.Slots[2].Color = 6;
		built.Slots[2].Handicap = 2;
		built.Slots[2].StartingPosition = 0;
		built.Slots[2].Alliances[0] = 0;

		std::string const built_text = built.Write_INI();
		SpawnerConfigClass const again = Read(built_text.c_str(), (int)built_text.size());
		Check(again.Session_Identity_CRC() == built.Session_Identity_CRC(), "a match built in code is the same match when read again");
		Check(again.ScenarioName == "XMP29U2.MAP" && again.MapName == "The Alamo (2)" && again.Seed == 123456 && again.AINamesByDifficulty && again.ComputerAINames,
			"the map, its title, the seed and the naming of computers come back");
		Check(again.Slots[0].Name == "Tester" && again.Slots[0].CustomColor != 0 && again.Slots[1].Country == -1 && again.Slots[2].Alliances[0] == 0
			&& again.Slots[0].Alliances[0] == 2 && again.Slots[1].Occupancy == OccupancyType::Computer, "the seats keep their kinds, countries and alliances");
		std::string fault;
		Check(again.Is_Playable(10, 8, fault), "a match written out can be launched");
	}

	/*
	 * A replay of a network match keeps the match without anybody's address. It can be played back, which opens no
	 * network, and cannot be launched as a match against other machines.
	 */
	{
		static char const online[] =
			"[Settings]\nScenario=spawnmap.ini\nName=Bob\nSide=2\nColor=3\nPort=1002\nAIPlayers=1\nSeed=77\nGameMode=2\n"
			"FrameSendRate=4\nMaxAhead=24\n"
			"[Other1]\nName=Ann\nSide=1\nColor=0\nIp=203.0.113.9\nPort=1001\n"
			"[Other2]\nName=Eve\nSide=0\nColor=5\nIsSpectator=True\nIp=203.0.113.8\nPort=1003\n"
			"[HouseCountries]\nMulti4=6\n[HouseColors]\nMulti4=7\n[HouseHandicaps]\nMulti4=1\n"
			"[SpawnLocations]\nMulti1=1\nMulti2=0\n[Multi1_Alliances]\nHouseAllyOne=1\n[Multi2_Alliances]\nHouseAllyOne=0\n"
			"[Tunnel]\nIp=203.0.113.7\nPort=50001\n";
		SpawnerConfigClass const first = Read(online, sizeof(online) - 1);
		std::string const text = first.Write_INI();
		SpawnerConfigClass const second = Read(text.c_str(), (int)text.size());
		std::string fault;
		Check(first.Is_Playable(10, 8, fault), "the network match can be launched");
		Check(text.find("203.0.113") == std::string::npos && text.find("Port=") == std::string::npos, "the match written out names no address and no port");
		Check(second.HumanCount == 3 && second.LocalSlot == 1 && second.Slots[0].Name == "Ann" && second.Slots[1].Name == "Bob"
			&& second.Slots[2].Name == "Eve" && second.Slots[2].IsSpectator && !second.Slots[1].IsSpectator, "the people keep their seats, and the spectator only watches");
		Check(second.Slots[3].Occupancy == OccupancyType::Computer && second.Slots[3].Country == 6 && second.Slots[3].Color == 7
			&& second.Slots[3].Handicap == 1, "the computer keeps its seat");
		Check(second.Slots[0].StartingPosition == 1 && second.Slots[1].StartingPosition == 0 && second.Slots[0].Alliances[0] == 1
			&& second.Slots[1].Alliances[0] == 0 && second.GameMode == 2 && second.Seed == 77, "start positions, teams, the mode and the seed are kept");
		Check(!second.Is_Playable(10, 8, fault), "it cannot be launched against other machines");
		Check(second.Is_Playable(10, 8, fault, false), "it can be played back");
	}

	/*
	 * A mod lobby's choice travels in [LobbyChoice] and counts in the identity only when written, and the
	 * [Settings] entries the game does not read are kept in order and written back.
	 */
	{
		static char const lobby[] =
			"[Settings]\n"
			"Scenario=XMP29U2.MAP\n"
			"Name=Tester\n"
			"Side=1\n"
			"Color=0\n"
			"StolenTech=True\n"
			"OreKind=Double\n"
			"[LobbyChoice]\n"
			"Mode=Walls Only\n"
			"chkAlpha=1\n"
			"cmbBeta=2\n";
		SpawnerConfigClass const config = Read(lobby, sizeof(lobby) - 1);
		Check(config.LobbyChoice == "Walls Only|chkAlpha=1|cmbBeta=2", "[LobbyChoice] is read as the choice's text");
		Check(config.UnreadSettings.size() == 2 && config.UnreadSettings[0].first == "StolenTech" && config.UnreadSettings[1].second == "Double",
			"entries the game does not read are kept in file order");

		std::string const text = config.Write_INI();
		SpawnerConfigClass const again = Read(text.c_str(), (int)text.size());
		Check(again.LobbyChoice == config.LobbyChoice && again.UnreadSettings.size() == 2, "the choice and the unread entries are written back");
		Check(again.Session_Identity_CRC() == config.Session_Identity_CRC(), "a lobby match written out is the same match");

		SpawnerConfigClass other = config;
		other.LobbyChoice = "Walls Only|chkAlpha=0|cmbBeta=2";
		Check(other.Session_Identity_CRC() != config.Session_Identity_CRC(), "another option value is another match");
		other.LobbyChoice = "Skirmish|chkAlpha=1|cmbBeta=2";
		Check(other.Session_Identity_CRC() != config.Session_Identity_CRC(), "another mode is another match");

		SpawnerConfigClass const plain = Read(_Skirmish, sizeof(_Skirmish) - 1);
		std::string const plain_text = plain.Write_INI();
		SpawnerConfigClass const reread = Read(plain_text.c_str(), (int)plain_text.size());
		Check(reread.LobbyChoice.empty() && reread.Session_Identity_CRC() == plain.Session_Identity_CRC(), "a file without a choice keeps its identity");

		static char const modeless[] = "[Settings]\nScenario=a.map\n[LobbyChoice]\nchkAlpha=1\n";
		Check(Read(modeless, sizeof(modeless) - 1).LobbyChoice.empty(), "a choice without a mode is no choice");
	}

	/*
	 * The launch text of a replay comes from whoever made it.
	 */
	{
		static char const hostile[] =
			"[Settings]\n"
			"Scenario=XMP29U2.MAP\n"
			"SaveGameName=\\\\host\\share\\a.sav\n"
			"CustomLoadScreen=\\\\host\\share\\a.pcx\n"
			"CustomLoadScreenPos=5,6\n"
			"SyncLog=yes\n";
		SpawnerConfigClass config = Read(hostile, sizeof(hostile) - 1);
		Check(config.CustomLoadScreen == "\\\\host\\share\\a.pcx" && config.SaveGameName == "a.sav", "a save's path is cut to its name");
		config.Limit_To_Replay();
		Check(config.CustomLoadScreen.empty() && config.CustomLoadScreenX == 0 && config.ScenarioName == "XMP29U2.MAP",
			"a replay names no loading picture and keeps its map");
		Check(!config.SyncLog, "and it does not turn the frame log on");
	}

	std::printf("\n%s\n", Failures == 0 ? "PASSED" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
