/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include "computerai.h"
#include "house.hh"
#include "playerlimits.h"
#include "nettiming.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class INIClass;


/*
 * What a client asked the game to launch. The file's spelling, defaults and shape belong to
 * the CnCNet client; reading cannot fail, and the result is judged at the launch.
 */
class SpawnerConfigClass
{
	public:

		// Bump when the game's reading of a launch file or the wire format of a network packet changes; it feeds the session identity.
		static constexpr int SCHEMA_VERSION = 9;

		// One seat per house a match may hold, and the fifty scenario flags the engine keeps.
		// Only the first MAX_NETWORK_PLAYERS seats may be people; the rest are computer players. A CnCNet room holds MAX_CNCNET_PLAYERS.
		static constexpr int SLOT_COUNT = MAX_MATCH_HOUSES;
		static constexpr int GLOBAL_FLAG_COUNT = 50;

		// Resume overrides the rest: a saved game carries its own type, options and houses.
		enum class LaunchType {
			Skirmish,
			Campaign,
			Multiplayer,
			Resume,
		};

		// A seat is human when the file writes a section for it; otherwise AIPlayers decides.
		enum class OccupancyType {
			Empty,
			Human,
			Computer,
		};

		/*
		 * A seat is held in the order the houses are created in, so its index is the house it
		 * becomes, which is what alliances and start positions name.
		 */
		struct SlotType {
			SlotType() { Alliances.fill(-1); }

			OccupancyType Occupancy = OccupancyType::Empty;
			std::string Name;
			int Color = -1;
			// The packed free color from a ColorRGB entry, or zero for the stock color at Color.
			unsigned int CustomColor = 0;
			int Country = -1;
			int Handicap = -1;
			// Unset, the seat plays the match's own ComputerAI.
			std::optional<ComputerAIType> ComputerAI;
			// The number of a PlayStyleType, or PLAY_STYLE_RANDOM. It counts for ComputerAIType::ADVANCED only.
			int ComputerStyle = static_cast<int>(PlayStyleType::BALANCED);
			bool IsSpectator = false;
			int StartingPosition = -1;
			std::array<int, SLOT_COUNT> Alliances;
			std::string Address = "0.0.0.0";
			int Port = 0;
		};

		void Read_INI(INIClass const & ini);

		// The launch file text that Read_INI reads back into the same match. A person's seat is written
		// as a section and a computer's by position, so a game started from the menus can be launched again.
		std::string Write_INI(void) const;
		LaunchType Launch_Type(void) const;
		int Session_Identity_CRC(void) const;

		// Drops what the launch file of a replay may not decide on the machine that plays it: a picture to open, and
		// the log of every frame.
		void Limit_To_Replay(void);

		// The rules' tables are handed in, so a reading can be judged without the game running. A match that is only played
		// back opens no network, so with networked false its addresses are not judged.
		bool Is_Playable(int countries, int colors, std::string & fault, bool networked = true) const;

		// Whether the people of this launch need the sixteen lobby colors: more of them than a CnCNet room holds, or
		// a person on one of the colors past the stock eight. A launch of the stock client never does.
		bool Humans_Need_Wide_Colors(void) const;

		static int Playable_Handicap(int asked);

		// How each computer player thinks, with the fallback for a file that does not name the match's own ComputerAI.
		ComputerAIChoiceType Computer_AI_Choice(ComputerAIType fallback) const;

		// What kind of game to start.
		bool IsCampaign = false;
		bool IsHost = false;
		int CampaignID = -1;

		// The scenario and the saved game.
		std::string ScenarioName = "spawnmap.ini";
		std::string MapName;
		bool LoadSaveGame = false;
		std::string SaveGameName;
		int AutoSaveInterval = 0;
		int AutoSaveKeep = 0;		// The timed saves a match against other machines keeps; 0 keeps them all.
		int NextCampaignAutoSave = 0;
		int NextSkirmishAutoSave = 0;

		// The options every house plays under.
		bool Bases = true;
		int Credits = 10000;
		bool BridgeDestroy = true;
		bool Crates = false;
		bool ShortGame = false;
		bool BuildOffAlly = false;
		bool SuperWeapons = true;
		int GameSpeed = 0;
		bool MultiEngineer = false;
		int UnitCount = 0;
		int AIPlayers = 0;
		int AIDifficulty = 1;
		// Unset when the file does not say, which plays the kind the rules' MPComputerAI names. A lobby choice that does not say leaves the lobby's own setting.
		std::optional<ComputerAIType> ComputerAI;
		bool AlliesAllowed = false;
		// The MPModesMD.ini index of the multiplayer mode the match plays; 1 is Battle.
		int GameMode = 1;
		bool HarvesterTruce = false;
		bool FogOfWar = false;
		bool MCVRedeploy = true;
		bool AutoDeployMCV = false;
		int Seed = 0;
		int TechLevel = 10;
		bool Firestorm = true;
		int CampaignDifficulty = 1;
		int CampaignCDifficulty = 1;
		bool CoachMode = false;
		bool AutoSurrender = true;
		bool AttackNeutralUnits = false;
		bool ScrapMetal = false;
		bool ParallelPaths = false;
		bool PlayMoviesInMultiplayer = false;
		std::array<bool, GLOBAL_FLAG_COUNT> GlobalFlags = {};

		// The mode and options of a mod's lobby declarations, as LobbyChoiceType text from [LobbyChoice]; empty when
		// the file has none. The game applies the choice's overlays over the scenario (docs/LOBBY_MODES.md).
		std::string LobbyChoice;
		// The [Settings] entries the game does not read, in file order, kept so a file written back still holds them.
		std::vector<std::pair<std::string, std::string>> UnreadSettings;

		// Where the machines reach one another, settled by whatever service arranged the match.
		int TunnelId = 0;
		int ListenPort = 1234;
		// The address the listening socket binds in a direct match; empty binds every address.
		std::string BindAddress;
		std::string TunnelAddress = "0.0.0.0";
		int TunnelPort = 0;

		// How long this machine waits on another, in 16 ms ticks, clamped to these bounds.
		static constexpr int TIMEOUT_MIN = 60;
		static constexpr int TIMEOUT_MAX = 36000;
		int ConnTimeout = 3600;
		int ReconnectTimeout = 2400;
		// TimingPolicy=Adaptive selects the adaptive rung table. Any other value, and the default, plays
		// gamemd's timing. Each machine's own, like the timeouts.
		bool AdaptiveTiming = false;
		// PeerCheck says what a player whose game build, data or mods differ from another's brings about: Refuse (the default)
		// ends the start, Warn plays on after logging it, Off sends no report and judges none. Each machine's own, so it is
		// left out of the session identity.
		std::string PeerCheck;
		// The send period and look-ahead the host chose, from FrameSendRate and MaxAhead. The CnCNet client writes
		// its default send period (7) with no look-ahead when its host chose nothing, which reads as no choice.
		// Shared by every machine, so it is part of the session identity. Unset plays gamemd's timing.
		NetTiming::HostTimingChoice TimingChoice;
		// The network protocol the match plays: 2, or 0 when the host chose it.
		int Protocol = 2;
		// MeasuredMaxAhead=yes, which the built-in CnCNet lobby writes when its host chose a send period and no look-ahead:
		// the look-ahead follows the measured round trip. It holds only without a chosen look-ahead and under protocol 2.
		// StartRoundTrip is the lobby's round-trip estimate in milliseconds for the start look-ahead, 0 when it has none.
		// Both are shared, so both are part of the session identity when the first is set.
		bool MeasuredMaxAhead = false;
		int StartRoundTrip = 0;

		// A debugging aid that logs the frame check value each frame. It does not change the match,
		// so it stays out of the session identity.
		bool SyncLog = false;

		// What a player is shown.
		bool QuickMatch = false;
		bool SkipScoreScreen = false;
		bool AINamesByDifficulty = false;
		// A lobby seated the computer players: each is named after its AI, whatever AINamesByDifficulty says, and has only the
		// alliances the file gives it.
		bool ComputerAINames = false;
		std::string CustomLoadScreen;
		int CustomLoadScreenX = 0;
		int CustomLoadScreenY = 0;
		std::string DifficultyName;

		// The match's seats, and where in them the machine reading the file sits.
		std::array<SlotType, SLOT_COUNT> Slots;
		int HumanCount = 0;

		// Every human seat of the file plays at this machine and no network is opened (a test run's PeopleHere entry).
		bool PeopleHere = false;
		int LocalSlot = 0;

	private:

		void Read_Slots(INIClass const & ini);
};
