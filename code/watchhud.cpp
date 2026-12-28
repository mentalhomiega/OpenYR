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

#include "_command.h"
#include "_rect.h"
#include "_tooltip.h"
#include "cctooltip.h"
#include "globals.h"
#include "goptions.h"
#include "hud.h"
#include "options.h"
#include "ownrdraw.h"
#include "playerdisplay.h"
#include "replay.h"
#include "stimer.h"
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

// The tooltip regions of the skip buttons, between those of the map and those of the build cameos.
constexpr unsigned SKIP_TIP_FIRST = 950;
constexpr unsigned TIMELINE_TIP = SKIP_TIP_FIRST + (unsigned)WatchSkip::COUNT;
constexpr int TIMELINE_LEAST_WIDTH = 240;
constexpr int TIMELINE_MOST_WIDTH = 1200;
constexpr int REFUSAL_SECONDS = 4;

HudWatchInput Input;
WatchTableSize Table;
WatchMenu Menu = WatchMenu::NONE;
int TopRow = 0;
int ViewRows = 0;
int TopView = 0;
bool IsTimelineHeld = false;


int View_Entries(void)
{
	return((int)Watch_Players().size() + 1);
}


// The buttons the replay has a use for, without their places.
std::vector<WatchSkipButton> Skip_Choices(void)
{
	std::vector<WatchSkipButton> buttons;
	if (Replay_Can_Go_Back()) {
		buttons.push_back({WatchSkip::BACK, "skip-back", "-1 min", Rect(0, 0, 0, 0)});
	}
	if (Replay_Can_Go_Back() || Replay_Can_Skip()) {
		buttons.push_back({WatchSkip::ONE, "skip-one", "+1 min", Rect(0, 0, 0, 0)});
		buttons.push_back({WatchSkip::FIVE, "skip-five", "+5 min", Rect(0, 0, 0, 0)});
		buttons.push_back({WatchSkip::TIME, "skip-time", Replay_Is_Skipping() ? "Cancel" : "Go to", Rect(0, 0, 0, 0)});
	}
	return(buttons);
}


// The width of the skip buttons that find room between the page picker and the clock.
int Skip_Width(int scale)
{
	Rect const pages = Hud_Drawn_Place(HUD_WATCH_PAGES).Box;
	int const room = (Hud_Drawn_Place(HUD_WATCH_CLOCK).Box.X - pages.X - pages.Width) * 100 / scale - WATCH_SKIP_BUTTON_GAP;
	int const step = WATCH_SKIP_BUTTON_WIDTH + WATCH_SKIP_BUTTON_GAP;
	int const count = std::clamp(room / step, 0, (int)Skip_Choices().size());
	return(std::max(count * step - WATCH_SKIP_BUTTON_GAP, 0));
}


// The timeline has the same distance to both sides, so that it clears the card of the selection at the bottom right.
int Timeline_Width(int scale)
{
	int const width = VisibleRect.Width * 100 / scale - 2 * (HUD_PANEL_WIDTH + HUD_MARGIN);
	return(Replay_Can_Go_Back() && width >= TIMELINE_LEAST_WIDTH ? std::min(width, TIMELINE_MOST_WIDTH) : 0);
}


// Keeps one tooltip region where its part stands. An empty box takes it away.
void Place_Tip(unsigned id, Rect const & box)
{
	ToolTip placed;
	bool const is_placed = ToolTips->Find(id, &placed);
	if (!box.Is_Valid()) {
		if (is_placed) {
			ToolTips->Remove(id);
		}
	} else if (!is_placed || placed.Region != box) {
		ToolTip tip;
		tip.ID = id;
		tip.Region = box;
		ToolTips->Replace(&tip);
	}
}


void Place_Tips(void)
{
	if (ToolTips == NULL) {
		return;
	}
	std::vector<WatchSkipButton> const buttons = Watch_Skip_Buttons();
	for (int skip = 0; skip < (int)WatchSkip::COUNT; skip++) {
		auto const button = std::find_if(buttons.begin(), buttons.end(), [skip](WatchSkipButton const & each) {return((int)each.Skip == skip);});
		Place_Tip(SKIP_TIP_FIRST + skip, button != buttons.end() ? button->Box : Rect(0, 0, 0, 0));
	}
	Place_Tip(TIMELINE_TIP, Watch_Timeline_Track());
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
		if (Input.On) {
			Input = HudWatchInput();
			IsTimelineHeld = false;
			Place_Tips();
		}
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
	Input.SkipWidth = Skip_Width(scale);
	Input.TimelineWidth = Timeline_Width(scale);
	Input.TextTop = (HUD_MARGIN + BAR_HEIGHT + TEXT_GAP + (Table.Height > 0 ? Table.Height + TEXT_GAP : 0)) * scale / 100;
	Place_Tips();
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


std::vector<WatchSkipButton> Watch_Skip_Buttons(void)
{
	std::vector<WatchSkipButton> buttons = Skip_Choices();
	int const step = WATCH_SKIP_BUTTON_WIDTH + WATCH_SKIP_BUTTON_GAP;
	int const count = std::min((Input.SkipWidth + WATCH_SKIP_BUTTON_GAP) / step, (int)buttons.size());
	buttons.erase(buttons.begin(), buttons.end() - count);
	if (buttons.empty()) {
		return(buttons);
	}

	Rect const strip = Hud_Drawn_Place(HUD_WATCH_SKIP).Box;
	for (int index = 0; index < count; index++) {
		int const left = strip.Width * index * step / Input.SkipWidth;
		int const right = strip.Width * (index * step + WATCH_SKIP_BUTTON_WIDTH) / Input.SkipWidth;
		buttons[index].Box = Rect(strip.X + left, strip.Y, right - left, strip.Height);
	}
	return(buttons);
}


// Says why a replay cannot go where the watcher sent it. Nothing for an empty text.
static void Tell_Refusal(std::string const & refusal)
{
	if (!refusal.empty()) {
		Post_Player_Message(refusal.c_str(), TICKS_PER_SECOND * REFUSAL_SECONDS);
	}
}


void Watch_Hud_Press_Skip(WatchSkip skip)
{
	if (!Replay_Can_Skip() && !Replay_Can_Go_Back()) {
		return;
	}
	if (skip == WatchSkip::TIME) {
		if (Replay_Is_Skipping()) {
			Replay_Cancel_Skip();
		} else {
			SpecialDialog = SDLG_REPLAY_TIME;
		}
		return;
	}
	Tell_Refusal(Replay_Skip_Ahead(skip == WatchSkip::BACK ? -60 : skip == WatchSkip::ONE ? 60 : 300));
}


Rect Watch_Timeline_Track(void)
{
	if (Input.TimelineWidth <= WATCH_TIMELINE_SIDE * 2) {
		return(Rect(0, 0, 0, 0));
	}
	Rect const bar = Hud_Drawn_Place(HUD_WATCH_TIMELINE).Box;
	int const side = bar.Width * WATCH_TIMELINE_SIDE / Input.TimelineWidth;
	return(Rect(bar.X + side, bar.Y, bar.Width - side * 2, bar.Height));
}


static int Time_At_Mouse(Rect const & track)
{
	int const across = std::clamp(Get_Mouse_X() - track.X, 0, track.Width);
	return((int)((long long)Replay_End_Seconds() * across / track.Width));
}


void Watch_Timeline_Grab(void)
{
	IsTimelineHeld = Watch_Timeline_Track().Is_Valid();
}


void Watch_Timeline_Drop(void)
{
	int const seconds = Watch_Timeline_Held();
	IsTimelineHeld = false;
	if (seconds >= 0) {
		Tell_Refusal(Replay_Skip_To(seconds));
	}
}


int Watch_Timeline_Held(void)
{
	Rect const track = Watch_Timeline_Track();
	return(IsTimelineHeld && track.Is_Valid() ? Time_At_Mouse(track) : -1);
}


int Watch_Timeline_Pointed(void)
{
	Rect const track = Watch_Timeline_Track();
	return(track.Is_Valid() && track.Is_Point_Within(Point2D(Get_Mouse_X(), Get_Mouse_Y())) ? Time_At_Mouse(track) : -1);
}


bool Is_Watch_Hud_Tip(unsigned id)
{
	return(id >= SKIP_TIP_FIRST && id <= TIMELINE_TIP);
}


char const * Watch_Hud_Tip(unsigned id)
{
	if (!Is_Watch_Hud_Tip(id)) {
		return(NULL);
	}
	if (id == TIMELINE_TIP) {
		return(IsTimelineHeld ? "" : "Click or drag to go to another moment of the match.");
	}

	char const * command = NULL;
	static std::string _text;
	switch ((WatchSkip)(id - SKIP_TIP_FIRST)) {
		case WatchSkip::BACK:
			command = "ReplayBackOne";
			_text = "Goes back 1 minute of the match. Press again to go back 1 more.";
			break;

		case WatchSkip::ONE:
			command = "ReplaySkipOne";
			_text = "Skips 1 minute of the match. Press again to add 1 more.";
			break;

		case WatchSkip::FIVE:
			command = "ReplaySkipFive";
			_text = "Skips 5 minutes of the match. Press again to add 5 more.";
			break;

		default:
			if (Replay_Is_Skipping()) {
				_text = "Stops here and goes on as before the skip.";
				return(_text.c_str());
			}
			command = "ReplayGoTo";
			_text = "Goes to a time of the match that you type.";
			break;
	}
	for (HotkeyEntry const & entry : HotkeyBindings) {
		if (entry.Command == command && entry.Key != 0) {
			_text += "\nKey: " + Build_Hotkey_String((KeyNumType)entry.Key);
			break;
		}
	}
	return(_text.c_str());
}
