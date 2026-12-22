/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "watchtable.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>


namespace
{

using Figures = WatchFigures const &;

std::string Number(int value)
{
	return(std::to_string(value));
}

// A base that uses more power than it makes is marked, so that the state does not hang on a colour.
std::string Power_Text(Figures of)
{
	return(Number(of.PowerUsed) + "/" + Number(of.PowerMade) + (of.PowerUsed > of.PowerMade ? " !" : ""));
}

constexpr WatchColumn Basic_Columns[] = {
	{"Cash", 66, [](Figures of) {return(Watch_Money_Text(of.Cash));}},
	{"Power", 80, Power_Text},
	{"Kills", 46, [](Figures of) {return(Number(of.UnitsKilled + of.BuildingsKilled));}},
	{"Losses", 52, [](Figures of) {return(Number(of.UnitsLost + of.BuildingsLost));}},
	{"Score", 60, [](Figures of) {return(Number(of.Score));}},
	{"APM", 44, [](Figures of) {return(of.Actions < 0 ? std::string("-") : Number(of.Actions));}},
};

constexpr WatchColumn Economy_Columns[] = {
	{"Income/min", 80, [](Figures of) {return(Watch_Money_Text(of.Income));}},
	{"Harvested", 76, [](Figures of) {return(Watch_Money_Text(of.Harvested));}},
	{"Spent", 70, [](Figures of) {return(Watch_Money_Text(of.Spent));}},
	{"Harvesters", 76, [](Figures of) {return(Number(of.Harvesters));}},
	{"Refineries", 72, [](Figures of) {return(Number(of.Refineries));}},
	{"Oil derricks", 80, [](Figures of) {return(Number(of.Derricks));}},
};

constexpr WatchColumn Combat_Columns[] = {
	{"Destroyed", 76, [](Figures of) {return(Watch_Money_Text(of.ValueDestroyed));}},
	{"Lost", 66, [](Figures of) {return(Watch_Money_Text(of.ValueLost));}},
	{"Units killed", 80, [](Figures of) {return(Number(of.UnitsKilled));}},
	{"Units lost", 70, [](Figures of) {return(Number(of.UnitsLost));}},
	{"Bldgs killed", 82, [](Figures of) {return(Number(of.BuildingsKilled));}},
	{"Bldgs lost", 72, [](Figures of) {return(Number(of.BuildingsLost));}},
	{"Army value", 80, [](Figures of) {return(Watch_Money_Text(of.ArmyValue));}},
};

constexpr WatchPageType Pages[] = {
	{.Page = WatchPage::NONE, .Name = "None", .Label = "None"},
	{.Page = WatchPage::BASIC, .Name = "Basic", .Label = "Basic", .Columns = Basic_Columns},
	{.Page = WatchPage::ECONOMY, .Name = "Economy", .Label = "Economy", .Columns = Economy_Columns},
	{.Page = WatchPage::COMBAT, .Name = "Combat", .Label = "Combat", .Columns = Combat_Columns},
	{.Page = WatchPage::ARMY, .Name = "Army", .Label = "Army", .Icons = true},
};

static_assert(std::size(Pages) == (std::size_t)WatchPage::COUNT, "WatchPage and the page table must list the same pages");


double Linear(int channel)
{
	double const value = std::clamp(channel, 0, 255) / 255.0;
	return(value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4)); // sim-math-ok
}

}


std::span<WatchPageType const> Watch_Pages(void)
{
	return(Pages);
}


WatchPageType const & Watch_Page(WatchPage page)
{
	return(Pages[std::clamp((int)page, 0, (int)WatchPage::COUNT - 1)]);
}


WatchTableSize Watch_Table_Size(WatchPage page, int players, int frame_width, int frame_height, int panel_width)
{
	WatchPageType const & type = Watch_Page(page);
	WatchTableSize size;
	if (players <= 0 || (type.Columns.empty() && !type.Icons)) {
		return(size);
	}

	int const fixed = WATCH_TABLE_PADDING * 2 + WATCH_HEADING_HEIGHT;
	size.RowHeight = type.Icons ? WATCH_ICON_ROW_HEIGHT : WATCH_ROW_HEIGHT;
	int const fitting = std::max((frame_height * 2 / 5 - fixed) / size.RowHeight, (int)WATCH_ROWS_LEAST);
	size.Rows = std::min(players, fitting);
	size.Scrolls = size.Rows < players;
	size.Height = fixed + size.Rows * size.RowHeight;

	int const room = frame_width - panel_width - WATCH_TABLE_PADDING * 2;
	int width = WATCH_TABLE_PADDING * 2 + WATCH_PLAYER_WIDTH + (size.Scrolls ? WATCH_SCROLLBAR_WIDTH : 0);
	if (type.Icons) {
		size.Icons = std::clamp((room - width - WATCH_ICONS_MORE_WIDTH) / WATCH_ICON_STEP, 1, (int)WATCH_ICONS_MOST);
		width += size.Icons * WATCH_ICON_STEP + WATCH_ICONS_MORE_WIDTH;
	}
	for (WatchColumn const & column : type.Columns) {
		width += column.Width;
	}
	size.Width = std::min(width, std::max(room, (int)WATCH_PLAYER_WIDTH));
	return(size);
}


int Watch_Scrolled(int top, int by, int players, int rows)
{
	return(std::clamp(top + by, 0, std::max(0, players - rows)));
}


std::string Watch_Money_Text(int credits)
{
	return(credits < 0 ? "-$" + std::to_string(-(long long)credits) : "$" + std::to_string(credits));
}


std::string Watch_Clock_Text(int seconds)
{
	seconds = std::max(seconds, 0);
	char text[32];
	if (seconds >= 3600) {
		std::snprintf(text, sizeof(text), "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
	} else {
		std::snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
	}
	return(text);
}


void Watch_Sort_Army(std::vector<WatchArmyType> & army)
{
	std::sort(army.begin(), army.end(), [](WatchArmyType const & one, WatchArmyType const & two) {
		return(one.Value != two.Value ? one.Value > two.Value : one.Name < two.Name);
	});
}


double Watch_White_Contrast(WatchRGB color)
{
	double const luminance = 0.2126 * Linear(color.Red) + 0.7152 * Linear(color.Green) + 0.0722 * Linear(color.Blue);
	return(1.05 / (luminance + 0.05));
}


WatchRGB Watch_Row_Color(WatchRGB color)
{
	WatchRGB shade = color;
	for (int percent = 100; percent > 0 && Watch_White_Contrast(shade) < WATCH_LEAST_CONTRAST; percent -= 2) {
		shade = {color.Red * percent / 100, color.Green * percent / 100, color.Blue * percent / 100};
	}
	return(shade);
}


void WatchRateClass::Add(int second, int amount)
{
	if (second < 0) {
		return;
	}
	Bucket & bucket = Buckets[second % SECONDS];
	if (bucket.Second != second) {
		bucket = {second, 0};
	}
	bucket.Amount += amount;
}


int WatchRateClass::Per_Minute(int second) const
{
	long long total = 0;
	for (Bucket const & bucket : Buckets) {
		if (bucket.Second >= 0 && bucket.Second <= second && bucket.Second > second - SECONDS) {
			total += bucket.Amount;
		}
	}
	return((int)(total * SECONDS / std::clamp(second, LEAST_SECONDS, SECONDS)));
}
