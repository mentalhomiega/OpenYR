/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include <span>
#include <string>


/*
 * The Phobos numbers of trigger actions, trigger events and team script lines, which lie far beyond the engine's own
 * enumerations. An action, event or line of a map keeps such a number as it is, and phobosaction.cpp, phobosevent.cpp
 * and phobosscript.cpp hold what each one does. The names follow the Phobos documentation. tests/mapnumbers compares
 * these tables with the list of documented numbers, and mapinfo prints them.
 */
namespace MapNumbers
{
	enum SupportType {
		RUNS,			// Does what the documentation says.
		PARTLY,			// Does a part of it; the manual says which.
		MISSING,		// Is read and reported, and does nothing.
	};

	struct RangeType {
		int First;
		int Last;
		SupportType Support;
		char const * Name;
	};

	inline constexpr RangeType PhobosActions[] = {
		{500, 500, RUNS, "Save Game"},
		{501, 501, RUNS, "Edit Variable"},
		{502, 502, RUNS, "Generate Random Number"},
		{503, 503, RUNS, "Print Variable Value"},
		{504, 504, RUNS, "Binary Operation"},
		{505, 505, RUNS, "Fire Super Weapon at Location"},
		{506, 506, RUNS, "Fire Super Weapon at Waypoint"},
		{510, 510, RUNS, "Toggle MCV Redeploy"},
		{511, 511, RUNS, "Undeploy Building to Waypoint"},
		{512, 512, RUNS, "Set Follower for Associated Unit"},
		{513, 513, RUNS, "Set Mission Timer Properties"},
		{600, 600, RUNS, "Configure Drop Crate"},
		{606, 606, RUNS, "Edit Hate-Value"},
		{607, 607, RUNS, "Clear Hate-Value"},
		{608, 608, RUNS, "Set Force Enemy"},
		{609, 609, RUNS, "Set Radar Mode"},
		{610, 610, RUNS, "Set House's TeamDelays Value"},
		{611, 611, RUNS, "Set Next Scenario"},
		{800, 800, MISSING, "Create Banner with Local Variable"},
		{801, 801, MISSING, "Create Banner with Global Variable"},
		{802, 802, MISSING, "Delete Banner"},
	};

	inline constexpr RangeType PhobosEvents[] = {
		{500, 505, RUNS, "Local Variable Compared with Number"},
		{506, 511, RUNS, "Global Variable Compared with Number"},
		{512, 517, RUNS, "Local Variable Compared with Local Variable"},
		{518, 523, RUNS, "Global Variable Compared with Local Variable"},
		{524, 529, RUNS, "Local Variable Compared with Global Variable"},
		{530, 535, RUNS, "Global Variable Compared with Global Variable"},
		{600, 600, RUNS, "Shield of the Attached Object Is Broken"},
		{601, 601, RUNS, "House Owns Techno Type"},
		{602, 602, RUNS, "House Doesn't Own Techno Type"},
		{604, 604, RUNS, "Techno Type Enters Cell"},
		{605, 605, RUNS, "Techno Type of List Enters Cell"},
		{606, 606, RUNS, "AttachEffect Is Attached"},
	};

	inline constexpr RangeType PhobosScriptLines[] = {
		{10000, 10017, RUNS, "Attack"},
		{10050, 10061, RUNS, "Move Team to Techno Location"},
		{10100, 10100, RUNS, "Timed Area Guard"},
		{10101, 10101, RUNS, "Wait Until Ammo Is Full"},
		{10102, 10102, RUNS, "Regroup Around the Team Leader"},
		{10103, 10103, RUNS, "Load Onto Transports"},
		{10104, 10104, RUNS, "Chronoshift to Enemy Base"},
		{12000, 12000, RUNS, "Wait if No Target Found"},
		{12001, 12001, RUNS, "Modify Target Distance"},
		{12002, 12002, RUNS, "Set Move Action End Mode"},
		{14000, 14000, RUNS, "Team's Trigger Weight Reward"},
		{14001, 14001, RUNS, "Increase AI Trigger Current Weight"},
		{14002, 14002, RUNS, "Decrease AI Trigger Current Weight"},
		{14003, 14003, RUNS, "Unregister Team Success"},
		{14004, 14004, RUNS, "Force Global OnlyTargetHouseEnemy"},
		{16000, 16000, RUNS, "Timed Jump to the Same Line"},
		{16001, 16001, RUNS, "Timed Jump to the Next Line"},
		{16002, 16002, RUNS, "Stop the Timed Jumps"},
		{16003, 16003, RUNS, "Randomly Skip Next Action"},
		{16004, 16004, RUNS, "Pick a Random Script"},
		{16005, 16005, RUNS, "Jump Back to Previous Script"},
		{18000, 18011, RUNS, "Edit Local Variable by Number"},
		{18012, 18023, RUNS, "Edit Global Variable by Number"},
		{18024, 18035, RUNS, "Edit Local Variable by Local Variable"},
		{18036, 18047, RUNS, "Edit Global Variable by Local Variable"},
		{18048, 18059, RUNS, "Edit Local Variable by Global Variable"},
		{18060, 18071, RUNS, "Edit Global Variable by Global Variable"},
	};

	// The entry that holds a number, or null for a number that Phobos does not document.
	constexpr RangeType const * Find(std::span<RangeType const> ranges, int number)
	{
		for (RangeType const & range : ranges) {
			if (number >= range.First && number <= range.Last) {
				return(&range);
			}
		}
		return(nullptr);
	}

	// Does the engine act on this Phobos number, wholly or in part?
	constexpr bool Is_Run(std::span<RangeType const> ranges, int number)
	{
		RangeType const * range = Find(ranges, number);
		return(range != nullptr && range->Support != MISSING);
	}

	// The number for a message, with its Phobos name when it has one, such as "800 (Create Banner with Local Variable)".
	inline std::string Describe(std::span<RangeType const> ranges, int number)
	{
		RangeType const * range = Find(ranges, number);
		return(range != nullptr ? std::to_string(number) + " (" + range->Name + ")" : std::to_string(number));
	}
}
