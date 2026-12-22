/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the spectator's table: its pages, the text of its figures, the size it takes, the rows' colours and the rates.

#include "watchtable.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


std::string Cell(WatchPage page, char const * heading, WatchFigures const & figures)
{
	for (WatchColumn const & column : Watch_Page(page).Columns) {
		if (std::string(column.Heading) == heading) {
			return(column.Text(figures));
		}
	}
	return("no such column");
}


void Check_Pages(void)
{
	int index = 0;
	for (WatchPageType const & page : Watch_Pages()) {
		Check((int)page.Page == index++, page.Name);
	}
	Check(Watch_Page((WatchPage)99).Page == WatchPage::ARMY && Watch_Page((WatchPage)-1).Page == WatchPage::NONE, "a page out of range is held to the table");

	WatchFigures figures;
	figures.Cash = 9432;
	figures.PowerUsed = 120;
	figures.PowerMade = 200;
	figures.UnitsKilled = 7;
	figures.BuildingsKilled = 2;
	figures.UnitsLost = 3;
	figures.BuildingsLost = 1;
	figures.ValueDestroyed = 5100;
	figures.Income = 1800;
	Check(Cell(WatchPage::BASIC, "Cash", figures) == "$9432", "cash");
	Check(Cell(WatchPage::BASIC, "Power", figures) == "120/200", "power used and made");
	Check(Cell(WatchPage::BASIC, "Kills", figures) == "9" && Cell(WatchPage::BASIC, "Losses", figures) == "4", "kills and losses count units and buildings");
	Check(Cell(WatchPage::BASIC, "APM", figures) == "-", "a computer player has no orders to count");
	Check(Cell(WatchPage::ECONOMY, "Income/min", figures) == "$1800", "income");
	Check(Cell(WatchPage::COMBAT, "Destroyed", figures) == "$5100" && Cell(WatchPage::COMBAT, "Units killed", figures) == "7", "combat");
	figures.PowerUsed = 250;
	figures.Actions = 0;
	Check(Cell(WatchPage::BASIC, "Power", figures) == "250/200 !", "a shortage of power is marked with a sign");
	Check(Cell(WatchPage::BASIC, "APM", figures) == "0", "a person with no orders yet");
	Check(Watch_Money_Text(-20) == "-$20", "a debt");
	Check(Watch_Clock_Text(125) == "2:05" && Watch_Clock_Text(3725) == "1:02:05" && Watch_Clock_Text(-1) == "0:00", "the clock");
}


void Check_Size(void)
{
	struct Frame { int Width; int Height; char const * Name; };
	// 3840x2160 has an interface scale of 1.875.
	for (Frame const & frame : {Frame{1280, 720, "1280x720"}, Frame{1920, 1080, "1920x1080"}, Frame{2560, 1440, "2560x1440"}, Frame{2048, 1152, "3840x2160"}}) {
		std::printf("%s\n", frame.Name);
		for (WatchPageType const & page : Watch_Pages()) {
			for (int players : {2, 4, 8, 16}) {
				WatchTableSize const size = Watch_Table_Size(page.Page, players, frame.Width, frame.Height, 250);
				if (page.Page == WatchPage::NONE) {
					Check(size.Height == 0 && size.Width == 0, "no table");
					continue;
				}
				bool const fits = size.Width <= frame.Width - 250 && size.Height <= frame.Height * 2 / 5;
				bool const whole = size.Rows == players ? !size.Scrolls : size.Scrolls && size.Rows >= WATCH_ROWS_LEAST;
				Check(fits && whole, (std::string(page.Name) + " with " + std::to_string(players) + " players fits and scrolls only when it must").c_str());
			}
		}
	}
	Check(!Watch_Table_Size(WatchPage::BASIC, 16, 1920, 1080, 250).Scrolls, "sixteen players fit at 1920x1080");
	Check(Watch_Table_Size(WatchPage::BASIC, 16, 1280, 720, 250).Scrolls, "sixteen players scroll at 1280x720");
	Check(Watch_Table_Size(WatchPage::ARMY, 4, 1280, 720, 250).Icons == WATCH_ICONS_MOST, "the army page has all its pictures at 1280x720");
	Check(Watch_Table_Size(WatchPage::BASIC, 0, 1280, 720, 250).Height == 0, "no players, no table");
	Check(Watch_Scrolled(0, -1, 16, 12) == 0 && Watch_Scrolled(3, 5, 16, 12) == 4 && Watch_Scrolled(9, 0, 4, 4) == 0, "scrolling stops at the ends");
}


void Check_Colors(void)
{
	bool readable = true;
	for (int red = 0; red <= 255; red += 15) {
		for (int green = 0; green <= 255; green += 15) {
			for (int blue = 0; blue <= 255; blue += 15) {
				readable = readable && Watch_White_Contrast(Watch_Row_Color({red, green, blue})) >= WATCH_LEAST_CONTRAST;
			}
		}
	}
	Check(readable, "white text is readable on every player colour");
	WatchRGB const dark = Watch_Row_Color({120, 10, 10});
	Check(dark.Red == 120 && dark.Green == 10 && dark.Blue == 10, "a dark colour stays as it is");
}


void Check_Rates(void)
{
	WatchRateClass rate;
	Check(rate.Per_Minute(0) == 0, "no income at the start");
	rate.Add(5, 500);
	Check(rate.Per_Minute(5) == 2000, "the first seconds count as fifteen");
	Check(rate.Per_Minute(30) == 1000, "half a minute doubles the sum");
	rate.Add(50, 100);
	rate.Add(50, 100);
	Check(rate.Per_Minute(60) == 700, "a full minute is the sum");
	Check(rate.Per_Minute(65) == 200, "what is older than a minute no longer counts");
	Check(rate.Per_Minute(500) == 0, "nothing in the last minute");
	rate.Add(125, 40);
	Check(rate.Per_Minute(125) == 40, "a second of an earlier minute starts again");
}


void Check_Army(void)
{
	std::vector<WatchArmyType> army = {{"a", "Conscript", 10, 1000}, {"b", "Rhino Tank", 3, 2700}, {"c", "Attack Dog", 5, 1000}};
	Watch_Sort_Army(army);
	Check(army[0].Name == "Rhino Tank" && army[1].Name == "Attack Dog" && army[2].Name == "Conscript", "the most valuable kind comes first, equals by name");
}

}


int main(void)
{
	Check_Pages();
	Check_Size();
	Check_Colors();
	Check_Rates();
	Check_Army();
	std::printf(Failures == 0 ? "all passed\n" : "%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
