/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The maps a player starred and the maps the player played last, which the map picker offers as filters. Maps are known by
// file name, without regard to case. The lists live here; the engine side in uiscenariodlg.cpp keeps them in a file of the
// player's own folder.

#pragma once

#include <string>
#include <vector>


class UIMapFavoritesClass
{
	public:
		/// How many played maps the recent list keeps.
		static constexpr size_t RECENT_MAX = 10;

		bool Is_Favorite(std::string const & file) const;

		/// Stars the map, or takes its star away. Returns whether it is starred now.
		bool Toggle_Favorite(std::string const & file);
		void Set_Favorite(std::string const & file, bool starred);

		/// Puts the map first in the recent list; the list keeps the last RECENT_MAX different maps.
		void Note_Played(std::string const & file);

		/// The map's place in the recent list, 1 for the newest, or 0 when it is not in the list.
		int Recent_Rank(std::string const & file) const;

		/// The starred maps and the recent maps (newest first) as the file names were first given.
		std::vector<std::string> const & Favorites(void) const { return(Starred); }
		std::vector<std::string> const & Recent(void) const { return(Played); }

		/// Replaces the lists, as read from a file. A name that repeats is kept once; the recent list is cut to RECENT_MAX.
		void Assign(std::vector<std::string> const & favorites, std::vector<std::string> const & recent);

	private:
		std::vector<std::string> Starred;
		std::vector<std::string> Played;
};


/// Whether the maps' stars, the Favourites filter and the Recent list show and are kept: the player's Favourite and recent
/// maps setting, or a mod's [Lobby] MapFavorites= over it.
bool UI_Map_Favorites_In_Force(void);

/// The player's lists, read from the user folder's MapFavorites.ini on first use. A change to them is written back by
/// UI_Map_Favorites_Save.
UIMapFavoritesClass & UI_Map_Favorites(void);
void UI_Map_Favorites_Save(void);

/// Notes that a game was started on the map, for the recent list. Does nothing while the feature is off.
void UI_Map_Played(char const * file);
