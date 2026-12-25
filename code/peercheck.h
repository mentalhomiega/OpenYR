/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "buildidentity.h"
#include "modsync.h"

#include "playerlimits.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>

/*
 * Every player of a launch-file network game tells every other player which game build, game data
 * and mods he runs, as soon as the connections are open. A LAN host judges the same facts when a
 * player joins. Here each player judges every other for himself before the first frame, and a
 * player who sent nothing, as a build without this check does, is unknown and not refused.
 */
namespace PeerCheck
{
	// What a player runs: the build, the identities of the rules, art and AI files in force, and the mods.
	struct Facts
	{
		unsigned int Build = 0;
		BuildIdentity Identity;
		int Rules = 0;
		int Art = 0;
		int AI = 0;
		ModSync::Signature Mods;

		// SWITCH_* bits: development switches that change what the simulation does.
		unsigned int Switches = 0;
	};

	// The autotest harness is running: its steps can change a copy of the game without an event.
	constexpr unsigned int SWITCH_HARNESS = 1;

	// OPENYR_PATH_AHEAD forces paths ahead on or off, whatever the match's rule says.
	constexpr unsigned int SWITCH_PATH_AHEAD_ON = 2;
	constexpr unsigned int SWITCH_PATH_AHEAD_OFF = 4;

	// How far apart two players are, coarsest first. A different build makes everything else moot, and
	// different mods usually explain different data.
	enum class Level
	{
		SAME,
		BUILD,
		MODS,
		DATA,
		SWITCHES,
	};

	struct Verdict
	{
		Level Differs = Level::SAME;

		// Tells a player how the other differs from him; empty when the same.
		std::string Text;
	};

	// The text gives a mod found in installed its title (ModSync::List_Names).
	Verdict Judge(Facts const & here, Facts const & there, std::string const & who, std::vector<ModClass> const & installed = {});

	// The values of a game's starting state, taken once the map has loaded and before the first orders run.
	enum class StartValue : std::size_t
	{
		NEXT_ID,
		UNITS,
		INFANTRY,
		BUILDINGS,
		AIRCRAFT,
		TERRAIN,
		OVERLAYS,
		ORE_QUEUE,
		TRIGGERS,
		TEAMS,
		MODE,
		MAP,
		RANDOM,
		OPTIONS,
		SPECIAL_FLAGS,
		RULES_FILES,
		RULES,
		HOUSE_COUNTRIES,
		HOUSE_DIFFICULTIES,
		HOUSE_CREDITS,
		HOUSE_ALLIANCES,
		HOUSE_STARTS,
		COUNT,
	};

	constexpr std::size_t START_VALUES = static_cast<std::size_t>(StartValue::COUNT);

	struct StartState
	{
		std::array<std::uint32_t, START_VALUES> Values = {};

		std::uint32_t & operator[](StartValue value) {return(Values[static_cast<std::size_t>(value)]);}
		std::uint32_t operator[](StartValue value) const {return(Values[static_cast<std::size_t>(value)]);}
	};

	// Lists every value, such as "next object ID 1000123, units 4".
	std::string Describe_Start(StartState const & state);

	// Lists each value that differs with both numbers, such as "units (here 4, Bob 5)"; empty when the same. Rules read
	// from different files are the players' own choice, which the check of their data names, so they do not count here.
	std::string Start_Differences(StartState const & here, StartState const & there, std::string const & who);

	// The only build number that Beta 37 and older compare: the packed project version plus the network
	// revision in its last part, with the platform in the top byte. "x86" gives platform 0, as every build
	// before the platform was added does. Newer builds compare Facts::Identity.
	unsigned int Network_Build(unsigned int packed_version, unsigned int revision, std::string_view architecture);

	// Names a build number for a player, such as "0.2.0, 64-bit".
	std::string Describe_Build(unsigned int build);

	// The starting states other players reported, each kept under its sender's network address, because
	// a report can arrive while a save loads and before the sender has a house.
	class StartReports
	{
		public:
			// Replaces any report the sender gave before.
			void Note(std::uint64_t sender, int frame, StartState const & state);

			// Has the sender reported on the game of this frame?
			bool Has(std::uint64_t sender, int frame) const;

			// Removes and returns the sender's report of this frame.
			std::optional<StartState> Take(std::uint64_t sender, int frame);

			void Clear(void);

		private:
			struct Report
			{
				int Frame;
				StartState State;
			};
			std::map<std::uint64_t, Report> Reports;
	};

	// What a launch file's PeerCheck key asks for.
	enum class Mode
	{
		REFUSE,
		WARN,
		OFF,
	};

	// Reads the key's text. An unknown text gives REFUSE, the safe choice.
	Mode Mode_From_Text(std::string const & text);

	// The facts each seat reported, by seat in the session's list.
	class Roster
	{
		public:
			static constexpr std::size_t SEATS = MAX_NETWORK_PLAYERS;

			void Clear(void);
			void Note(std::size_t seat, Facts const & facts);
			bool Has(std::size_t seat) const;
			Facts const & Get(std::size_t seat) const;

		private:
			std::array<std::optional<Facts>, SEATS> Reports;
	};
}
