/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include "interfacekeys.h"
#include "playercolor.h"
#include "point.h"
#include "rgb.h"
#include "rtti.hh"
#include "stimer.h"
#include "superbarlayout.h"
#include "uicolors.h"

#include <string>
#include <vector>

class CCINIClass;

// The meaning of a force key such as SupportPowersTab: 1 for yes, 0 for no, and FORCE_NONE for any other value,
// such as auto, which leaves the choice to the player.
constexpr int FORCE_NONE = -1;
int Force_Choice(std::string const & text);


/*
 * How one kind of order line is drawn: dashed or solid, single or doubled, and whether a
 * shadow is laid below it.
 */
struct UILineStyleType
{
	bool IsDashed = false;
	bool IsThick = false;
	bool IsDropShadow = false;
	RGBClass Color;
	RGBClass DropShadowColor;
};


/*
 * The title menu buttons that [UISettings] of the UI file can change, and what a button can be
 * changed to.
 */
enum UIMenuButtonType {
	UI_BUTTON_SINGLE_PLAYER,
	UI_BUTTON_NETWORK,
	UI_BUTTON_WW_ONLINE,
	UI_BUTTON_MOVIES_AND_CREDITS,
	UI_BUTTON_CAMPAIGN,
	UI_BUTTON_SKIRMISH,
	UI_BUTTON_SNEAK_PEEKS,
	UI_BUTTON_PLAY_MOVIES,
	UI_BUTTON_VIEW_CREDITS,
	UI_BUTTON_COUNT
};

enum UIMenuActionType {
	UI_ACTION_DEFAULT,
	UI_ACTION_DISABLE,
	UI_ACTION_HIDE,
	UI_ACTION_MESSAGE,
	UI_ACTION_CREDITS,
	UI_ACTION_SNEAK_PEEK
};


/*
 * One slot of a UI file's [Colors] section, which lists the lobby's player colors. An empty name
 * or a false flag leaves that part of the slot to the default for its position.
 */
struct UILobbyColorType
{
	std::string Scheme;
	bool HasDisplay = false;
	RGBClass Display;
	std::string Tooltip;
};


/*
 * The presentation settings UI.INI carries. Every value has a default, so the file is
 * optional and may name only what it changes.
 */
class UIControlsClass
{
	public:
		bool Read_INI(CCINIClass const & ini);
		bool Read_INI_File(char const * filename, bool reset);

		UILineStyleType Movement_Line_Style(void) const;
		UILineStyleType Target_Line_Style(void) const;
		UILineStyleType Target_Laser_Style(void) const;
		UILineStyleType Navigation_Queue_Line_Style(void) const;
		Point2D Group_Number_Offset(RTTIType rtti, bool has_pips) const;

		bool IsAlwaysShowActionLines = false;

		bool IsMovementLineDashed = false;
		bool IsMovementLineDropShadow = false;
		bool IsMovementLineThick = false;
		RGBClass MovementLineColor = RGBClass(0, 170, 0);
		RGBClass MovementLineDropShadowColor = RGBClass(0, 0, 0);

		bool IsTargetLineDashed = false;
		bool IsTargetLineDropShadow = false;
		bool IsTargetLineThick = false;
		RGBClass TargetLineColor = RGBClass(173, 0, 0);
		RGBClass TargetLineDropShadowColor = RGBClass(0, 0, 0);

		bool IsTargetLaserDashed = true;
		bool IsTargetLaserDropShadow = false;
		bool IsTargetLaserThick = false;
		RGBClass TargetLaserColor = RGBClass(173, 0, 0);
		RGBClass TargetLaserDropShadowColor = RGBClass(0, 0, 0);
		int TargetLaserTime = TICKS_PER_SECOND;

		bool IsShowNavComQueueLines = true;
		bool IsNavComQueueLineDashed = false;
		bool IsNavComQueueLineDropShadow = false;
		bool IsNavComQueueLineThick = false;
		RGBClass NavComQueueLineColor = RGBClass(74, 77, 255);
		RGBClass NavComQueueLineDropShadowColor = RGBClass(0, 0, 0);

		Point2D UnitGroupNumberOffset = Point2D(-4, -36);
		Point2D InfantryGroupNumberOffset = Point2D(-4, -39);
		Point2D BuildingGroupNumberOffset = Point2D(-4, -36);
		Point2D AircraftGroupNumberOffset = Point2D(-4, -36);
		Point2D UnitWithPipGroupNumberOffset = Point2D(-4, -36);
		Point2D InfantryWithPipGroupNumberOffset = Point2D(-4, -39);
		Point2D BuildingWithPipGroupNumberOffset = Point2D(-4, -36);
		Point2D AircraftWithPipGroupNumberOffset = Point2D(-4, -36);

		// The colors of the relationship view: the local player, allies and enemies.
		RGBClass PlayerColorOwn = RGBClass(0, 114, 178);
		RGBClass PlayerColorAlly = RGBClass(86, 180, 233);
		RGBClass PlayerColorEnemy = RGBClass(213, 94, 0);

		// The color-blind safe colors that replace the eight stock lobby colors, in lobby order.
		RGBClass ColorBlindSafeColors[PLAYER_COLOR_SEATS] = {
			RGBClass(240, 228, 66), RGBClass(213, 94, 0), RGBClass(0, 114, 178), RGBClass(0, 158, 115),
			RGBClass(230, 159, 0), RGBClass(86, 180, 233), RGBClass(204, 121, 167), RGBClass(240, 240, 240)};

		// The lobby's player colors: how many the lobby lists, from 8 to 16, and what each slot sets.
		int LobbyColorCount = PLAYER_COLOR_SEATS;
		UILobbyColorType LobbyColors[PLAYER_COLOR_LISTED_MAX];
		UILobbyColorType ObserverColor;

		// The [Sidebar] keys of Phobos. The superweapon column is off until SuperWeaponSidebar says otherwise.
		bool IsSuperBar = false;
		SuperBarLayoutType SuperBarLayout;

		// The power surplus and harvester counters near the credits. A counter is on screen when the player's
		// ShowSidebarCounters option is on and the file allows it (Show, yes unless the file says no), or when the
		// file forces it (Force, no by default), whatever the option says. A counter turns yellow, then red, as its
		// fraction passes the condition: the power used over the power made for the power counter (above), and the
		// harvesters at work over all harvesters for the other (at or below).
		bool IsPowerDeltaAllowed = true;
		bool IsPowerDeltaForced = false;
		double PowerDeltaYellow = 0.75;
		double PowerDeltaRed = 1.0;
		bool IsHarvesterCounterAllowed = true;
		bool IsHarvesterCounterForced = false;
		std::string HarvesterCounterLabel;
		double HarvesterCounterYellow = 0.99;
		double HarvesterCounterRed = 0.5;

		// [Sidebar] SupportPowersTab: 1 puts superweapons and support powers on a tab of their own for every player, 0 leaves them on the
		// defence tab, and FORCE_NONE lets the player's SupportPowersTab option decide. The rules and a map can say it too, and win.
		int SupportPowersTabForce = FORCE_NONE;

		// The keys that Phobos adds to [ToolTips] and [Sidebar].
		ToolTipInterfaceKeys ToolTipKeys;
		SidebarInterfaceKeys SidebarKeys;
		LoadingInterfaceKeys LoadingKeys;

		// [Sidebar] CameoLabelPlates: 1 sets the queued unit count and the Hold and Ready labels on a dark plate for every player, 0 draws them
		// bare, and FORCE_NONE lets the player's CameoLabelPlates option decide. The rules and a map can say it too, and win.
		int CameoLabelPlatesForce = FORCE_NONE;

		// What [UISettings] says each title menu button does, UI_ACTION_DEFAULT when it says nothing.
		UIMenuActionType MenuButtonActions[UI_BUTTON_COUNT] = {};

		// The colors the dialogs' controls are drawn in, from the Ares Color.* keys of [UISettings].
		UIDialogColorsType DialogColors;

		// Whether the campaign list also offers the campaigns marked DebugOnly (Ares ShowDebugCampaigns).
		bool IsShowDebugCampaigns = false;

		// Whether the campaign list shows a campaign's summary under the difficulty (Ares ShowSummary).
		bool IsShowSummary = true;

		// The rows the campaign list shows without scrolling, or 0 to keep the screen's own height (Ares CampaignListSize).
		int CampaignListSize = 0;

		// The string table labels of the button, and of its tip, on the page with which a mission of ShowBriefing=yes starts (Phobos).
		std::string BriefingResumeLabel = "GUI:Resume";
		std::string BriefingResumeStatusLabel = "STT:BriefingButtonReturn";

		// The ButtonList names of [AdvancedCommandBar] and [MultiplayerAdvancedCommandBar], in order.
		std::vector<std::string> CommandBarButtons;
		std::vector<std::string> MultiplayerCommandBarButtons;
};
