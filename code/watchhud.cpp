/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "watchhud.h"

#include "_rect.h"
#include "globals.h"
#include "goptions.h"
#include "hud.h"
#include "options.h"
#include "watchstats.h"
#include "watchview.h"

#include <algorithm>


namespace
{

constexpr int BAR_HEIGHT = WATCH_PICKER_HEIGHT;
constexpr int VALUES_HEADING = 16;
constexpr int VALUES_ROW = 17;
constexpr int CARD_HEIGHT = 64;
constexpr int OUT_HEIGHT = 48;
constexpr int TEXT_GAP = 4;

HudWatchInput Input;
WatchTableSize Table;
WatchMenu Menu = WatchMenu::NONE;
int TopRow = 0;
int ViewRows = 0;
int TopView = 0;


int View_Entries(void)
{
	return((int)Watch_Players().size() + 1);
}


}


void Watch_Hud_Note_Press(Point2D const & point)
{
	if (Menu != WatchMenu::NONE && !Hud_Drawn_Place(Menu == WatchMenu::PAGES ? HUD_WATCH_PAGES : HUD_WATCH_VIEWS).Box.Is_Point_Within(point)) {
		Menu = WatchMenu::NONE;
	}
}


void Watch_Hud_Update(void)
{
	if (!Spectator_View_On()) {
		Input = HudWatchInput();
		Menu = WatchMenu::NONE;
		TopRow = 0;
		return;
	}

	int const players = (int)Watch_Players().size();
	int const scale = Hud_Framework_On() ? Hud_Scale_Percent() : 100;
	int longest = 0;
	if (auto const pictures = Watch_Page(Watch_Hud_Page()).Pictures) {
		for (WatchPlayer const & player : Watch_Players()) {
			longest = std::max(longest, (int)pictures(player.Figures).size());
		}
	}
	Table = Watch_Table_Size(Watch_Hud_Page(), players, VisibleRect.Width * 100 / scale, VisibleRect.Height * 100 / scale, HUD_PANEL_WIDTH, longest);
	TopRow = Watch_Scrolled(TopRow, 0, players, Table.Rows);

	int const pages = (int)Watch_Pages().size();
	int const values = (int)Watch_Selected_Values().size();
	Input.On = true;
	Input.PagesHeight = BAR_HEIGHT + (Menu == WatchMenu::PAGES ? pages * WATCH_MENU_ROW_HEIGHT + WATCH_TABLE_PADDING : 0);
	Input.TableWidth = Table.Width;
	Input.TableHeight = Table.Height;
	ViewRows = Watch_Menu_Rows(View_Entries(), Hud_Drawn_Place(HUD_WATCH_VIEWS).Box.Y * 100 / scale, VisibleRect.Height * 100 / scale);
	TopView = Watch_Scrolled(TopView, 0, View_Entries(), ViewRows);
	Input.ViewsHeight = BAR_HEIGHT + (Menu == WatchMenu::VIEWS ? ViewRows * WATCH_MENU_ROW_HEIGHT + WATCH_TABLE_PADDING : 0);
	Input.ValuesHeight = values > 0 ? VALUES_HEADING + values * VALUES_ROW : 0;
	Input.CardHeight = values > 0 ? CARD_HEIGHT : 0;
	Input.OutHeight = Is_Out_Of_Match() ? OUT_HEIGHT : 0;
	Input.TextTop = (HUD_MARGIN + BAR_HEIGHT + TEXT_GAP + (Table.Height > 0 ? Table.Height + TEXT_GAP : 0)) * scale / 100;
}


HudWatchInput const & Watch_Hud_Input(void)
{
	return(Input);
}


WatchPage Watch_Hud_Page(void)
{
	return(Watch_Page((WatchPage)Options.SpectatorPage).Page);
}


bool Watch_Hud_Set_Page(WatchPage page)
{
	if (!Spectator_View_On()) {
		return(false);
	}
	Menu = WatchMenu::NONE;
	if (Watch_Hud_Page() != page) {
		Options.SpectatorPage = (int)page;
		TopRow = 0;
		Options.Save_Settings();
	}
	return(true);
}


WatchMenu Watch_Hud_Menu(void)
{
	return(Menu);
}


void Watch_Hud_Toggle_Menu(WatchMenu menu)
{
	Menu = (Menu == menu || !Spectator_View_On()) ? WatchMenu::NONE : menu;
}


WatchTableSize const & Watch_Hud_Table(void)
{
	return(Table);
}


int Watch_Hud_Top_Row(void)
{
	return(TopRow);
}


void Watch_Hud_Scroll(int rows)
{
	TopRow = Watch_Scrolled(TopRow, rows, (int)Watch_Players().size(), Table.Rows);
}


int Watch_Hud_View_Rows(void)
{
	return(ViewRows);
}


int Watch_Hud_Top_View(void)
{
	return(TopView);
}


void Watch_Hud_Scroll_Views(int rows)
{
	TopView = Watch_Scrolled(TopView, rows, View_Entries(), ViewRows);
}
