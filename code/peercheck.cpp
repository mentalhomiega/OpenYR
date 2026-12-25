/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "peercheck.h"

#include <cctype>
#include <cstdio>
#include <iterator>

namespace PeerCheck
{
	// Names the files whose identities differ, such as "rules, art".
	static std::string Differing_Data(Facts const & here, Facts const & there)
	{
		std::string text;
		auto add = [&text](char const * name) {
			text += text.empty() ? "" : ", ";
			text += name;
		};
		if (here.Rules != there.Rules) {
			add("rules");
		}
		if (here.Art != there.Art) {
			add("art");
		}
		if (here.AI != there.AI) {
			add("AI");
		}
		return(text);
	}


	// Names the switches that one player has in force and the other does not.
	static std::string Differing_Switches(Facts const & here, Facts const & there)
	{
		struct Named
		{
			unsigned int Bit;
			char const * Name;
		};
		static constexpr Named NAMED[] = {
			{SWITCH_HARNESS, "the autotest harness"},
			{SWITCH_PATH_AHEAD_ON, "OPENYR_PATH_AHEAD forcing paths ahead on"},
			{SWITCH_PATH_AHEAD_OFF, "OPENYR_PATH_AHEAD forcing paths ahead off"},
		};
		std::string text;
		for (Named const & named : NAMED) {
			if ((here.Switches & named.Bit) != (there.Switches & named.Bit)) {
				text += text.empty() ? "" : ", ";
				text += named.Name;
			}
		}
		return(text);
	}


	Verdict Judge(Facts const & here, Facts const & there, std::string const & who, std::vector<ModClass> const & installed)
	{
		Verdict verdict;

		if (!here.Identity.Same_Build(there.Identity)) {
			verdict.Differs = Level::BUILD;
			verdict.Text = Build_Difference_Text(here.Identity, there.Identity, who);
			return(verdict);
		}

		if (here.Build != there.Build) {
			verdict.Differs = Level::BUILD;
			verdict.Text = who + " runs game build " + Describe_Build(there.Build) + ". You run build " + Describe_Build(here.Build) + ".";
			return(verdict);
		}

		ModSync::Difference const difference = ModSync::Compare(here.Mods, there.Mods);
		if (!difference.Same()) {
			verdict.Differs = Level::MODS;
			verdict.Text = ModSync::Describe_Difference(difference, here.Mods, there.Mods, who, installed);
			return(verdict);
		}

		std::string const data = Differing_Data(here, there);
		if (!data.empty()) {
			verdict.Differs = Level::DATA;
			verdict.Text = who + " has different game data. These files differ: " + data + ".";
			return(verdict);
		}

		std::string const switches = Differing_Switches(here, there);
		if (!switches.empty()) {
			verdict.Differs = Level::SWITCHES;
			verdict.Text = who + " and you differ in development switches: " + switches + ". Every player must use the same ones.";
		}
		return(verdict);
	}


	static constexpr char const * START_NAMES[] = {
		"next object ID", "units", "infantry", "buildings", "aircraft", "terrain objects", "overlay cells", "ore cells due to grow or spread",
		"triggers", "teams", "game mode", "map checksum", "random generator checksum", "match options", "special flags",
		"rules files", "rules", "house countries", "house difficulties", "house credits", "house alliances", "house start positions",
	};
	static_assert(std::size(START_NAMES) == START_VALUES);


	// Checksums read as hexadecimal, every other value as a count.
	static std::string Start_Number(std::size_t index, std::uint32_t value)
	{
		bool const checksum = index >= static_cast<std::size_t>(StartValue::MAP);
		char text[16];
		std::snprintf(text, sizeof(text), checksum ? "%08X" : "%u", static_cast<unsigned>(value));
		return(text);
	}


	std::string Describe_Start(StartState const & state)
	{
		std::string text;
		for (std::size_t index = 0; index < START_VALUES; index++) {
			text += text.empty() ? "" : ", ";
			text += START_NAMES[index];
			text += " " + Start_Number(index, state.Values[index]);
		}
		return(text);
	}


	std::string Start_Differences(StartState const & here, StartState const & there, std::string const & who)
	{
		bool const same_files = here[StartValue::RULES_FILES] == there[StartValue::RULES_FILES];
		std::string text;
		for (std::size_t index = 0; index < START_VALUES; index++) {
			StartValue const value = static_cast<StartValue>(index);
			if (value == StartValue::RULES_FILES || (value == StartValue::RULES && !same_files)) {
				continue;
			}
			if (here.Values[index] != there.Values[index]) {
				text += text.empty() ? "" : ", ";
				text += START_NAMES[index];
				text += " (here " + Start_Number(index, here.Values[index]) + ", " + who + " " + Start_Number(index, there.Values[index]) + ")";
			}
		}
		return(text);
	}


	void StartReports::Note(std::uint64_t sender, int frame, StartState const & state)
	{
		Reports[sender] = Report{frame, state};
	}


	bool StartReports::Has(std::uint64_t sender, int frame) const
	{
		auto const found = Reports.find(sender);
		return(found != Reports.end() && found->second.Frame == frame);
	}


	std::optional<StartState> StartReports::Take(std::uint64_t sender, int frame)
	{
		if (!Has(sender, frame)) {
			return(std::nullopt);
		}
		StartState const state = Reports[sender].State;
		Reports.erase(sender);
		return(state);
	}


	void StartReports::Clear(void)
	{
		Reports.clear();
	}


	// Platform codes of the build number's top byte. Builds that differ in it compute different games.
	static constexpr unsigned int PLATFORM_X86 = 0;
	static constexpr unsigned int PLATFORM_X64 = 1;
	static constexpr unsigned int PLATFORM_ARM64 = 2;
	static constexpr unsigned int PLATFORM_OTHER = 0xFF;


	unsigned int Network_Build(unsigned int packed_version, unsigned int revision, std::string_view architecture)
	{
		unsigned int platform = PLATFORM_OTHER;
		if (architecture == "x86") {
			platform = PLATFORM_X86;
		} else if (architecture == "x64") {
			platform = PLATFORM_X64;
		} else if (architecture == "arm64") {
			platform = PLATFORM_ARM64;
		}
		return(((packed_version + revision) & 0x00FFFFFFu) | (platform << 24));
	}


	std::string Describe_Build(unsigned int build)
	{
		char text[64];
		std::snprintf(text, sizeof(text), "%u.%u.%u", (build >> 16) & 0xFFu, (build >> 8) & 0xFFu, build & 0xFFu);
		std::string described = text;
		unsigned int const platform = build >> 24;
		if (platform == PLATFORM_X86) {
			described += ", 32-bit or older";
		} else if (platform == PLATFORM_X64) {
			described += ", 64-bit";
		} else if (platform == PLATFORM_ARM64) {
			described += ", ARM64";
		} else {
			std::snprintf(text, sizeof(text), ", platform %u", platform);
			described += text;
		}
		return(described);
	}


	Mode Mode_From_Text(std::string const & text)
	{
		std::string lower;
		for (char ch : text) {
			lower += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
		}
		if (lower == "warn") {
			return(Mode::WARN);
		}
		if (lower == "off") {
			return(Mode::OFF);
		}
		return(Mode::REFUSE);
	}


	void Roster::Clear(void)
	{
		for (std::optional<Facts> & report : Reports) {
			report.reset();
		}
	}


	void Roster::Note(std::size_t seat, Facts const & facts)
	{
		if (seat < SEATS) {
			Reports[seat] = facts;
		}
	}


	bool Roster::Has(std::size_t seat) const
	{
		return(seat < SEATS && Reports[seat].has_value());
	}


	Facts const & Roster::Get(std::size_t seat) const
	{
		static Facts const none;
		return(Has(seat) ? *Reports[seat] : none);
	}
}
