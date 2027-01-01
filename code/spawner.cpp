/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "always.h"

#include "lobbycolor.h"

#include "spawner.h"

#include "spawnerconfig.h"
#include "spawnpeers.h"

#include "_rules.h"
#include "addon.h"
#include "autotest.h"
#include "ramfile.h"
#include "replay.h"
#include "savemgr.h"
#include "campaign.h"
#include "ccfile.h"
#include "ccini.h"
#include "computerai.h"
#include "dbgprint.h"
#include "enviro.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "init.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "loaddlg.h"
#include "modlobby.h"
#include "mplayer.h"
#include "mpmode.h"
#include "netshare.h"
#include "msgbox.h"
#include "rules.h"
#include "saveload.h"
#include "savever.h"
#include "scenario.h"
#include "session.h"
#include "stimer.h"
#include "utf8.h"
#include "ui/uiscript.h"
#include "watchlive.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <winsock.h>


static_assert(HOUSE_NAME_MAX == MPLAYER_NAME_MAX,
	"a seat is judged and ordered by the name the session carries");

// Only the first launch runs; a later Spawner_Prepare answers false, so the game exits.
static bool SpawnRequested = false;
static bool SpawnConsumed = false;
static SpawnerConfigClass SpawnConfig;

// The mode this launch resolved to, set before the session is assembled.
static MPModeType SpawnMode;

// The GameMode a replay's launch text gives for a match without a mode, which the lobbies set up for Battle. A launch file with no
// GameMode plays Battle with the rules file of that mode, so the text cannot leave the key out.
static int constexpr NO_GAME_MODE = 0;


/// <summary>
/// Refuses the launch, telling the player why and leaving the reason in the log.
/// </summary>
/// <param name="fault">A printf style description of the fault.</param>
/// <returns>false, so a caller can refuse and return in one statement.</returns>
bool Spawner_Refuse(char const * fault, ...)
{
	char buffer[768];

	va_list args;
	va_start(args, fault);
	std::vsnprintf(buffer, sizeof(buffer), fault, args);
	va_end(args);

	DebugString("[Spawner] Refusing to launch: %s\n", buffer);
	// An unattended test run has nobody to press OK, so the log line is the report there, unless its script has menu steps.
	if (!AutoTest_Active() || UIScript_Pending()) {
		// The scenario may have loaded already, and the match must not run behind the message.
		Session.Suspended++;
		WWMessageBox().Process(buffer, TXT_OK);
		Session.Suspended--;
	}

	return(false);
}


/// <summary>
/// Converts a seat's alliance list into the bit mask a node carries.
/// </summary>
/// <returns>One bit set per seat this one is allied with.</returns>
static unsigned Spawner_Allies_Mask(SpawnerConfigClass::SlotType const & seat)
{
	unsigned mask = 0;

	for (int ally : seat.Alliances) {
		if (ally >= 0 && ally < SpawnerConfigClass::SLOT_COUNT) {
			mask |= 1u << ally;
		}
	}

	return(mask);
}


/// <summary>
/// The difficulty a seat is played at, logged when it differs from the one asked for.
/// </summary>
/// <returns>The difficulty to play the seat at, or -1 for the session default.</returns>
static int Spawner_Seat_Handicap(int index, int asked)
{
	int played = SpawnerConfigClass::Playable_Handicap(asked);

	if (played != asked) {
		DebugString("[Spawner] Seat %d asked for difficulty %d and is played at %d.\n",
			index + 1, asked, played);
	}

	return(played);
}


/// <summary>
/// Tells the session who is playing at this machine.
/// </summary>
static void Spawner_Seat_Local(void)
{
	SpawnerConfigClass::SlotType const & local = SpawnConfig.Slots[SpawnConfig.LocalSlot];

	std::snprintf(Session.Handle, sizeof(Session.Handle), "%s",
		local.Name.empty() ? "Player" : local.Name.c_str());
	Session.Set_Local_Look(local.Country, local.Color, local.CustomColor);
}


/// <summary>
/// Adds one human seat to the list the houses are created from.
/// </summary>
static void Spawner_Seat_Human(int index)
{
	SpawnerConfigClass::SlotType const & seat = SpawnConfig.Slots[index];

	NodeNameType * node = new NodeNameType;
	std::snprintf(node->Name, sizeof(node->Name), "%s",
		seat.Name.empty() ? "Player" : seat.Name.c_str());
	node->Player.House = seat.Country;
	node->Player.Color = seat.Color;
	node->Player.CustomColor = seat.CustomColor;
	node->Player.ProcessTime = -1;
	node->Player.SpawnChoice = seat.StartingPosition;
	node->Player.AlliesMask = Spawner_Allies_Mask(seat);
	node->Player.IsObserver = seat.IsSpectator;

	// Through a tunnel a machine is addressed by its tunnel number, written where the port goes.
	if (SpawnConfig.TunnelPort != 0) {
		node->Address.Set_Address(0, htons((unsigned short)seat.Port));
	} else if (seat.Port > 0) {
		node->Address.Set_Address(inet_addr(seat.Address.c_str()), htons((unsigned short)seat.Port));
	}

	Session.Players.Add(node);
}


/// <summary>
/// Adds the human seats, this machine's first, because the game takes the first entry to be
/// the local player.
/// </summary>
static void Spawner_Seat_Humans(void)
{
	Spawner_Seat_Human(SpawnConfig.LocalSlot);

	for (int index = 0; index < SpawnConfig.HumanCount; index++) {
		if (index != SpawnConfig.LocalSlot) {
			Spawner_Seat_Human(index);
		}
	}

	Session.NumPlayers = SpawnConfig.HumanCount;
}


/// <summary>
/// Adds the computer seats the client named to the list the houses are created from.
/// </summary>
static void Spawner_Seat_Computers(void)
{
	ComputerAIChoiceType const ai = SpawnConfig.Computer_AI_Choice(Rule->MPComputerAI);
	Session.ComputersFromLobby = SpawnConfig.ComputerAINames;

	for (int index = SpawnConfig.HumanCount; index < SpawnerConfigClass::SLOT_COUNT; index++) {
		SpawnerConfigClass::SlotType const & seat = SpawnConfig.Slots[index];
		if (seat.Occupancy != SpawnerConfigClass::OccupancyType::Computer) {
			continue;
		}

		NodeNameType * node = new NodeNameType;
		node->Player.House = seat.Country;
		node->Player.Color = seat.Color;
		node->Player.Handicap = Spawner_Seat_Handicap(index, seat.Handicap);
		node->Player.SpawnChoice = seat.StartingPosition;
		node->Player.AlliesMask = Spawner_Allies_Mask(seat);

		// Session difficulty is numbered the opposite way round from a seat's handicap.
		if (SpawnConfig.ComputerAINames) {
			std::snprintf(node->Name, sizeof(node->Name), "%s", Computer_AI_Name(ai.For_Seat(Session.Computers.Count())));
		} else if (SpawnConfig.AINamesByDifficulty) {
			int played = node->Player.Handicap >= 0
				? node->Player.Handicap
				: Opposite_Difficulty(SpawnConfig.AIDifficulty);
			// Handicap 0 is the rules' easy table, which makes the hardest opponent.
			std::snprintf(node->Name, sizeof(node->Name), "%s",
				Computer_Difficulty_Name(Opposite_Difficulty(std::clamp(played, 0, DIFF_COUNT - 1))));
		}

		Session.Computers.Add(node);
	}
}


static void Spawner_Bind_Machine_Settings(void)
{
	if (Session.Type == GAME_NORMAL) {
		// The missions after a loaded one go on at this speed too.
		Options.GameSpeed = SpawnConfig.GameSpeed;
	} else {
		Options.Play_Match_At(SpawnConfig.GameSpeed);
	}
	Session.PlayMovies = SpawnConfig.PlayMoviesInMultiplayer;
	Session.ConnTimeout = SpawnConfig.ConnTimeout;
	Session.ReconnectTimeout = SpawnConfig.ReconnectTimeout;
}


/// <summary>
/// Copies a launch file's options every house plays under into the session, and the tech level.
/// </summary>
static void Spawner_Bind_Match_Options(SpawnerConfigClass const & config)
{
	Session.Options.Bases = config.Bases;
	Session.Options.Credits = config.Credits;
	Session.Options.BridgeDestruction = config.BridgeDestroy;
	Session.Options.Goodies = config.Crates;
	Session.Options.ShortGame = config.ShortGame;
	Session.Options.GameSpeed = config.GameSpeed;
	Session.Options.CrapEngineers = config.MultiEngineer;
	Session.Options.UnitCount = config.UnitCount;
	Session.Options.AlliesAllowed = config.AlliesAllowed;
	Session.Options.FogOfWar = config.FogOfWar;
	Session.Options.MCVRedeploy = config.MCVRedeploy;
	Session.Options.CoachMode = config.CoachMode;
	Session.Options.BuildOffAlly = config.BuildOffAlly;
	Session.Options.SWAllowed = config.SuperWeapons;
	Session.Options.AutoDeployMCV = config.AutoDeployMCV;
	Session.Options.AttackNeutralUnits = config.AttackNeutralUnits;
	Session.Options.ScrapMetal = config.ScrapMetal;
	Session.Options.ParallelPaths = config.ParallelPaths;
	Session.Options.ComputerAI = config.Computer_AI_Choice(Rule->MPComputerAI);

	// AutoSurrender=no hands a departing player's base to the computer.
	Session.Options.AITakeover = !config.AutoSurrender;

	Session.Options.HarvTruce = config.HarvesterTruce;

	Session.Options.LobbyChoice = config.LobbyChoice;
	BuildLevel = config.TechLevel;
}


/// <summary>
/// Logs each launch file entry the game does not read, once a run, so a key a mod's lobby writes is not lost silently.
/// </summary>
static void Spawner_Log_Unread(SpawnerConfigClass const & config)
{
	static std::set<std::string> logged;
	for (auto const & entry : config.UnreadSettings) {
		if (logged.insert(entry.first).second) {
			DebugString("[Spawner] The game does not read %s=%s; the entry is kept.\n", entry.first.c_str(), entry.second.c_str());
		}
	}
}


/// <summary>
/// Copies the launch file's match options into the session and the game options.
/// </summary>
static void Spawner_Bind_Options(void)
{
	Spawner_Bind_Match_Options(SpawnConfig);
	Session.Options.AIPlayers = SpawnConfig.AIPlayers;
	Session.Options.AIDifficulty = (DiffType)SpawnConfig.AIDifficulty;

	Spawner_Bind_Machine_Settings();

	// Init_Random uses this for a game played alone, and draws its own seed when it is zero.
	CustomSeed = SpawnConfig.Seed;
}


/// <summary>
/// Loads the mode table and resolves the launch file's GameMode. A table that cannot be read, or an
/// index it does not list, runs the game as Battle, and one debug line says so. Nothing is refused.
/// </summary>
/// <param name="playing">What runs as Battle, for the debug line.</param>
static MPModeType Spawner_Resolve_Mode(char const * playing)
{
	if (Replay_Is_Playing() && SpawnConfig.GameMode == NO_GAME_MODE) {
		return(MPModeType());
	}

	bool loaded = MPMode_Load();
	bool found = false;
	MPModeType mode = MPMode_Resolve(SpawnConfig.GameMode, found);

	if (!loaded) {
		DebugString("[Spawner] MPModesMD.ini cannot be read; %s runs as Battle.\n", playing);
	} else if (!found) {
		DebugString("[Spawner] GameMode %d is not listed in MPModesMD.ini; %s runs as Battle.\n",
			SpawnConfig.GameMode, playing);
	}

	return(mode);
}


/// <summary>
/// Plays the multiplayer mode this launch resolved to. The mode can clear the file's AlliesAllowed
/// and can turn Bases on, and RulesClass::Initialize reads the mode's own rules file over the rules.
/// </summary>
static void Spawner_Bind_Mode(MPModeType const & mode)
{
	MPMode_Set_Current(mode);
	Session.Options.AlliesAllowed = Session.Options.AlliesAllowed && mode.AlliesAllowed;

	if (mode.Kind == MPModeKind::Unholy) {
		Session.Options.Bases = true;
	}
}


/// <summary>
/// Copies what the launch file asks a player be shown into the session.
/// </summary>
static void Spawner_Bind_Presentation(void)
{
	Session.SkipScoreScreen = SpawnConfig.SkipScoreScreen;
	Session.QuickMatch = SpawnConfig.QuickMatch;
	std::snprintf(Session.LoadScreen, sizeof(Session.LoadScreen), "%s", SpawnConfig.CustomLoadScreen.c_str());
	Session.LoadScreenX = SpawnConfig.CustomLoadScreenX;
	Session.LoadScreenY = SpawnConfig.CustomLoadScreenY;
	std::snprintf(Session.DifficultyName, sizeof(Session.DifficultyName), "%s", SpawnConfig.DifficultyName.c_str());
}


/// <summary>
/// Hands the game the automatic-save schedule and ring positions the launch file names. A
/// resumed save overrides the positions when it loads.
/// </summary>
static void Spawner_Bind_Autosave(void)
{
	// A launch file counts in frames, which every machine of a network game shares.
	SaveManager.Autosave.Set_Interval_Minutes(0);
	SaveManager.Set_Match_Autosave(SpawnConfig.AutoSaveInterval, SpawnConfig.AutoSaveKeep);
	SaveManager.Autosave.Seed_Slots(SpawnConfig.NextCampaignAutoSave, SpawnConfig.NextSkirmishAutoSave);
}


/// <summary>
/// Sends the host announcement when this machine's launch file made it the host: once the
/// connections exist, and again after an in-place load. Every machine has fixed the lowest
/// seat as the master by the first announcement, so the host takes over only after a load.
/// </summary>
void Spawner_Announce_Master(void)
{
	if (Spawner_Is_Active() && SpawnConfig.IsHost && Session.Type == GAME_INTERNET) {
		Session.Announce_Master();
	}
}


/// <summary>
/// Names the scenario the session plays, in place of the menu's map list.
/// </summary>
static void Spawner_Bind_Scenario(void)
{
	std::snprintf(Scen->ScenarioName, sizeof(Scen->ScenarioName), "%s", SpawnConfig.ScenarioName.c_str());
	std::snprintf(Session.ScenarioFileName, sizeof(Session.ScenarioFileName), "%s", SpawnConfig.ScenarioName.c_str());
	std::snprintf(Session.Options.ScenarioDescription, sizeof(Session.Options.ScenarioDescription),
		"%s", SpawnConfig.MapName.c_str());

	Session.Options.ScenarioIndex = -1;
	Session.ScenarioFileLength = CCFileClass(Scen->ScenarioName).Size();
	Session.ScenarioIsOfficial = false;
	Session.ScenarioDigest[0] = '\0';
}


/// <summary>
/// Opens the network a match against other machines is played over, through the tunnel the
/// file names or straight to the address each seat carries.
/// </summary>
/// <returns>bool; Is the network ready to carry the match?</returns>
static bool Spawner_Wire_Network(void)
{
	// Create_Connections reads these to set the start timing, so they are set before it runs.
	Session.NetworkTimingAdaptive = SpawnConfig.AdaptiveTiming;
	Session.NetworkTimingChoice = SpawnConfig.TimingChoice;
	Session.CommProtocol = SpawnConfig.Protocol == 0 ? COMM_PROTOCOL_SINGLE_NO_COMP : COMM_PROTOCOL_MULTI_E_COMP;
	Session.NetworkThroughTunnel = SpawnConfig.TunnelPort != 0;
	Session.NetworkMeasuredMaxAhead = SpawnConfig.MeasuredMaxAhead;
	Session.NetworkStartRoundTrip = static_cast<unsigned int>(SpawnConfig.StartRoundTrip);

	if (SpawnConfig.TunnelPort != 0) {
		Ipx.Configure_Tunnel(htons((unsigned short)SpawnConfig.TunnelId),
			inet_addr(SpawnConfig.TunnelAddress.c_str()), htons((unsigned short)SpawnConfig.TunnelPort));
	} else {
		uint32_t const bind_address = SpawnConfig.BindAddress.empty()
			? htonl(INADDR_ANY) : inet_addr(SpawnConfig.BindAddress.c_str());
		Ipx.Configure_Direct_Peers((unsigned short)SpawnConfig.ListenPort, bind_address);
	}

	// The local seat is first, so every seat after it is another machine.
	for (int index = 1; index < Session.Players.Count(); index++) {
		Ipx.Add_Peer(Session.Players[index]->Address);
	}

	if (!Ipx.Init()) {
		return(Spawner_Refuse("The network could not be opened."));
	}

	// Loading-screen progress goes out before the in-game timing is set, and the manager's
	// default 33 ms retry floods a slow link.
	Ipx.Set_Timing(TIMER_SECOND, (unsigned int)-1, 10 * TIMER_SECOND);

	Peers_Announce(PeerCheck::Mode_From_Text(SpawnConfig.PeerCheck));

	return(true);
}


/// <summary>
/// Judges the other players' game build, data and mods once the scenario has loaded and every
/// machine has had time to report.
/// </summary>
/// <returns>bool; May the match start?</returns>
bool Spawner_Verify_Peers(void)
{
	if (!Spawner_Is_Active() || Session.Type != GAME_INTERNET) {
		return(true);
	}
	return(Peers_Verify());
}


/// <summary>
/// Resumes the saved game a launch file names. The save carries the game and its houses,
/// while a match against other machines takes its seats and their addresses from the file.
/// </summary>
/// <param name="gameloaded">Set when the save loads, so the caller starts no scenario.</param>
/// <returns>bool; Is the saved game running?</returns>
static bool Spawner_Resume(bool & gameloaded)
{
	if (SpawnConfig.SaveGameName.empty()) {
		return(Spawner_Refuse("The file asks to resume a saved game without naming one."));
	}

	SaveVersionInfo info;
	if (!Get_Savefile_Info(SpawnConfig.SaveGameName.c_str(), &info)) {
		return(Spawner_Refuse("The saved game %s is missing or unreadable.", SpawnConfig.SaveGameName.c_str()));
	}

	if (!info.Is_Expected_Version(ExpectedGameVersion)) {
		return(Spawner_Refuse("The saved game was made by another version of the game."));
	}

	if (!info.Is_Readable_Revision()) {
		return(Spawner_Refuse("The saved game was made by a build that stores games differently: it holds "
			"game state revision %d, and this build reads revision %d.", info.Get_Revision(), SaveVersionInfo::REVISION));
	}

	// A client never arranges a local network game, so no launch file describes one.
	GameType type = (GameType)info.Get_Game_Type();
	if (type == GAME_IPX) {
		return(Spawner_Refuse("Resuming a game arranged over the local network is not supported."));
	}

	// The file seats the same people again, so the network opens before the load.
	if (type == GAME_INTERNET) {
		Lobby_Colors_Widen(SpawnConfig.Humans_Need_Wide_Colors());
		std::string fault;
		if (!SpawnConfig.Is_Playable(HouseTypes.Count(), Launch_Color_Count(), fault)) {
			return(Spawner_Refuse("%s", fault.c_str()));
		}

		Clear_Vector(&Session.Players);
		Clear_Vector(&Session.Computers);

		Spawner_Seat_Local();
		Spawner_Seat_Humans();

		if (!Spawner_Wire_Network()) {
			return(false);
		}

		Session.LoadGame = true;
	}

	if (!LoadOptionsClass().Load_File(SpawnConfig.SaveGameName.c_str())) {
		return(Spawner_Refuse("The saved game %s could not be loaded.", SpawnConfig.SaveGameName.c_str()));
	}

	// A save does not record the mode, so the file's GameMode names it again. The save's options
	// stay as they are; an unreadable table or an unlisted index plays Battle.
	MPMode_Set_Current(Spawner_Resolve_Mode("the saved game"));

	if (type == GAME_INTERNET && !Reconcile_Players()) {
		return(Spawner_Refuse("The saved game and the file do not agree on who is playing."));
	}

	// The save's options apply, except game speed, movies and this machine's waits.
	Spawner_Bind_Machine_Settings();

	gameloaded = true;

	return(true);
}


/// <summary>
/// Assembles the campaign mission a launch asks for: the mission, its difficulty pair, and
/// the scenario flags carried over from an earlier mission.
/// </summary>
/// <returns>bool; Can the campaign the file describes be played?</returns>
static bool Spawner_Setup_Campaign(void)
{
	if (SpawnConfig.CampaignDifficulty < 0 || SpawnConfig.CampaignDifficulty >= DIFF_COUNT ||
		SpawnConfig.CampaignCDifficulty < 0 || SpawnConfig.CampaignCDifficulty >= DIFF_COUNT) {
		return(Spawner_Refuse("A campaign is played at difficulty 0, 1 or 2, and the file says %d and %d.",
			SpawnConfig.CampaignDifficulty, SpawnConfig.CampaignCDifficulty));
	}

	if (SpawnConfig.CampaignID < -1 || SpawnConfig.CampaignID >= Campaigns.Count()) {
		return(Spawner_Refuse("The file names campaign %d, and there are %d.",
			SpawnConfig.CampaignID, Campaigns.Count()));
	}

	Session.Type = GAME_NORMAL;
	Options.GameSpeed = SpawnConfig.GameSpeed;
	Session.CampaignDifficulty = (DiffType)SpawnConfig.CampaignDifficulty;
	Session.CampaignCDifficulty = (DiffType)SpawnConfig.CampaignCDifficulty;
	CustomSeed = SpawnConfig.Seed;
	Scen->Campaign = (CampaignType)SpawnConfig.CampaignID;

	// A launch that names no campaign takes the one whose mission it plays, so the briefing is
	// printed in that campaign's colors.
	if (Scen->Campaign == CAMPAIGN_NONE) {
		for (int index = 0; index < Campaigns.Count(); index++) {
			if (stricmp(Campaigns[index]->ScenarioName, SpawnConfig.ScenarioName.c_str()) == 0) {
				Scen->Campaign = (CampaignType)index;
				break;
			}
		}
	}

	// A fresh launch carries nothing over, so the file's flags replace an earlier mission's.
	new (&Environment) EnvironmentClass;
	for (int index = 0; index < SpawnerConfigClass::GLOBAL_FLAG_COUNT; index++) {
		Environment.Globals[index] = SpawnConfig.GlobalFlags[index];
	}

	std::snprintf(Scen->ScenarioName, sizeof(Scen->ScenarioName), "%s", SpawnConfig.ScenarioName.c_str());

	return(true);
}


/// <summary>
/// The type of the session a launch asks for. A replay plays as the type of match it was recorded from, since rules of the
/// match depend on it.
/// </summary>
static GameType Spawner_Session_Type(void)
{
	if (Replay_Is_Playing()) {
		switch (Replay_Match()) {
			case ReplayFile::MatchType::LAN:
				return(GAME_IPX);
			case ReplayFile::MatchType::ONLINE:
				return(GAME_INTERNET);
			case ReplayFile::MatchType::SKIRMISH:
				return(GAME_SKIRMISH);
		}
	}
	return(SpawnConfig.Launch_Type() == SpawnerConfigClass::LaunchType::Multiplayer ? GAME_INTERNET : GAME_SKIRMISH);
}


/// <summary>
/// Assembles the session a launch asks for, in place of what a setup dialog commits.
/// </summary>
static void Spawner_Setup_Session(void)
{
	Session.Type = Spawner_Session_Type();

	// Every machine must draw alike, and no lobby is there to share a seed.
	if (Session.Type != GAME_SKIRMISH) {
		Seed = SpawnConfig.Seed;
	}

	Clear_Vector(&Session.Players);
	Clear_Vector(&Session.Computers);

	Spawner_Bind_Options();
	if (Replay_Is_Playing() && SpawnConfig.GameMode == NO_GAME_MODE) {
		MPMode_Clear_Current();
	} else {
		Spawner_Bind_Mode(SpawnMode);
	}

	if (Session.Type != GAME_SKIRMISH) {
		Commit_Session_Specials();
	}

	Spawner_Seat_Local();
	Spawner_Seat_Humans();
	Spawner_Seat_Computers();
	Spawner_Bind_Scenario();
}


/// <summary>
/// The launch file a lobby choice writes for a map, read as the game reads one: the client's defaults with the
/// choice's launch keys in [Settings].
/// </summary>
static SpawnerConfigClass Lobby_Launch_Config(LobbyChoiceType const & choice, char const * map, bool network = false)
{
	INIClass ini;
	for (LobbyKeyValueType const & key : Mod_Lobby_Launch_Keys(choice, map, network)) {
		ini.Put_String("Settings", key.Key.c_str(), key.Value.c_str());
	}
	SpawnerConfigClass config;
	config.Read_INI(ini);
	config.LobbyChoice = choice.To_Text();
	return(config);
}


/// <summary>
/// Plays the skirmish the menus set up under a mod's lobby choice. The launch keys the choice writes for the map set
/// the match options and the multiplayer mode as a launch file would, and the session keeps the choice, whose
/// overlays apply when the scenario is read.
/// </summary>
void Spawner_Commit_Lobby_Choice(LobbyChoiceType const & choice, char const * map, bool network)
{
	Session.Keep_Own_Switches();
	SpawnerConfigClass const config = Lobby_Launch_Config(choice, map, network);
	Spawner_Log_Unread(config);
	ComputerAIChoiceType const ai = config.ComputerAI.has_value() ? ComputerAIChoiceType(*config.ComputerAI) : Session.Options.ComputerAI;
	Spawner_Bind_Match_Options(config);
	Session.Options.ComputerAI = ai;
	if (config.ComputerAI.has_value() && !network) {
		// The lobby named its computers after its own choice.
		for (int seat = 0; seat < Session.Computers.Count(); seat++) {
			UTF8::Copy(Session.Computers[seat]->Name, sizeof(Session.Computers[seat]->Name), Computer_AI_Name(ai.For_Seat(seat)));
		}
	}
	Options.Play_Match_At(config.GameSpeed);

	bool found = false;
	MPMode_Load();
	MPModeType const mode = MPMode_Resolve(config.GameMode, found);
	if (!found) {
		DebugString("[Spawner] GameMode %d is not listed in MPModesMD.ini; the skirmish runs as Battle.\n", config.GameMode);
	}
	Spawner_Bind_Mode(mode);
	DebugString("[Lobby] %s in %s on %s with %s.\n", network ? "LAN game" : "Skirmish", choice.Mode.c_str(), map, config.LobbyChoice.c_str());
}


// The mode of the game's table that a stock choice plays.
static MPModeType Stock_Mode_Rules(LobbyChoiceType const & choice)
{
	bool found = false;
	return(MPMode_Resolve(Lobby_Launch_Config(choice, Session.ScenarioFileName).GameMode, found));
}


void Spawner_Commit_Stock_Mode(LobbyChoiceType const & choice)
{
	Session.Options.LobbyChoice.clear();
	if (Stock_Lobby_Mode(choice.Mode) < 0) {
		return;
	}
	Session.Keep_Own_Switches();
	Session.Options.LobbyChoice = choice.Mode;
	MPModeType const mode = Stock_Mode_Rules(choice);
	// The room shows Allies Allowed as on in such a mode, whatever the host's own choice for the other modes is.
	Session.Options.AlliesAllowed = Session.Options.AlliesAllowed || mode.MustAlly;
	Spawner_Bind_Mode(mode);
	DebugString("[Lobby] The match is played as %s.\n", choice.Mode.c_str());
}


void Spawner_Resume_Stock_Mode(void)
{
	if (Session.Type != GAME_NORMAL && Stock_Lobby_Mode(Session.Options.LobbyChoice) >= 0) {
		MPMode_Set_Current(Stock_Mode_Rules(LobbyChoiceType::From_Text(Session.Options.LobbyChoice)));
		DebugString("[Lobby] The saved match is played on as %s.\n", Session.Options.LobbyChoice.c_str());
	} else if (Mod_Lobby().Is_Empty() && !Spawner_Is_Active()) {
		MPMode_Clear_Current();
	}
}


/// <summary>
/// Describes the skirmish or LAN match a menu committed to the session as launch file text, so that a launch
/// can start the same match again: the options, the people's seats, the computers' seats with their
/// countries, colors, difficulties and start positions, and which seats are allied. No address is written.
/// </summary>
/// <returns>The text, or an empty string when the session holds no such match with a person in it.</returns>
std::string Spawner_Describe_Session(void)
{
	if ((Session.Type != GAME_SKIRMISH && Session.Type != GAME_IPX) || Session.Players.Count() < 1) {
		return(std::string());
	}

	// A seat's place is the house it becomes, and Assign_Houses takes the people in the order of their colors.
	std::vector<NodeNameType const *> people;
	for (int index = 0; index < Session.Players.Count(); index++) {
		people.push_back(Session.Players[index]);
	}
	std::stable_sort(people.begin(), people.end(), [](NodeNameType const * left, NodeNameType const * right) {
		return(left->Player.Color < right->Player.Color);
	});

	SpawnerConfigClass config;
	config.ScenarioName = Scen->ScenarioName;
	config.MapName = Session.Options.ScenarioDescription;
	config.Bases = Session.Options.Bases;
	config.Credits = Session.Options.Credits;
	config.BridgeDestroy = Session.Options.BridgeDestruction;
	config.Crates = Session.Options.Goodies;
	config.ShortGame = Session.Options.ShortGame;
	config.BuildOffAlly = Session.Options.BuildOffAlly;
	config.SuperWeapons = Session.Options.SWAllowed;
	config.GameSpeed = Session.Options.GameSpeed;
	config.MultiEngineer = Session.Options.CrapEngineers;
	config.UnitCount = Session.Options.UnitCount;
	config.AIDifficulty = (int)Session.Options.AIDifficulty;
	config.ComputerAI = Session.Options.ComputerAI.All;
	config.AlliesAllowed = Session.Options.AlliesAllowed;
	config.HarvesterTruce = Session.Options.HarvTruce;
	config.FogOfWar = Session.Options.FogOfWar;
	config.MCVRedeploy = Session.Options.MCVRedeploy;
	config.AutoDeployMCV = Session.Options.AutoDeployMCV;
	config.Seed = Seed;
	config.TechLevel = BuildLevel;
	config.Firestorm = Addon_Enabled(ADDON_FIRESTORM);
	config.CoachMode = Session.Options.CoachMode;
	config.AutoSurrender = !Session.Options.AITakeover;
	config.AttackNeutralUnits = Session.Options.AttackNeutralUnits;
	config.ScrapMetal = Session.Options.ScrapMetal;
	config.ParallelPaths = Session.Options.ParallelPaths;
	config.AINamesByDifficulty = true;
	config.ComputerAINames = Session.ComputersFromLobby;
	config.GameMode = MPMode_Has_Current() ? MPMode_Current().Index : NO_GAME_MODE;
	config.LobbyChoice = Session.Options.LobbyChoice;
	if (!config.LobbyChoice.empty()) {
		config.UnreadSettings = Lobby_Launch_Config(LobbyChoiceType::From_Text(config.LobbyChoice), Scen->ScenarioName, Session.Type == GAME_IPX).UnreadSettings;
	}

	// A computer player no lobby seated leaves its seat open for the game to fill.
	int const humans = std::min(Session.Players.Count(), SpawnerConfigClass::SLOT_COUNT);
	int const computers = std::min(std::max(Session.Computers.Count(), Session.Options.AIPlayers), SpawnerConfigClass::SLOT_COUNT - humans);
	config.HumanCount = humans;
	config.AIPlayers = computers;
	config.LocalSlot = static_cast<int>(std::find(people.begin(), people.end(), Session.Players[0]) - people.begin());

	for (int index = 0; index < humans + computers; index++) {
		bool const human = index < humans;
		SpawnerConfigClass::SlotType & slot = config.Slots[index];
		slot.Occupancy = human ? SpawnerConfigClass::OccupancyType::Human : SpawnerConfigClass::OccupancyType::Computer;
		if (!human && Session.Options.ComputerAI.Seats[index - humans] != ComputerAIChoiceType::FOLLOW_ALL) {
			slot.ComputerAI = Session.Options.ComputerAI.For_Seat(index - humans);
		}
		if (!human) {
			slot.ComputerStyle = Session.Options.ComputerAI.Style_For_Seat(index - humans);
		}
		if (!human && index - humans >= Session.Computers.Count()) {
			continue;
		}
		NodeNameType const & node = human ? *people[index] : *Session.Computers[index - humans];

		slot.Name = node.Name;
		slot.Color = node.Player.Color;
		slot.CustomColor = human ? node.Player.CustomColor : 0;
		slot.Country = node.Player.House;
		slot.Handicap = human ? -1 : node.Player.Handicap;
		slot.IsSpectator = human && node.Player.IsObserver;
		slot.StartingPosition = node.Player.SpawnChoice;

		int allies = 0;
		for (int seat = 0; seat < SpawnerConfigClass::SLOT_COUNT; seat++) {
			if ((node.Player.AlliesMask & (1u << seat)) != 0) {
				slot.Alliances[allies++] = seat;
			}
		}
	}

	return(config.Write_INI());
}


namespace
{

/// What a replay started from the menus changes in the menus' own state, kept to put it back.
struct MenuStateType
{
	bool Held = false;
	GameOptionsType Options;
	char Handle[sizeof(Session.Handle)];
	int House = 0;
	int ColorIdx = 0;
	int PrefColor = 0;
	unsigned int CustomColor = 0;
	unsigned int PrefCustomColor = 0;
	int GameSpeed = 0;
	int BuildLevel = 0;
	int CustomSeed = 0;
	int AutosaveInterval = 0;
	int AutosaveMinutes = 0;
	int CampaignSlot = 0;
	int SkirmishSlot = 0;
	bool AddonEnabled = false;
	AddonType RequiredAddon = ADDON_BASE_GAME;
	bool SkipScoreScreen = false;
	bool QuickMatch = false;
	bool PlayMovies = false;
	char LoadScreen[sizeof(Session.LoadScreen)];
	int LoadScreenX = 0;
	int LoadScreenY = 0;
	char DifficultyName[sizeof(Session.DifficultyName)];
};

MenuStateType MenuState;

}


static void Hold_Menu_State(void)
{
	MenuState.Held = true;
	MenuState.Options = Session.Options;
	std::memcpy(MenuState.Handle, Session.Handle, sizeof(MenuState.Handle));
	MenuState.House = Session.House;
	MenuState.ColorIdx = Session.ColorIdx;
	MenuState.PrefColor = Session.PrefColor;
	MenuState.CustomColor = Session.CustomColor;
	MenuState.PrefCustomColor = Session.PrefCustomColor;
	MenuState.GameSpeed = Options.GameSpeed;
	MenuState.BuildLevel = BuildLevel;
	MenuState.CustomSeed = CustomSeed;
	MenuState.AutosaveInterval = SaveManager.Autosave.Interval();
	MenuState.AutosaveMinutes = SaveManager.Autosave.Interval_Minutes();
	MenuState.CampaignSlot = SaveManager.Autosave.Campaign_Slot();
	MenuState.SkirmishSlot = SaveManager.Autosave.Skirmish_Slot();
	MenuState.AddonEnabled = Addon_Enabled(ADDON_FIRESTORM);
	MenuState.RequiredAddon = Get_Required_Addon();
	MenuState.SkipScoreScreen = Session.SkipScoreScreen;
	MenuState.QuickMatch = Session.QuickMatch;
	MenuState.PlayMovies = Session.PlayMovies;
	std::memcpy(MenuState.LoadScreen, Session.LoadScreen, sizeof(MenuState.LoadScreen));
	MenuState.LoadScreenX = Session.LoadScreenX;
	MenuState.LoadScreenY = Session.LoadScreenY;
	std::memcpy(MenuState.DifficultyName, Session.DifficultyName, sizeof(MenuState.DifficultyName));
}


/// <summary>
/// Starts the replay that request asks for as the launch file would, from the menus. The menus' own settings are put
/// back by Spawner_Release when the replay has ended, or here when it cannot be played.
/// </summary>
/// <returns>bool; Is the replay ready to start?</returns>
template<class Function>
static bool Start_Menu_Replay(bool & gameloaded, Function request)
{
	if (SpawnConsumed || MenuState.Held) {
		return(false);
	}

	Hold_Menu_State();
	request();
	Spawner_Request();
	if (!Spawner_Prepare(gameloaded)) {
		Spawner_Release();
		return(false);
	}
	return(true);
}


bool Spawner_Play_Replay(char const * path, bool & gameloaded)
{
	return(Start_Menu_Replay(gameloaded, [path]() { Replay_Request_Playback(path); }));
}


bool Spawner_Watch_Live(std::string const & host, unsigned short port, bool & gameloaded)
{
	return(Start_Menu_Replay(gameloaded, [&]() { Replay_Request_Live(host, port); }));
}


bool Spawner_Is_Menu_Replay(void)
{
	return(MenuState.Held);
}


/// <summary>
/// Gives the menus back what a replay started with Spawner_Play_Replay changed, so that the next game
/// they start is the one the player sets up. A game started from a launch file keeps what it has.
/// </summary>
void Spawner_Release(void)
{
	if (!MenuState.Held) {
		return;
	}
	MenuState.Held = false;

	SpawnRequested = false;
	SpawnConsumed = false;
	SpawnConfig = SpawnerConfigClass();
	Replay_Release();

	Session.Options = MenuState.Options;
	std::memcpy(Session.Handle, MenuState.Handle, sizeof(Session.Handle));
	Session.House = MenuState.House;
	Session.ColorIdx = MenuState.ColorIdx;
	Session.PrefColor = MenuState.PrefColor;
	Session.CustomColor = MenuState.CustomColor;
	Session.PrefCustomColor = MenuState.PrefCustomColor;
	Options.Give_Back_Game_Speed();
	Options.GameSpeed = MenuState.GameSpeed;
	BuildLevel = MenuState.BuildLevel;
	CustomSeed = MenuState.CustomSeed;
	SaveManager.Autosave.Set_Interval(MenuState.AutosaveInterval);
	SaveManager.Autosave.Set_Interval_Minutes(MenuState.AutosaveMinutes);
	SaveManager.Autosave.Seed_Slots(MenuState.CampaignSlot, MenuState.SkirmishSlot);
	Disable_Addon(ADDON_ANY);
	if (MenuState.AddonEnabled) {
		Enable_Addon(ADDON_FIRESTORM);
	}
	Set_Required_Addon(MenuState.RequiredAddon);
	Session.SkipScoreScreen = MenuState.SkipScoreScreen;
	Session.QuickMatch = MenuState.QuickMatch;
	Session.PlayMovies = MenuState.PlayMovies;
	std::memcpy(Session.LoadScreen, MenuState.LoadScreen, sizeof(Session.LoadScreen));
	Session.LoadScreenX = MenuState.LoadScreenX;
	Session.LoadScreenY = MenuState.LoadScreenY;
	std::memcpy(Session.DifficultyName, MenuState.DifficultyName, sizeof(Session.DifficultyName));

	Clear_Vector(&Session.Players);
	Clear_Vector(&Session.Computers);
	Session.Type = GAME_NORMAL;
}


/// <summary>
/// Records that a client asked the game to launch what SPAWN.INI describes.
/// </summary>
void Spawner_Request(void)
{
	SpawnRequested = true;
}


/// <summary>
/// Did a client ask the game to launch what its file describes?
/// </summary>
bool Spawner_Is_Requested(void)
{
	return(SpawnRequested);
}


/// <summary>
/// Is the running game the one a launch file described? Asked by code that must leave a
/// client's choices alone.
/// </summary>
bool Spawner_Is_Active(void)
{
	return(SpawnConsumed);
}


/// <summary>
/// Returns the launch file's session identity digest, which two peers handed the same match
/// share, or 0 when the game was not launched from a spawn file.
/// </summary>
int Spawner_Session_Identity(void)
{
	return(Spawner_Is_Active() ? SpawnConfig.Session_Identity_CRC() : 0);
}


/// <summary>
/// Reads the launch file and assembles the game it describes, in place of the menu. Answers
/// false once that game has ended, so the process exits rather than showing one.
/// </summary>
/// <param name="gameloaded">Set when the launch resumed a saved game.</param>
/// <returns>bool; Is a game ready to start?</returns>
bool Spawner_Prepare(bool & gameloaded)
{
	if (SpawnConsumed) {
		return(false);
	}

	// A replay supplies the launch file text it was recorded from.
	std::string launch_text;
	if (Replay_Is_Requested()) {
		std::string fault;
		if (!Replay_Launch_Text(launch_text, fault)) {
			return(!fault.empty() && Spawner_Refuse("%s", fault.c_str()));
		}
	} else {
		CCFileClass file("SPAWN.INI");
		if (!file.Is_Available()) {
			return(Spawner_Refuse("SPAWN.INI is missing, and it says what to launch."));
		}
		if (file.Open(FileClass::READ)) {
			launch_text.resize(static_cast<std::size_t>(std::max(0, file.Size())));
			int const got = launch_text.empty() ? 0 : file.Read(launch_text.data(), static_cast<int>(launch_text.size()));
			launch_text.resize(static_cast<std::size_t>(std::max(0, got)));
			file.Close();
		}
	}

	CCINIClass ini;
	RAMFileClass launch_file(launch_text.data(), static_cast<int>(launch_text.size()));
	ini.Load(launch_file, false);
	SpawnConfig.Read_INI(ini);
	Watch_Live_Serve_Relay(Replay_Is_Playing() ? 0 : static_cast<std::uint16_t>(std::clamp(ini.Get_Int("Settings", Spawner_Late_Spectator_Key(), 0), 0, 65535)));
	SpawnConfig.PeopleHere = AutoTest_Active() && ini.Get_Bool("Settings", "PeopleHere", false);
	Spawner_Log_Unread(SpawnConfig);

	SpawnerConfigClass::LaunchType const launch_type = SpawnConfig.Launch_Type();
	if (Replay_Is_Playing()) {
		if (launch_type != SpawnerConfigClass::LaunchType::Skirmish && launch_type != SpawnerConfigClass::LaunchType::Multiplayer) {
			return(Spawner_Refuse("The replay does not hold a match."));
		}

		// Anybody can have written the replay.
		SpawnConfig.Limit_To_Replay();
		if (!CDFileClass::Is_In_Game_Folders(SpawnConfig.ScenarioName.c_str())) {
			return(Spawner_Refuse("%s", Replay_Foreign_Map_Text(SpawnConfig.ScenarioName).c_str()));
		}

		// A replay has no score to keep, so the match ends on its own when it is decided.
		SpawnConfig.SkipScoreScreen = true;

		// How many colors the lobby has depends on the session type.
		Session.Type = Spawner_Session_Type();
	}

	// A network match's file also names everybody's address, so its replay gets the match written out again without them.
	if (launch_type == SpawnerConfigClass::LaunchType::Skirmish) {
		Replay_Note_Launch(launch_text, ReplayFile::MatchType::SKIRMISH);
	} else if (launch_type == SpawnerConfigClass::LaunchType::Multiplayer) {
		Replay_Note_Launch(SpawnConfig.Write_INI(), ReplayFile::MatchType::ONLINE);
	} else {
		Replay_Note_Launch(std::string(), std::nullopt);
	}

	SpawnConsumed = true;

	// The scenario may sit in a map pack, which the skirmish list would otherwise mount later.
	Mount_Map_Packs();

	Spawner_Bind_Autosave();
	Spawner_Bind_Presentation();

	if (SpawnConfig.SyncLog) {
		Debug_SyncLog = true;
	}

	// Every kind of launch uses this speed, so it is checked first.
	if (SpawnConfig.GameSpeed < 0 || SpawnConfig.GameSpeed >= OptionsClass::MAX_SPEED_SETTING) {
		return(Spawner_Refuse("The file asks for game speed %d, and the game has 0 through %d.",
			SpawnConfig.GameSpeed, OptionsClass::MAX_SPEED_SETTING - 1));
	}

	// A seat names its country by the rules' own numbering, so the roster is read first.
	Prepare_Side_Roster();

	if (SpawnConfig.Launch_Type() == SpawnerConfigClass::LaunchType::Resume) {
		return(Spawner_Resume(gameloaded));
	}

	Disable_Addon(ADDON_ANY);
	// A save records the add-on the game requires and loads only if it is installed, so a
	// deployment without the expansion plays as the base game.
	if (SpawnConfig.Firestorm && Addon_Installed(ADDON_FIRESTORM)) {
		Enable_Addon(ADDON_FIRESTORM);
		Set_Required_Addon(ADDON_FIRESTORM);
	}

	if (SpawnConfig.Launch_Type() == SpawnerConfigClass::LaunchType::Campaign) {
		if (!Spawner_Setup_Campaign()) {
			return(false);
		}
	} else {
		SpawnMode = Spawner_Resolve_Mode("the match");

		Lobby_Colors_Widen(SpawnConfig.Humans_Need_Wide_Colors());
		std::string fault;
		if (!SpawnConfig.Is_Playable(HouseTypes.Count(), Launch_Color_Count(), fault, !Replay_Is_Playing())) {
			return(Spawner_Refuse("%s", fault.c_str()));
		}

		Spawner_Setup_Session();
	}

	DebugString("[Spawner] Launching %s with session identity %08x.\n",
		Scen->ScenarioName, SpawnConfig.Session_Identity_CRC());

	// The network comes last, once the session it carries is fully assembled.
	if (Session.Type == GAME_INTERNET && Session.Has_Peers() && !Spawner_Wire_Network()) {
		return(false);
	}

	return(true);
}
