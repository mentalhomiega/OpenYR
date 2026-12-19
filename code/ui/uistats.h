/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The player's own match statistics for the Statistics page, kept in Statistics.ini of the user folder and never sent anywhere.
// Each mod has figures of its own, so a mod's matches do not mix with the base game's.

#pragma once

#include "ui/uiuserfile.h"

#include <string>
#include <string_view>
#include <vector>


enum UIStatsKind
{
	UI_STATS_SKIRMISH,
	UI_STATS_NETWORK,
	UI_STATS_CAMPAIGN,
	UI_STATS_KIND_COUNT
};

enum UIStatsResult
{
	UI_STATS_WON,
	UI_STATS_LOST,
	UI_STATS_LEFT,
};


/// One finished match, as the statistics keep it.
struct UIStatsMatchType
{
	UIStatsKind Kind = UI_STATS_SKIRMISH;
	UIStatsResult Result = UI_STATS_LEFT;
	std::string Country;
	std::string Map;

	/// The day the match ended, as YYYY-MM-DD.
	std::string Date;
	long long Seconds = 0;

	/// The round's score, or a negative number for a match that has none (a campaign mission).
	long long Score = -1;
	long long UnitsDestroyed = 0;
	long long BuildingsDestroyed = 0;
	long long UnitsLost = 0;
	long long BuildingsLost = 0;
};


struct UIStatsKindTotals
{
	long long Won = 0;
	long long Lost = 0;
	long long Left = 0;
	long long Seconds = 0;

	long long Played(void) const { return(Won + Lost + Left); }
};


struct UIStatsCountryType
{
	std::string Name;
	long long Played = 0;
	long long Won = 0;
};


/// The figures of one game or mod.
struct UIStatsScopeType
{
	/// The mods in force by their folder names, lower case and comma separated; empty for the base game.
	std::string Key;

	/// What the page calls it.
	std::string Name;

	UIStatsKindTotals Kinds[UI_STATS_KIND_COUNT];
	std::vector<UIStatsCountryType> Countries;
	long long UnitsDestroyed = 0;
	long long BuildingsDestroyed = 0;
	long long UnitsLost = 0;
	long long BuildingsLost = 0;

	bool HasBest = false;
	UIStatsMatchType Best;

	/// The latest matches, newest first, at most UIStatsClass::RECENT_MAX.
	std::vector<UIStatsMatchType> Recent;

	long long Played(void) const;
	long long Won(void) const;

	/// The country with the most games, the one with more wins among equals, or null when no match named a country.
	UIStatsCountryType const * Favourite(void) const;
};


class UIStatsClass
{
	public:
		static constexpr std::size_t RECENT_MAX = 10;

		/// Adds a match to the figures of the scope with this key, which is made when it is new. The name replaces the scope's
		/// name, so a renamed mod shows its current one.
		void Record(std::string_view key, std::string_view name, UIStatsMatchType const & match);

		/// The figures of the scope, or null when nothing was recorded for it.
		UIStatsScopeType const * Scope(std::string_view key) const;

		/// Forgets the figures of one scope; the others stay.
		void Reset(std::string_view key);

		bool Is_Empty(void) const { return(Scopes.empty()); }

		/// Replaces the figures with the file's. Returns false, leaving them empty, when the file holds a value it cannot read.
		bool Load(UIUserFileClass const & file);

		UIUserFileClass Save(void) const;

	private:
		std::vector<UIStatsScopeType> Scopes;
};


/// What a match was, when it ended, for deciding whether it counts.
struct UIStatsContextType
{
	bool Spectator = false;
	bool Replay = false;
	bool Autotest = false;
	bool MenuBackground = false;
	bool Desynced = false;
};

/// The seconds a match must have run before leaving it counts.
inline constexpr long long UI_STATS_LEFT_MINIMUM = 120;

/// Why a match that ended with this result and had run this long is not added to the figures, in words for the log, or null when
/// it is added. UI_Stats_Counts says the same as a yes or no.
char const * UI_Stats_Refusal(UIStatsContextType const & context, UIStatsResult result, long long seconds);

/// Whether a match that ended with this result and had run this long is added to the figures. A finished match counts; one left
/// counts from UI_STATS_LEFT_MINIMUM seconds. A spectator's match, a replay, an autotest run, the menu's background battle and a
/// match a desync ended never count.
bool UI_Stats_Counts(UIStatsContextType const & context, UIStatsResult result, long long seconds);

/// The text as a name the file can keep: the separator and control characters become spaces, and the ends are trimmed.
std::string UI_Stats_Clean_Text(std::string_view text);


/// The statistics of this PC, read from Statistics.ini of the user folder on first use. A file that cannot be read is moved to
/// another name first, and UI_Stats_Load_Notice says so.
UIStatsClass & UI_Stats(void);

/// A sentence naming where an unreadable Statistics.ini went, for the page; empty when the file was read or was not there.
std::string const & UI_Stats_Load_Notice(void);

/// The key and the page's name for the figures of the game in force: the active mods, or the base game when there are none.
std::string UI_Stats_Scope_Key(void);
std::string UI_Stats_Scope_Name(void);

/// Writes the statistics to Statistics.ini.
bool UI_Stats_Save(void);

/// Forgets the figures of the game in force and writes the file.
void UI_Stats_Reset(void);

/// Notes that a match has begun, so a desync of an earlier one is not held against it.
void UI_Stats_Match_Started(void);

/// Notes that the running match went out of sync; it does not count when it ends.
void UI_Stats_Match_Desynced(void);

/// Adds the match that has just ended to the figures when it counts (UI_Stats_Counts). Reads the finished match from the game; the
/// writing of the file takes well under a frame.
void UI_Stats_Match_Ended(UIStatsResult result);

/// Adds a match as given, for test scripts. Does nothing outside an autotest.
void UI_Stats_Add_For_Test(UIStatsMatchType const & match);
