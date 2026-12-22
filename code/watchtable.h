/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The table of players a spectator reads: its pages and columns, the text of each figure, and the size it takes on the
// screen (docs/INGAME_UI.md, "Spectator view"). Nothing here reads the game, so tests/watchtable builds it alone.

#pragma once

#include <array>
#include <span>
#include <string>
#include <vector>


// To add a page, add its value here and its entry in Pages of watchtable.cpp, in the same place.
enum class WatchPage : int
{
	NONE,
	BASIC,
	ECONOMY,
	COMBAT,
	ARMY,
	COUNT
};


// One kind of unit a player has, with the picture a document shows for it.
struct WatchArmyType
{
	std::string Icon;
	std::string Name;
	int Count = 0;
	int Value = 0;		// What all of them cost.

	bool operator==(WatchArmyType const &) const = default;
};


// What the table knows of one player.
struct WatchFigures
{
	int Cash = 0;
	int PowerUsed = 0;
	int PowerMade = 0;
	int Score = 0;
	int Actions = -1;		// Orders a minute, or -1 for a computer player, whose orders are not events.
	int Income = 0;			// Credits in the last minute.
	int Harvested = 0;
	int Spent = 0;
	int Harvesters = 0;
	int Refineries = 0;
	int Derricks = 0;
	int ValueDestroyed = 0;
	int ValueLost = 0;
	int UnitsKilled = 0;
	int UnitsLost = 0;
	int BuildingsKilled = 0;
	int BuildingsLost = 0;
	int ArmyValue = 0;
	std::vector<WatchArmyType> Army;
};


struct WatchColumn
{
	char const * Heading = nullptr;
	int Width = 0;				// In frame pixels.
	std::string (*Text)(WatchFigures const & figures) = nullptr;
};


struct WatchPageType
{
	WatchPage Page = WatchPage::NONE;
	char const * Name = nullptr;	// The value of [Options] SpectatorPage in RA2MD.INI.
	char const * Label = nullptr;
	std::span<WatchColumn const> Columns = {};
	bool Icons = false;			// Shows a picture for each kind of unit in place of columns.
};

std::span<WatchPageType const> Watch_Pages(void);
WatchPageType const & Watch_Page(WatchPage page);

enum WatchTableEnums
{
	WATCH_TABLE_PADDING = 6,
	WATCH_HEADING_HEIGHT = 18,
	WATCH_ROW_HEIGHT = 20,
	WATCH_ICON_ROW_HEIGHT = 28,
	WATCH_PLAYER_WIDTH = 180,		// The row's colour mark, flag and name.
	WATCH_ICON_STEP = 42,
	WATCH_ICONS_MOST = 10,
	WATCH_ICONS_MORE_WIDTH = 34,	// Room for "+3" after the last picture.
	WATCH_SCROLLBAR_WIDTH = 10,
	WATCH_ROWS_LEAST = 3,
	WATCH_MENU_ROW_HEIGHT = 20
};


struct WatchTableSize
{
	int Width = 0;			// All zero for a page without a table, or without players.
	int Height = 0;
	int Rows = 0;			// The rows shown at a time; the rest scroll.
	int RowHeight = 0;
	int Icons = 0;			// The pictures a row of the army page has room for.
	bool Scrolls = false;
};

// The table's size on a frame of the given size beside a panel of the given width at the frame's right, in frame pixels. It
// takes at most two fifths of the frame's height, so that a match of many players leaves the map in view.
WatchTableSize Watch_Table_Size(WatchPage page, int players, int frame_width, int frame_height, int panel_width);

// The first row to show when the list is moved by rows, held so that the last page is full.
int Watch_Scrolled(int top, int by, int players, int rows);

// "$1234", and "-$20" for a debt.
std::string Watch_Money_Text(int credits);

// "2:05", or "1:02:05" from an hour.
std::string Watch_Clock_Text(int seconds);

// The army's kinds, the most valuable first. A tie keeps the names in order, so that the pictures do not swap places.
void Watch_Sort_Army(std::vector<WatchArmyType> & army);

struct WatchRGB
{
	int Red = 0;
	int Green = 0;
	int Blue = 0;
};

// A player's colour as a row's background: darkened as far as white text on it needs, and no further.
WatchRGB Watch_Row_Color(WatchRGB color);

// The contrast of white text on the colour, from 1 to 21, as WCAG 2 counts it.
double Watch_White_Contrast(WatchRGB color);
constexpr double WATCH_LEAST_CONTRAST = 5.5;


// How much came in over the last minute of the match clock.
class WatchRateClass
{
	public:
		void Add(int second, int amount);

		// The amount a minute at that second. Before the first minute is over it is worked out from the time so far, and from
		// LEAST_SECONDS at the start.
		int Per_Minute(int second) const;

	private:
		static constexpr int SECONDS = 60;
		static constexpr int LEAST_SECONDS = 15;
		struct Bucket
		{
			int Second = -1;
			int Amount = 0;
		};
		std::array<Bucket, SECONDS> Buckets;
};
