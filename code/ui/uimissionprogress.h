/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The campaign missions the player has won, kept in MissionProgress.ini of the user folder: the file name of each won map and
// the hardest difficulty it was won on.

#pragma once

#include "ui/uiuserfile.h"

#include <map>
#include <string>
#include <string_view>


class UIMissionProgressClass
{
	public:
		/// The level of a mission that was won with no difficulty on record, as in a file from before the levels were kept.
		static constexpr int LEVEL_UNKNOWN = -1;

		/// The highest level a file may hold, so a damaged number is refused.
		static constexpr int LEVEL_MAX = 9;

		/// Whether the map was won. Maps match without regard to case.
		bool Is_Won(std::string_view map) const;

		/// The hardest difficulty the map was won on, or LEVEL_UNKNOWN when it was not won or won with none on record.
		int Level(std::string_view map) const;

		/// Records a win. A map already won keeps the harder of its level and this one. Returns whether the record changed.
		bool Note_Won(std::string_view map, int level);

		void Clear(void);
		int Count(void) const { return((int)Won.size()); }

		/// Replaces the record with the file's. Returns false, leaving the record empty, when the file holds a level that is
		/// not a number. A file with only the won maps (from before the levels were kept) gives missions with no level.
		bool Load(UIUserFileClass const & file);

		UIUserFileClass Save(void) const;

	private:
		// Lower-case map file name to its level.
		std::map<std::string, int> Won;
};


/// Whether the mission list shows its progress: the player's Mission progress setting, or a mod's [Missions] Progress= over it.
bool UI_Mission_Progress_In_Force(void);

/// Whether the player has won the campaign mission that starts with this map file.
bool UI_Mission_Is_Won(char const * map_file);

/// The hardest difficulty the mission was won on, as the index of the difficulty list (Easy first), or
/// UIMissionProgressClass::LEVEL_UNKNOWN.
int UI_Mission_Won_Level(char const * map_file);

/// Records a won campaign mission, by the file name of its map and the difficulty it was won on, and writes the record.
void UI_Mission_Won(char const * map_file, int level = UIMissionProgressClass::LEVEL_UNKNOWN);

/// Clears the record of won missions, and the file. For test scripts.
void UI_Mission_Progress_Forget(void);
