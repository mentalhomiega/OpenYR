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

// A rate of what a person does. A computer player has none.
std::string Rate_Text(int rate)
{
	return(rate < 0 ? "-" : Number(rate));
}

constexpr WatchColumn Basic_Columns[] = {
	{"Cash", 66, [](Figures of) {return(Watch_Money_Text(of.Cash));}},
	{"Power", 80, Power_Text},
	{"Kills", 46, [](Figures of) {return(Number(of.UnitsKilled + of.BuildingsKilled));}},
	{"Losses", 52, [](Figures of) {return(Number(of.UnitsLost + of.BuildingsLost));}},
	{"Score", 60, [](Figures of) {return(Number(of.Score));}},
	{"APM", 44, [](Figures of) {return(Rate_Text(of.Actions));}},
	{"Camera", 54, [](Figures of) {return(Rate_Text(of.CameraMoves));}},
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

// A state is written out, since the bar alone does not tell one from another.
std::string State_Text(WatchStage stage, std::string running)
{
	switch (stage) {
		case WatchStage::HELD: return("Hold");
		case WatchStage::NO_CASH: return("No cash");
		case WatchStage::READY: return("Ready");
		case WatchStage::ACTIVE: return("Active");
		case WatchStage::RUNNING: break;
	}
	return(running);
}

template<WatchQueue QUEUE>
WatchPicture Queue_Picture(Figures of)
{
	WatchProduction const & item = of.Production[(std::size_t)QUEUE];
	WatchPicture picture;
	if (!item.Icon.empty()) {
		picture.Icon = item.Icon;
		picture.Percent = item.Stage == WatchStage::READY ? 100 : item.Percent;
		picture.State = State_Text(item.Stage, Number(item.Percent) + "%");
		picture.Behind = item.Behind > 0 ? "+" + Number(item.Behind) : "";
	}
	return(picture);
}

std::vector<WatchPicture> Army_Pictures(Figures of)
{
	std::vector<WatchPicture> pictures;
	for (WatchArmyType const & type : of.Army) {
		pictures.push_back({.Icon = type.Icon, .Count = Number(type.Count)});
	}
	return(pictures);
}

std::vector<WatchPicture> Power_Pictures(Figures of)
{
	std::vector<WatchPicture> pictures;
	for (WatchPower const & power : of.Powers) {
		pictures.push_back({.Icon = power.Icon, .State = State_Text(power.Stage, Watch_Clock_Text(power.Seconds)),
			.Percent = power.Stage == WatchStage::READY ? 100 : power.Percent});
	}
	return(pictures);
}

constexpr WatchColumn Production_Columns[] = {
	{.Heading = "Buildings", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::BUILDINGS>},
	{.Heading = "Defense", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::DEFENSES>},
	{.Heading = "Infantry", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::INFANTRY>},
	{.Heading = "Vehicles", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::VEHICLES>},
	{.Heading = "Ships", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::SHIPS>},
	{.Heading = "Aircraft", .Width = WATCH_QUEUE_WIDTH, .Picture = Queue_Picture<WatchQueue::AIRCRAFT>},
};

static_assert(std::size(Production_Columns) == (std::size_t)WatchQueue::COUNT, "The production page must show every queue");

constexpr WatchPageType Pages[] = {
	{.Page = WatchPage::NONE, .Name = "None", .Label = "None"},
	{.Page = WatchPage::BASIC, .Name = "Basic", .Label = "Basic", .Columns = Basic_Columns},
	{.Page = WatchPage::ECONOMY, .Name = "Economy", .Label = "Economy", .Columns = Economy_Columns},
	{.Page = WatchPage::COMBAT, .Name = "Combat", .Label = "Combat", .Columns = Combat_Columns},
	{.Page = WatchPage::ARMY, .Name = "Army", .Label = "Army", .Pictures = Army_Pictures, .PicturesHeading = "Units",
		.PictureWidth = WATCH_ICON_STEP, .Least = WATCH_ICONS_MOST, .Most = WATCH_ICONS_MOST},
	{.Page = WatchPage::PRODUCTION, .Name = "Production", .Label = "Production", .Columns = Production_Columns, .Tall = true},
	{.Page = WatchPage::POWERS, .Name = "Powers", .Label = "Support powers", .Pictures = Power_Pictures, .PicturesHeading = "Powers",
		.PictureWidth = WATCH_POWER_STEP, .Least = WATCH_POWERS_LEAST, .Most = WATCH_POWERS_MOST, .Tall = true},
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


WatchTableSize Watch_Table_Size(WatchPage page, int players, int frame_width, int frame_height, int panel_width, int longest)
{
	WatchPageType const & type = Watch_Page(page);
	WatchTableSize size;
	if (players <= 0 || (type.Columns.empty() && type.Pictures == nullptr)) {
		return(size);
	}

	int const fixed = WATCH_TABLE_PADDING * 2 + WATCH_HEADING_HEIGHT;
	size.RowHeight = type.Tall ? WATCH_TALL_ROW_HEIGHT : (type.Pictures != nullptr ? WATCH_ICON_ROW_HEIGHT : WATCH_ROW_HEIGHT);
	int const fitting = std::max((frame_height * 2 / 5 - fixed) / size.RowHeight, (int)WATCH_ROWS_LEAST);
	size.Rows = std::min(players, fitting);
	size.Scrolls = size.Rows < players;
	size.Height = fixed + size.Rows * size.RowHeight;

	int const room = frame_width - panel_width - WATCH_TABLE_PADDING * 2;
	int width = WATCH_TABLE_PADDING * 2 + WATCH_PLAYER_WIDTH + (size.Scrolls ? WATCH_SCROLLBAR_WIDTH : 0);
	if (type.Pictures != nullptr) {
		size.Icons = std::clamp((room - width - WATCH_ICONS_MORE_WIDTH) / type.PictureWidth, 1, std::clamp(longest, type.Least, type.Most));
		width += size.Icons * type.PictureWidth + WATCH_ICONS_MORE_WIDTH;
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


int Watch_Menu_Rows(int entries, int top, int frame_height)
{
	int const room = frame_height - top - WATCH_PICKER_HEIGHT - WATCH_TABLE_PADDING;
	return(std::min(entries, std::max(room / WATCH_MENU_ROW_HEIGHT, (int)WATCH_ROWS_LEAST)));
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
