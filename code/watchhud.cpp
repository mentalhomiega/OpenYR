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

#include "_keyboar.h"
#include "_rect.h"
#include "conquer.h"
#include "globals.h"
#include "goptions.h"
#include "hud.h"
#include "keyboard.h"
#include "options.h"
#include "watchstats.h"
#include "watchview.h"

#include <algorithm>


namespace
{

constexpr int BAR_HEIGHT = 26;			// As the elements of hudelements.cpp have it.
constexpr int VALUES_HEADING = 16;
constexpr int VALUES_ROW = 17;
constexpr int CARD_HEIGHT = 64;
constexpr int TEXT_GAP = 4;

HudWatchInput Input;
WatchTableSize Table;
WatchMenu Menu = WatchMenu::NONE;
int TopRow = 0;


// A menu closes at a press outside it. A press on it reaches its document, which closes it when an entry is chosen.
void Close_Left_Menu(void)
{
	if (Menu == WatchMenu::NONE || !Keyboard->Down(KN_LMOUSE)) {
		return;
	}
	HudLayoutClass layout(Hud_Current_Input(Hud_Framework_On()));
	Rect const box = layout.Box(Menu == WatchMenu::PAGES ? HUD_WATCH_PAGES : HUD_WATCH_VIEWS);
	if (!box.Is_Point_Within(Point2D(Get_Mouse_X(), Get_Mouse_Y()))) {
		Menu = WatchMenu::NONE;
	}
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
	Close_Left_Menu();

	int const players = (int)Watch_Players().size();
	int const scale = Hud_Framework_On() ? Hud_Scale_Percent() : 100;
	Table = Watch_Table_Size(Watch_Hud_Page(), players, VisibleRect.Width * 100 / scale, VisibleRect.Height * 100 / scale, HUD_PANEL_WIDTH);
	TopRow = Watch_Scrolled(TopRow, 0, players, Table.Rows);

	int const pages = (int)Watch_Pages().size();
	int const values = (int)Watch_Selected_Values().size();
	Input.On = true;
	Input.PagesHeight = BAR_HEIGHT + (Menu == WatchMenu::PAGES ? pages * WATCH_MENU_ROW_HEIGHT + WATCH_TABLE_PADDING : 0);
	Input.TableWidth = Table.Width;
	Input.TableHeight = Table.Height;
	Input.ViewsHeight = BAR_HEIGHT + (Menu == WatchMenu::VIEWS ? (players + 1) * WATCH_MENU_ROW_HEIGHT + WATCH_TABLE_PADDING : 0);
	Input.ValuesHeight = values > 0 ? VALUES_HEADING + values * VALUES_ROW : 0;
	Input.CardHeight = values > 0 ? CARD_HEIGHT : 0;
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
