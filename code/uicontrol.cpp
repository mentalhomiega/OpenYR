/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "uicontrol.h"

#include "ccfile.h"
#include "ccini.h"
#include "netglobal.h"
#include "playerdisplay.h"
#include "strutil.h"

#include <algorithm>
#include <cstdio>


namespace {

char const * const INGAME = "Ingame";
char const * const PIPS = "Pips";
char const * const RELATIONSHIP = "Relationship";
char const * const COLORBLIND_SAFE = "ColorBlindSafe";
char const * const SIDEBAR = "Sidebar";
char const * const TOOLTIPS = "ToolTips";

// Empty names between commas are skipped.
std::vector<std::string> Split_Button_List(std::string const & value)
{
	return(Split_List(value, ',', std::string_view(), true));
}

}


int Force_Choice(std::string const & text)
{
	std::string const word = Trimmed(text, TRIM_SPACE_TAB);
	if (word.empty()) {
		return(FORCE_NONE);
	}
	if (Starts_With_No_Case(word, "y") || Starts_With_No_Case(word, "t") || word[0] == '1') {
		return(1);
	}
	if (Starts_With_No_Case(word, "n") || Starts_With_No_Case(word, "f") || word[0] == '0') {
		return(0);
	}
	return(FORCE_NONE);
}


/// <summary>
/// Reads every value the file names and keeps the current value of any it leaves out.
/// </summary>
bool UIControlsClass::Read_INI(CCINIClass const & ini)
{
	IsAlwaysShowActionLines = ini.Get_Bool(INGAME, "AlwaysShowActionLines", IsAlwaysShowActionLines);

	IsMovementLineDashed = ini.Get_Bool(INGAME, "MovementLineDashed", IsMovementLineDashed);
	IsMovementLineDropShadow = ini.Get_Bool(INGAME, "MovementLineDropShadow", IsMovementLineDropShadow);
	IsMovementLineThick = ini.Get_Bool(INGAME, "MovementLineThick", IsMovementLineThick);
	MovementLineColor = ini.Get_RGBClass(INGAME, "MovementLineColor", MovementLineColor);
	MovementLineDropShadowColor = ini.Get_RGBClass(INGAME, "MovementLineDropShadowColor", MovementLineDropShadowColor);

	IsTargetLineDashed = ini.Get_Bool(INGAME, "TargetLineDashed", IsTargetLineDashed);
	IsTargetLineDropShadow = ini.Get_Bool(INGAME, "TargetLineDropShadow", IsTargetLineDropShadow);
	IsTargetLineThick = ini.Get_Bool(INGAME, "TargetLineThick", IsTargetLineThick);
	TargetLineColor = ini.Get_RGBClass(INGAME, "TargetLineColor", TargetLineColor);
	TargetLineDropShadowColor = ini.Get_RGBClass(INGAME, "TargetLineDropShadowColor", TargetLineDropShadowColor);

	IsTargetLaserDashed = ini.Get_Bool(INGAME, "TargetLaserDashed", IsTargetLaserDashed);
	IsTargetLaserDropShadow = ini.Get_Bool(INGAME, "TargetLaserDropShadow", IsTargetLaserDropShadow);
	IsTargetLaserThick = ini.Get_Bool(INGAME, "TargetLaserThick", IsTargetLaserThick);
	TargetLaserColor = ini.Get_RGBClass(INGAME, "TargetLaserColor", TargetLaserColor);
	TargetLaserDropShadowColor = ini.Get_RGBClass(INGAME, "TargetLaserDropShadowColor", TargetLaserDropShadowColor);
	TargetLaserTime = ini.Get_Int(INGAME, "TargetLaserTime", TargetLaserTime);

	IsShowNavComQueueLines = ini.Get_Bool(INGAME, "ShowNavComQueueLines", IsShowNavComQueueLines);
	IsNavComQueueLineDashed = ini.Get_Bool(INGAME, "NavComQueueLineDashed", IsNavComQueueLineDashed);
	IsNavComQueueLineDropShadow = ini.Get_Bool(INGAME, "NavComQueueLineDropShadow", IsNavComQueueLineDropShadow);
	IsNavComQueueLineThick = ini.Get_Bool(INGAME, "NavComQueueLineThick", IsNavComQueueLineThick);
	NavComQueueLineColor = ini.Get_RGBClass(INGAME, "NavComQueueLineColor", NavComQueueLineColor);
	NavComQueueLineDropShadowColor = ini.Get_RGBClass(INGAME, "NavComQueueLineDropShadowColor", NavComQueueLineDropShadowColor);

	UnitGroupNumberOffset = ini.Get_Point(PIPS, "UnitGroupNumberOffset", UnitGroupNumberOffset);
	InfantryGroupNumberOffset = ini.Get_Point(PIPS, "InfantryGroupNumberOffset", InfantryGroupNumberOffset);
	BuildingGroupNumberOffset = ini.Get_Point(PIPS, "BuildingGroupNumberOffset", BuildingGroupNumberOffset);
	AircraftGroupNumberOffset = ini.Get_Point(PIPS, "AircraftGroupNumberOffset", AircraftGroupNumberOffset);
	UnitWithPipGroupNumberOffset = ini.Get_Point(PIPS, "UnitWithPipGroupNumberOffset", UnitWithPipGroupNumberOffset);
	InfantryWithPipGroupNumberOffset = ini.Get_Point(PIPS, "InfantryWithPipGroupNumberOffset", InfantryWithPipGroupNumberOffset);
	BuildingWithPipGroupNumberOffset = ini.Get_Point(PIPS, "BuildingWithPipGroupNumberOffset", BuildingWithPipGroupNumberOffset);
	AircraftWithPipGroupNumberOffset = ini.Get_Point(PIPS, "AircraftWithPipGroupNumberOffset", AircraftWithPipGroupNumberOffset);

	PlayerColorOwn = ini.Get_RGBClass(RELATIONSHIP, "OwnColor", PlayerColorOwn);
	PlayerColorAlly = ini.Get_RGBClass(RELATIONSHIP, "AllyColor", PlayerColorAlly);
	PlayerColorEnemy = ini.Get_RGBClass(RELATIONSHIP, "EnemyColor", PlayerColorEnemy);

	IsSuperBar = ini.Get_Bool(SIDEBAR, "SuperWeaponSidebar", IsSuperBar);
	SuperBarLayout.Pyramid = ini.Get_Bool(SIDEBAR, "SuperWeaponSidebar.Pyramid", SuperBarLayout.Pyramid);
	SuperBarLayout.Interval = ini.Get_Int(SIDEBAR, "SuperWeaponSidebar.Interval", SuperBarLayout.Interval);
	SuperBarLayout.LeftOffset = ini.Get_Int(SIDEBAR, "SuperWeaponSidebar.LeftOffset", SuperBarLayout.LeftOffset);
	SuperBarLayout.CameoHeight = ini.Get_Int(SIDEBAR, "SuperWeaponSidebar.CameoHeight", SuperBarLayout.CameoHeight);
	SuperBarLayout.Max = ini.Get_Int(SIDEBAR, "SuperWeaponSidebar.Max", SuperBarLayout.Max);
	SuperBarLayout.MaxColumns = ini.Get_Int(SIDEBAR, "SuperWeaponSidebar.MaxColumns", SuperBarLayout.MaxColumns);

	KeyTable::Read(ToolTipKeys, ini, TOOLTIPS);
	KeyTable::Read(SidebarKeys, ini, SIDEBAR);
	KeyTable::Read(LoadingKeys, ini, "LoadingScreen");
	IsPowerDeltaAllowed = ini.Get_Bool(SIDEBAR, "PowerDelta.Show", IsPowerDeltaAllowed);
	IsPowerDeltaForced = ini.Get_Bool(SIDEBAR, "PowerDelta.Force", IsPowerDeltaForced);
	PowerDeltaYellow = ini.Get_Double(SIDEBAR, "PowerDelta.ConditionYellow", PowerDeltaYellow);
	PowerDeltaRed = ini.Get_Double(SIDEBAR, "PowerDelta.ConditionRed", PowerDeltaRed);
	IsHarvesterCounterAllowed = ini.Get_Bool(SIDEBAR, "HarvesterCounter.Show", IsHarvesterCounterAllowed);
	IsHarvesterCounterForced = ini.Get_Bool(SIDEBAR, "HarvesterCounter.Force", IsHarvesterCounterForced);
	HarvesterCounterLabel = ini.Get_String(SIDEBAR, "HarvesterCounter.Label", HarvesterCounterLabel.c_str());
	HarvesterCounterYellow = ini.Get_Double(SIDEBAR, "HarvesterCounter.ConditionYellow", HarvesterCounterYellow);
	HarvesterCounterRed = ini.Get_Double(SIDEBAR, "HarvesterCounter.ConditionRed", HarvesterCounterRed);

	if (ini.Is_Present(SIDEBAR, "SupportPowersTab")) {
		SupportPowersTabForce = Force_Choice(ini.Get_String(SIDEBAR, "SupportPowersTab", ""));
	}
	if (ini.Is_Present(SIDEBAR, "CameoLabelPlates")) {
		CameoLabelPlatesForce = Force_Choice(ini.Get_String(SIDEBAR, "CameoLabelPlates", ""));
	}

	// The stock lobby colors in lobby order: gold, red, blue, green, orange, sky blue, purple and pink.
	static char const * const STOCK_KEYS[PLAYER_COLOR_SEATS] = {"Gold", "Red", "Blue", "Green", "Orange", "SkyBlue", "Purple", "Pink"};
	for (int seat = 0; seat < PLAYER_COLOR_SEATS; seat++) {
		ColorBlindSafeColors[seat] = ini.Get_RGBClass(COLORBLIND_SAFE, STOCK_KEYS[seat], ColorBlindSafeColors[seat]);
	}

	// The lobby's player colors. Count is held between 8 and 16, and a slot keeps what an earlier
	// file set for the parts this file leaves out.
	LobbyColorCount = std::clamp(ini.Get_Int("Colors", "Count", LobbyColorCount), (int)PLAYER_COLOR_SEATS, (int)PLAYER_COLOR_LISTED_MAX);
	NetGlobal::Set_Color_Limit(LobbyColorCount);
	auto read_slot = [&ini](UILobbyColorType & slot, char const * prefix) {
		char key[48];
		std::snprintf(key, sizeof(key), "%s.ColorScheme", prefix);
		slot.Scheme = ini.Get_String("Colors", key, slot.Scheme.c_str());
		std::snprintf(key, sizeof(key), "%s.DisplayColor", prefix);
		if (ini.Is_Present("Colors", key)) {
			slot.Display = ini.Get_RGBClass("Colors", key, slot.Display);
			slot.HasDisplay = true;
		}
		std::snprintf(key, sizeof(key), "%s.Tooltip", prefix);
		slot.Tooltip = ini.Get_String("Colors", key, slot.Tooltip.c_str());
	};
	for (int slot = 0; slot < PLAYER_COLOR_LISTED_MAX; slot++) {
		char prefix[16];
		std::snprintf(prefix, sizeof(prefix), "Slot%d", slot + 1);
		read_slot(LobbyColors[slot], prefix);
	}
	read_slot(ObserverColor, "Observer");

	// The title menu buttons, in UIMenuButtonType order.
	static char const * const BUTTON_KEYS[UI_BUTTON_COUNT] = {
		"SinglePlayerButton", "NetworkButton", "WWOnlineButton", "MoviesAndCreditsButton", "CampaignButton",
		"SkirmishButton", "SneakPeeksButton", "PlayMoviesButton", "ViewCreditsButton"};
	static char const * const ACTION_NAMES[] = {"default", "disable", "hide", "message", "credits", "sneakpeek"};
	for (int button = 0; button < UI_BUTTON_COUNT; button++) {
		std::string const action = ini.Get_String("UISettings", BUTTON_KEYS[button]);
		for (int kind = 0; kind < (int)(sizeof(ACTION_NAMES) / sizeof(ACTION_NAMES[0])); kind++) {
			if (_stricmp(action.c_str(), ACTION_NAMES[kind]) == 0) {
				MenuButtonActions[button] = (UIMenuActionType)kind;
			}
		}
	}

	DialogColors.Read(ini);
	IsShowDebugCampaigns = ini.Get_Bool("UISettings", "ShowDebugCampaigns", IsShowDebugCampaigns);
	IsShowSummary = ini.Get_Bool("UISettings", "ShowSummary", IsShowSummary);
	CampaignListSize = ini.Get_Int("UISettings", "CampaignListSize", CampaignListSize);
	BriefingResumeLabel = ini.Get_String("UISettings", "ShowBriefingResumeButtonLabel", BriefingResumeLabel.c_str());
	BriefingResumeStatusLabel = ini.Get_String("UISettings", "ShowBriefingResumeButtonStatusLabel", BriefingResumeStatusLabel.c_str());

	// A missing section keeps its list; an empty one clears it.
	if (ini.Is_Present("AdvancedCommandBar")) {
		CommandBarButtons = Split_Button_List(ini.Get_String("AdvancedCommandBar", "ButtonList"));
	}
	if (ini.Is_Present("MultiplayerAdvancedCommandBar")) {
		MultiplayerCommandBarButtons = Split_Button_List(ini.Get_String("MultiplayerAdvancedCommandBar", "ButtonList"));
	}

	return(true);
}


/// <summary>
/// Reads the named file through the game's file layer. A missing or unreadable file leaves
/// the current values alone, which after a reset are the defaults.
/// </summary>
/// <param name="reset">Return every value to its default before reading.</param>
/// <returns>bool; Was the file read?</returns>
bool UIControlsClass::Read_INI_File(char const * filename, bool reset)
{
	if (reset) {
		*this = UIControlsClass();
		NetGlobal::Set_Color_Limit(LobbyColorCount);
		Player_View_Changed();
	}

	CCFileClass file(filename);
	if (!file.Is_Available()) {
		return(false);
	}

	CCINIClass ini;
	if (!ini.Load(file, false)) {
		return(false);
	}
	bool const read = Read_INI(ini);
	Player_View_Changed();
	return(read);
}


UILineStyleType UIControlsClass::Movement_Line_Style(void) const
{
	return(UILineStyleType{IsMovementLineDashed, IsMovementLineThick, IsMovementLineDropShadow, MovementLineColor, MovementLineDropShadowColor});
}


UILineStyleType UIControlsClass::Target_Line_Style(void) const
{
	return(UILineStyleType{IsTargetLineDashed, IsTargetLineThick, IsTargetLineDropShadow, TargetLineColor, TargetLineDropShadowColor});
}


UILineStyleType UIControlsClass::Target_Laser_Style(void) const
{
	return(UILineStyleType{IsTargetLaserDashed, IsTargetLaserThick, IsTargetLaserDropShadow, TargetLaserColor, TargetLaserDropShadowColor});
}


UILineStyleType UIControlsClass::Navigation_Queue_Line_Style(void) const
{
	return(UILineStyleType{IsNavComQueueLineDashed, IsNavComQueueLineThick, IsNavComQueueLineDropShadow, NavComQueueLineColor, NavComQueueLineDropShadowColor});
}


/// <summary>
/// Returns where an object's control group number is printed, relative to the corner its
/// pips start from. Any kind other than infantry, a structure or an aircraft uses the
/// vehicle offsets.
/// </summary>
/// <param name="has_pips">Does the object's type draw pips?</param>
Point2D UIControlsClass::Group_Number_Offset(RTTIType rtti, bool has_pips) const
{
	switch (rtti) {
		case RTTI_INFANTRY:
			return(has_pips ? InfantryWithPipGroupNumberOffset : InfantryGroupNumberOffset);

		case RTTI_BUILDING:
			return(has_pips ? BuildingWithPipGroupNumberOffset : BuildingGroupNumberOffset);

		case RTTI_AIRCRAFT:
			return(has_pips ? AircraftWithPipGroupNumberOffset : AircraftGroupNumberOffset);

		default:
			return(has_pips ? UnitWithPipGroupNumberOffset : UnitGroupNumberOffset);
	}
}
