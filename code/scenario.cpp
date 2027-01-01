/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

//Mono_Printf("%d %s\n",__LINE__,__FILE__);
/* $Header: /CounterStrike/SCENARIO.CPP 15    3/13/97 2:06p Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : SCENARIO.CPP                                                 *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 10, 1993                                           *
 *                                                                                             *
 *                  Last Update : October 21, 1996 [JLB]                                       *
 *                                                                                             *
 * This module handles the scenario reading and writing. Scenario related                      *
 * code that is executed between scenario play can also be here.                               *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Assign_Houses -- Assigns multiplayer houses to various players                            *
 *   Clear_Flag_Spots -- Clears flag overlays off the map                                      *
 *   Clear_Scenario -- Clears all data in preparation for scenario load.                       *
 *   Clip_Move -- moves in given direction from given cell; clips to map                       *
 *   Clip_Scatter -- randomly scatters from given cell; won't fall off map                     *
 *   Create_Units -- Creates infantry & units, for non-base multiplayer                        *
 *   Do_Lose -- Display losing comments.                                                       *
 *   Do_Restart -- Handle the restart mission process.                                         *
 *   Do_Win -- Display winning congratulations.                                                *
 *   Fill_In_Data -- Recreate all data that is not loaded with scenario.                       *
 *   Post_Load_Game -- Fill in an inferred data from the game state.                           *
 *   Read_Scenario -- Reads a scenario from disk.                                              *
 *   Read_Scenario_INI -- Read specified scenario INI file.                                    *
 *   Remove_AI_Players -- Removes the computer AI houses & their units                         *
 *   Restate_Mission -- Handles restating the mission objective.                               *
 *   Scan_Place_Object -- places an object >near< the given cell                               *
 *   ScenarioClass::ScenarioClass -- Constructor for the scenario control object.              *
 *   ScenarioClass::Set_Global_To -- Set scenario global to value specified.                   *
 *   Set_Scenario_Name -- Creates the INI scenario name string.                                *
 *   Start_Scenario -- Starts the scenario.                                                    *
 *   Write_Scenario_INI -- Write the scenario INI file.                                        *
 *   ScenarioClass::Do_BW_Fade -- Cause the palette to temporarily shift to B/W.               *
 *   ScenarioClass::Do_Fade_AI -- Process the palette fading effect.                           *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "cameramoves.h"
#include "mapparse.h"

#include "lobbycolor.h"
#include "pathahead.h"
#include "renderscene.h"
#include "phobosdebug.h"
#include "playerdisplay.h"
#include "scenario.h"
#include "layerfade.h"
#include "shellmap.h"
#include "side.h"

#include "autotest.h"
#include "messageboard.h"
#include "overlaylayer.h"
#include "replay.h"
#include "_bench.h"
#include "_deploymentconfig.h"
#include "_keyboar.h"
#include "_kamikaze.h"
#include "_logic.h"
#include "_map.h"
#include "_palette.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_timer.h"
#include "_tooltip.h"
#include "_ui.h"
#include "_wsproto.h"
#include "addon.h"
#include "aircraft.h"
#include "beacon.h"
#include "aitrig.h"
#include "anim.h"
#include "armortypes.h"
#include "astar.h"
#include "bench.h"
#include "building.h"
#include "builtype.h"
#include "campaign.h"
#include "cinematic.h"
#include "ccfile.h"
#include "ccrand.h"
#include "computerai.h"
#include "cctooltip.h"
#include "cell.h"
#include "conquer.h"
#include "convert.h"
#include "crc.h"
#include "csf.h"
#include "data.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "egos.h"
#include "empulse.h"
#include "enviro.h"
#include "gapshroud.h"
#include "getcpu.h"
#include "globals.h"
#include "goptions.h"
#include "hangwatch.h"
#include "houstype.h"
#include "objectkeyrules.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "inline.h"
#include "intro.h"
#include "ion.h"
#include "lightingini.h"
#include "lstorm.h"
#include "ipxmgr.h"
#include "isotype.h"
#include "language/language.h"
#include "light.h"
#include "loaddlg.h"
#include "loadprogress.h"
#include "loadscreen.h"
#include "logic.h"
#include "mainopt.h"
#include "mapgen.h"
#include "mapsel.h"
#include "misc.h"
#include "modlobby.h"
#include "mouse.h"
#include "movie.h"
#include "movies.h"
#include "movieskip.h"
#include "mpmode.h"
#include "mpu.h"
#include "msgbox.h"
#include "ui/screens/missionlost/uimissionlost.h"
#include "ui/screens/missionscore/uimissionscore.h"
#include "netdlg.h"
#include "netshare.h"
#include "newmenu.h"
#include "overlay.h"
#include "overtype.h"
#include "parasite.h"
#include "partsys.h"
#include "pcx.h"
#include "preview.h"
#include "progress.h"
#include "psystype.h"
#include "queue.h"
#include "restate.h"
#include "revent.h"
#include "rules.h"
#include "saveload.h"
#include "savemgr.h"
#include "savestream.h"
#include "scheme.h"
#include "score.h"
#include "script.h"
#include "sdl/sdlwindow.h"
#include "secretlab.h"
#include "session.h"
#include "smudge.h"
#include "spawnhouse.h"
#include "startspots.h"
#include "strutil.h"
#include "super.h"
#include "stats.h"
#include "surface.h"
#include "swizzle.h"
#include "syncrechook.h"
#include "syncreport.h"
#include "taction.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "taskforc.h"
#include "teamtype.h"
#include "terrain.h"
#include "theme.h"
#include "tiberium.h"
#include "tracker.h"
#include "trigger.h"
#include "trigtype.h"
#include "trim.h"
#include "tube.h"
#include "tutorial.h"
#include "ui/screens/gameopt/uigameopt.h"
#include "ui/uishell.h"
#include "unit.h"
#include "unittype.h"
#include "utf8.h"
#include "vein.h"
#include "viewzoom.h"
#include "voc.h"
#include "vox.h"
#include "wave.h"
#include "waypoint.h"
#include "win.h"
#include "wsproto.h"
#include "xstraw.h"

#include "bench.hh"
#include "psydom.h"
#include "radsite.h"
#include "ramp.hh"
#include "ra2rules.h"
#include "rawfile.h"
#include "rulescheck.h"
#include "typelookup.h"

#include "mapgen.h"
#include "watchstats.h"
#include "watchview.h"
#include "ui/uimapfavs.h"
#include "ui/uimissionprogress.h"
#include "ui/uisettings.h"
#include "ui/uistats.h"
#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

CDTimerClass<SystemTimerClass> ScenUnusedTimer;


// How many of a map's first start positions the map keeps for people in a Cooperative match, from
// [Header] NumCoopHumanStartSpots. The computer players start at the positions after them.
static int CoopHumanStartSpots = 4;

// How many numbered start waypoints the loaded map offers, from [Basic] StartWaypoints.
static int StartWaypointLimit = DEFAULT_START_WAYPOINTS;

void Set_Start_Waypoint_Limit(int count)
{
	StartWaypointLimit = Start_Waypoint_Count(count);
}


int Start_Waypoint_Limit(void)
{
	return(StartWaypointLimit);
}
static void Assign_Start_Positions(bool official);
static void Read_Spawn_Houses(CCINIClass const & ini);
static void Create_Units(bool official);
static Cell const Clip_Scatter(Cell const & cell, int maxdist);
static Cell const Clip_Move(Cell const & cell, FacingType facing, int dist);
static void Multiplayer_Last_Minute_Fixups(bool official = true);
static char const * Pick_Load_Background_Name(Point2D & text_pos);
static int Load_Scenario_File(CCINIClass & ini, char const * name, bool withdigest);

// Where the loading notice's bar stands as each part of a scenario load starts, in step with the share of
// the time each part takes for a large mod's mission.
static double const LOAD_STEP_GENERATE = 0.0;
static double const LOAD_STEP_TERRAIN = 0.0;
static double const LOAD_STEP_RULES = 0.01;
static double const LOAD_STEP_MAP = 0.43;
static double const LOAD_STEP_OBJECTS = 0.63;
static double const LOAD_STEP_BATTLEFIELD = 0.94;


/***********************************************************************************************
 * ScenarioClass::ScenarioClass -- Constructor for the scenario control object.                *
 *                                                                                             *
 *    This constructs the default scenario control object. Normally, all the default values    *
 *    are meaningless since the act of starting a scenario will fill in all of the values with *
 *    settings retrieved from the scenario control file.                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
ScenarioClass::ScenarioClass(void)
{
	Reset();
	IsReadingScenario = false;
	IsRandom = false;
	Special.Init();

	Scenario = 1;
	Campaign = CAMPAIGN_NONE;
	NextScenarioName[0] = '\0';
	AltNextScenarioName[0] = '\0';

	int i;
	for (i = 0; i < ARRAY_SIZE(Waypoint); i++) {
		Waypoint[i] = CELL_NONE;
	}
	strcpy(Description, "");
	strcpy(ScenarioName, "");
	strcpy(BriefingText, "");
	for (i = 0; i < ARRAY_SIZE(GlobalFlags); i++) {
		GlobalFlags[i].VariableName[0] = '\0';
		Set_Global_To(i, false);
	}
	for (i = 0; i < ARRAY_SIZE(LocalFlags); i++) {
		LocalFlags[i].VariableName[0] = '\0';
		Set_Local_To(i, false);
	}
	Clear_Extra_Variables(true);
	Clear_Extra_Variables(false);
	memset(Views, '\0', sizeof(Views));
}


// The GUI keys shown for a mission whose [Ranking] section leaves the text out.
static char const * const UNDER_PAR_TITLE_DEFAULT = "GUI:NoUnderParTitle";
static char const * const UNDER_PAR_MESSAGE_DEFAULT = "GUI:NoUnderParMessage";
static char const * const OVER_PAR_TITLE_DEFAULT = "GUI:NoOverParTitle";
static char const * const OVER_PAR_MESSAGE_DEFAULT = "GUI:NoOverParMessage";


/// <summary>
/// Resets the scenario data back to its defaults.
/// This routine runs before a scenario is read, so that any setting the mission neglects
/// to mention falls back on a sensible value rather than a leftover from the last game.
/// </summary>
void ScenarioClass::Reset(void)
{
	Home = WAYPT_HOME;
	AltHome = WAYPT_HOME;
	UniqueID = 1000 * 1000;
	Difficulty = DIFF_NORMAL;
	CDifficulty = DIFF_NORMAL;
	ElapsedTimer = 0;
	ElapsedTimer.Stop();
	for (int rank = 0; rank < 3; rank++) {
		ParTime[rank] = TIMER_MINUTE;
	}
	strcpy(UnderParTitle, UNDER_PAR_TITLE_DEFAULT);
	strcpy(UnderParMessage, UNDER_PAR_MESSAGE_DEFAULT);
	strcpy(OverParTitle, OVER_PAR_TITLE_DEFAULT);
	strcpy(OverParMessage, OVER_PAR_MESSAGE_DEFAULT);
	MissionTimer = 0;
	MissionTimer.Stop();
	MissionTimerText[0] = '\0';
	MissionTimerLook = MissionTimerLookType();
	MCVRedeployOverride.reset();
	ShroudTimer = 0;
	FogTimer = 0;
	IceGrowthTimer = 0;
	VeinGrowthTimer = 0;
	AmbientChangeTimer = 0;
	Theater = THEATER_NONE;
	IntroMovie = VQ_NONE;
	BriefMovie = VQ_NONE;
	WinMovie = VQ_NONE;
	LoseMovie = VQ_NONE;
	ActionMovie = VQ_NONE;
	PostScoreMovie = VQ_NONE;
	PreMapSelectMovie = VQ_NONE;
	TransitTheme = THEME_NONE;
	PlayerHouse = HOUSE_FIRST;
	PlayerSide = SIDE_FIRST;
	LoadScreen[0] = '\0';
	LoadScreenX = 0;
	LoadScreenY = 0;
	CarryOverPercent = 0;
	CarryOverCap = 0;
	Percent = 0;
	BridgeCount = 0;
	IsFreeRadar = false;
	IsTrainCargo = false;
	IsTibGrowth = true;
	IsVeinGrowth = true;
	IsIceGrowth = true;
	IsBridgeChanged = false;
	IsGlobalChanged = false;
	IsAmbientLightChanged = false;
	IsEndOfGame = false;
	IsInheritTimer = false;
	IsSkipScore = false;
	IsOneTimeOnly = false;
	IsNoMapSel = false;
	IsTruckCrate = false;
	IsMoneyTiberium = false;
	IsIgnoreGlobalAITriggers = false;
	IsMultiplayerOnly = false;
	IsMPAIBaseNodes = false;
	TeamsPresent = false;
	IsCrateBeenPickedUp = false;
	FadeTimer = 0;
	StartingDropships = 0;
	AmbientLight = 100;
	CurrentAmbientLight = 100;
	DesiredAmbientLight = 100;
	RedTint = 100;
	GreenTint = 100;
	BlueTint = 100;
	GroundLight = LightingIni::GROUND;
	LevelLight = LightingIni::LEVEL;
	IonAmbientLight = LightingIni::ION_AMBIENT;
	IonRedTint = LightingIni::ION_RED;
	IonGreenTint = LightingIni::ION_GREEN;
	IonBlueTint = LightingIni::ION_BLUE;
	IonGroundLight = LightingIni::ION_GROUND;
	IonLevelLight = LightingIni::ION_LEVEL;
	DominatorAmbientLight = 150;
	DominatorRedTint = 85;
	DominatorGreenTint = 20;
	DominatorBlueTint = 30;
	DominatorGroundLight = 0;
	DominatorLevelLight = 0;
	DominatorAmbientChangeRate = 1;
	NukeAmbientChangeRate = 1;
	InitTime = 10000;
	Stage = 0;
	IsInputLocked = false;
	IsTiberiumDeathToVisceroid = true;

	AllowableUnits.Clear();
	AllowableUnitMaximums.Clear();
	AllowableUnitCounts.Clear();

	RequiredAddOn = ADDON_BASE_GAME;
	SpeechSide = SIDE_NONE;
}


// Tells whether a trigger of the mission shows its difficulty in a message of its own, as Mental Omega's missions do. It is a
// text that begins as the game's own message does, from a trigger that is on at the difficulty being played.
static bool Mission_Names_Its_Difficulty(void)
{
	std::string const own = Fetch_String(TXT_DIFFICULTY_LEVEL);
	std::string const beginning = own.substr(0, own.find('%'));
	if (beginning.empty()) {
		return(false);
	}
	for (int index = 0; index < TriggerTypes.Count(); index++) {
		TriggerTypeClass const * const type = TriggerTypes[index];
		if (!type->Is_Enabled_At(Scen->Difficulty)) {
			continue;
		}
		for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
			if (action->Action == TACTION_TEXT_TRIGGER && Starts_With_No_Case(StringTable.Find_UTF8(action->Text), beginning)) {
				return(true);
			}
		}
	}
	return(false);
}


/***********************************************************************************************
 * Start_Scenario -- Starts the scenario.                                                      *
 *                                                                                             *
 *    This routine will start the scenario. In addition to loading the scenario data, it will  *
 *    play the briefing and action movies.                                                     *
 *                                                                                             *
 * INPUT:   root     -- Pointer to the filename root for this scenario (e.g., "SCG01EA").      *
 *                                                                                             *
 *          briefing -- Should the briefing be played? Normally this is true except when the   *
 *                      scenario is restarting.                                                *
 *                                                                                             *
 * OUTPUT:  Was the scenario started without error?                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool Start_Scenario(char const * name, bool briefing, CampaignType campaign)
{
	if ((name == NULL || strlen(name) == 0) && campaign != CAMPAIGN_NONE) {
		if (Debug_ForceScenario == true) {
			name = Debug_ScenarioName;
		} else {
			name = Campaigns[campaign]->ScenarioName;
		}
	}

	Scen->Campaign = campaign;
	Use_Campaign_Files_Of(campaign, name);
	AutoTest_Require_Files();
	UI_Stats_Match_Started();

	DebugString("\n----- Starting scnenario: %s -----\n", name);
	DebugString("Player Count: %d\n", Session.Players.Count());

	// Restarts pass the scenario's own name, and strcpy may not copy a string onto itself.
	if (name != Scen->ScenarioName) {
		strcpy(Scen->ScenarioName, name);
	}
	strupr(Scen->ScenarioName);

	Path_Ahead_Choose_Rule();

	Theme.Stop();

	if ((briefing == true) && (campaign != CAMPAIGN_NONE) && (Scen->Scenario == 1) && (Campaigns[Scen->Campaign]->CDNumber < 2)) {
		Choose_Side(Campaigns[Scen->Campaign]->CDNumber);
	}

	DebugString("Reading scenario: %s\n", name);

	LoadScreen.Clear_Campaign_Briefing();
	if (!Read_Scenario(name)) {
		return(false);
	}
	if (campaign == CAMPAIGN_NONE && Session.Type != GAME_NORMAL && !Session.Play && stricmp(name, RANDOM_MAP_FILE_NAME) != 0) {
		UI_Map_Played(name);
	}
	if (Session.Type == GAME_NORMAL && Options.CampaignDefaultGameSpeed != -1) {
		int const speed = Options.CampaignDefaultGameSpeed;
		Options.Play_Match_At(6 - (speed >= 0 && speed <= 6 ? speed : 4));
	}
	// Yuri's Revenge prints a campaign mission's briefing on its loading screen and has no page for it.
	bool const briefing_on_loading_screen = LoadScreen.Shows_Campaign_Briefing();
	// ShowBriefing of Phobos shows the page whatever else the mission starts with, unless the player turned that off.
	bool const briefing_page = briefing && Session.Type == GAME_NORMAL && Scen->Phobos.IsBriefingShown && Options.ShowBriefing;

	// The music of the loading screen goes on behind such a page, and its own theme takes over.
	if (!briefing_page) {
		Theme.Stop();
	}

	// An unattended test run has nobody to watch the movies, so it goes straight to the briefing page.
	if (briefing && !AutoTest_Active()) {
		Play_Movie(Scen->IntroMovie);
		Play_Movie(Scen->BriefMovie);
	}

	/*
	**	If there's no briefing movie, restate the mission at the beginning.
	*/
	char buffer[25];
	bool has_briefing_movie = Scen->BriefMovie != VQ_NONE && Scen->BriefMovie >= 0 && Scen->BriefMovie < Movies.Count();

	if (has_briefing_movie) {
		snprintf(buffer, sizeof(buffer), "%s.VQA", Movies[Scen->BriefMovie]);
		has_briefing_movie = CCFileClass(buffer).Is_Available();
	}

	bool transit_playing = false;

	if (briefing_page) {
		ThemeType theme = Scen->Phobos.BriefingTheme;
		int const side = PlayerPtr->Planning_Side();
		if (theme == THEME_NONE && side >= 0 && side < Sides.Count() && !Sides[side]->BriefingTheme.empty()) {
			theme = Theme.From_Name(Sides[side]->BriefingTheme.c_str());
		}
		if (theme != THEME_NONE) {
			DebugString("Briefing: playing the theme %s\n", Theme.Base_Name(theme));
			Theme.Play_Song(theme);
		}
		Show_Starting_Briefing(Scen);
		Theme.Stop(true);
	} else if (briefing && Session.Type == GAME_NORMAL && !has_briefing_movie && !briefing_on_loading_screen) {
		if (Scen->TransitTheme != THEME_NONE) {
			Theme.Play_Song(Scen->TransitTheme);
			transit_playing = true;
		}

		Restate_Mission(Scen, true);
	}

	/*
	 * An action movie carries its own sound, so the music the page opened with makes way for
	 * it rather than playing underneath.
	 */
	if (transit_playing && briefing && Scen->ActionMovie != VQ_NONE) {
		Theme.Stop(true);
	}

	if (Scen->StartingDropships > 0) {
		Dropship_Screen();
	}

	if (briefing && !AutoTest_Active()) {
		Play_Movie(Scen->ActionMovie, Scen->TransitTheme);
	}

	if (Scen->ActionMovie == VQ_NONE && Scen->TransitTheme != THEME_NONE) {
		// A transit theme already playing behind the briefing hands over to the playlist
		// unless it repeats; one not yet playing is queued.
		Theme.Queue_Song(transit_playing ? THEME_PICK_ANOTHER : Scen->TransitTheme);
	} else {
		Theme.Queue_Song(THEME_PICK_ANOTHER);
	}

	/*
	**	Set the options values, since the palette has been initialized by Read_Scenario
	*/
	Options.Set();

	HiddenSurface->Fill(0);
	Update_Visible_Surface();

	Scen->ElapsedTimer.Start();
	if (!Cinematic_Active()) {
		SaveManager.Autosave.Schedule(Frame);
	}
	SaveManager.Begin_Objective_Saves(true);

	if (Session.Type == GAME_NORMAL && !Cinematic_Active()) {
		/*
		 * A mission is named by how hard it is rather than by the slot the computer plays at,
		 * and the two run opposite ways: the computer on its easiest table is the hardest game.
		 */
		static int const _difficulty_names[DIFF_COUNT] = { TXT_HARD, TXT_NORMAL, TXT_EASY };

		char message[64];
		char const * named = Session.DifficultyName;

		if (named[0] == '\0') {
			named = Fetch_String(_difficulty_names[std::clamp((int)Scen->CDifficulty, 0, DIFF_COUNT - 1)]);
		}

		if (!Mission_Names_Its_Difficulty()) {
			sprintf(message, Fetch_String(TXT_DIFFICULTY_LEVEL), named);
			Session.Messages.Add_Message(NULL, 0, message, House_Display_Scheme(PlayerPtr),
				TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW),
				int(Rule->MessageDelay * TICKS_PER_MINUTE));
		}
	}

	Reset_Off_Map_Cell_Location();
	ScenarioActive = true;
	TacticalActive = true;

	return(true);
}


/// <summary>
/// Pauses the scenario in progress.
/// The mission clock is stopped for solo play, any in-game movie is suspended, and the
/// tactical map is redrawn with the plain cursor so that the game is left looking tidy
/// while the player is away from it.
/// </summary>
void Pause_Scenario(void)
{
	bool const stops = Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH;
	if (stops) {
		DebugString("Paused ElapsedTimer = %d\n", (int)Scen->ElapsedTimer);
		Scen->ElapsedTimer.Stop();
	}

	Pause_Ingame_Movie(true);

	if (ToolTips != NULL) {
		ToolTips->Activate(false);
	}

	Map.Abort_Drag_Select();

	Map.Override_Mouse_Shape(MOUSE_NORMAL, false);

	// A match against other machines goes on drawing under the menu, and a whole redraw here would hold every player up.
	if (stops) {
		Hide_Mouse();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
		Map.Render();
		Show_Mouse();
	}
}


/// <summary>
/// Resumes a scenario that was paused.
/// The mission clock starts again, the mouse shape is put back the way the player left it,
/// and any in-game movie picks up where it stopped.
/// </summary>
void Resume_Scenario(void)
{
	Map.Revert_Mouse_Shape();

	Scen->ElapsedTimer.Start();
	DebugString("Resume ElapsedTimer = %d\n", (int)Scen->ElapsedTimer);

	if (ToolTips != NULL) {
		ToolTips->Activate(Options.ToolTips);
	}

	Pause_Ingame_Movie(false);
}


// The game is held while the timed hold runs or a radar movie that holds the game plays.
static unsigned int HoldEnd = 0;
static bool IsTimedHold = false;
static bool IsHeld = false;


/// <summary>
/// Freezes the game for a number of real seconds, as the Pause Game trigger action does. The
/// scenario stops advancing and the clock and input stop with it. A hold already running is
/// timed again from now instead of being added to.
/// </summary>
/// <param name="seconds">How many seconds to hold the game.</param>
/// <returns>bool; Was the game held? Only a campaign or skirmish game can be, and not for no time.</returns>
bool Pause_Game_For(int seconds)
{
	if ((Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) || seconds <= 0) {
		return(false);
	}
	HoldEnd = timeGetTime() + (unsigned int)seconds * 1000;
	IsTimedHold = true;
	if (!IsHeld) {
		IsHeld = true;
		Pause_Scenario();
	}
	return(true);
}


/// <summary>
/// Is the game frozen by Pause_Game_For or by a radar movie that holds it? A hold begins here for a movie, and
/// both kinds are lifted here once they are over.
/// </summary>
bool Is_Game_Held(void)
{
	if (IsTimedHold && (int)(timeGetTime() - HoldEnd) >= 0) {
		IsTimedHold = false;
		Pause_Ingame_Movie(false);
	}

	bool const solo = Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH;
	bool const hold = IsTimedHold || (solo && Ingame_Movie_Holds_Game());
	if (hold && !IsHeld) {
		IsHeld = true;
		Pause_Scenario();
		// The movie is what the game waits for, so it goes on.
		Pause_Ingame_Movie(false);
	} else if (!hold && IsHeld) {
		IsHeld = false;
		Resume_Scenario();
		Keyboard->Clear();
	}
	return(IsHeld);
}


/// <summary>
/// Whether the game is held, as Is_Game_Held last found it.
/// </summary>
bool Game_Hold_Is_On(void)
{
	return(IsHeld);
}


/// <summary>
/// Takes control of the game away from the player.
/// This routine is used while a scripted sequence plays out, so that the player cannot
/// interfere with it. The mouse is hidden and all input is discarded until
/// Unlock_Scenario_Input is called.
/// </summary>
void Lock_Scenario_Input(void)
{
	Map.Abort_Drag_Select();

	if (!Scen->IsInputLocked) {
		Hide_Mouse();
	}

	Scen->IsInputLocked = true;
	IgnoreInput = true;
}


/// <summary>
/// Returns control of the game to the player.
/// This routine undoes Lock_Scenario_Input. The mouse comes back and anything the player
/// typed while input was being ignored is thrown away.
/// </summary>
void Unlock_Scenario_Input(void)
{
	if (Scen->IsInputLocked == true) {
		Show_Mouse();
	}

	Scen->IsInputLocked = false;
	IgnoreInput = false;
	Keyboard->Clear();
}


/// <summary>
/// Waits for the other players to finish loading the scenario.
/// The network is kept alive and the progress display updated until every machine reports
/// that it is ready. A player who stops making progress is dropped rather than being
/// allowed to hold the game up forever. Solo and skirmish games have nobody to wait for.
/// </summary>
/// <returns>bool; Did everyone make it into the game?</returns>
bool Wait_For_Players_To_Load(void)
{
	if (!Session.Has_Peers()) {
		return(true);
	}

	CDTimerClass<SystemTimerClass> wait_timeout;
	CDTimerClass<SystemTimerClass> timer = TIMER_SECOND * 5;

	wait_timeout = Session.ConnTimeout;
	double last_progress = Progress.Get_Current_Progress();

	for (;;) {
		Keyboard->Check();
		Call_Back();

		if (wait_timeout <= 0) {
			for (int i = 1; i < Session.Players.Count(); i++) {
				if (Progress.Get_Current_Progress(i) != 1.0) {
					DebugString("Player %s failed to make it into the game. Dropping %s\n", Session.Players[i]->Name, Session.Players[i]->Name);
					Destroy_Connection(Session.Players[i]->Player.ID, 1);
					i--;
				}
			}
			return(false);
		}

		double current_progress = Progress.Get_Current_Progress();
		if (current_progress >= 0.9995) {
			Session.Update_Progress(100 + (Scen->IsRandom ? 100 : 0));
			break;
		}

		if (current_progress != last_progress) {
			wait_timeout = Session.ConnTimeout;
			last_progress = current_progress;
		}

		if (timer <= 0) {
			timer = TIMER_SECOND;
			Session.Update_Progress(100 + (Scen->IsRandom ? 100 : 0));
		}
	}
	return(true);
}


/// <summary>
/// Puts the picture a launch file asked for, or without one the picture the scenario kept from
/// the launch that started it, in place of the game's own loading backdrop, and its bar position
/// in place of the game's. A picture that is missing leaves both alone. The position is taken
/// to be within the picture, so it is centered along with it.
/// </summary>
/// <returns>Returns with where the picture came from, or NULL when the game's own stands.</returns>
static char const * Apply_Custom_Load_Screen(char const * & background, Point2D & bar)
{
	bool launched = Session.LoadScreen[0] != '\0';
	char const * name = launched ? Session.LoadScreen : Scen->LoadScreen;
	int x = launched ? Session.LoadScreenX : Scen->LoadScreenX;
	int y = launched ? Session.LoadScreenY : Scen->LoadScreenY;
	if (name[0] == '\0') {
		return(NULL);
	}

	CCFileClass file(name);
	if (!file.Is_Available()) {
		DebugString("The load screen %s is missing.\n", name);
		return(NULL);
	}

	background = name;

	int width = 0;
	int height = 0;
	if (x > 0 && y > 0 && Read_PCX_Size(file, width, height)) {
		bar = Point2D(x, y) + Point2D((VisibleRect.Width - width) / 2, (VisibleRect.Height - height) / 2);
	}
	return(launched ? "from the launch file" : "kept by the scenario");
}


/***********************************************************************************************
 * Read_Scenario -- Reads a scenario from disk.                                                *
 *                                                                                             *
 *    This will read a scenario from disk. Use this to begin a scenario.                       *
 *    It doesn't perform any rendering, it merely sets up the system                           *
 *    with the proper data. Setting of the right game state will start                         *
 *    the scenario running.                                                                    *
 *                                                                                             *
 * INPUT:   root     -- Scenario root filename                                                 *
 *                                                                                             *
 * OUTPUT:     none                                                                            *
 *                                                                                             *
 * WARNINGS:   You must clear out the system variables before calling                          *
 *             this function. Use the Clear_Scenario() function.                               *
 *               It is assumed that Scenario is set to the current scenario number.            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/22/1991     : Created.                                                                 *
 *   02/03/1992 JLB : Uses house identification.                                               *
 *=============================================================================================*/
bool Read_Scenario(char const * fname)
{
	// A load can run a long time between message pumps, so the watchdog allows it a longer stall.
	HangWatchLoadScope const loading;

	char name[_MAX_PATH];

	strcpy(name, fname);

	Frame = 0;

	if (TournamentTime > 0) {
		TournamentTimer = TournamentTime * TICKS_PER_MINUTE;
	}

	BStart(BENCH_SCENARIO);

	Scen->IsReadingScenario = true;
	ScenarioInit++;

	char * ext = name + std::max<int>((int)strlen(name) - 4, 0);

	// Any file but a seed file is read once, both to see whether it asks to be generated and to play.
	CCINIClass requested;
	bool const is_seed_file = (stricmp(ext, ".SED") == 0);
	bool file_read = false;
	bool random_map = false;
	if (!is_seed_file) {
		file_read = Load_Scenario_File(requested, name, true) != 0;
		if (file_read) {
			random_map = requested.Get_Bool("Basic", "RandomMap", false);
		}
		// A mod's game mode and game options rewrite the map before anything reads it, as the client's merge does.
		if (file_read && !random_map && !Mod_Lobby_Apply_To_Scenario(requested, name)) {
			BEnd(BENCH_SCENARIO);
			ScenarioInit--;
			Scen->IsReadingScenario = false;
			return(false);
		}
	}

	Scen->IsRandom = is_seed_file || random_map;
	DebugString("Scen->IsRandom = %s\n", Scen->IsRandom ? "true" : "false");

	// The menu battle loads behind the menus, with no loading screen, and leaves the start-up notice as it stands.
	bool const loading_screen = !Debug_Map && !Shellmap_In_Scope();
	LoadProgressMuteClass const quiet(Shellmap_In_Scope());
	std::optional<LoadProgressScopeClass> notice;

	if (loading_screen) {

		int players = 1;

		if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
			players = Session.Players.Count();
		}

		Point2D prog_bar_pos;
		// The older screen is picked even when it is not shown, since the pick draws a game random number.
		char const * background = Pick_Load_Background_Name(prog_bar_pos);
		char const * source = Apply_Custom_Load_Screen(background, prog_bar_pos);
		Progress.Initialize(100, players);

		// A picture from a launch file, or one the scenario kept, is shown in place of the Yuri's Revenge screen.
		bool const yr_screen = source == NULL && LoadScreen.Begin(name, file_read ? &requested : NULL, players);
		if (yr_screen) {
			DebugString("Loading screen %s\n", LoadScreen.Picture_Name().c_str());
		} else {
			DebugString("Loading screen %s%s%s%s\n", background, source != NULL ? " (" : "", source != NULL ? source : "", source != NULL ? ")" : "");
		}

		char * prog_msg = NULL;
		char prog_msg_buffer[129];

		if (Session.Type == GAME_INTERNET && WestwoodOnline_Tournament) {
			sprintf(prog_msg_buffer, Fetch_String(TXT_GAME_ID), WestwoodOnline_GameID);
			prog_msg = prog_msg_buffer;
		}

		if (!yr_screen) {
			Progress.Set_Graphic_Data((players > 1) ? "PROGBARM.SHP" : "PROGBAR.SHP", background, prog_msg, prog_bar_pos);
		}
		Progress.Display_Progress();
		// LoadingTheme (Ares): the theme a campaign map plays while it loads.
		LoadScreen.Play_Start_Theme(Session.Type == GAME_NORMAL && file_read ? requested.Get_String("Basic", "LoadingTheme") : "");
		// A picture draws the progress bar itself, except where nothing but the older screen's text runs in a single-player game.
		LoadNoticeKind kind = LoadNoticeKind::CampaignPicture;
		if (!yr_screen && players == 1) {
			kind = LoadNoticeKind::BarePicture;
		} else if (yr_screen && LoadScreen.Is_Match()) {
			kind = LoadNoticeKind::MatchPicture;
		}
		notice.emplace("Loading...", kind);

		if (PacketTransport != NULL && Ipx.Transport_Mode() == IPXManagerClass::TRANSPORT_DIRECT && Session.Players.Count() > 1) {
			DebugString("Setting addresses for UDP broadcast\n");
			PacketTransport->Clear_Broadcast_Addresses();

			for (int p = 1; p < Session.Players.Count(); p++) {
				DebugString("Adding broadcast address %s\n", Session.Players[p]->Address.As_String());
				PacketTransport->Set_Broadcast_Address (Session.Players[p]->Address);
			}
		}
	}

	ScenarioState state = ScenarioState::Ok;

	if (Scen->IsRandom) {
		Load_Progress_Step("Generating the map...", LOAD_STEP_GENERATE);
		bool loaded = true;
		std::vector<std::uint8_t> const * const held_seed = Replay_Map(name);
		if (random_map) {
			RandomMapGen.SeedData.Read_INI(requested);
		} else if (held_seed != NULL) {
			BufferStraw straw(held_seed->data(), (int)held_seed->size());
			INIClass seed;
			seed.Load(straw);
			RandomMapGen.SeedData.Read_INI(seed);
		} else {
			loaded = RandomMapGen.SeedData.Load(name);
		}

		if (loaded) {
			RandomMapGen.SeedData.Fixup_Settings();

			// Such a file makes a new map each match, from the seed every machine was given.
			if (random_map) {
				RandomMapGen.SeedData.Seed = Seed;
			}

			state = RandomMapGen.Generate_Random_Map(false, random_map ? &requested : NULL);
			if (state == ScenarioState::Ok) {
				Multiplayer_Last_Minute_Fixups();
			}
		} else {
			state = ScenarioState::NotRead;
		}
		strcpy(Scen->ScenarioName, name);
	} else if (file_read) {
		strcpy(Scen->ScenarioName, name);
		state = Read_Scenario_INI(requested);
	} else {
		DebugString("Scenario ini load failed!\n");
		state = ScenarioState::NotRead;
	}

	if (state != ScenarioState::Ok) {
		char message[_MAX_PATH + 256];
		char const * text = NULL;

		if (state == ScenarioState::TerrainDamaged) {
			// An older language library answers with an empty string, which would show a
			// message box with nothing in it.
			char const * damaged = Fetch_String(TXT_SCENARIO_DATA_DAMAGED);
			if (damaged[0] != '\0') {
				snprintf(message, sizeof(message), damaged, name);
				text = message;
			}
		}

		if (text == NULL) {
			snprintf(message, sizeof(message), "%s\n\n%s", Fetch_String(TXT_UNABLE_READ_SCENARIO), name);
			text = message;
		}

		DebugString("Error - %s\n", text);
		LoadScreen.End();
		notice.reset();
		// An unattended test has nobody to dismiss the box; the log line above carries the message.
		if (!Shellmap_In_Scope() && !AutoTest_Active()) {
			WWMessageBox().Process(text, TXT_OK);
		}

		BEnd(BENCH_SCENARIO);
		ScenarioInit--;
		Scen->IsReadingScenario = false;
		return(false);
	}


	/*
	**	For multiplayer games, initialize the inter-player message system.
	**	Do this after loading the scenario, so the map's upper-left corner is
	**	properly set.
	*/
	Session.Messages.Init(
		ScreenTacticalRect.X, ScreenTacticalRect.Y,	// x,y for messages
		6, 										// max # msgs
		MAX_MESSAGE_LENGTH - 14,			// max msg length
		7 * 2,									// font height in pixels
		-1, -1, 									// x,y for edit line (appears above msgs)
		0,//BG		1,							// enable edit overflow
		20,										// min,
		MAX_MESSAGE_LENGTH - 14,			// max for trimming overflow
		ScreenTacticalRect.Width);					// Width in pixels of buffer

	Fill_In_Data();

	// A match does not stop for a player's menus, so what they read from the disk is read before it starts.
	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		UI_Game_Options_Warm();
		if (UI_Settings_Tabbed()) {
			UI_Settings_Warm();
		}
	}

	Session.Update_Progress(100 + (Scen->IsRandom ? 100 : 0));
	if (Session.Has_Peers()) {
		Load_Progress_Step("Waiting for the other players...", 1.0);
	}

	Session.SawGameCompletion = false;
	Session.OutOfSync = false;
	Sync_Report_Reset();
	Sync_Recorder_Arm();

	bool all_loaded = Wait_For_Players_To_Load();

	if (Session.Type == GAME_INTERNET) {
		Session.Init_Fixed_Alliances();
	}

	ScenarioInit--;

	if (loading_screen) {
		if (all_loaded) {

			Call_Back();
			double progress = Progress.Get_Current_Progress();

			while (progress < 1.0) {
				for (int i = 0; i < Session.Players.Count(); i++) {
					Progress.Set_Progress_Percent(i, 100);
				}
				progress = Progress.Get_Current_Progress();
			}
		}
		AutoTest_Loading_Screen_Shown();
	}

	Scen->IsReadingScenario = false;

	// A trigger action can have what each house starts with put back.
	for (int index = 0; index < Houses.Count(); index++) {
		Houses[index]->Record_Starting_Forces();
	}

	Progress.End();
	LoadScreen.End();

	BEnd(BENCH_SCENARIO);

	return(true);
}


// Works out the ground every cell offers and which cells connect, from the terrain as it is now.
static void Rebuild_Movement_Zones(void)
{
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		cell->Recalc_Attributes();
	}

	Map.Compute_Zone_Connections();
	Map.Zone_Reset();
}


/***********************************************************************************************
 * Fill_In_Data -- Recreate all data that is not loaded with scenario.                         *
 *                                                                                             *
 *    This routine is called after the INI file for the scenario has been processed. It will   *
 *    infer the game state from the scenario INI data.                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *=============================================================================================*/
void Fill_In_Data(void)
{
	/*
	**	The basic scenario data load does not contain the full set of
	**	game data. We now must fill in the missing pieces.
	*/
	ScenarioInit++;
	int index;
	for (index = 0; index < Buildings.Count(); index++) {
		Buildings[index]->Update_Buildables();
	}

	Map.Flag_To_Redraw(GS_REDRAW_ALL);

	/*
	**	Since the sidebar starts up activated, adjust the home start position so that
	**	the right edge of the map will still be visible.
	*/
	if (!Debug_Map) {
		Map.SidebarClass::Activate(1);

		if (Session.Type == GAME_NORMAL) {
			bool flag = Environment.Globals[0];
			Cell view = Scen->Get_Waypoint_Cell(flag ? Scen->AltHome : Scen->Home);

			Scen->Views[0] = Scen->Views[1] = Scen->Views[2] = Scen->Views[3] = view;
			Coord coord = Coord(view);
			coord.Z = Map.Get_Height_GL(coord);
			Map.Set_Tactical_Position(coord);
		}
	}

	/*
	**	Handle any data resetting that can be safely inferred from the actual
	**	data that has been loaded.
	*/
	/*
	**	Distribute the trigger pointers to the appropriate working lists.
	*/
	for (index = 0; index < TagTypes.Count(); index++) {
		TagTypeClass * tp = TagTypes[index];

		if (tp->Attaches_To() & ATTACH_MAP) {
			MapTags.Add(Find_Or_Make(tp));
		}

		if (tp->Attaches_To() & ATTACH_GENERAL) {
			LogicTags.Add(Find_Or_Make(tp));
		}

		if (tp->Attaches_To() & ATTACH_HOUSE) {
			TagClass * tt = Find_Or_Make(tp);
			HouseClass * owner = tt->Class->FirstTrigger->House;
			if (owner != NULL) {
				owner->HouseTags.Add(tt);
			}
		}
	}

	ScenarioInit--;

#ifdef DO_CARRYOVERS
	/*
	**	If inheriting from a previous scenario was indicated, then create the carry over
	**	objects at this time.
	*/
	if (Scen->IsToInherit) {
		CarryoverClass * cptr = Carryover;

		while (cptr != NULL) {
			cptr->Create();
			cptr = (CarryoverClass *)cptr->Get_Next();
		}
	}
#endif

	/*
	**	The "allow win" action is a special case that is handled here. The total number
	**	of triggers that have this action must be recorded.
	*/
	for (index = 0; index < TagTypes.Count(); index++) {
		TagTypeClass * tp = TagTypes[index];
		if (tp->Is_Allow_Win() && tp->FirstTrigger->House != NULL) {
			tp->FirstTrigger->House->Blockage++;
		}
	}

	/*
	**	Move available money to silos, if the scenario flag so indicates.
	*/
	if (Scen->IsMoneyTiberium) {
		for (int house = 0; house < Houses.Count(); house++) {
			HouseClass * hptr = Houses[house];

			if (hptr != NULL) {
				int money = hptr->Available_Money();
				TiberiumClass const * tib = Tiberiums[0];

				while (money > tib->CreditValue && hptr->Available_Storage() > 0) {
					hptr->Harvested(1, TiberiumType(0));
					money -= tib->CreditValue;
				}
			}
		}
	}

	Map.All_To_Look(true);
	WaveClass::Init_Statics();

	/*
	**	Reset the movement zones according to the terrain passability.
	*/
	Rebuild_Movement_Zones();
	Map.Reset_All_Subzones();
	Map.Set_WasUnderBridge_Flags();

	if (GasSystem == NULL) {
		ParticleSystemTypeClass * gas_type = Find_Type<ParticleSystemTypeClass>(ParticleSystemTypes, "GasCloudSys");
		if (gas_type != NULL) {
			GasSystem = new ParticleSystemClass(gas_type, Cell(10, 10));
		}
	}

	// One ore cell in OreTwinkleChance gets a sparkle that plays for the rest of the game.
	if (Rule->OreTwinkle != NULL && Rule->OreTwinkleChance > 0) {
		Map.Reset_Iterator();
		for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
			if (cell->Tiberium_Value() > 0 && Random_Pick(0, Rule->OreTwinkleChance - 1) == 0) {
				new AnimClass(Rule->OreTwinkle, cell->Center_Coord());
			}
		}
	}
}


/***********************************************************************************************
 * Post_Load_Game -- Fill in an inferred data from the game state.                             *
 *                                                                                             *
 *    This routine is typically called after a game has been loaded. Some working data lists   *
 *    can be rebuild from the game state. This working data is rebuilt rather than being       *
 *    stored with the game data file.                                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Although it is safe to call this routine whenever, it is only needed after a    *
 *             game load.                                                                      *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/30/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void Post_Load_Game(void)
{
	BuildingTypeClass::Post_Load_Game();
	BuildingClass::Post_Load_Game();
	HouseClass::Post_Load_Game();
	TiberiumClass::Post_Load_Game();
	VeinholeMonsterClass::Init(Scen->Theater);
	Rebuild_Grapple_Holders();
	// A fire particle system swings its stream by these tables, and a newly started game that loads a save has not built them yet.
	WaveClass::Init_Statics();
	FootClass::Restore_Sensor_Radii();
	ObjectClass::Restore_Line_Trails();
	Gap_Post_Load_Game();

	// Up to Beta 37.4 a game started over the menu battle was saved with the battle's view of the whole map.
	if (Session.ObiWan && PlayerPtr != NULL && !PlayerPtr->IsObserver && !PlayerPtr->IsDefeated) {
		Session.ObiWan = 0;
		PlayerPtr->RecalcRadar = true;
	}

	Map.Post_Load_Radar_Fixup();
	Map.Find_Completed_Buildings();

	TechnoClass::ActionLineTimer.Stop();
	TechnoClass::ActionLineTimer.Start();

	Search.Update_Map_Dimensions(Map.PlayRect);

	IonStormClass::Apply_Secondary_Effect(false);
	IonStormClass::Restore_Special_Lighting();

	AnimClass::Post_Load_Game();

	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	Main_Window_Request_Repaint();
}


/***********************************************************************************************
 * Clear_Scenario -- Clears all data in preparation for scenario load.                         *
 *                                                                                             *
 *    This routine will clear out all data specific to a scenario in                           *
 *    preparation for a subsequent scenario data load. This will free                          *
 *    all units, animations, and icon maps.                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/22/1991     : Created.                                                                 *
 *   03/21/1992 JLB : Changed buffer allocations, so changes memset code.                      *
 *   07/13/1995 JLB : End count down moved here.                                               *
 *=============================================================================================*/
void Clear_Scenario(void)
{
	// A scenario the menus start takes the world from the menu battle.
	if (!Shellmap_In_Scope()) {
		Shellmap_Stop();
	}

	// A zoom kept for a scripted scene does not outlive the scenario it belongs to.
	Forget_Scene_View_Zoom();
	Reset_Debug_Tools();
	Forget_Chrono_Screen_Effect();
	// It holds a frame of this game, which would keep the order lines on for as long in the next one. gamemd leaves it.
	TechnoClass::ActionLineTimer = 0;
	TechnoClass::ActionLineTimer.Stop();
	LayerFade_Clear();
	Path_Ahead_Clear();
	RenderScene_Reset();
	Stop_All_Sound_Effects();
	Stop_Ingame_Movie();
	Reset_Speech();
	Sync_Recorder_Disarm();
	AutoTest_Scenario_Cleared();

	int index;

	Scen->UniqueID = 1000 * 1000;

	// The objects of the game taken down draw random numbers as they go. The next game already has its seed, so its
	// numbers are put back once they are gone.
	Random2Class const random = Scen->RandomNumber;

	PlayerPtr = NULL;
	Watch_View_Reset();
	Camera_Moves_Reset();
	Watch_Stats_Reset();

	Scen->Reset();
	Scen->Special.Init();
	// A recording under playback has already put its own flags here.
	if (!Session.Play) {
		Special.Forget_Last_Game();
	}
	TutorialText.Clear_Overrides();

	IonStormClass::Ion_Storm_End();

	for (index = AbstractTypes.Count() - 1; index >= 0; index--) {
		AbstractTypeClass * abstype = AbstractTypes[index];
		if (abstype->What_Am_I() == RTTI_ISOTILETYPE) {
			AbstractTypes.Delete_Index(index);
		}
	}
	Delete_All_Objects();
	TechnoClass::DrainsExist = false;
	TechnoClass::AirstrikesExist = false;
	SuperClass::ChargeDrainsExist = false;

	// Beacons are not saved, so a load or a new scenario starts with none.
	Beacons.Clear();

	// No message or chat line of the last game is carried into the next.
	Session.Messages.Clear();
	Message_Board_Clear();

	// The planning hints show again in each scenario, as gamemd's Clear_Scenario resets them.
	Map.Reset_Planning_Hints();

	Reset_Selection_Filters();
	for (index = 0; index < IsometricTileTypes.Count(); index++) {
		AbstractTypes.Add(IsometricTileTypes[index]);
	}

	Map.Free_Cells();

	Map.ZoneConnections.Clear();

	TagClass::Delete_All();

	for (index = 0; index < ARRAY_SIZE(Scen->GlobalFlags); index++) {
		Scen->Set_Global_To(index, false);
	}
	for (auto & [number, variable] : Scen->ExtraVariables[true]) {
		variable.Value = 0;
	}

	delete TacticalMap;
	TacticalMap = new Tactical;
	TacticalMap->Reset_Dirty_Rectangles();

	LightSourceClass::Recalc = false;
	while (Objects.Count()) {
		delete Objects[0];
	}

	LightSourceClass::Recalc = true;

	while (TagTypes.Count()) {
		delete TagTypes[0];
	}

	MapTags.Clear();
	LogicTags.Clear();


	LightSourceClass::Reset();
	IonStormClass::Init();
	LightningStormClass::Clear();
	LastCheerFrame = -100;
	PsychicDominatorClass::Clear();
	IonStormClass::Clear_Special_Lighting();
	RadSiteClass::Clear_All();
	Kamikaze.Clear();
	EMPulseClass::Reset();
	VeinholeMonsterClass::Reset();

	TiberiumClass::Deinit_Tiberium_Spread_System();
	TiberiumClass::Deinit_Tiberium_Growth_System();

	Scen->RandomNumber = random;

	/*
	**	Call everyone's Init routine, except the Map's; for the Map, only call
	**	MapClass::Init, which clears the Cell array.  The Display::Init requires
	**	a Theater argument, and the theater is not known at this point; also, it
	**	would reload MixFiles, which isn't desired.  Display::Read_INI calls its
	**	own Init, which will Init the entire Map hierarchy.
	*/
	Map.PlayRect = Rect(0, 0, 0, 0);
	Map.LocalRect = Rect(0, 0, 0, 0);
	DebugString("Map.Init_Clear()\n");
	Map.Init_Clear();
	DebugString("Logic.Init()\n");
	Logic.Init();

	DebugString("CurrentObjects.Clear()\n");
	CurrentObject.Clear();

	DebugString("Scen->Clear_All_Waypoints()\n");
	Scen->Clear_All_Waypoints();

	DebugString("Init_Campaigns()\n");
	Init_Campaigns();

	if (GasSystem) {
		GasSystem->Clear_System();
		delete GasSystem;
		GasSystem = NULL;
	}

	Scen->UniqueID = 1000 * 1000;

	Set_Speech_State(true);
}


// The world stops at the end of a mission, so no object is left to end its own looping sound.
static void Fade_Out_Sound_Effects(void)
{
	int const FADE_MS = 250;
	Stop_All_Sound_Effects(FADE_MS);
}


/// <summary>
/// Silences a mission that was won or lost before its movie and its score, as gamemd's Do_Win (0x685670) and Do_Lose
/// (0x685DC0) do: the sound effects fade, and the announcer has five seconds to end her line.
/// </summary>
static void End_Mission_Sound(void)
{
	Fade_Out_Sound_Effects();

	int const timeout = TickCount + TIMER_SECOND * 5;
	while (Is_Speaking() && timeout > TickCount) {
		Call_Back();
	}
	Stop_Speaking();
}


/// <summary>
/// Starts the scenario named in Scen in place of the one just played, and gives it what the campaign carries over.
/// </summary>
/// <returns>bool; Did it start? When it did not, the player has been told and the game ends, back to the main menu.</returns>
static bool Continue_With_Scenario(bool briefing)
{
	if (!Start_Scenario(Scen->ScenarioName, briefing, Scen->Campaign)) {
		// The refusal may have cleared the last scenario, the player's house included, so nothing of it can go on.
		GameActive = false;
		return(false);
	}
	Environment.Restore();
	return(true);
}


/***********************************************************************************************
 * Do_Win -- Display winning congratulations.                                                  *
 *                                                                                             *
 *    Perform the win the mission process. This will display any winning movies and the score  *
 *    screen. Followed by the map selection screen and then the load of the new scenario.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1992 JLB : Created.                                                                 *
 *   01/01/1995 JLB : Carries money forward into next scenario.                                *
 *=============================================================================================*/
void Do_Win(void)
{
	Replay_Note_Game_Over(true);
	AutoTest_Game_Over(true);

	if (Session.Has_Peers()) {
		Wait_For_End_Of_Queue();
	}

	ScenarioActive = false;
	TacticalActive = false;

	Scen->ElapsedTimer.Stop();
	if (Rule->PhobosGeneral.IsVariablesSavedAtEnd) {
		Save_Variables_To_Files();
	}
	UI_Stats_Match_Ended(UI_STATS_WON);
	Stop_Ingame_Movie();

	Map.Set_Default_Mouse(MOUSE_NORMAL);
	Hide_Mouse();
	IonStormClass::Stop_Audio();
	Theme.Queue_Song(THEME_QUIET);
	End_Mission_Sound();

	/*
	**	If this is a multiplayer game, clear the game's name so we won't respond
	**	to game queries any more (in Call_Back)
	*/
	if (Session.Type != GAME_NORMAL) {
		Session.GameName[0] = 0;
	}

	/*
	**	Stop here if this is a multiplayer game.
	*/
	if (Session.Type != GAME_NORMAL) {
		if (!Session.Play) {
			Session.GamesPlayed++;

			if (Session.SkipScoreScreen) {
				DebugString("Passing over the score screen.\n");
			} else {
				Multi_Score_Presentation(true);
			}

			Session.CurGame++;
			if (Session.CurGame >= MAX_MULTI_GAMES) {
				Session.CurGame = MAX_MULTI_GAMES - 1;
			}

			// Nothing keeps the machines in step past the score screen, so ESC ends this movie alone.
			MovieSkip::LocalScope local;
			Play_Movie(Scen->WinMovie);
		}

		GameActive = false;
		Show_Mouse();
		return;
	}

	if (!Session.Play && Scen->Campaign != CAMPAIGN_NONE) {
		UI_Mission_Won(Campaign_Progress_Key(Scen->Campaign, Scen->ScenarioName).c_str(), (int)Scen->Difficulty);
	}

	Play_Movie(Scen->WinMovie);

	/*
	**	Do the ending screens only if not playing back a recorded game.
	*/
	if (!Session.Play) {
		/*
		**	If the score presentation should be performed, then do
		**	so now.
		*/
		Keyboard->Clear();

		if (!Scen->IsSkipScore) {
			switch (ScoreClass().Presentation()) {
				case UIMissionScoreChoice::Replay:
					DebugString("Won mission: replay\n");
					if (Continue_With_Scenario(false)) {
						Map.Render();
					}
					return;

				case UIMissionScoreChoice::MainMenu:
					DebugString("Won mission: main menu\n");
					GameActive = false;
					Show_Mouse();
					return;

				default:
					DebugString("Won mission: continue\n");
					break;
			}
		}

		if (Scen->PostScoreMovie != VQ_NONE) {
			Play_Movie(Scen->PostScoreMovie);
		}
		if (Scen->PreMapSelectMovie != VQ_NONE) {
			Play_Movie(Scen->PreMapSelectMovie);
		}

		if (Scen->IsOneTimeOnly) {
			GameActive = false;
			Show_Mouse();
			return;
		}

		/*
		**	If this scenario is flagged as ending the game then print the credits and exit.
		*/
		if (Scen->IsEndOfGame) {
			if (Scen->Campaign != CAMPAIGN_NONE) {
				Play_Movie(Campaigns[Scen->Campaign]->FinalMovie);
			}
			Show_Who_Was_Responsible();
#ifdef _DEMO
			Load_Title_Page("tsdemoss.pcx", true);
			Keyboard->Clear();
			Keyboard->Get();
#endif
			GameActive = false;
			Show_Mouse();
			return;
		}

		/*
		** Hack section.  If it's allied scenario 10, variation A, then skip the
		** score and map selection, don't increment scenario, and set it to
		** variation B.
		*/
		if (Scenario_Is_From_RA2()) {
			// The map names no successor that exists, as Red Alert 2 chooses its next mission outside the map.
			CampaignType const next = Campaign_Next_RA2_Mission();
			if (next == CAMPAIGN_NONE) {
				GameActive = false;
				Show_Mouse();
				return;
			}
			Scen->Campaign = next;
			strcpy(Scen->ScenarioName, Campaigns[next]->ScenarioName);
		} else if (Scen->IsNoMapSel) {
#ifdef _DEMO
			if (Scen->GlobalFlags[1].Value) {
				strcpy(Scen->ScenarioName, Scen->AltNextScenarioName);
			} else {
				strcpy(Scen->ScenarioName, Scen->NextScenarioName);
			}
#else
			Map_Select_Advance(Scen, Scen->Is_Alternate_Next() ? Scen->AltNextScenarioName : Scen->NextScenarioName);
#endif
		} else {
			Show_Mouse();
			Map_Selection(Scen);
			Hide_Mouse();
		}

		Keyboard->Clear();
	}

	Show_Mouse();

	Environment.Store();

	Scen->Scenario++;

	/*
	**	Generate a new scenario filename
	*/
	if (Continue_With_Scenario(true)) {
		Map.Render();
	}
}


// Offers the newest save of a lost mission, a restart at a chosen difficulty or the main menu, until one of them takes.
static void Offer_Lost_Mission(void)
{
	int difficulty = Scen->Difficulty;

	for (;;) {
		FileEntryClass save;
		std::string stamp;
		if (SaveManager.Find_Mission_Save(save)) {
			char date[64];
			char timeofday[64];
			if (LoadOptionsClass::Stamp_Strings(save, date, sizeof(date), timeofday, sizeof(timeofday))) {
				stamp = std::string(date) + "  " + timeofday;
			}
		}

		switch (UI_Mission_Lost_Dialog(Scen->Description, stamp, difficulty)) {
			case UI_MISSION_LOST_LOAD:
				DebugString("Lost mission: load %s\n", save.Filename);
				Keyboard->Clear();
				if (LoadOptionsClass().Load_File(save.Filename)) {
					Map.Render();
					return;
				}
				if (!Load_Left_Game_Unplayable()) {
					WWMessageBox().Process(TXT_ERROR_LOADING_GAME, TXT_OK);
					continue;
				}
				break;

			case UI_MISSION_LOST_RESTART:
				Session.CampaignDifficulty = (DiffType)difficulty;
				Session.CampaignCDifficulty = (DiffType)Opposite_Difficulty(difficulty);
				DebugString("Lost mission: restart at difficulty %d\n", difficulty);
				Keyboard->Clear();
				if (Continue_With_Scenario(false)) {
					Map.Render();
				}
				return;

			default:
				DebugString("Lost mission: main menu\n");
				break;
		}

		GameActive = false;
		return;
	}
}


/***********************************************************************************************
 * Do_Lose -- Display losing comments.                                                         *
 *                                                                                             *
 *    Performs the lose mission processing. This will generally display a "would you like      *
 *    to replay" dialog and then either reload the scenario or set flags such that the main    *
 *    menu will appear.                                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1992 JLB : Created.                                                                 *
 *=============================================================================================*/
void Do_Lose(void)
{
	Replay_Note_Game_Over(false);
	AutoTest_Game_Over(false);

	if (Session.Has_Peers()) {
		Wait_For_End_Of_Queue();
	}

	ScenarioActive = false;
	TacticalActive = false;

	Scen->ElapsedTimer.Stop();
	if (Rule->PhobosGeneral.IsVariablesSavedAtEnd) {
		Save_Variables_To_Files();
	}
	UI_Stats_Match_Ended(UI_STATS_LOST);
	Stop_Ingame_Movie();

	Map.Set_Default_Mouse(MOUSE_NORMAL);
	Hide_Mouse();

	IonStormClass::Stop_Audio();
	Theme.Queue_Song(THEME_QUIET);

	/*
	**	If this is a multiplayer game, clear the game's name so we won't respond
	**	to game queries any more (in Call_Back)
	*/
	if (Session.Type != GAME_NORMAL) {
		Session.GameName[0] = 0;
	}

	End_Mission_Sound();

	/*
	**	Stop here if this is a multiplayer game.
	*/
	if (Session.Type != GAME_NORMAL) {
		if (!Session.Play) {
			Session.GamesPlayed++;

			if (Session.SkipScoreScreen) {
				DebugString("Passing over the score screen.\n");
			} else {
				Multi_Score_Presentation(false);
			}

			Session.CurGame++;

			if (Session.CurGame >= MAX_MULTI_GAMES) {
				Session.CurGame = MAX_MULTI_GAMES - 1;
			}

			MovieSkip::LocalScope local;
			Play_Movie(Scen->LoseMovie);
		}
		GameActive = false;
		Show_Mouse();
		return;
	}

	Play_Movie(Scen->LoseMovie);

	Draw_Menu_Background();
	Show_Mouse();

	if (!Session.Play) {
		Offer_Lost_Mission();
	} else {
		GameActive = false;
	}
}


/// <summary>
/// Ends a cinematic the player only watched. Like an abort it leaves the game loop, but it asks for no confirmation, speaks
/// nothing, shows no score or result and keeps the scenario counter, so nothing about the run is remembered.
/// </summary>
void Do_Cinematic_End(void)
{
	DebugString("AUTOTEST cinematic ended frame %d\n", Frame);
	ScenarioActive = false;
	TacticalActive = false;

	Scen->ElapsedTimer.Stop();
	Stop_Ingame_Movie();
	Unlock_Scenario_Input();
	Keyboard->Clear();

	Map.Set_Default_Mouse(MOUSE_NORMAL);
	IonStormClass::Stop_Audio();
	Fade_Out_Sound_Effects();
	Stop_Speaking();
	Theme.Queue_Song(THEME_QUIET);

	Cinematic_Finished();
	GameActive = false;
}


/***********************************************************************************************
 * Do_Restart -- Handle the restart mission process.                                           *
 *                                                                                             *
 *    This routine is called in the main game loop when the mission must be restarted. This    *
 *    routine will throw away the current game and reload the appropriate mission. The         *
 *    game will "resume" at the start of the mission.                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void Do_Restart(void)
{
	ScenarioActive = false;
	TacticalActive = false;

	Scen->ElapsedTimer.Stop();
	UI_Stats_Match_Ended(UI_STATS_LEFT);
	Stop_Ingame_Movie();

	/*
	**	Start a timer going, before we restart the scenario
	*/
	CDTimerClass<SystemTimerClass> timer;
	timer = TICKS_PER_SECOND * 4;
	IonStormClass::Stop_Audio();
	Theme.Queue_Song(THEME_QUIET);

	Map.Set_Default_Mouse(MOUSE_NORMAL);
	Keyboard->Clear();

	if (!Continue_With_Scenario(false)) {
		return;
	}

	/*
	**	Make sure the message stays displayed for at least 1 second
	*/
	while (timer > 0) {
		Call_Back();
	}
	Keyboard->Clear();

	Map.Render();
}


/// <summary>
/// Handles the player abandoning the mission in progress.
/// The scenario is shut down and the exit acknowledgement is spoken. This routine waits
/// for that speech to finish before letting the game fall back out to the menus.
/// </summary>
void Do_Abort(void)
{
	ScenarioActive = false;
	TacticalActive = false;

	Scen->ElapsedTimer.Stop();
	UI_Stats_Match_Ended(UI_STATS_LEFT);
	Scen->Scenario = 1;

	Stop_Ingame_Movie();
	Keyboard->Clear();

	Map.Set_Default_Mouse(MOUSE_NORMAL);
	IonStormClass::Stop_Audio();
	Theme.Queue_Song(THEME_QUIET);

	Fade_Out_Sound_Effects();
	Stop_Speaking();
	Speak(VOX_CONTROL_EXIT);

	int timeout = TickCount + (TICKS_PER_SECOND * 20);

	while (Is_Speaking() && timeout > TickCount) {
		Call_Back();
	}

	Stop_Speaking();
	GameActive = false;
}


/// <summary>
/// Sets the name of the scenario being played.
/// The name is what the save game system records and what the mission description and
/// briefing text are looked up by.
/// </summary>
/// <remarks>A NULL name is quietly ignored, leaving the previous name in place.</remarks>
void ScenarioClass::Set_Scenario_Name(char const * name)
{
	if (name != NULL) {
		strncpy(ScenarioName, name, sizeof(ScenarioName));
		ScenarioName[ARRAY_SIZE(ScenarioName) - 1] = '\0';
	}
}


/// <summary>
/// Fills the database from the copy of the scenario file the scenario holds.
/// </summary>
/// <returns>What the INI load returned: 0 when nothing loaded.</returns>
static int Load_Held_Scenario_File(CCINIClass & ini, char const * name, bool withdigest)
{
	DebugString("Load_Held_Scenario_File - %s read from the held copy (%d bytes)\n", name, Scen->SourceFile.Size());

	BufferStraw straw(Scen->SourceFile.Data(), Scen->SourceFile.Size());
	return(ini.Load(straw, withdigest, false, name));
}


/// <summary>
/// Fills the database from the scenario file named: from the copy the scenario holds when
/// that is the file, and otherwise from disk, which the scenario then holds in its place
/// where the deployment asked for the file to travel in the save.
/// </summary>
/// <returns>What the INI load returned: 0 when nothing loaded.</returns>
static int Load_Scenario_File(CCINIClass & ini, char const * name, bool withdigest)
{
	if (Scen->SourceFile.Matches(name)) {
		return(Load_Held_Scenario_File(ini, name, withdigest));
	}

	// A replay of a match on a map others may not have holds the map.
	std::vector<char> bytes;
	CCFileClass file(name);
	std::vector<std::uint8_t> const * const held_map = Replay_Map(name);
	if (held_map != NULL) {
		bytes.assign(held_map->begin(), held_map->end());
	} else {
		if (!file.Is_Available() || !file.Open(FileClass::READ)) {
			DebugString("Load_Scenario_File - %s is not available\n", name);
			return(0);
		}

		int size = file.Size();
		if (size > 0) {
			bytes.resize(size);
			int read = file.Read(bytes.data(), size);
			bytes.resize(read > 0 ? read : 0);
		}
		file.Close();
	}

	if (bytes.empty()) {
		return(0);
	}
	DebugString("Load_Scenario_File - %s read from the %s (%d bytes)\n", name, held_map != NULL ? "replay" : "file", (int)bytes.size());

	BufferStraw straw(bytes.data(), (int)bytes.size());
	int result = ini.Load(straw, withdigest, false, file.File_Name());
	if (result != 0 && DeploymentConfig.CarryScenarioFile) {
		Scen->SourceFile.Assign(name, std::move(bytes));
	}
	return(result);
}


bool Load_Running_Scenario_File(CCINIClass & ini)
{
	if (Scen->SourceFile.Size() > 0) {
		return(Load_Held_Scenario_File(ini, Scen->ScenarioName, false) != 0);
	}
	CCFileClass file(Scen->ScenarioName);
	return(file.Is_Available() && ini.Load(file, false) != 0);
}


/// <summary>
/// Fetches the side the local player is presented with: that of the country being played.
/// </summary>
/// <returns>Returns with the player's country's side, or the first side when it has none.</returns>
SideType Side_For_Player(void)
{
	HousesType house = Scen->PlayerHouse;
	if (house >= HOUSE_FIRST && house < HouseTypes.Count() && HouseTypes[house]->Side != SIDE_NONE) {
		return(HouseTypes[house]->Side);
	}
	return(SIDE_FIRST);
}


/// <summary>
/// Finds the side of a map's player house before the map's houses exist. The side comes from the
/// Side= or ParentCountry= of the country the house section names.
/// </summary>
/// <returns>Returns with the side, or SIDE_NONE when the map names none.</returns>
static SideType Side_For_Map_House(CCINIClass const & ini, char const * house)
{
	std::string country = ini.Get_String(house, "Country");
	for (int depth = 0; depth < 8 && !country.empty(); depth++) {
		SideType side = ini.Get_Side(country.c_str(), "Side", SIDE_NONE);
		if (side != SIDE_NONE) {
			return(side);
		}
		HousesType type = HouseTypeClass::From_Name(country.c_str());
		if (type != HOUSE_NONE && HouseTypes[type]->Side != SIDE_NONE) {
			return(HouseTypes[type]->Side);
		}
		country = ini.Get_String(country.c_str(), "ParentCountry");
	}
	return(SIDE_NONE);
}


/// <summary>
/// Fetches the side whose loading backdrop a campaign's missions show. The side is the campaign's CD number when
/// that is 0 or 1; a campaign with a CD number above 1 takes side 1 unless its scenario name contains GDI, and any
/// other campaign takes side 0.
/// </summary>
/// <param name="campaign">The campaign whose mission is loading.</param>
/// <returns>Returns with 0 or 1.</returns>
int Campaign_Load_Side(CampaignClass const & campaign)
{
	int side = campaign.CDNumber;

	if (side > 1) {
		side = 0;
		if (strstr(campaign.ScenarioName, "GDI") == 0) {
			side = 1;
		}
	}

	if (side < 0 || side > 1) {
		side = 0;
	}
	return(side);
}


/// <summary>
/// Fetches the artwork to display while a scenario loads.
/// The picture is chosen to suit the player's side and the current screen resolution, and
/// one of the pair available is taken at random so that the loading screen is not always
/// the same one.
/// </summary>
/// <param name="pos">Filled in with the position the loading text belongs at.</param>
/// <returns>Returns with the filename of the backdrop picture to display.</returns>
char const * Pick_Load_Background_Name(Point2D & pos)
{
	int player = 0;

	if (Session.Type == GAME_NORMAL) {
		if (Scen->Campaign != CAMPAIGN_NONE) {
			player = Campaign_Load_Side(*Campaigns[Scen->Campaign]);
		}
	} else if (Session.PlayerHouse >= HOUSE_FIRST && Session.PlayerHouse < HouseTypes.Count()) {
		player = HouseTypes[Session.PlayerHouse]->Side;
	}

	// Only two sides have loading art, so any other side is shown the first side's.
	if (player < 0 || player > 1) {
		player = 0;
	}

	int choice = (player << 1) + Random_Pick(0, 1);
	return(Load_Background_Name(player, choice, pos));
}


/// <summary>
/// Fetches the loading backdrop of a side at the current screen resolution. The pair of pictures a side has is at
/// choice 0 and 1 for side 0, and 2 and 3 for side 1. A caller that needs no random pick passes choice 0 or 2.
/// </summary>
/// <param name="player">The side, 0 or 1.</param>
/// <param name="choice">Which of the side's two pictures, as 2 times the side plus 0 or 1.</param>
/// <param name="pos">Filled in with the position the loading text belongs at.</param>
/// <returns>Returns with the filename of the backdrop picture.</returns>
char const * Load_Background_Name(int player, int choice, Point2D & pos)
{
	static char _backgrounds[12][13] = {
		"LOAD400C.PCX",
		"LOAD400D.PCX",
		"LOAD400A.PCX",
		"LOAD400B.PCX",
		"LOAD480C.PCX",
		"LOAD480D.PCX",
		"LOAD480A.PCX",
		"LOAD480B.PCX",
		"LOAD600C.PCX",
		"LOAD600D.PCX",
		"LOAD600A.PCX",
		"LOAD600B.PCX"
	};

	if (VisibleRect.Width == 640) {
		if (VisibleRect.Height == 480) {
			if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
				pos = Point2D(440, 189);
			} else {
				pos = Point2D(570, 180);
			}
			if (player == 1) {
				pos += Point2D(-4, 10);
			} else {
				pos += Point2D(-4, 3);
			}

			return(_backgrounds[choice + 4]);
		}
	}

	if (VisibleRect.Width >= 800 && VisibleRect.Height >= 600) {
		if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
			pos = Point2D(550, 236);
		} else {
			pos = Point2D(715, 230);
		}

		int x_adjust = (VisibleRect.Width - 800) / 2;
		int y_adjust = (VisibleRect.Height- 600) / 2;

		pos += Point2D(x_adjust, y_adjust);

		if (player == 1) {
			pos += Point2D(-4, 10);
		} else {
			pos += Point2D(-4, 3);
		}

		return(_backgrounds[choice + 8]);
	}

	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		pos = Point2D(440, 158);
	} else {
		pos = Point2D(570, 155);
	}

	if (player == 1) {
		pos += Point2D(-4, 10);
	} else {
		pos += Point2D(-4, 3);
	}

	return(_backgrounds[choice]);
}


/// <summary>
/// Draws the item each tech secret lab on the map offers.
/// Two labs can draw the same item, and no lab draws when the map has more labs than listed items.
/// </summary>
void Pick_Secret_Lab_Items(void)
{
	if (Are_Ares_Rules()) {
		Pick_Ares_Secret_Lab_Items();
		return;
	}

	int const infantry = Rule->SecretInfantry.Count();
	int const units = Rule->SecretUnits.Count();
	int const total = infantry + units + Rule->SecretBuildings.Count();

	int labs = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->Class->IsSecretLab) {
			labs++;
		}
	}
	if (labs == 0 || labs > total) {
		return;
	}

	int remaining = total;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * lab = Buildings[index];
		if (!lab->Class->IsSecretLab) continue;

		int choice = Random_Pick(0, remaining - 1);
		remaining--;

		TechnoTypeClass const * item = NULL;
		if (choice < infantry) {
			item = Rule->SecretInfantry[choice];
		} else if (choice - infantry < units) {
			item = Rule->SecretUnits[choice - infantry];
		} else {
			item = Rule->SecretBuildings[choice - infantry - units];
		}
		lab->SecretProduct = item;
	}
}


/// <summary>
/// Performs the multiplayer adjustments that must wait for the map.
/// Each side's starting units and any random crates are placed, and everyone is allied
/// with the special house. None of this can be done until every object in the scenario
/// has been read, so it is left until the very end.
/// </summary>
/// <param name="official">Is this one of the maps that shipped with the game?</param>
void Multiplayer_Last_Minute_Fixups(bool official)
{
	Call_Back();

	/*
	**	Units must be created for each house.  If bases are ON, this routine
	**	will create an MCV along with the units; otherwise, it will just create
	**	a whole bunch of units.  Session.Options.UnitCount is the total # of units
	**	to create.
	*/
	if (!Debug_Map) {
		int save_init = ScenarioInit;			// turn ScenarioInit off
		ScenarioInit = 0;
		Create_Units(official);
		ScenarioInit = save_init;				// turn ScenarioInit back on
	}
	Session.Update_Progress(93);
	Call_Back();

	/*
	**	Place crates if random crates are enabled for
	**	this scenario.
	*/
	if (Session.Options.Goodies) {
		int count = std::max(Rule->CrateMinimum, Session.NumPlayers);
		count = std::min(count, Rule->CrateMaximum);
		for (int index = 0; index < count; index++) {
			Map.Place_Random_Crate();
		}
	}
	Call_Back();

	/*
	**	Compute my starting location as the average Coord of all my stuff.
	*/
	Map.Compute_Start_Pos();

	HouseClass * special_hptr = House_From_HousesType(HouseTypeClass::From_Name("Special"));

	for (int i = 0; i < Houses.Count(); i++) {
		Houses[i]->Base.House = Houses[i];

		if (!Houses[i]->IsHuman && !Houses[i]->Class->IsMultiplayPassive) {

			Houses[i]->PickEnemyTimer = Rule->AIHateDelays[Houses[i]->Difficulty];

			int available_money = Houses[i]->Available_Money();
			Houses[i]->Refund_Money((int)((Rule->MultiplayerAICreditMultipliers[Houses[i]->Difficulty] / 100.0) * available_money));
		}

		if (Houses[i]->Class->IsMultiplayPassive) {
			Houses[i]->Class->IsWallOwner = false;
		} else {
			Houses[i]->Class->IsWallOwner = true;
		}

		if (Houses[i] != special_hptr) {
			Houses[i]->Make_Ally(special_hptr);
			special_hptr->Make_Ally(Houses[i]);
		}
	}

	Pick_Secret_Lab_Items();
}


std::optional<std::string> Mission_UI_Text(std::string const & label)
{
	if (!label.empty() && StringTable.Find(label.c_str()) != nullptr) {
		return(StringTable.Find_UTF8(label.c_str()));
	}
	return(std::nullopt);
}


std::string Mission_Label_Text(char const * label, bool log_missing)
{
	if (StringTable.Find(label) == nullptr) {
		if (log_missing) {
			DebugString("Restate: no string table label %s\n", label);
		}
		return(std::string("MISSING:'") + label + "'");
	}
	return(StringTable.Find_UTF8(label));
}


std::string Mission_Database_Briefing_Label(char const * map, bool & has_database)
{
	CCFileClass database(DeploymentConfig.MissionFile.c_str());
	has_database = database.Is_Available();
	if (!has_database) {
		return(std::string());
	}
	CCINIClass missions;
	missions.Load(database, false);
	return(missions.Get_String(Mission_Database_Section(missions, map).c_str(), "Briefing"));
}


std::string Mission_Database_Section(CCINIClass const & missions, char const * map)
{
	if (!missions.Is_Present(map)) {
		auto const plain = [](char const * name) {
			std::string text = Upper(name);
			std::replace(text.begin(), text.end(), '\\', '/');
			return(text);
		};
		std::string const wanted = plain(map);
		for (int index = 0; index < missions.Section_Count(); index++) {
			if (plain(missions.Section_Name(index)) == wanted) {
				return(missions.Section_Name(index));
			}
		}
	}
	return(map);
}


std::string Mission_Ini_Label_Briefing(char const * map)
{
	CCFileClass file("MISSION.INI");
	if (!file.Is_Available()) {
		return(std::string());
	}
	CCINIClass ini;
	ini.Load(file, false);
	return(Mission_UI_Text(ini.Get_String(map, "Briefing")).value_or(std::string()));
}


// Writes a problem found in a map's lines to the debug log.
static void Log_Map_Problem(char const * text)
{
	DebugString("%s", text);
}


// Names the scenario by the string table label its entry in a mission file gives under UIName=, when it gives one.
static void Read_Mission_Name(char const * mission_file)
{
	CCFileClass file(mission_file);
	if (!file.Is_Available()) {
		return;
	}
	CCINIClass missions;
	missions.Load(file, false);
	std::optional<std::string> const name = Mission_UI_Text(missions.Get_String(Scen->ScenarioName, "UIName"));
	if (name.has_value()) {
		UTF8::Copy(Scen->Description, sizeof(Scen->Description), name->c_str());
	}
}


// Adds the mission INI files of the scenario being started to the rules, and reads its name and
// briefing from them.
static void Read_Mission_Files(void)
{
	char buffer[_MAX_FNAME + 8];
	CCINIClass mini;
	CCFileClass cfile;

	if (Session.Type == GAME_NORMAL) {
		_splitpath(Scen->ScenarioName, NULL, NULL, buffer, NULL);
		strcat(buffer, ".INI");
		cfile.Set_Name(buffer);

		// When this is the scenario file itself, a restart must apply what the launch applied.
		if (Scen->SourceFile.Matches(buffer)) {
			Load_Held_Scenario_File(mini, buffer, false);
			Rule->Addition(mini);
		} else if (cfile.Is_Available() == true) {
			mini.Load(cfile, false);
			Rule->Addition(mini);
		}

		cfile.Close();
		if (Scen->RequiredAddOn > ADDON_FIRST) {
			char fname[32];
			sprintf(fname, "MISSION%1d.INI", Scen->RequiredAddOn);
			cfile.Set_Name(fname);
		} else {
			cfile.Set_Name("MISSION.INI");
		}

		if (cfile.Is_Available() == true) {
			mini.Load(cfile, false);

			if (mini.Is_Present(Scen->ScenarioName, "Name")) {
				mini.Get_String(Scen->ScenarioName, "Name", "", Scen->Description, sizeof(Scen->Description));
			}

			if (mini.Is_Present(Scen->ScenarioName, "Briefing")) {
				mini.Get_String(Scen->ScenarioName, "Briefing", "", buffer, sizeof(buffer));

				if (strlen(buffer) > 0) {
					mini.Get_TextBlock(buffer, Scen->BriefingText, sizeof(Scen->BriefingText));
				}
			}
		}

		// Yuri's Revenge names a mission in MISSIONMD.INI and Red Alert 2 in MISSION.INI, and campaign saves take that name.
		if (Scenario_Is_From_RA2()) {
			Read_Mission_Name("MISSION.INI");
		}
		Read_Mission_Name(DeploymentConfig.MissionFile.c_str());
	}

	if (Session.Type == GAME_SKIRMISH) {
		if (Just4Fun) {
			cfile.Close();
			cfile.Set_Name("TMCJ4F.INI");

			if (cfile.Is_Available() == true) {
				mini.Load(cfile, false);
				Rule->Addition(mini);
			}
		}
	}
}


/// <summary>
/// Reads a scenario from the database supplied.
/// This is the workhorse of scenario startup. Whatever scenario was in place is cleared,
/// the theater, side, and rules are prepared, and then every object type in the game is
/// given the chance to read itself in. The loading screen is kept moving throughout, since
/// this can take a while.
/// </summary>
/// <param name="is_mapgen">Is the scenario built by the random map generator?</param>
/// <returns>bool; Was the scenario read successfully?</returns>
ScenarioState Read_Scenario_INI(CCINIClass const & ini, bool is_mapgen)
{
	char buffer[32];

	std::optional<ScenarioInitScope> init(std::in_place);

	Load_Progress_Step("Preparing the terrain...", LOAD_STEP_TERRAIN);
	DebugString("Clearing old scenario\n");
	Clear_Scenario();
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		Commit_Session_Specials();
	}

	// A generated map has no file to hold.
	if (is_mapgen) {
		Scen->SourceFile.Clear();
	}

	if (Session.Type == GAME_NORMAL) {
		Scen->Difficulty = Session.CampaignDifficulty;
		Scen->CDifficulty = Session.CampaignCDifficulty;
		Scen->Special.IsFogOfWar = false;
		Special.IsFogOfWar = false;
	} else {
		Scen->Difficulty = (DiffType)Session.Options.AIDifficulty;
		Scen->CDifficulty = (DiffType)Opposite_Difficulty(Scen->Difficulty);
		Scen->Special.IsFogOfWar = Session.Options.FogOfWar;
		Special.IsFogOfWar = Session.Options.FogOfWar;
	}

	// Outside the branch above because a campaign obeys the launch file too. A scenario
	// can still overrule it through [SpecialFlags].
	Scen->Special.IsScrapMetal = Session.Options.ScrapMetal;
	Special.IsScrapMetal = Session.Options.ScrapMetal;

	char const * const BASIC = "Basic";
	Scen->InitTime = ini.Get_Int(BASIC, "InitTime", 10000);
	bool official = ini.Get_Bool(BASIC, "Official", false);

	if (Session.Type == GAME_NORMAL) {
		Disable_Addon(ADDON_ANY);
		Scen->RequiredAddOn = (AddonType)ini.Get_Int(BASIC, "RequiredAddOn", ADDON_BASE_GAME);
		Set_Required_Addon(Scen->RequiredAddOn);
		if (!Addon_Installed(Scen->RequiredAddOn)) {
			return(ScenarioState::NotRead);
		}
		Enable_Addon(Scen->RequiredAddOn);
	} else {
		Scen->RequiredAddOn = Get_Required_Addon();
	}

	/*
	**
	*/
	Session.Update_Progress(3);
	Swizzler.Discard();

	/*
	**
	*/
	DebugString("Creating new tactical map\n");
	if (TacticalMap != NULL) {
		delete TacticalMap;
	}

	TacticalMap = new Tactical;
	TacticalMap->Set_View_Dimensions(TacticalRect);

	/*
	**
	*/
	DebugString("Initializing Theater\n");
	Scen->Theater = ini.Get_TheaterType("Map", "Theater", THEATER_FIRST);
	Init_Theater(Scen->Theater);

	Session.Update_Progress(30);
	Load_Progress_Step("Reading the rules...", LOAD_STEP_RULES);
	// Reading the types and the map's theater tiles probes for thousands of art files, most of which no folder holds.
	FileProbeScope probes;

	// Clearing the scenario emptied the countries, and the rules are read only after the
	// side's archives are mounted, so the roster is rebuilt before the side is chosen.
	Prepare_Side_Roster();

	if (Session.Type == GAME_NORMAL) {
		ini.Get_String(BASIC, "Player", "GDI", buffer, sizeof(buffer));
		HousesType player = HouseTypeClass::From_Name(buffer);
		Scen->PlayerHouse = player != HOUSE_NONE ? player : HOUSE_FIRST;
	} else {
		Scen->PlayerHouse = Session.PlayerHouse;
	}

	SideType playerside = Side_For_Player();
	if (Session.Type == GAME_NORMAL && HouseTypeClass::From_Name(buffer) == HOUSE_NONE) {
		SideType const mapside = Side_For_Map_House(ini, buffer);
		if (mapside != SIDE_NONE) {
			playerside = mapside;
		}
	}
	DebugString("Calling Prep_For_Side()\n");
	if (Prep_For_Side_Or_First(playerside) == SIDE_NONE) {
		return(ScenarioState::NotRead);
	}
	Scen->PlayerSide = playerside;

	// A launch file's loading picture is kept with the scenario for a restart or a resume.
	if (Session.LoadScreen[0] != '\0') {
		strncpy(Scen->LoadScreen, Session.LoadScreen, sizeof(Scen->LoadScreen));
		Scen->LoadScreen[ARRAY_SIZE(Scen->LoadScreen) - 1] = '\0';
		Scen->LoadScreenX = Session.LoadScreenX;
		Scen->LoadScreenY = Session.LoadScreenY;
	}
	Scen->SpeechSide = playerside;

	/*
	**
	*/
	DebugString("Initializeing Rules\n");
	Rule->Initialize(*RuleINI);
	LoadScreen.Play_Theme();
	Session.Update_Progress(35);
	Call_Back();

	/*
	**
	*/
	if (Session.Type == GAME_NORMAL) {
		Scen->SpeechSide = ini.Get_Side("Basic", "SpeechSide", Scen->SpeechSide);
	}

	/*
	**
	*/
	DebugString("Calling Prep_Speech_For_Side()\n");
	Scen->SpeechSide = Prep_Speech_For_Side_Or_First(Scen->SpeechSide);
	if (Scen->SpeechSide == SIDE_NONE) {
		return(ScenarioState::NotRead);
	}

	/*
	**
	*/
	DebugString("Calling Scen->Read_Global_INI(*RuleINI);\n");
	Scen->Read_Global_INI(*RuleINI);
	Call_Back();

	/*
	**
	*/
	Read_RA2_Mission_Rules(ini);
	DebugString("Calling Rule->Addition() with scenario overrides\n");
	Rule->Addition(ini);
	Limit_RA2_Player_Types(ini);
	DebugString("Finished Rule->Addition() with scenario overrides\n");
	if (Session.Type == GAME_NORMAL) {
		Session.Set_Mission_Options();
	}
	HouseTypeClass::Prepare_RA2_Numbering(ini);
	AutoTest_Require_RA2_Numbering(HouseTypeClass::RA2_Numbering_Loaded());
	MapParse::Begin_Map(Scen->ScenarioName, Log_Map_Problem);
	Check_Map_Rules(Scen->ScenarioName, std::string_view(Scen->SourceFile.Data(), Scen->SourceFile.Size()), DeploymentConfig.RulesFile.c_str());
	TutorialText.Read_Overrides(ini);
	AutoTest_Rules_Read();
	Session.Update_Progress(45);

	/*
	**	Init the Scenario CRC value
	*/
	ScenarioCRC = 0;
#ifdef TOFIX
	len = strlen(buffer);
	for (int i = 0; i < len; i++) {
		val = (unsigned char)buffer[i];
		Add_CRC(&ScenarioCRC, (unsigned int)val);
	}
#endif

	Load_Progress_Step("Reading the map...", LOAD_STEP_MAP);

	/*
	**	Read in the specific information for each of the house types.  This creates
	**	the houses of different types.
	*/
	if (Session.Type == GAME_NORMAL) {
		DebugString("Reading in scenario house types\n");
		HouseClass::Read_All(ini);
	}
	Session.Update_Progress(50);

	/*
	**
	*/
	if (Scen->Read_INI(ini) == false) {
		return(ScenarioState::NotRead);
	}

	Session.Update_Progress(58);

	/*
	**
	*/
	// Skirmish never calls Commit_Session_Specials, so a non-campaign session with the bridge option off
	// turns DestroyableBridges off here, after the map's [SpecialFlags] are read.
	if (Session.Type != GAME_NORMAL && !Session.Options.BridgeDestruction) {
		Special.IsDestroyBridges = Session.Options.BridgeDestruction;
	}
	// Set both ways, so a truce of an earlier match does not stay.
	if (Session.Type == GAME_SKIRMISH) {
		Special.IsHarvesterImmune = Session.Options.HarvTruce;
	}
	Special.Apply_To_Game();

	Call_Back();

	/*
	**	Read the Waypoint entries.
	*/
	Scen->Read_Waypoints(ini);

	// The preview and the start positions read the limit, a generated map's included.
	StartWaypointLimit = Start_Waypoint_Count(ini.Get_Int("Basic", "StartWaypoints", DEFAULT_START_WAYPOINTS));
	Scen->Phobos.Read(ini);

	// Owners are resolved as objects are read, so start positions are settled ahead of them.
	if (Session.Type != GAME_NORMAL && !is_mapgen && !Debug_Map) {
		CoopHumanStartSpots = ini.Get_Int("Header", "NumCoopHumanStartSpots", 4);
		Assign_Start_Positions(official);
		Read_Spawn_Houses(ini);
	}

	/*
	**	Read in the team-type data. The team types must be created before any
	**	triggers can be created.
	*/
	TeamTypeClass::Read_All(AIINI, SCOPE_GLOBAL);
	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		TeamTypeClass::Read_All(FSAIINI, SCOPE_GLOBAL);
	}
	TeamTypeClass::Read_All(ini, SCOPE_LOCAL);

	/*
	**
	*/
	ScriptTypeClass::Read_All(AIINI, SCOPE_GLOBAL);
	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		ScriptTypeClass::Read_All(FSAIINI, SCOPE_GLOBAL);
	}
	ScriptTypeClass::Read_All(ini, SCOPE_LOCAL);
	TeamTypeClass::Ensure_Scripts_If_No_Script_Types();

	/*
	**
	*/
	TaskForceClass::Read_All(AIINI, SCOPE_GLOBAL);
	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		TaskForceClass::Read_All(FSAIINI, SCOPE_GLOBAL);
	}
	TaskForceClass::Read_All(ini, SCOPE_LOCAL);

	/*
	**	Read in the trigger data. The triggers must be created before any other
	**	objects can be initialized.
	*/
	TriggerTypeClass::Read_All(ini);
	TagTypeClass::Read_All(ini);
	TeamTypeClass::Ensure_Task_Forces();

	AITriggerTypeClass::Read_All(AIINI, SCOPE_GLOBAL);
	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		AITriggerTypeClass::Read_All(FSAIINI, SCOPE_GLOBAL);
	}
	AITriggerTypeClass::Read_All(ini, SCOPE_LOCAL);

	Session.Update_Progress(60);

	/*
	**	Read in the map control values. This includes dimensions
	**	as well as theater information.
	*/
	if (!Map.Read_INI(ini)) {
		return(ScenarioState::TerrainDamaged);
	}
	// A mod lobby's "No Spawn Previews" option empties the [Header] entries that place the starts, which removes them from the
	// merged map; the load screen then shows no start marks.
	bool const show_starts = Session.Options.LobbyChoice.empty() || Stock_Lobby_Mode(Session.Options.LobbyChoice) >= 0 || !ini.Is_Present("Header") || ini.Is_Present("Header", "NumberStartingPoints");
	if (!show_starts) {
		DebugString("[LoadScreen] The map shows no start positions.\n");
	}
	LoadScreen.Show_Start_Positions(show_starts);
	Call_Back();

	/*
	**
	*/
	TubeClass::Read_INI(ini);

	BuildingTypeClass::Post_Read_Tile_Fixup();

	Map.Flag_To_Redraw(GS_REDRAW_ALL);

	Session.Update_Progress(70);

	Call_Back();
	Load_Progress_Step("Placing objects...", LOAD_STEP_OBJECTS);

	/*
	**	Read in any normal overlay objects.
	*/
	OverlayClass::Read_INI(ini);
	Call_Back();

	/*
	**
	*/
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr) {
		cptr->Remove_Steep_Slope_Tiberium();
		cptr->Recalc_Attributes();
		cptr = Map.Iterate();
	}

	/*
	**
	*/
	OverlayClass::Post_Read_Vein_Fixups();

	/*
	**	Read in and place the 3D terrain objects.
	*/
	TerrainClass::Read_INI(ini);
	Call_Back();

	/*
	**
	*/
	VeinholeMonsterClass::Init_Vein_Growth_System(true);
	TiberiumClass::Init_Tiberium_Growth_System();
	TiberiumClass::Init_Tiberium_Spread_System();
	Session.Update_Progress(72);

	/*
	**
	*/
	Map.Compute_Radar_Image();

	/*
	**	Read in and place the units (all sides).
	*/
	UnitClass::Read_INI(ini);
	Call_Back();
	Session.Update_Progress(74);

	AircraftClass::Read_INI(ini);
	Call_Back();

	/*
	**	Read in and place the infantry units (all sides).
	*/
	InfantryClass::Read_INI(ini);
	Call_Back();
	Session.Update_Progress(76);

	LightSourceClass::Recalc = false;

	/*
	**	Read in and place all the buildings on the map.
	*/
	BuildingClass::Read_INI(ini);
	Call_Back();
	Session.Update_Progress(78);

	LightSourceClass::Recalc = true;

	Call_Back();

	/*
	**	Read in any smudge overlays.
	*/
	SmudgeClass::Read_INI(ini);
	Call_Back();

	Load_Progress_Step("Preparing the battlefield...", LOAD_STEP_BATTLEFIELD);
	Read_Mission_Files();

	Session.Update_Progress(82);
	Call_Back();

	/*
	**	Perform a final overpass of the map. This handles smoothing of certain
	**	types of terrain (tiberium).
	*/
	Map.Overpass();

	Session.Update_Progress(86);
	Call_Back();

	Session.Update_Progress(90);
	Call_Back();

	/*
	**	Multi-player last-minute fixups:
	**	- If bases are disabled, create the scenario dynamically
	**	- Remove any flag spot overlays lying around
	**	- If capture-the-flag is enabled, assign flags to cells.
	*/
	if (Session.Type != GAME_NORMAL && !is_mapgen) {
		Multiplayer_Last_Minute_Fixups(ini.Get_Bool(BASIC, "Official", false));
	}

	Call_Back();

	Swizzler.Resolve();

	Session.Update_Progress(96);
	Call_Back();

	Process_Deferred_Deletion();

	if (Session.Type != GAME_NORMAL) {
		Scen->Special = Special;
	}

	/*
	**	Return with flag saying that the scenario file was read.
	*/
	init.reset();

	int save_init = ScenarioInit;
	ScenarioInit = 0;
	BuildingClass::Init_All_Laser_Fences();
	ScenarioInit = save_init;

	Session.Update_Progress(98);
	Call_Back();

	Map.Clear_Background_Stack();

	if (Scen->Special.IsFogOfWar) {
		Map.Init_Fog_System();
	}

	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->IsObserver) {
			Map.Reveal_The_Map(Houses[index], true);
		}
	}

	if (Session.Type != GAME_NORMAL && PlayerPtr->IsObserver) {
		PlayerPtr->Become_ObiWan();
	}

	RadarEventClass::Clear();

	Map.Complete_Radar_Refresh();

	return(ScenarioState::Ok);
}


/***********************************************************************************************
 * Write_Scenario_INI -- Write the scenario INI file.                                          *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      root      root filename for the scenario                                               *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *   05/11/1995 JLB : Updates movie data.                                                      *
 *=============================================================================================*/
void Write_Scenario_INI(char const * fname, bool mplayer)
{
	CCINIClass ini;

	/*
	**	Preload the old scenario if it is present because there may
	**	be some fields in the INI that are processed but not written
	**	out. Preloading the scenario will preserve these manually
	**	maintained entries.
	*/
	if (Debug_Map) {
		if (CCFileClass(fname).Is_Available()) {
			CCFileClass cfile(fname);
			ini.Load(cfile, true);
		}
	}

	Scen->Write_INI(ini, mplayer);

	if (mplayer) {
		if (RandomMapGen.MapPreview != NULL && RandomMapGen.MapPreview->Get_Preview_Surface() != NULL) {
			RandomMapGen.MapPreview->Write_INI(ini);
		} else {
			MapPreviewClass map_preview;
			map_preview.Create_Preview();
			map_preview.Write_INI(ini);
		}
	} else {
		HouseClass::Write_All(ini);
	}
	Map.Write_INI(ini);
	TerrainClass::Write_INI(ini);
	UnitClass::Write_INI(ini);
	InfantryClass::Write_INI(ini);
	AircraftClass::Write_INI(ini);
	BuildingClass::Write_All(ini);
	OverlayClass::Write_INI(ini);
	SmudgeClass::Write_INI(ini);
	TubeClass::Write_INI(ini);

	if (!mplayer || Debug_Map) {
		ScriptTypeClass::Write_All(ini, SCOPE_LOCAL);
		TaskForceClass::Write_All(ini, SCOPE_LOCAL);
		TeamTypeClass::Write_All(ini, SCOPE_LOCAL);
		AITriggerTypeClass::Write_All(ini, SCOPE_LOCAL);
	}

	TriggerTypeClass::Write_All(ini);
	TagTypeClass::Write_All(ini);

	RawFileClass rawfile(fname);
	ini.Save(rawfile, true);
}


/// <summary>
/// Fetches the node describing one seat of the match. The player list is in each machine's
/// own order, so a seat is found by the house it was assigned, not by position.
/// </summary>
/// <returns>The node describing that seat, or NULL if the match does not hold it.</returns>
static NodeNameType * Seated_Node(int seat)
{
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (Session.Players[i]->Player.ID == seat) {
			return(Session.Players[i]);
		}
	}

	for (int i = 0; i < Session.Computers.Count(); i++) {
		if (Session.Computers[i]->Player.ID == seat) {
			return(Session.Computers[i]);
		}
	}

	return(NULL);
}


/// <summary>
/// Makes the playing houses of one kind allies of each other: the people, the computer players, or both.
/// </summary>
static void Ally_Players_By_Kind(bool humans, bool computers)
{
	for (int first = 0; first < Houses.Count(); first++) {
		HouseClass * housep = Houses[first];
		if (housep->IsObserver || housep->Class->IsMultiplayPassive) {
			continue;
		}
		for (int second = first + 1; second < Houses.Count(); second++) {
			HouseClass * other = Houses[second];
			if (other->IsObserver || other->Class->IsMultiplayPassive || housep->Is_Human_Player() != other->Is_Human_Player()) {
				continue;
			}
			if (housep->Is_Human_Player() ? humans : computers) {
				housep->Make_Ally(other);
				other->Make_Ally(housep);
			}
		}
	}
}


/// <summary>
/// Puts the computer players a co-op map seats as the people's allies on the people's team, with each other, and, when the
/// mod keeps the enemies together, the other computer players on one team.
/// </summary>
static void Ally_Computer_Seats(LobbyLayoutType const & layout)
{
	if (layout.Allies.empty()) {
		return;
	}
	std::vector<HouseClass *> allies;
	std::vector<HouseClass *> enemies;
	for (int seat = 0; seat < Session.Computers.Count(); seat++) {
		NodeNameType const * node = Session.Computers[seat];
		if (node->Player.IsObserver || node->Player.ID < 0 || node->Player.ID >= Houses.Count()) {
			continue;
		}
		(seat < (int)layout.Allies.size() ? allies : enemies).push_back(Houses[node->Player.ID]);
	}
	auto const join = [](HouseClass * first, HouseClass * second) {
		first->Make_Ally(second);
		second->Make_Ally(first);
	};
	for (std::size_t first = 0; first < allies.size(); first++) {
		for (int person = 0; person < Houses.Count(); person++) {
			if (Houses[person]->Is_Human_Player() && !Houses[person]->IsObserver) {
				join(allies[first], Houses[person]);
			}
		}
		for (std::size_t second = first + 1; second < allies.size(); second++) {
			join(allies[first], allies[second]);
		}
	}
	for (std::size_t first = 0; layout.EnemiesAllied && first < enemies.size(); first++) {
		for (std::size_t second = first + 1; second < enemies.size(); second++) {
			join(enemies[first], enemies[second]);
		}
	}
}


/***********************************************************************************************
 * Assign_Houses -- Assigns multiplayer houses to various players                              *
 *                                                                                             *
 * This routine assigns all players to a multiplayer house slot; it forms network connections  *
 * to each player.  The Connection ID used is the value for that player's HousesType.          *
 *                                                                                             *
 * PlayerPtr is also set here.                                                                 *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      This routine assumes the 'Players' vector has been properly filled in with players'    *
 *      names, addresses, color, etc.                                                          *
 *      Also, it's assumed that the HouseClass's have all been created & initialized.          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/09/1995 BRR : Created.                                                                 *
 *   07/14/1995 JLB : Records name of player in house structure.                               *
 *=============================================================================================*/
void Assign_Houses(void)
{
	int i;
	HousesType pref_house;

	//------------------------------------------------------------------------
	// Initialize
	//------------------------------------------------------------------------
	bool color_used[LAUNCH_COLOR_MAX];
	for (i = 0; i < ARRAY_SIZE(color_used); i++) {
		color_used[i] = false;
	}

	bool assigned[MAX_NETWORK_PLAYERS];
	for (i = 0; i < MAX_NETWORK_PLAYERS; i++) {
		assigned[i] = false;
	}

//	DebugString( "Assign_Houses()\n" );
	//------------------------------------------------------------------------
	// Assign each player in 'Players' to a multiplayer house.  Players will
	// be sorted by their chosen color value (this value must be unique among
	// all the players).
	//------------------------------------------------------------------------
	for (i = 0; i < Session.Players.Count(); i++) {

		//.....................................................................
		// Find the player with the lowest color index
		//.....................................................................
		int index = -1;
		int lowest_color = -1;
		for (int j = 0; j < Session.Players.Count(); j++) {
			//..................................................................
			// If we've already assigned this house, skip it.
			//..................................................................
			if (!assigned[j] && (lowest_color == -1 || Session.Players[j]->Player.Color < lowest_color)) {
				lowest_color = Session.Players[j]->Player.Color;
				index = j;
			}
		}
		assigned[index] = true;

		NodeNameType * player = Session.Players[index];

		//.....................................................................
		// Mark this player as having been assigned.
		//.....................................................................
		color_used[player->Player.Color] = true;

		/*
		**	Assign the lowest-color'd player to the next available slot in the
		**	HouseClass array.
		*/
		HouseClass * housep = new HouseClass(HouseTypes[player->Player.House]);

		housep->IniName = player->Name;
		housep->IsHuman = true;
		housep->Init_Data(player->Player.Color, (HousesType)player->Player.House, Session.Options.Credits);

		housep->CustomColor = player->Player.CustomColor;
		housep->Scheme = Session.Scheme_For_Color(player->Player.Color, player->Player.CustomColor);
		housep->Initialize_Radar_Color();

		if (index == 0) {
			PlayerPtr = housep;
			PlayerPtr->IsPlayerControl = true;
		}

		/*
		**	Convert the build level into an actual tech level to assign to the house.
		**	There isn't a one-to-one correspondence.
		*/
		housep->Control.TechLevel = BuildLevel;

		housep->Assign_Handicap(DIFF_NORMAL);

		housep->SpawnWaypoint = player->Player.SpawnChoice;
		// A computer may take the house over.
		housep->ComputerAI = Session.Options.ComputerAI.All;

		if (player->Player.IsObserver) {
			housep->IsObserver = true;
			housep->IsDefeated = true;
		}

		//.....................................................................
		// Record where we placed this player
		//.....................................................................
		player->Player.ID = housep->HeapID;

//		DebugString( "Assigned ID of %i to %s\n", house, player->Name );
	}

	// A computer player is given one of the countries the lobby offers, by their selection weights (Ares).
	DynamicVectorClass<HousesType> playable;
	std::vector<int> weights;
	for (int country = HOUSE_FIRST; country < HouseTypes.Count(); country++) {
		if (HouseTypes[country]->IsMultiplay) {
			playable.Add((HousesType)country);
			HouseTypeClass const * type = HouseTypes[country];
			weights.push_back(type->AIRandomSelectionWeight >= 0 ? type->AIRandomSelectionWeight : type->RandomSelectionWeight);
		}
	}
	int const weight_total = ObjectKeyRules::Weight_Total(weights);

	//------------------------------------------------------------------------
	// Now assign computer players to the remaining houses.
	//------------------------------------------------------------------------
	for (i = Session.Players.Count(); i < Session.Players.Count() + Session.Options.AIPlayers; i++) {

		/*
		 * A launch file may have seated this computer player. Anything it left unnamed the game
		 * picks, as it does for a game set up from the menu.
		 */
		int seatnum = i - Session.Players.Count();
		NodeNameType * seat = seatnum < Session.Computers.Count() ? Session.Computers[seatnum] : NULL;

		// With every weight 1 the pick draws exactly as an unweighted one; with every weight 0 it is unweighted.
		pref_house = HOUSE_FIRST;
		if (playable.Count() > 0) {
			if (weight_total > 0) {
				pref_house = playable[ObjectKeyRules::Weighted_Index(weights, Random_Pick(0, weight_total - 1))];
			} else {
				pref_house = playable[Random_Pick(0, playable.Count() - 1)];
			}
		}
		if (seat != NULL && seat->Player.House != -1) {
			pref_house = (HousesType)seat->Player.House;
		}

		// Pick a color for this house; keep looping until we find one.
		int color = -1;
		bool pool_free = false;
		for (int candidate = 0; candidate < Lobby_Color_Count(); candidate++) {
			pool_free = pool_free || !color_used[candidate];
		}
		if (pool_free) {
			for (;;) {
				color = Random_Pick(0, Lobby_Color_Count() - 1);
				if (color_used[color] == false) {
					break;
				}
			}
		} else {
			// A match of more houses than the lobby has colors takes the next unused one.
			for (color = 0; color < Match_Color_Count() - 1 && color_used[color]; color++) {
			}
		}

		/*
		 * A seated color is taken as written, repeats included: a cooperative team shares one.
		 */
		unsigned int custom = 0;
		if (seat != NULL && seat->Player.Color != -1) {
			color = seat->Player.Color;
			custom = seat->Player.CustomColor;
		}
		color_used[color] = true;

		/*
		**	Set up the house
		*/
		HouseClass * housep = new HouseClass(HouseTypes[pref_house]);

		housep->Control.TechLevel = BuildLevel;
		housep->IsHuman = false;

		housep->Init_Data(color, pref_house, Session.Options.Credits);
		housep->CustomColor = custom;
		housep->Scheme = Session.Scheme_For_Color(color, custom);
		housep->Initialize_Radar_Color();
		housep->IniName = (seat != NULL && seat->Name[0] != '\0') ? seat->Name : Fetch_String(TXT_COMPUTER);

		// A computer seat with allies makes this a team game, which Computer_Paranoid skips.
		if (seat != NULL && seat->Player.AlliesMask != 0) {
			Scen->TeamsPresent = true;
		}

		if (Session.Type != GAME_NORMAL) {
			housep->IQ = Rule->MaxIQ;
		}

		DiffType difficulty = Scen->CDifficulty;
		if (seat != NULL && seat->Player.Handicap >= 0) {
			difficulty = (DiffType)seat->Player.Handicap;
		}
		if (Session.Players.Count() > 1 && Rule->IsCompEasyBonus && difficulty > DIFF_EASY) {
			difficulty = (DiffType)(difficulty - 1);
		}
		housep->Assign_Handicap(difficulty);
		housep->ComputerAI = Session.Options.ComputerAI.For_Seat(seatnum);
		housep->PlayStyle = Play_Style_Drawn(Session.Options.ComputerAI.Style_For_Seat(seatnum), static_cast<unsigned int>(Seed), seatnum);

		if (seat != NULL) {
			housep->SpawnWaypoint = seat->Player.SpawnChoice;
			seat->Player.ID = housep->HeapID;
		}
	}

	// A seat's mask names other seats, not the houses they became. An observer takes no side.
	int seated = Session.Players.Count() + Session.Computers.Count();
	for (int seatnum = 0; seatnum < seated; seatnum++) {
		NodeNameType * node = Seated_Node(seatnum);
		if (node == NULL || node->Player.AlliesMask == 0 || node->Player.IsObserver) {
			continue;
		}

		for (int target = 0; target < seated; target++) {
			if (target == seatnum || (node->Player.AlliesMask & (1u << target)) == 0) {
				continue;
			}

			NodeNameType * other = Seated_Node(target);
			if (other != NULL && !other->Player.IsObserver) {
				Houses[node->Player.ID]->Make_Ally(Houses[other->Player.ID]);
			}
		}
	}

	/*
	 * A Cooperative match puts every person on one side and every computer player on another
	 * (gamemd's AllyTeams for that mode, slot 34 at 0x5C3220).
	 */
	if (MPMode_Is_Cooperative()) {
		Ally_Players_By_Kind(true, true);
	}

	// gamemd's network lobby starts every computer player on one team. Our lobbies give theirs none, which the mode does
	// not allow.
	if (Stock_Lobby_Allies_Computers()) {
		Ally_Players_By_Kind(false, true);
	}

	// A co-op or challenge map of a mod's lobby seats the people as one team, and its computer seats as another unless
	// the mod says each plays alone.
	LobbyLayoutType const layout = Mod_Lobby_Session_Layout();
	if (layout.Coop) {
		// Marked first: online, a person's new alliance regroups the computer players unless the game has teams, which
		// would put a computer player on the people's team back with the enemy.
		Scen->TeamsPresent = true;
		Ally_Players_By_Kind(true, layout.EnemiesAllied && layout.Allies.empty());
		Ally_Computer_Seats(layout);
	}

	for (char const * name : {"Neutral", "Special"}) {
		HouseTypeClass * type = Find_Type<HouseTypeClass>(HouseTypes, name);
		if (type != NULL) {
			HouseClass * house = new HouseClass(type);
			house->Scheme = Fetch_Scheme_Index_By_Name("LightGrey", NUM_INTENSITY_LEVELS);
			house->Initialize_Radar_Color();
		}
	}
}


// The numbered starts the houses hold.
static std::vector<StartCandidate> Held_Starts(void)
{
	std::vector<StartCandidate> held;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->SpawnWaypoint >= 0) {
			Cell const cell = Scen->Get_Waypoint_Cell(Houses[index]->SpawnWaypoint);
			held.push_back({cell.X, cell.Y, false});
		}
	}
	return(held);
}


// Can a vehicle drive between this cell and one of the starts? A start on ground no vehicle can stand on is left out, and without any other
// start every cell will do. The movement zones must be those of the loaded terrain.
static bool Reaches_A_Start(std::vector<StartCandidate> const & held, Cell const & start)
{
	constexpr int NO_ZONE = 0xFFFF;

	bool asked = false;
	for (StartCandidate const & other : held) {
		Cell const cell(other.X, other.Y);
		if (Map.Get_Cell_Zone(cell, MZONE_NORMAL, false) == NO_ZONE) {
			continue;
		}
		if (Map.Is_Same_Cell_Zone(cell, start)) {
			return(true);
		}
		asked = true;
	}
	return(!asked);
}


/// <summary>
/// Makes up a shortfall of starting locations with random open ground, since a map need not declare
/// a start position for everybody playing.
/// </summary>
/// <param name="waypts">The list of starting locations to append to.</param>
/// <param name="held">The starts held so far; the spots appended are added.</param>
/// <param name="usable">How many of the locations may actually be started from; raised as
/// spots are appended.</param>
/// <param name="wanted">How many are needed. Fewer are appended when the tries run out.</param>
static void Append_Open_Start_Positions(DynamicVectorClass<Cell> & waypts, std::vector<StartCandidate> & held, int & usable, int wanted)
{
	constexpr int TRIES = 100;
	constexpr int MIN_GAP = 16;

	DebugString("Multiplayer start waypoint deficiency - looking for more start positions\n");

	for (int tries = 0; tries < TRIES && usable < wanted; tries++) {
		Cell trycell = Cell(Map.MapRect.X + Random_Pick(10, Map.MapRect.Width - 10), Map.MapRect.Y + 10 + Random_Pick(0, Map.MapRect.Height - 10));

		trycell = Map.Nearby_Location(trycell, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(8, 8));

		// Nearby_Location tests only the anchor cell against the playable area, so the open 8x8
		// block is tested here too. The start is cell 3 along each axis of the block, so a deploy
		// foundation of up to six cells, laid one cell north-west of the start, stays inside it.
		if (trycell != CELL_NONE && Map.In_Local_Radar(Rect(trycell.X, trycell.Y, 8, 8))) {
			Cell const start(trycell.X + 3, trycell.Y + 3);
			StartCandidate const spot{start.X, start.Y, false};
			if (Pick_Start_Candidate({spot}, held, MIN_GAP) < 0 || !Reaches_A_Start(held, start)) {
				continue;
			}
			held.push_back(spot);
			waypts.Add(start);
			usable++;
			DebugString("Random multiplayer start waypoint added at cell %d,%d\n", start.X, start.Y);
		}
	}
}


/// <summary>
/// Can a construction yard deploy from this cell, with a cell to spare on each side? The ground must be level and hold no
/// ore, overlay or object. Is_Clear_To_Build passes every cell while the scenario loads, so it cannot answer this here.
/// </summary>
bool Takes_Start_Building(Cell const & start)
{
	// The yard covers four cells along each axis, from one cell north-west of the start.
	constexpr int FIRST = -2;
	constexpr int LAST = 3;

	int const level = Map[start].Height;
	for (int y = FIRST; y <= LAST; y++) {
		for (int x = FIRST; x <= LAST; x++) {
			Cell const spot(start.X + x, start.Y + y);
			if (!Map.In_Local_Radar(spot)) {
				return(false);
			}
			CellClass const & cell = Map[spot];
			if (cell.Height != level || cell.Ramp != RAMP_NONE || cell.Overlay != OVERLAY_NONE || cell.Cell_Object() != NULL || !::Ground[cell.Land_Type()].Build) {
				return(false);
			}
		}
	}
	return(true);
}


/// <summary>
/// Makes up a shortfall of starting locations in a match of more houses than the eight the old
/// positions served, or where random spots did not do: each house takes the open ground furthest from
/// every start held so far, in land one of the held starts can reach, with ore within sight where the
/// map has any. The search reads the map alone, so every machine settles on the same cells. Fewer cells
/// than wanted are appended when the map has no more room.
/// </summary>
static void Append_Spread_Start_Positions(DynamicVectorClass<Cell> & waypts, std::vector<StartCandidate> & held, int & usable, int wanted)
{
	constexpr int BLOCK = 8;			// The open square a construction yard and its neighbours need.
	constexpr int GRID = 2;				// Spacing of the cells looked at.
	constexpr int START_IN_BLOCK = 3;	// The start is cell 3 along each axis of the block.
	constexpr int ORE_REACH = 12;

	std::vector<StartCandidate> candidates;
	for (int y = Map.MapRect.Y; y + BLOCK <= Map.MapRect.Y + Map.MapRect.Height; y += GRID) {
		for (int x = Map.MapRect.X; x + BLOCK <= Map.MapRect.X + Map.MapRect.Width; x += GRID) {
			Cell const corner(x, y);
			if (!Map.In_Local_Radar(Rect(x, y, BLOCK, BLOCK)) || !Map.Is_Clear_To_Move(corner, BLOCK, BLOCK, SPEED_TRACK, -1, MZONE_NORMAL, -1, false, false)) {
				continue;
			}

			Cell const start(x + START_IN_BLOCK, y + START_IN_BLOCK);
			if (!Takes_Start_Building(start) || !Reaches_A_Start(held, start)) {
				continue;
			}

			bool ore = false;
			for (int oy = -ORE_REACH; oy <= ORE_REACH && !ore; oy++) {
				for (int ox = -ORE_REACH; ox <= ORE_REACH && !ore; ox++) {
					Cell const nearby(start.X + ox, start.Y + oy);
					ore = Map.In_Radar(nearby) && Map[nearby].Tiberium_Value() > 0;
				}
			}
			candidates.push_back({start.X, start.Y, ore});
		}
	}

	while (usable < wanted) {
		int const pick = Pick_Start_Candidate(candidates, held, BLOCK);
		if (pick < 0) {
			DebugString("Multiplayer start positions: the map has room for no more than %d further houses\n", usable);
			return;
		}
		Cell const start(candidates[pick].X, candidates[pick].Y);
		held.push_back(candidates[pick]);
		waypts.Add(start);
		usable++;
		DebugString("Spread multiplayer start added at cell %d,%d%s\n", start.X, start.Y, candidates[pick].Ore ? " near ore" : "");
	}
}


/// <summary>
/// Takes a house out of the match when the map has no ground left to start it on, and says so.
/// </summary>
static void Seat_Out_For_No_Room(HouseClass * housep)
{
	housep->IsObserver = true;
	housep->IsDefeated = true;
	DebugString("House %s has no start position left on this map and sits out\n", (char const *)housep->IniName);
	char text[128];
	std::snprintf(text, sizeof(text), "The map has no room for %s; it sits out.", Session.Shown_Name(housep).c_str());
	Session.Messages.Add_Message(NULL, 0, text, House_Display_Scheme(PlayerPtr), TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), TICKS_PER_SECOND * 10);
}


/// <summary>
/// Allies the house with whoever the section names: a spawn house, or every playing house
/// of a country. One way, as a campaign house record is.
/// </summary>
static void Read_Spawn_House_Allies(CCINIClass const & ini, char const * hname, HouseClass * housep)
{
	char buffer[128];
	if (ini.Get_String(hname, "Allies", "", buffer, sizeof(buffer)) == 0) {
		return;
	}

	for (char * name = strtok(buffer, ","); name != nullptr; name = strtok(nullptr, ",")) {
		name = strtrim(name);

		int spawn_waypoint = Spawn_House_Waypoint(name);
		if (spawn_waypoint != -1) {
			HouseClass * ally = House_At(spawn_waypoint);
			if (ally != nullptr && ally != housep) {
				housep->Make_Ally(ally);
			}
			continue;
		}

		HousesType country = HouseTypeClass::From_Name(name);
		if (country == HOUSE_NONE) {
			DebugString("[%s] Allies names %s, which is neither a country nor a spawn house\n", hname, name);
			continue;
		}
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * ally = Houses[index];
			if (ally != housep && !ally->IsObserver && ally->Class->House == country) {
				housep->Make_Ally(ally);
			}
		}
	}
}


/// <summary>
/// Reads what a scenario wrote for each held start position: the base plan the computer
/// follows when the scenario asks for it, and the alliances the house starts with.
/// </summary>
static void Read_Spawn_Houses(CCINIClass const & ini)
{
	for (int spawn_waypoint = 0; spawn_waypoint < SPAWN_HOUSE_COUNT; spawn_waypoint++) {
		char const * section = Spawn_House_Name(spawn_waypoint);
		HouseClass * housep = House_At(spawn_waypoint);
		if (housep == nullptr || !ini.Section_Present(section)) {
			continue;
		}

		if (Scen->IsMPAIBaseNodes) {
			housep->Base.Read_INI(ini, section);
			housep->Base.House = housep;
			DebugString("House %s at waypoint %d follows the [%s] base plan (%d nodes)\n", (char const *)housep->IniName, spawn_waypoint, section, housep->Base.Nodes.Count());
		}

		Read_Spawn_House_Allies(ini, section, housep);
	}
}


/// <summary>
/// Settles which numbered start position each playing house holds, from the waypoints the map
/// declares. A house that named a position keeps it while it is free; the rest draw, the first
/// at random and each after it the position furthest from those already held. A house left
/// over when the positions run out holds none until the loaded map can offer open ground.
/// </summary>
/// <param name="official">Is this one of the maps that shipped with the game?</param>
/// <remarks>Calling this again leaves every house that already holds a position alone.</remarks>
static void Assign_Start_Positions(bool official)
{
	static_assert(SPAWN_HOUSE_COUNT == DEFAULT_START_WAYPOINTS, "a spawn house names a multiplayer start position");

	/*
	 * Only a playing house holds a position, whatever a launch file wrote for a spectator's seat.
	 */
	int playing = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (housep->IsObserver || housep->Class->IsMultiplayPassive) {
			housep->SpawnWaypoint = -1;
		} else {
			playing++;
		}
	}

	/*
	 * A seat that named a position by number makes every declared waypoint eligible. Otherwise
	 * an official map is trusted to have placed waypoint 0 onward for as many as play, and
	 * nothing past that run is drawn from; any other map offers every waypoint it placed.
	 */
	bool choices = false;
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (!Session.Players[i]->Player.IsObserver && Session.Players[i]->Player.SpawnChoice >= 0) {
			choices = true;
		}
	}
	for (int i = 0; i < Session.Computers.Count(); i++) {
		if (!Session.Computers[i]->Player.IsObserver && Session.Computers[i]->Player.SpawnChoice >= 0) {
			choices = true;
		}
	}

	int const limit = StartWaypointLimit;
	int look_for = limit;
	if (official && !choices) {
		int placed = 0;
		while (placed < limit && Scen->Is_Valid_Waypoint(placed)) {
			placed++;
		}
		look_for = std::max(placed, playing);
	}

	bool open[MAX_START_WAYPOINTS];
	bool held[MAX_START_WAYPOINTS];
	for (int spot = 0; spot < limit; spot++) {
		open[spot] = spot < look_for && Scen->Is_Valid_Waypoint(spot);
		held[spot] = false;
	}

	/*
	 * A house that named a position holds it before anybody draws. When two name the same one,
	 * the first keeps it and the other draws as though it had named none.
	 */
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		int spot = housep->SpawnWaypoint;
		if (spot < 0) {
			continue;
		}
		if (spot < limit && open[spot]) {
			open[spot] = false;
			held[spot] = true;
		} else {
			housep->SpawnWaypoint = -1;
		}
	}

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (housep->IsObserver || housep->Class->IsMultiplayPassive || housep->SpawnWaypoint >= 0) {
			continue;
		}

		bool anyone = false;
		for (int spot = 0; spot < limit; spot++) {
			anyone = anyone || held[spot];
		}

		int best = -1;

		/*
		 * In a Cooperative match a person draws among the positions the map keeps for people, and a
		 * computer player takes the first free position after them (gamemd's slot 49, 0x5C2DE0).
		 */
		if (MPMode_Is_Cooperative()) {
			int const reserved = std::clamp(CoopHumanStartSpots, 1, limit);
			if (housep->Is_Human_Player()) {
				int const first = Random_Pick(0, reserved - 1);
				for (int step = 0; step < reserved && best == -1; step++) {
					int const spot = (first + step) % reserved;
					if (open[spot]) {
						best = spot;
					}
				}
			} else {
				for (int spot = reserved; spot < limit && best == -1; spot++) {
					if (open[spot]) {
						best = spot;
					}
				}
			}
		}

		if (best == -1 && !anyone) {
			int candidates[MAX_START_WAYPOINTS];
			int count = 0;
			for (int spot = 0; spot < limit; spot++) {
				if (open[spot]) {
					candidates[count++] = spot;
				}
			}
			if (count > 0) {
				best = candidates[Random_Pick(0, count - 1)];
			}
		} else if (best == -1) {
			int bestvalue = 0;
			for (int spot = 0; spot < limit; spot++) {
				if (!open[spot]) {
					continue;
				}
				int score = 0;
				for (int other = 0; other < limit; other++) {
					if (held[other]) {
						score += Gamemd_Distance(Scen->Get_Waypoint_Cell(spot), Scen->Get_Waypoint_Cell(other));
					}
				}
				if (best == -1 || score > bestvalue) {
					bestvalue = score;
					best = spot;
				}
			}
		}

		if (best == -1) {
			break;
		}

		housep->SpawnWaypoint = best;
		open[best] = false;
		held[best] = true;
		DebugString("House %s starts at waypoint %d\n", (char const *)housep->IniName, best);
	}

	/*
	 * Each house's starting cell is its waypoint cell, as gamemd's start-position assignment
	 * (FUN_005EE9D0) stores it through FUN_0050E000.
	 */
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (housep->SpawnWaypoint >= 0) {
			housep->BaseSpawnCell = Scen->Get_Waypoint_Cell(housep->SpawnWaypoint);
		}
	}
}


/// <summary>
/// Places a finished building on the open ground nearest a multiplayer start, laid out as the base unit would deploy
/// from that cell. Ares' StartInMultiplayer.WithConst starts a country with its construction yard this way.
/// </summary>
/// <returns>BuildingClass *; The building, or NULL when no cell would take it.</returns>
static BuildingClass * Place_Start_Building(HouseClass * house, BuildingTypeClass const * type, Cell const & start)
{
	constexpr int MAX_START_BUILDING_RADIUS = 8;

	Cell const origin = type->Vehicle_On_Corner() ? start : Adjacent_Cell(start, FACING_NW);
	for (int radius = 0; radius <= MAX_START_BUILDING_RADIUS; radius++) {
		for (int y = -radius; y <= radius; y++) {
			for (int x = -radius; x <= radius; x++) {
				if (std::max(std::abs(x), std::abs(y)) != radius) continue;

				Cell const cell(origin.X + x, origin.Y + y);
				BuildingClass * building = NULL;
				if (Map.In_Radar(cell) && type->Legal_Placement(cell, NULL) && house->Place_Scenario_Building(type, cell, &building)) {
					return(building);
				}
			}
		}
	}
	return(NULL);
}


/***********************************************************************************************
 * Create_Units -- Creates infantry & units, for non-base multiplayer                          *
 *                                                                                             *
 * This routine uses data tables to determine which units to create for either                 *
 * a GDI or NOD house, and how many of each.                                                   *
 *                                                                                             *
 * It also sets each house's FlagHome & FlagLocation to the Waypoint selected                  *
 * as that house's "home" cell.                                                                *
 *                                                                                             *
 * INPUT:   official -- Directs the placement logic to use the full set of waypoints rather    *
 *                      than biasing toward the first four.                                    *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/09/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static void Create_Units(bool official)
{
	// Keep the cells within two of the start clear so the base unit can deploy in place.
	constexpr int MIN_PLACEMENT_DISTANCE = 3;
	constexpr int MAX_PLACEMENT_DISTANCE = 32;
	constexpr int MAX_FAILED_PLACEMENTS = 100;		// In a row for one house.

	Cell centroid;			// centroid of this house's stuff
	int unit_count = Session.Options.UnitCount;

	if (Session.Options.Bases && Rule->BaseUnit.Count() > 0) {
		unit_count--;
	}

	DebugString ("Creating %d units\n", unit_count);
	DebugString ("UniqueID is %08x\n", Scen->UniqueID);

	int total_cost = 0;
	int total_objs = 0;
	for (int u = 0; u < UnitTypes.Count(); u++) {
		UnitTypeClass * utype = UnitTypes[u];
		if (utype->IsAllowedToStartInMultiplayer) {
			if (!Rule->BaseUnit.Is_In_List(utype)) {
				total_cost += utype->Raw_Cost();
				total_objs++;
			}
		}
	}

	for (int inf = 0; inf < InfantryTypes.Count(); inf++) {
		InfantryTypeClass * itype = InfantryTypes[inf];
		if (itype->IsAllowedToStartInMultiplayer) {
			total_cost += itype->Raw_Cost();
			total_objs++;
		}
	}

	int average_cost = total_objs > 0 ? total_cost / total_objs : 0;
	int max_value = unit_count * average_cost;

	Assign_Start_Positions(official);

	/*
	 * A house the numbered positions could not hold starts on open ground, which needs the loaded
	 * map and so could not be found any earlier. Such a house holds no numbered position.
	 */
	DynamicVectorClass<Cell> open_ground;
	int usable = 0;
	int wanted = 0;
	int playing = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (!housep->IsObserver && !housep->Class->IsMultiplayPassive) {
			playing++;
			if (housep->SpawnWaypoint < 0) {
				wanted++;
			}
		}
	}
	if (wanted > 0) {
		// The zones are still those of the bare map the terrain was read into.
		Rebuild_Movement_Zones();
		std::vector<StartCandidate> held = Held_Starts();
		if (playing <= DEFAULT_START_WAYPOINTS) {
			Append_Open_Start_Positions(open_ground, held, usable, wanted);
		}
		if (usable < wanted) {
			Append_Spread_Start_Positions(open_ground, held, usable, wanted);
		}
	}
	int next_open = 0;

	DynamicVectorClass<Cell> homes;

	/*
	**	Loop through all houses.  Computer-controlled houses, with Session.Options.Bases
	**	ON, are treated as though bases are OFF (since we have no base-building
	**	AI logic.)
	*/
	for (HousesType house = HOUSE_FIRST; house < Houses.Count(); house++) {

		/*
		**	Get a pointer to this house; if there is none, go to the next house
		*/
		HouseClass * hptr = Houses[house];

		if (hptr->Class->IsMultiplayPassive || hptr->IsObserver) continue;

		if (hptr->SpawnWaypoint < 0 && next_open >= open_ground.Count()) {
			Seat_Out_For_No_Room(hptr);
			continue;
		}

		DebugString("Generating units for house %d (%s)\n", (int)house, (char const *)hptr->Class->IniName);

		DynamicVectorClass<UnitTypeClass*> units;
		DynamicVectorClass<InfantryTypeClass*> infantry;
		unsigned int mask = 1 << hptr->Class->HeapID;

		for (int unit = 0; unit < UnitTypes.Count(); unit++) {
			UnitTypeClass * utype = UnitTypes[unit];
			if (utype->IsAllowedToStartInMultiplayer) {
				if (utype->Level <= hptr->Control.TechLevel && (utype->Ownable & mask)) {
					if (!Rule->BaseUnit.Is_In_List(utype)) {
						units.Add(utype);
					}
				}
			}
		}

		for (int inf = 0; inf < InfantryTypes.Count(); inf++) {
			InfantryTypeClass * itype = InfantryTypes[inf];
			if (itype->IsAllowedToStartInMultiplayer) {
				if (itype->Level <= hptr->Control.TechLevel && (itype->Ownable & mask)) {
					infantry.Add(itype);
				}
			}
		}


		if (hptr->SpawnWaypoint >= 0) {
			centroid = Scen->Get_Waypoint_Cell(hptr->SpawnWaypoint);
		} else {
			centroid = open_ground[next_open++];
		}
		homes.Add(centroid);

		/*
		**	Assign the center of this house to the waypoint location.
		*/
		hptr->Center = Coord(Cell(centroid));

		/*
		**	If Bases are ON, human & computer houses are treated differently
		*/
		if (Session.Options.Bases) {

			/*
			**	- For a human-controlled house:
			**	- Set 'scaleval' to 1
			**	- Create an MCV
			**	- Attach a flag to it for capture-the-flag mode
			*/
//			scaleval = 1;

			/*
			 * Unholy Alliance gives each house every base unit the rules list. Other modes give the
			 * house's own base unit. Only the first unit placed takes the capture-the-flag flag.
			 */
			bool const every_unit = MPMode_Spawns_All_Base_Units();
			int const wanted = every_unit ? Rule->BaseUnit.Count() : 1;
			bool flagged = false;

			// StartInMultiplayer.WithConst: the first construction yard the country may build stands in place of its base unit.
			// Capture-the-flag keeps the base unit, since the flag needs a unit to carry it.
			BuildingTypeClass const * const start_yard = hptr->Class->IsStartWithConst && !every_unit && !Scen->Special.IsCaptureTheFlag ? hptr->Get_First_Acted(Rule->BuildConst) : NULL;
			BuildingClass * const start_building = start_yard != NULL ? Place_Start_Building(hptr, start_yard, centroid) : NULL;
			bool const yard_placed = start_building != NULL;
			if (yard_placed) {
				// The yard stands finished, so the computer starts its base as it would when its MCV deploys.
				if (!hptr->Is_Player_Control()) {
					start_building->IsToRebuild = true;
					start_building->IsToRepair = true;
				}
				hptr->Start_Computer_Base(*start_building);
				hptr->FlagHome = CELL_NONE;
				hptr->FlagLocation = NULL;
			}
			for (int which = 0; which < wanted && !yard_placed; which++) {
				UnitTypeClass const * baseunit = every_unit ? Rule->BaseUnit[which] : hptr->Get_Preferred(Rule->BaseUnit);
				TechnoClass * obj = baseunit != NULL ? new UnitClass(baseunit, hptr) : NULL;
				if (obj != NULL && !obj->Unlimbo(Coord(centroid))) {
					if (!Scan_Place_Object(obj, centroid)) {
						delete obj;
						obj = NULL;
					}
				}
				if (obj != NULL) {
					if (!flagged) {
						hptr->FlagHome = CELL_NONE;
						hptr->FlagLocation = NULL;
						if (Scen->Special.IsCaptureTheFlag) {
							hptr->Flag_Attach((UnitClass *)obj, true);
						}
						flagged = true;
					}
					if (Session.Options.AutoDeployMCV) {
						obj->Set_Mission(MISSION_UNLOAD);
					}
				}
			}
		} else {

			/*
			**	If bases are OFF, set 'scaleval' to 1 & create a Mobile HQ for
			**	capture-the-flag mode.
			*/
//			scaleval = 1;
#ifdef TOFIX
			if (Special.IsCaptureTheFlag) {
				obj = new UnitClass(UNIT_TRUCK, house);
				obj->Unlimbo(Coord(centroid).As_Coord());
				hptr->FlagHome = 0;					// turn house's flag off
				hptr->FlagLocation = 0;
			}
#endif
		}

		int deployed_value = 0;
		int failures = 0;

		/*
		**	Place objects; loop through all unit in this category
		*/
		while (deployed_value < max_value) {

			if (failures >= MAX_FAILED_PLACEMENTS) {
				DebugString("House %s has no room for more starting units\n", (char const *)hptr->Class->IniName);
				break;
			}

			TechnoTypeClass const * tech = NULL;

			if (deployed_value < (max_value * 2) / 3 && units.Count() > 0) {
				tech = units[Random_Pick(0, units.Count() - 1)];
			} else if (infantry.Count() > 0) {
				tech = infantry[Random_Pick(0, infantry.Count() - 1)];
			}

			if (tech == NULL) {
				DebugString("House %s has nothing left to draw\n", (char const *)hptr->Class->IniName);
				break;
			}

			/*
			 * Create units (Note: Unlimbo calls Enter_Idle_Mode(), which
			 * assigns the unit to HUNT; we must use Set_Mission() to override
			 * this state.)
			 */
			ObjectClass * obj = tech->Create_One_Of(hptr);
			TechnoClass * tobj = Dynamic_Cast<TechnoClass *>(obj);

			if (!Scan_Place_Object(obj, centroid, MIN_PLACEMENT_DISTANCE, MAX_PLACEMENT_DISTANCE)) {
				delete obj;
				failures++;
			} else {
				failures = 0;
				DebugString("House %s deployed object %s\n", (char const *)hptr->Class->IniName, (char const *)tech->IniName);

				// A free object takes an average share, so the budget always runs out.
				int const cost = tech->Raw_Cost();
				deployed_value += cost > 0 ? cost : average_cost;

				if (Scen->Special.IsInitialVeteran) {
					tobj->Veterancy.Set_Elite(true);
				}

				if (!hptr->Is_Human_Player()) {
					tobj->Set_Mission(MISSION_GUARD_AREA);
				} else {
					tobj->Set_Mission(MISSION_GUARD);
				}
			}
		}
	}

	/*
	 * An observer starts looking at somebody's start position, or at the middle of the map when
	 * nobody plays, and never holds a position of its own.
	 */
	for (HousesType house = HOUSE_FIRST; house < Houses.Count(); house++) {
		HouseClass * hptr = Houses[house];
		if (hptr == NULL || !hptr->IsObserver) continue;

		centroid = Cell(Map.MapRect.X + Map.MapRect.Width / 2, Map.MapRect.Y + Map.MapRect.Height / 2);
		if (homes.Count() > 0) {
			centroid = homes[Random_Pick(0, homes.Count() - 1)];
		}

		hptr->Center = Coord(centroid);
	}
	DebugString("[Match] %s loaded: next object %08x, %d buildings, %d units, %d infantry, %d terrain, %d anims, %d triggers, %d anim types\n",
		Scen->ScenarioName, Scen->UniqueID, Buildings.Count(), Units.Count(), Infantry.Count(), Terrains.Count(), Anims.Count(), Triggers.Count(), AnimTypes.Count());
	DebugString("Finished unit generation. Random number is %d\n", Random_Pick(0, 65535));

}


/***********************************************************************************************
 * Scan_Place_Object -- places an object >near< the given cell                                 *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      obj      ptr to object to Unlimbo                                                      *
 *      cell      center of search area                                                        *
 *      min_dist  nearest ring of cells around the center to try                               *
 *      max_dist  farthest ring of cells around the center to try                              *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      true = object was placed; false = it wasn't                                            *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/09/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
int Scan_Place_Object(ObjectClass * obj, Cell const & cell, int min_dist, int max_dist)
{
	int dist;               // for object placement
	FacingType rot;         // for object placement
	FacingType fcounter;    // for object placement
	int tryval;
	Cell newcell;
	TechnoClass * techno;
	int skipit;

	/*
	**	First try to unlimbo the object in the given cell.
	*/
	if (Map.In_Radar(cell)) {
		techno = Map[cell].Cell_Techno();
		if (!techno || (techno->RTTI == RTTI_INFANTRY &&
			obj->RTTI == RTTI_INFANTRY)) {
			if (obj->Unlimbo(Coord(cell, Map.Get_Height_GL(Coord(cell))))) {
				return(true);
			}
		}
	}

	/*
	**	Loop through distances from the given center cell; skip the center cell.
	**	For each distance, try placing the object along each rotational direction;
	**	if none are available, try each direction with a random scatter value.
	**	If that fails, go to the next distance.
	**	This ensures that the closest coordinates are filled first.
	*/
	for (dist = min_dist; dist <= max_dist; dist++) {

		/*
		**	Pick a random starting direction
		*/
		rot = Random_Pick(FACING_N, FACING_NW);

		/*
		**	Try all directions twice
		*/
		for (tryval = 0; tryval < 2; tryval++) {

			/*
			**	Loop through all directions, at this distance.
			*/
			for (fcounter = FACING_N; fcounter <= FACING_NW; fcounter++) {

				skipit = false;

				/*
				**	Pick a coordinate along this directional axis
				*/
				newcell = Clip_Move(cell, rot, dist);

				/*
				**	If this is our second try at this distance, add a random scatter
				**	to the desired cell, so our units aren't all aligned along spokes.
				*/
				if (tryval > 0) {
					newcell = Clip_Scatter(newcell, 1);
				}

				/*
				**	If, by randomly scattering, we've chosen the exact center, skip
				**	it & try another direction.
				*/
				if (newcell == cell) {
					skipit = true;
				}

				if (Map.In_Radar(newcell) && !skipit) {
					/*
					**	Only attempt to Unlimbo the object if:
					**	- there is no techno in the cell
					**	- the techno in the cell & the object are both infantry
					*/
					techno = Map[newcell].Cell_Techno();
					if (techno == NULL || (techno->RTTI == RTTI_INFANTRY &&
						obj->RTTI == RTTI_INFANTRY)) {
						if (obj->Unlimbo(Coord(newcell, Map.Get_Height_GL(Coord(newcell))))) {
							return(true);
						}
					}
				}

				rot++;
				if (rot > FACING_NW) {
					rot = FACING_N;
				}
			}
		}
	}

	return(false);
}


/***********************************************************************************************
 * Clip_Scatter -- randomly scatters from given cell; won't fall off map                       *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      cell      cell to scatter from                                                         *
 *      maxdist   max distance to scatter                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      new cell number                                                                        *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static Cell const Clip_Scatter(Cell const & cell, int maxdist)
{
	int x, y;
	int xdist;
	int ydist;
	int xmin, xmax;
	int ymin, ymax;

	/*
	**	Get X & Y coords of given starting cell
	*/
	x = cell.X;
	y = cell.Y;

	/*
	**	Compute our x & y limits
	*/
	xmin = Map.MapRect.X;
	xmax = xmin + Map.MapRect.Width - 1;
	ymin = Map.MapRect.Y;
	ymax = ymin + Map.MapRect.Height - 1;

	/*
	**	Adjust the x-coordinate
	*/
	xdist = Random_Pick(0, maxdist);
	if (Percent_Chance(50)) {
		x += xdist;
		if (x > xmax) {
			x = xmax;
		}
	} else {
		x -= xdist;
		if (x < xmin) {
			x = xmin;
		}
	}

	/*
	**	Adjust the y-coordinate
	*/
	ydist = Random_Pick(0, maxdist);
	if (Percent_Chance(50)) {
		y += ydist;
		if (y > ymax) {
			y = ymax;
		}
	} else {
		y -= ydist;
		if (y < ymin) {
			y = ymin;
		}
	}

	return(Cell(x, y));
}


/***********************************************************************************************
 * Clip_Move -- moves in given direction from given cell; clips to map                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      cell      cell to start from                                                           *
 *      facing   direction to move                                                             *
 *      dist      distance to move                                                             *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      new cell number                                                                        *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static Cell const Clip_Move(Cell const & cell, FacingType facing, int dist)
{
	int x, y;
	int xmin, xmax;
	int ymin, ymax;

	/*
	**	Get X & Y coords of given starting cell
	*/
	x = cell.X;
	y = cell.Y;

	/*
	**	Compute our x & y limits
	*/
	xmin = Map.MapRect.X;
	xmax = xmin + Map.MapRect.Width - 1;
	ymin = Map.MapRect.Y;
	ymax = ymin + Map.MapRect.Height - 1;

	/*
	**	Adjust the x-coordinate
	*/
	switch (facing) {
		case FACING_N:
			y -= dist;
			break;

		case FACING_NE:
			x += dist;
			y -= dist;
			break;

		case FACING_E:
			x += dist;
			break;

		case FACING_SE:
			x += dist;
			y += dist;
			break;

		case FACING_S:
			y += dist;
			break;

		case FACING_SW:
			x -= dist;
			y += dist;
			break;

		case FACING_W:
			x -= dist;
			break;

		case FACING_NW:
			x -= dist;
			y -= dist;
			break;
	}

	/*
	**	Clip to the map
	*/
	if (x > xmax) {
		x = xmax;
	}
	if (x < xmin) {
		x = xmin;
	}

	if (y > ymax) {
		y = ymax;
	}
	if (y < ymin) {
		y = ymin;
	}

	return(Cell(x, y));
}


/// <summary>
/// Writes the scenario object to the save game stream.
/// The elapsed mission clock is halted across the write so that the time recorded is the
/// one the player will be given back when the game is resumed.
/// </summary>
void ScenarioClass::Save(SaveStreamClass & stream) const
{
	if (stream.Is_Steady()) {
		const_cast<ScenarioClass *>(this)->Serialize(stream);
		return;
	}

	DebugString("Scenario Save: ElapsedTimer = %d\n", (int)ElapsedTimer);
	ElapsedTimer.Stop();


	/*
	 * One member list serves both directions, so it cannot be declared const even though
	 * writing changes nothing.
	 */
	const_cast<ScenarioClass *>(this)->Serialize(stream);

	ElapsedTimer.Start();
}


/// <summary>
/// Reads the scenario object back from the save game stream.
/// The elapsed mission clock is halted across the read for the same reason it is halted
/// across the write, so that it does not advance over the value coming back in.
/// </summary>
void ScenarioClass::Load(SaveStreamClass & stream)
{
	ElapsedTimer.Stop();

	stream.Set_Context("ScenarioClass");
	Serialize(stream);

	ElapsedTimer.Start();
	DebugString("Scenario Load: ElapsedTimer = %d\n", (int)ElapsedTimer);
}


/// <summary>
/// Lists the members the scenario holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void ScenarioClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Special);
	stream.Serialize(NextScenarioName);
	stream.Serialize(AltNextScenarioName);
	stream.Serialize(Home);
	stream.Serialize(AltHome);
	stream.Serialize(UniqueID);
	stream.Serialize(RandomNumber);
	stream.Serialize(Difficulty);
	stream.Serialize(CDifficulty);
	if (!stream.Is_Steady()) {
		stream.Serialize(ElapsedTimer);
	}
	stream.Serialize(Waypoint);
	stream.Serialize(ExtraWaypoints);
	stream.Serialize(MissionTimer);
	stream.Serialize(MissionTimerText);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(MissionTimerLook);
		stream.Serialize(MCVRedeployOverride);
	} else {
		MissionTimerLook = MissionTimerLookType();
		MCVRedeployOverride.reset();
	}
	stream.Serialize(ShroudTimer);
	stream.Serialize(FogTimer);
	stream.Serialize(IceGrowthTimer);
	stream.Serialize(VeinGrowthTimer);
	stream.Serialize(AmbientChangeTimer);
	stream.Serialize(Scenario);
	stream.Serialize(Theater);
	stream.Serialize(ScenarioName);
	stream.Serialize(Description);
	stream.Serialize(IntroMovie);
	stream.Serialize(BriefMovie);
	stream.Serialize(WinMovie);
	stream.Serialize(LoseMovie);
	stream.Serialize(ActionMovie);
	stream.Serialize(PostScoreMovie);
	stream.Serialize(PreMapSelectMovie);
	stream.Serialize(BriefingText);
	stream.Serialize(TransitTheme);
	stream.Serialize(PlayerHouse);
	stream.Serialize(PlayerSide);
	stream.Serialize(LoadScreen);
	stream.Serialize(LoadScreenX);
	stream.Serialize(LoadScreenY);
	stream.Serialize(CarryOverPercent);
	stream.Serialize(CarryOverCap);
	stream.Serialize(Percent);
	stream.Serialize(GlobalFlags);
	stream.Serialize(LocalFlags);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(ExtraVariables[false]);
		stream.Serialize(ExtraVariables[true]);
	} else {
		// Those declared now are of the scenario before the load. The global ones come from the rules and were reset with it.
		Clear_Extra_Variables(false);
	}
	stream.Serialize(Views);
	stream.Serialize(BridgeCount);
	stream.Serialize(IsFreeRadar);
	stream.Serialize(IsTrainCargo);
	stream.Serialize(IsTibGrowth);
	stream.Serialize(IsVeinGrowth);
	stream.Serialize(IsIceGrowth);
	stream.Serialize(IsBridgeChanged);
	stream.Serialize(IsGlobalChanged);
	stream.Serialize(IsAmbientLightChanged);
	stream.Serialize(IsEndOfGame);
	stream.Serialize(IsInheritTimer);
	stream.Serialize(IsSkipScore);
	stream.Serialize(IsOneTimeOnly);
	stream.Serialize(IsNoMapSel);
	stream.Serialize(IsTruckCrate);
	stream.Serialize(IsMoneyTiberium);
	stream.Serialize(IsTiberiumDeathToVisceroid);
	stream.Serialize(IsIgnoreGlobalAITriggers);
	stream.Serialize(IsMultiplayerOnly);
	stream.Serialize(IsRandom);
	stream.Serialize(IsCrateBeenPickedUp);
	stream.Serialize(FadeTimer);
	stream.Serialize(Campaign);
	stream.Serialize(StartingDropships);
	stream.Serialize(AllowableUnits);
	stream.Serialize(AllowableUnitMaximums);
	stream.Serialize(AllowableUnitCounts);
	stream.Serialize(AmbientLight);
	stream.Serialize(CurrentAmbientLight);
	stream.Serialize(DesiredAmbientLight);
	stream.Serialize(RedTint);
	stream.Serialize(GreenTint);
	stream.Serialize(BlueTint);
	stream.Serialize(GroundLight);
	stream.Serialize(LevelLight);
	stream.Serialize(IonAmbientLight);
	stream.Serialize(IonRedTint);
	stream.Serialize(IonGreenTint);
	stream.Serialize(IonBlueTint);
	stream.Serialize(IonGroundLight);
	stream.Serialize(IonLevelLight);
	stream.Serialize(DominatorAmbientLight);
	stream.Serialize(DominatorRedTint);
	stream.Serialize(DominatorGreenTint);
	stream.Serialize(DominatorBlueTint);
	stream.Serialize(DominatorGroundLight);
	stream.Serialize(DominatorLevelLight);
	stream.Serialize(DominatorAmbientChangeRate);
	stream.Serialize(NukeAmbientChangeRate);
	stream.Serialize(IsReadingScenario);
	stream.Serialize(InitTime);
	stream.Serialize(RequiredAddOn);
	stream.Serialize(SpeechSide);
	stream.Serialize(Stage);
	// A save does not hold the chronoshift screen effect, and so must not hold the lock that ends with it.
	bool locked = IsInputLocked && !Chrono_Screen_Effect_Locks_Input();
	stream.Serialize(locked);
	if (stream.Is_Loading()) {
		IsInputLocked = locked;
	}
	stream.Serialize(IsMPAIBaseNodes);
	stream.Serialize(TeamsPresent);
	stream.Serialize(SourceFile);
	stream.Serialize(ParTime);
	stream.Serialize(UnderParTitle);
	stream.Serialize(UnderParMessage);
	stream.Serialize(OverParTitle);
	stream.Serialize(OverParMessage);
	int starts = stream.Is_Loading() ? DEFAULT_START_WAYPOINTS : StartWaypointLimit;
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(starts);
	}
	if (stream.Is_Loading()) {
		StartWaypointLimit = Start_Waypoint_Count(starts);
	}
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Phobos);
		stream.Serialize(MessageRecords);
	} else {
		Phobos = PhobosScenarioState();
	}
}


/// <summary>
/// Whether the mission after this one is AltNextScenario: when a variable named <Alternate Next Scenario>, local or global, is above
/// zero (Phobos), or global 1 is.
/// </summary>
bool ScenarioClass::Is_Alternate_Next(void) const
{
	static char const * const NAME = "<Alternate Next Scenario>";
	auto const is_set = [](ScenarioFlagType const & variable) {return(variable.Value > 0 && strcmp(variable.VariableName, NAME) == 0);};
	if (AltNextScenarioName[0] != '\0') {
		for (bool is_global : {false, true}) {
			if (std::any_of(ExtraVariables[is_global].begin(), ExtraVariables[is_global].end(), [&](auto const & extra) {return(is_set(extra.second));})) {
				return(true);
			}
		}
		if (std::any_of(std::begin(LocalFlags), std::end(LocalFlags), is_set) || std::any_of(std::begin(GlobalFlags), std::end(GlobalFlags), is_set)) {
			return(true);
		}
	}
	return(GlobalFlags[1].Value > 0);
}


// In a campaign mission only MCVRedeploys of [Basic] and the trigger action (both Phobos) allow it.
bool ScenarioClass::Is_MCV_Redeploy_Allowed(void) const
{
	return(MCVRedeployOverride.value_or(Session.Type != GAME_NORMAL && Session.Options.MCVRedeploy));
}


/// <summary>
/// Forgets the declared variables that lie past the arrays every scenario has.
/// </summary>
void ScenarioClass::Clear_Extra_Variables(bool is_global)
{
	ExtraVariables[is_global].clear();
}


/// <summary>
/// Finds the slot of a scenario variable. The first ones exist in every scenario, declared or not; one with a higher
/// index exists only when [VariableNames] declares it, as in Phobos.
/// </summary>
/// <returns>ScenarioFlagType *; The slot, or NULL when there is no such variable.</returns>
ScenarioClass::ScenarioFlagType * ScenarioClass::Find_Variable(bool is_global, int index)
{
	if (index < 0) {
		return(NULL);
	}
	if (is_global && index < ARRAY_SIZE(GlobalFlags)) {
		return(&GlobalFlags[index]);
	}
	if (!is_global && index < ARRAY_SIZE(LocalFlags)) {
		return(&LocalFlags[index]);
	}
	for (auto & [number, variable] : ExtraVariables[is_global]) {
		if (number == index) {
			return(&variable);
		}
	}
	return(NULL);
}


/// <summary>
/// Finds the slot of a variable that [VariableNames] declares, and makes one when its index lies past the arrays.
/// </summary>
/// <returns>ScenarioFlagType *; The slot, or NULL for an index that is not one.</returns>
ScenarioClass::ScenarioFlagType * ScenarioClass::Declare_Variable(bool is_global, int index)
{
	ScenarioFlagType * variable = Find_Variable(is_global, index);
	if (variable == NULL && index >= 0) {
		variable = &ExtraVariables[is_global].emplace_back(index, ScenarioFlagType()).second;
	}
	return(variable);
}


/// <summary>
/// Fetches the number a scenario variable holds.
/// </summary>
/// <param name="value">Reference to be filled in with the number, left alone when there is no such variable.</param>
/// <returns>bool; Does the variable exist?</returns>
bool ScenarioClass::Fetch_Variable(bool is_global, int index, int & value) const
{
	ScenarioFlagType const * variable = const_cast<ScenarioClass *>(this)->Find_Variable(is_global, index);
	if (variable == NULL) {
		return(false);
	}
	value = variable->Value;
	return(true);
}


/// <summary>
/// Gives a scenario variable a number. A change is announced to the triggers: those that wait for the variable are
/// offered it, and their elapsed time events start again.
/// </summary>
/// <returns>bool; Does the variable exist?</returns>
bool ScenarioClass::Set_Variable(bool is_global, int index, int value)
{
	ScenarioFlagType * variable = Find_Variable(is_global, index);
	if (variable == NULL) {
		return(false);
	}
	if (variable->Value != value) {
		variable->Value = value;
		IsGlobalChanged = true;
		if (is_global) {
			TagClass::All_Timer_Global_Reset(index);
		} else {
			TagClass::All_Timer_Local_Reset(index);
		}
	}
	return(true);
}


/***********************************************************************************************
 * ScenarioClass::Set_Global_To -- Set scenario global to value specified.                     *
 *                                                                                             *
 *    This routine will set the global flag to the falue (true/false) specified. It will       *
 *    also scan for and spring any triggers that are dependant upon that global.               *
 *                                                                                             *
 * INPUT:   global   -- The global flag to change.                                             *
 *                                                                                             *
 *          value    -- The value to change the global flag to.                                *
 *                                                                                             *
 * OUTPUT:  Returns with the previous value of the flag.                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool ScenarioClass::Set_Global_To(int global, bool value)
{
	int previous = 0;
	Fetch_Variable(true, global, previous);
	Set_Variable(true, global, value ? 1 : 0);
	return(previous != 0);
}


/// <summary>
/// Sets a global scenario variable by name.
/// This routine is used by trigger and script code that refers to a global by the
/// designer's name rather than by its number.
/// </summary>
/// <returns>bool; What was the previous state of the global? Returns true if there is
/// no global by that name.</returns>
bool ScenarioClass::Set_Global_To(char const * variable_name, bool value)
{
	int index = Global_From_Name(variable_name);
	if (index != -1) {
		return(Set_Global_To(index, value));
	}
	return(true);
}


/// <summary>
/// Fetches the current state of a global scenario variable.
/// </summary>
/// <param name="value">Reference to be filled in with the state of the global.</param>
/// <returns>bool; Was the global index a legal one?</returns>
bool ScenarioClass::Fetch_Global_Value(int global, bool & value)
{
	int number;
	if (Fetch_Variable(true, global, number)) {
		value = number != 0;
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the current state of a global scenario variable by name.
/// </summary>
/// <param name="value">Reference to be filled in with the state of the global.</param>
/// <returns>bool; Was a global of that name found?</returns>
bool ScenarioClass::Fetch_Global_Value(char const * variable_name, bool & value)
{
	int index = Global_From_Name(variable_name);
	if (index != -1) {
		return(Fetch_Global_Value(index, value));
	}
	return(false);
}


/// <summary>
/// Finds the index of the global variable that carries the specified name.
/// The names are supplied by the rules database, so this is how designer-authored logic
/// reaches a global without knowing its number.
/// </summary>
/// <returns>Returns with the index of the global, or -1 if no global carries that
/// name.</returns>
int ScenarioClass::Global_From_Name(char const * variable_name)
{
	for (int i = 0; i < ARRAY_SIZE(GlobalFlags); i++) {
		if (!strcmp(variable_name, GlobalFlags[i].VariableName)) {
			return(i);
		}
	}
	return(-1);
}


/// <summary>
/// Reads the global variable names from an INI database.
/// This routine picks up the name assigned to each global flag so that triggers and
/// scripts can refer to the globals by name.
/// </summary>
bool ScenarioClass::Read_Global_INI(CCINIClass const & ini)
{
	char const * const SECTION = "VariableNames";
	Clear_Extra_Variables(true);
	int const length = ini.Entry_Count(SECTION);
	for (int i = 0; i < length; i++) {
		char const * entry = ini.Get_Entry(SECTION, i);
		ScenarioFlagType * variable = Declare_Variable(true, atoi(entry));
		if (variable != NULL) {
			ini.Get_String(SECTION, entry, NULL, variable->VariableName, sizeof(variable->VariableName));
		}
	}
	return(true);
}


/// <summary>
/// Sets one of the scenario's local variables.
/// This routine notifies the trigger system whenever the flag actually changes, so that
/// any elapsed time event keyed to this local is restarted.
/// </summary>
/// <returns>bool; What was the previous state of the local? Returns false if the index
/// is out of range.</returns>
bool ScenarioClass::Set_Local_To(int index, bool value)
{
	int previous = 0;
	Fetch_Variable(false, index, previous);
	Set_Variable(false, index, value ? 1 : 0);
	return(previous != 0);
}


/// <summary>
/// Sets one of the scenario's local variables by name.
/// </summary>
/// <returns>bool; What was the previous state of the local? Returns true if there is no
/// local by that name.</returns>
bool ScenarioClass::Set_Local_To(char const * variable_name, bool value)
{
	int index = Local_From_Name(variable_name);
	if (index != -1) {
		return(Set_Local_To(index, value));
	}
	return(true);
}


/// <summary>
/// Fetches the current state of a scenario local variable.
/// </summary>
/// <param name="value">Reference to be filled in with the state of the local.</param>
/// <returns>bool; Was the local index a legal one?</returns>
bool ScenarioClass::Fetch_Local_Value(int index, bool & value)
{
	int number;
	if (Fetch_Variable(false, index, number)) {
		value = number != 0;
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the current state of a scenario local variable by name.
/// </summary>
/// <param name="value">Reference to be filled in with the state of the local.</param>
/// <returns>bool; Was a local of that name found?</returns>
bool ScenarioClass::Fetch_Local_Value(char const * variable_name, bool & value)
{
	int index = Local_From_Name(variable_name);
	if (index != -1) {
		return(Fetch_Local_Value(index, value));
	}
	return(false);
}


/// <summary>
/// Finds the index of the local variable that carries the specified name.
/// </summary>
/// <returns>Returns with the index of the local, or -1 if no local carries that
/// name.</returns>
int ScenarioClass::Local_From_Name(char const * variable_name)
{
	for (int i = 0; i < ARRAY_SIZE(LocalFlags); i++) {
		if (strcmp(variable_name, LocalFlags[i].VariableName) == 0) {
			return(i);
		}
	}
	return(-1);
}


/// <summary>
/// Reads the scenario's local variables from an INI database.
/// Every local is cleared first, then those the designer named are given their name and
/// their starting state.
/// </summary>
bool ScenarioClass::Read_Local_INI(CCINIClass const & ini)
{
	char buffer[128];
	int index;

	for (index = 0; index < ARRAY_SIZE(LocalFlags); index++) {
		LocalFlags[index].VariableName[0] = '\0';
		// A mission may read what the one before it left; the machines of a match may have played different games before it.
		if (Session.Type != GAME_NORMAL) {
			LocalFlags[index].Value = false;
		}
	}

	Clear_Extra_Variables(false);
	char const * const SECTION = "VariableNames";
	int const length = ini.Entry_Count(SECTION);
	for (index = 0; index < length; index++) {
		char const * entry = ini.Get_Entry(SECTION, index);
		ScenarioFlagType * variable = Declare_Variable(false, atoi(entry));
		if (variable == NULL) {
			continue;
		}

		ini.Get_String(SECTION, entry, NULL, buffer, sizeof(buffer));
		MapParse::Begin_Line(SECTION, entry);
		char * token = strtok(buffer, ",");
		if (!MapParse::Copy_Text(variable->VariableName, sizeof(variable->VariableName), token)) {
			MapParse::Report("the variable name is too long and is cut");
		}

		token = strtok(NULL, ",");
		if (token != NULL) {
			variable->Value = atoi(token);
		}
	}

	return(true);
}


/// <summary>
/// Writes the scenario's named local variables to an INI database.
/// Locals that the designer never named are not recorded.
/// </summary>
bool ScenarioClass::Write_Local_INI(CCINIClass & ini) const
{
	static char const * const SECTION = "VariableNames";
	char index_buffer[10];
	char buffer[128];

	ini.Clear(SECTION);
	int length = ARRAY_SIZE(LocalFlags);
	for (int index = 0; index < length; index++) {
		if (LocalFlags[index].VariableName[0] != '\0') {
			snprintf(index_buffer, sizeof(index_buffer), "%d", index);
			snprintf(buffer, sizeof(buffer), "%s,%d", LocalFlags[index].VariableName, LocalFlags[index].Value);
			ini.Put_String(SECTION, index_buffer, buffer);
		}
	}
	for (auto const & [number, variable] : ExtraVariables[false]) {
		snprintf(index_buffer, sizeof(index_buffer), "%d", number);
		snprintf(buffer, sizeof(buffer), "%s,%d", variable.VariableName, variable.Value);
		ini.Put_String(SECTION, index_buffer, buffer);
	}
	return(true);
}


/// <summary>
/// Counts the local variables that the designer has named.
/// </summary>
/// <returns>Returns with the number of locals this scenario puts to use.</returns>
int ScenarioClass::Used_Local_Count(void)
{
	int count = 0;
	for (int i = 0; i < ARRAY_SIZE(LocalFlags); i++) {
		if (LocalFlags[i].VariableName[0] != '\0') {
			count++;
		}
	}
	return(count);
}


/// <summary>
/// Finds a local variable slot that has not been claimed.
/// This routine is used by the editor when the designer asks for another local.
/// </summary>
/// <returns>Returns with the index of the first free local, or -1 if all of them are
/// in use.</returns>
int ScenarioClass::First_Unused_Local(void) const
{
	for (int index = 0; index < ARRAY_SIZE(LocalFlags); index++) {
		if (LocalFlags[index].VariableName[0] == '\0') {
			return(index);
		}
	}
	return(-1);
}


/*
 * The ticks of a par time of the [Ranking] section, written hh:mm:ss. An empty text keeps the current value.
 * A value that does not parse gives the fields it has and zero for the rest, as gamemd does.
 */
static int Par_Time_Ticks(char const * text, int current)
{
	if (text[0] == '\0') {
		return(current);
	}
	int hours = 0;
	int minutes = 0;
	int seconds = 0;
	sscanf(text, "%d:%d:%d", &hours, &minutes, &seconds);
	return(((hours * 60) + minutes) * 60 + seconds) * TIMER_SECOND;
}


/// <summary>
/// Reads the par times and the texts of the score screen: the keys of a map's [Ranking], or those of the map's section in
/// MISSIONMD.INI, whose names begin with "Ranking." (Phobos). A key that is missing keeps its value.
/// </summary>
void ScenarioClass::Read_Ranking(CCINIClass const & ini, char const * section, char const * prefix)
{
	auto const key = [prefix](char const * name) {return(std::string(prefix) + name);};
	static constexpr struct {
		char const * Key;
		DiffType Difficulty;
	} TIMES[] = {{"ParTimeEasy", DIFF_EASY}, {"ParTimeMedium", DIFF_NORMAL}, {"ParTimeHard", DIFF_HARD}};
	for (auto const & time : TIMES) {
		ParTime[time.Difficulty] = Par_Time_Ticks(ini.Get_String(section, key(time.Key).c_str()).c_str(), ParTime[time.Difficulty]);
	}
	ini.Get_String(section, key("UnderParTitle").c_str(), UnderParTitle, UnderParTitle, sizeof(UnderParTitle));
	ini.Get_String(section, key("UnderParMessage").c_str(), UnderParMessage, UnderParMessage, sizeof(UnderParMessage));
	ini.Get_String(section, key("OverParTitle").c_str(), OverParTitle, OverParTitle, sizeof(OverParTitle));
	ini.Get_String(section, key("OverParMessage").c_str(), OverParMessage, OverParMessage, sizeof(OverParMessage));
}


/// <summary>
/// Reads the scenario's parameters from an INI database.
/// This routine picks up everything that describes the scenario itself -- the movies, the
/// theme, the carry over money rules, the growth switches and the ambient lighting. The
/// player's house is established here as well, since the objects created afterward attach
/// themselves to it.
/// </summary>
bool ScenarioClass::Read_INI(CCINIClass const & ini)
{
	char const * const BASIC = "Basic";

	int i;

	strcpy(UnderParTitle, UNDER_PAR_TITLE_DEFAULT);
	strcpy(UnderParMessage, UNDER_PAR_MESSAGE_DEFAULT);
	strcpy(OverParTitle, OVER_PAR_TITLE_DEFAULT);
	strcpy(OverParMessage, OVER_PAR_MESSAGE_DEFAULT);
	Read_Ranking(ini, "Ranking", "");
	Phobos.IsBriefingShown = false;
	Phobos.BriefingTheme = THEME_NONE;
	if (Session.Type == GAME_NORMAL) {
		CCFileClass file(DeploymentConfig.MissionFile.c_str());
		if (file.Is_Available()) {
			CCINIClass missions;
			missions.Load(file, false);
			std::string const section = Mission_Database_Section(missions, ScenarioName);
			Read_Ranking(missions, section.c_str(), "Ranking.");
			Phobos.Read_Briefing(missions, section.c_str());
		}
		Phobos.Read_Briefing(ini, BASIC);
	}

	// Only a campaign mission takes the fast-growth switch from its map. A skirmish keeps the value the session has.
	bool const fast_growth = Special.IsTGrowth;
	Special.Read_INI(ini);
	if (Campaign == CAMPAIGN_NONE) {
		Special.IsTGrowth = fast_growth;
	}
	ini.Get_String(BASIC, "Name", "<none>", Description, sizeof(Description));
	ini.Get_TextBlock("Briefing", BriefingText, sizeof(BriefingText));
	ini.Get_String(BASIC, "NextScenario", NextScenarioName, NextScenarioName, sizeof(NextScenarioName));
	ini.Get_String(BASIC, "AltNextScenario", AltNextScenarioName, AltNextScenarioName, sizeof(AltNextScenarioName));
	IntroMovie = ini.Get_VQType(BASIC, "Intro", IntroMovie);
	BriefMovie = ini.Get_VQType(BASIC, "Brief", BriefMovie);
	WinMovie = ini.Get_VQType(BASIC, "Win", WinMovie);
	LoseMovie = ini.Get_VQType(BASIC, "Lose", LoseMovie);
	ActionMovie = ini.Get_VQType(BASIC, "Action", ActionMovie);
	PostScoreMovie = ini.Get_VQType(BASIC, "PostScore", PostScoreMovie);
	PreMapSelectMovie = ini.Get_VQType(BASIC, "PreMapSelect", PreMapSelectMovie);

	IsMultiplayerOnly = ini.Get_Bool(BASIC, "MultiplayerOnly", IsMultiplayerOnly);
	IsInheritTimer = ini.Get_Bool(BASIC, "TimerInherit", IsInheritTimer);
	IsEndOfGame = ini.Get_Bool(BASIC, "EndOfGame", IsEndOfGame);
	TransitTheme = ini.Get_ThemeType(BASIC, "Theme", TransitTheme);
	NewINIFormat = ini.Get_Int(BASIC, "NewINIFormat", 0);
	CarryOverPercent = ini.Get_Float(BASIC, "CarryOverMoney", CarryOverPercent);
	CarryOverPercent = std::min(CarryOverPercent, 1.0);
	CarryOverCap = ini.Get_Int(BASIC, "CarryOverCap", CarryOverCap);
	IsSkipScore = ini.Get_Bool(BASIC, "SkipScore", IsSkipScore);
	IsOneTimeOnly = ini.Get_Bool(BASIC, "OneTimeOnly", IsOneTimeOnly);
	IsNoMapSel = ini.Get_Bool(BASIC, "SkipMapSelect", IsNoMapSel);
	IsTruckCrate = ini.Get_Bool(BASIC, "TruckCrate", IsTruckCrate);
	IsTrainCargo = ini.Get_Bool(BASIC, "TrainCrate", IsTrainCargo);
	IsMoneyTiberium = ini.Get_Bool(BASIC, "FillSilos", IsMoneyTiberium);
	IsIgnoreGlobalAITriggers = ini.Get_Bool(BASIC, "IgnoreGlobalAITriggers", IsIgnoreGlobalAITriggers);
	Percent = ini.Get_Int(BASIC, "Percent", Percent);
	StartingDropships = ini.Get_Int(BASIC, "StartingDropships", StartingDropships);
	AllowableUnits = ini.Get_TechnoType_List(BASIC, "AllowableUnits", AllowableUnits);
	AllowableUnitMaximums = ini.Get_IntList(BASIC, "AllowableUnitMaximums", AllowableUnitMaximums);
	IsTibGrowth = ini.Get_Bool(BASIC, "TiberiumGrowthEnabled", IsTibGrowth);
	IsVeinGrowth = ini.Get_Bool(BASIC, "VeinGrowthEnabled", IsVeinGrowth);
	IsIceGrowth = ini.Get_Bool(BASIC, "IceGrowthEnabled", IsIceGrowth);
	IsMPAIBaseNodes = ini.Get_Bool(BASIC, "UseMPAIBaseNodes", IsMPAIBaseNodes);
	IsTiberiumDeathToVisceroid = ini.Get_Bool(BASIC, "TiberiumDeathToVisceroid", IsTiberiumDeathToVisceroid);
	IsFreeRadar = ini.Get_Bool(BASIC, "FreeRadar", IsFreeRadar);
	Home = ini.Get_Int(BASIC, "HomeCell", Home);
	AltHome = ini.Get_Int(BASIC, "AltHomeCell", AltHome);
	RequiredAddOn = (AddonType)ini.Get_Int(BASIC, "RequiredAddOn", RequiredAddOn);

	if (Session.Type == GAME_NORMAL) {
		for (CCINIClass const * source : {&ini, static_cast<CCINIClass const *>(RuleINI)}) {
			if (!MCVRedeployOverride && source != NULL && source->Is_Present(BASIC, "MCVRedeploys")) {
				MCVRedeployOverride = source->Get_Bool(BASIC, "MCVRedeploys", false);
			}
		}
	}

	ini.Get_Bool(BASIC, "CivEvac", false);

	for (i = 0; i < AllowableUnits.Count() - AllowableUnitMaximums.Count(); i++) {
		AllowableUnitMaximums.Add(-1);
	}

	for (i = 0; i < AllowableUnitMaximums.Count(); i++) {
		AllowableUnitCounts.Add(0);
	}

	Read_Local_INI(ini);
	Call_Back();

	char const * const LIGHTING = "Lighting";

	// lightingini.h has gamemd's conversion; an omitted key keeps the value Reset gave it.
	AmbientLight        = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "Ambient", LightingIni::Percent_Fraction(AmbientLight)));
	CurrentAmbientLight = AmbientLight;
	DesiredAmbientLight = AmbientLight;
	RedTint         = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "Red", LightingIni::Percent_Fraction(RedTint)));
	GreenTint       = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "Green", LightingIni::Percent_Fraction(GreenTint)));
	BlueTint        = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "Blue", LightingIni::Percent_Fraction(BlueTint)));
	GroundLight     = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "Ground", LightingIni::Thousandths_Fraction(GroundLight)));
	LevelLight      = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "Level", LightingIni::Thousandths_Fraction(LevelLight)));
	IonAmbientLight = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "IonAmbient", LightingIni::Percent_Fraction(IonAmbientLight)));
	IonRedTint      = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "IonRed", LightingIni::Percent_Fraction(IonRedTint)));
	IonGreenTint    = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "IonGreen", LightingIni::Percent_Fraction(IonGreenTint)));
	IonBlueTint     = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "IonBlue", LightingIni::Percent_Fraction(IonBlueTint)));
	IonGroundLight  = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "IonGround", LightingIni::Thousandths_Fraction(IonGroundLight)));
	IonLevelLight   = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "IonLevel", LightingIni::Thousandths_Fraction(IonLevelLight)));
	NukeAmbientChangeRate = (int)ini.Get_Float(LIGHTING, "NukeAmbientChangeRate", (float)NukeAmbientChangeRate);
	DominatorAmbientLight = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "DominatorAmbient", LightingIni::Percent_Fraction(DominatorAmbientLight)));
	DominatorRedTint      = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "DominatorRed", LightingIni::Percent_Fraction(DominatorRedTint)));
	DominatorGreenTint    = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "DominatorGreen", LightingIni::Percent_Fraction(DominatorGreenTint)));
	DominatorBlueTint     = LightingIni::Fraction_Percent(ini.Get_Float(LIGHTING, "DominatorBlue", LightingIni::Percent_Fraction(DominatorBlueTint)));
	DominatorGroundLight  = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "DominatorGround", LightingIni::Thousandths_Fraction(DominatorGroundLight)));
	DominatorLevelLight   = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "DominatorLevel", LightingIni::Thousandths_Fraction(DominatorLevelLight)));
	// gamemd reads this like Ground (0x68AC59): the INI value counts thousands of frames, so DominatorAmbientChangeRate=1 is 1000 frames.
	DominatorAmbientChangeRate = LightingIni::Fraction_Thousandths(ini.Get_Float(LIGHTING, "DominatorAmbientChangeRate", LightingIni::Thousandths_Fraction(DominatorAmbientChangeRate)));

	Session.Update_Progress(55);
	Call_Back();

	/*
	**	Assign PlayerPtr by reading the player's house from the INI;
	**	Must be done before any TechnoClass objects are created.
	*/
	if (Session.Type == GAME_NORMAL) {
		HousesType house = ini.Get_HousesType(BASIC, "Player", HOUSE_NONE);
		PlayerPtr = house == HOUSE_NONE ? NULL : House_From_HousesType(house);
		if (PlayerPtr == NULL) {
			for (int index = 0; index < Houses.Count() && PlayerPtr == NULL; index++) {
				if (Houses[index]->IsPlayerControl) {
					PlayerPtr = Houses[index];
				}
			}
			if (PlayerPtr == NULL && Houses.Count() > 0) {
				PlayerPtr = Houses[0];
			}
			DebugString("[Basic] Player names no house of this mission; %s plays.\n", PlayerPtr != NULL ? PlayerPtr->Class->Name() : "nobody");
		}
		if (PlayerPtr == NULL) {
			return(false);
		}
		PlayerHouse = PlayerPtr->Class->House;

	} else {
		Assign_Houses();
	}

	PlayerPtr->IsHuman = true;
	PlayerPtr->IsPlayerControl = true;
	PlayerPtr->CurrentDropship = 0;

	Session.Update_Progress(58);
	Call_Back();

	if (Debug_Map) {
		IsometricTileTypeClass::Init_Drawers();
	}

	Session.Update_Progress(60);
	Call_Back();

	return(true);
}


/// <summary>
/// Writes the scenario's parameters to an INI database.
/// This routine is used by the map editor when it saves a scenario back out.
/// </summary>
/// <param name="mplayer">Is the scenario being saved as a multiplayer map?</param>
bool ScenarioClass::Write_INI(CCINIClass & ini, bool mplayer) const
{
	static char const * const BASIC = "Basic";
	ini.Clear(BASIC);

	ini.Clear(BASIC, "CivEvac");

	if (strlen(Scen->BriefingText)) {
		ini.Put_TextBlock("Briefing", Scen->BriefingText);
	}

	Special.Write_INI(ini);

	ini.Put_Int(BASIC, "RequiredAddOn", RequiredAddOn, ADDON_BASE_GAME);
	ini.Put_Side(BASIC, "SpeechSide", Scen->SpeechSide);
	ini.Put_String(BASIC, "NextScenario", NextScenarioName);
	ini.Put_String(BASIC, "AltNextScenario", AltNextScenarioName);
	ini.Put_String(BASIC, "Name", Description);
	ini.Put_Int(BASIC, "NewINIFormat", NewINIFormat >= WIDE_OVERLAY_FORMAT ? WIDE_OVERLAY_FORMAT : 4);
	ini.Put_Int(BASIC, "CarryOverCap", CarryOverCap / 100);
	ini.Put_Bool(BASIC, "EndOfGame", IsEndOfGame);
	ini.Put_Bool(BASIC, "SkipScore", IsSkipScore);
	ini.Put_Bool(BASIC, "OneTimeOnly", IsOneTimeOnly);
	ini.Put_Bool(BASIC, "SkipMapSelect", IsNoMapSel);
	ini.Put_Bool(BASIC, "Official", true);
	ini.Put_Bool(BASIC, "IgnoreGlobalAITriggers", IsIgnoreGlobalAITriggers);
	ini.Put_Bool(BASIC, "TruckCrate", IsTruckCrate);
	ini.Put_Bool(BASIC, "TrainCrate", IsTrainCargo);
	ini.Put_Int(BASIC, "Percent", Percent);
	ini.Put_TechnoType_List(BASIC, "AllowableUnits", AllowableUnits);
	ini.Put_IntList(BASIC, "AllowableUnitMaximums", AllowableUnitMaximums);

	if (!mplayer) {
		ini.Put_HousesType(BASIC, "Player", PlayerPtr->Class->House);
		ini.Put_VQType(BASIC, "Intro", IntroMovie);
		ini.Put_VQType(BASIC, "Brief", BriefMovie);
		ini.Put_VQType(BASIC, "Win", WinMovie);
		ini.Put_VQType(BASIC, "Lose", LoseMovie);
		ini.Put_VQType(BASIC, "Action", ActionMovie);
		ini.Put_VQType(BASIC, "PostScore", PostScoreMovie);
		ini.Put_VQType(BASIC, "PreMapSelect", PreMapSelectMovie);
		ini.Put_ThemeType(BASIC, "Theme", TransitTheme);
		ini.Put_Float(BASIC, "CarryOverMoney", CarryOverPercent);
		ini.Put_Bool(BASIC, "TimerInherit", IsInheritTimer);
		ini.Put_Bool(BASIC, "FillSilos", IsMoneyTiberium);
		ini.Put_Int(BASIC, "StartingDropships", StartingDropships);
		ini.Put_Int(BASIC, "HomeCell", Home);
		ini.Put_Int(BASIC, "AltHomeCell", AltHome);
	}

	ini.Put_Int(BASIC, "MultiplayerOnly", IsMultiplayerOnly);
	ini.Put_Bool(BASIC, "TiberiumGrowthEnabled", IsTibGrowth);
	ini.Put_Bool(BASIC, "VeinGrowthEnabled", IsVeinGrowth);
	ini.Put_Bool(BASIC, "IceGrowthEnabled", IsIceGrowth);
	ini.Put_Bool(BASIC, "UseMPAIBaseNodes", IsMPAIBaseNodes);
	ini.Put_Bool(BASIC, "TiberiumDeathToVisceroid", IsTiberiumDeathToVisceroid);
	ini.Put_Bool(BASIC, "FreeRadar", IsFreeRadar);

	ini.Put_Int(BASIC, "InitTime", InitTime);

	Write_Local_INI(ini);

	char const * const LIGHTING = "Lighting";
	ini.Clear(LIGHTING);
	ini.Put_Float(LIGHTING, "Ambient", ((double)AmbientLight) / 100.0);
	ini.Put_Float(LIGHTING, "Red",     ((double)RedTint)      / 100.0);
	ini.Put_Float(LIGHTING, "Green",   ((double)GreenTint)    / 100.0);
	ini.Put_Float(LIGHTING, "Blue",    ((double)BlueTint)     / 100.0);
	ini.Put_Float(LIGHTING, "Ground",  ((double)GroundLight)  / NORMAL_LIGHT);
	ini.Put_Float(LIGHTING, "Level",   ((double)LevelLight)   / NORMAL_LIGHT);
	ini.Put_Float(LIGHTING, "IonAmbient", ((double)IonAmbientLight) / 100.0);
	ini.Put_Float(LIGHTING, "IonRed",     ((double)IonRedTint)      / 100.0);
	ini.Put_Float(LIGHTING, "IonGreen",   ((double)IonGreenTint)    / 100.0);
	ini.Put_Float(LIGHTING, "IonBlue",    ((double)IonBlueTint)     / 100.0);
	ini.Put_Float(LIGHTING, "IonGround",  ((double)IonGroundLight)  / NORMAL_LIGHT);
	ini.Put_Float(LIGHTING, "IonLevel",   ((double)IonLevelLight)   / NORMAL_LIGHT);
	// gamemd writes the Dominator lighting next (0x68B79C to 0x68B88C); the change rate is kept in thousandths like Ground.
	ini.Put_Float(LIGHTING, "DominatorAmbient", LightingIni::Percent_Written(DominatorAmbientLight));
	ini.Put_Float(LIGHTING, "DominatorRed", LightingIni::Percent_Written(DominatorRedTint));
	ini.Put_Float(LIGHTING, "DominatorGreen", LightingIni::Percent_Written(DominatorGreenTint));
	ini.Put_Float(LIGHTING, "DominatorBlue", LightingIni::Percent_Written(DominatorBlueTint));
	ini.Put_Float(LIGHTING, "DominatorGround", LightingIni::Thousandths_Written(DominatorGroundLight));
	ini.Put_Float(LIGHTING, "DominatorLevel", LightingIni::Thousandths_Written(DominatorLevelLight));
	ini.Put_Float(LIGHTING, "DominatorAmbientChangeRate", LightingIni::Thousandths_Written(DominatorAmbientChangeRate));
	return(true);
}


/// <summary>
/// Adjusts a time value to suit the speed of this machine.
/// Use this routine where a delay should feel the same regardless of the processor it
/// runs on. The value is scaled against a normalized machine speed.
/// </summary>
/// <returns>Returns with the time value scaled for this machine.</returns>
int Adjust_To_CPU_Timing(int time)
{
	static const double P_SIX_TWEAK = .8;
	static const double TIME_SCALE = 200;

	int cpu_type;

	int speed = 0;

	Get_CPU_Type(cpu_type, NULL, 0);

	if (cpu_type > PROC_PENTIUM_PRO) {
		time = (int)(time * P_SIX_TWEAK);
	}

	double hiscale = ((__int64)2 << 31);

	unsigned int lo;
	unsigned int hi;
	lo = Get_CPU_Rate(hi);

	if (lo != 0 || hi != 0) {
		speed = (int)(((double)lo + ((double)hi * hiscale)) / (double)1000000);
	}

	time = (int)(time * TIME_SCALE / speed);
	return(time);
}


/// <summary>
/// Submits the scenario state to a CRC calculation.
/// The elapsed timer is left out: it counts the computer's clock, so it differs between runs
/// of one game.
/// </summary>
void ScenarioClass::Compute_CRC(CRCEngine & crc) const
{
	crc(Description);
	crc(IntroMovie);
	crc(BriefMovie);
	crc(BriefingText);
	crc(WinMovie);
	crc(LoseMovie);
	crc(ActionMovie);
	crc(PostScoreMovie);
	crc(PreMapSelectMovie);
	crc(PlayerHouse);
	crc(Percent);
	crc(TransitTheme);
	crc(CarryOverPercent);
	crc(IsMultiplayerOnly);
	crc(IsMPAIBaseNodes);
	crc(IsInheritTimer);
	crc(CarryOverCap / 100);
	crc(BridgeCount);
	crc(IsEndOfGame);
	crc(Campaign);
	crc(IsSkipScore);
	crc(IsOneTimeOnly);
	crc(IsNoMapSel);
	crc(IsMoneyTiberium);
	crc(IsIgnoreGlobalAITriggers);
	crc(IsTruckCrate);
	crc(Percent);
	crc(StartingDropships);
	crc((int)MissionTimer);
	crc((int)ShroudTimer);
	crc((int)FogTimer);
	crc((int)IceGrowthTimer);
	crc((int)VeinGrowthTimer);
	crc(Difficulty);
	crc(CDifficulty);
	crc(Theater);
	crc(GroundLight);
	crc(LevelLight);
	crc(IsFreeRadar);
	crc(IonAmbientLight);
	crc(IonRedTint);
	crc(IonGreenTint);
	crc(IonBlueTint);
	crc(IonGroundLight);
	crc(IonLevelLight);
	crc(AmbientLight);
	crc(CurrentAmbientLight);
	crc(DesiredAmbientLight);
	crc(DominatorAmbientLight);
	crc(DominatorRedTint);
	crc(DominatorGreenTint);
	crc(DominatorBlueTint);
	crc(DominatorGroundLight);
	crc(DominatorLevelLight);
	crc(DominatorAmbientChangeRate);
	crc(NukeAmbientChangeRate);
	crc(TeamsPresent);

	// Only variables that count go into the checksum, so that it stays the same for a map without them.
	auto const submit = [&crc](int index, int value) {
		if (value != 0 && value != 1) {
			crc(index);
			crc(value);
		}
	};
	for (bool const is_global : {false, true}) {
		ScenarioFlagType const * flags = is_global ? GlobalFlags : LocalFlags;
		int const count = is_global ? ARRAY_SIZE(GlobalFlags) : ARRAY_SIZE(LocalFlags);
		for (int index = 0; index < count; index++) {
			submit(index, flags[index].Value);
		}
		for (auto const & [number, variable] : ExtraVariables[is_global]) {
			submit(number, variable.Value);
		}
	}
}


/// <summary>
/// Fetches a unique identification number.
/// This routine hands out a number that nothing else in the scenario shares.
/// </summary>
/// <returns>Returns with the newly allocated identifier.</returns>
int ScenarioClass::Get_Unique_ID(void)
{
	UniqueID++;

	return(UniqueID);
}


std::vector<std::pair<WAYPOINT, Cell>>::const_iterator ScenarioClass::Find_Extra_Waypoint(WAYPOINT waypoint) const
{
	return(std::lower_bound(ExtraWaypoints.begin(), ExtraWaypoints.end(), waypoint,
		[](std::pair<WAYPOINT, Cell> const & entry, WAYPOINT number) { return(entry.first < number); }));
}


/// <summary>
/// Fetches the cell that a waypoint is anchored to.
/// </summary>
/// <returns>Returns with the cell the waypoint occupies, or CELL_NONE for a waypoint that is not placed,
/// whatever its number.</returns>
Cell ScenarioClass::Get_Waypoint_Cell(WAYPOINT waypoint) const
{
	if (waypoint < 0) {
		return(CELL_NONE);
	}
	if (waypoint < WAYPT_COUNT) {
		return(Waypoint[waypoint]);
	}
	auto const found = Find_Extra_Waypoint(waypoint);
	return((found != ExtraWaypoints.end() && found->first == waypoint) ? found->second : CELL_NONE);
}


/// <summary>
/// Fetches the waypoint's cell as a target.
/// This routine is used where mission and trigger logic needs something it can be sent to
/// rather than a bare cell number.
/// </summary>
/// <returns>Returns with a pointer to the cell object the waypoint occupies. A waypoint that is not
/// placed gives the cell Map returns for CELL_NONE.</returns>
AbstractClass * ScenarioClass::Get_Waypoint_Target(WAYPOINT waypoint) const
{
	return(&Map[Get_Waypoint_Cell(waypoint)]);
}


/// <summary>
/// Fetches the coordinate at the center of a waypoint's cell.
/// A waypoint that sits under a bridge is lifted to the bridge deck, so that whatever is
/// sent there travels over the span rather than beneath it.
/// </summary>
/// <returns>Returns with the coordinate of the waypoint. A waypoint that is not placed gives the
/// center of the cell Map returns for CELL_NONE.</returns>
Coord ScenarioClass::Get_Waypoint_Coord(WAYPOINT waypoint) const
{
	CellClass const * cell = &Map[Get_Waypoint_Cell(waypoint)];
	Coord coord = cell->Center_Coord();

	if (cell->IsUnderBridge || cell->WasUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	return(coord);
}


/// <summary>
/// Removes every waypoint from the scenario.
/// This routine is used when the scenario is being torn down to make room for another.
/// </summary>
void ScenarioClass::Clear_All_Waypoints(void)
{
	for (int index = 0; index < ARRAY_SIZE(Waypoint); index++) {
		Waypoint[index] = CELL_NONE;
	}
	ExtraWaypoints.clear();
}


/// <summary>
/// Has this waypoint been placed on the map?
/// </summary>
/// <returns>bool; Does the waypoint refer to a real cell?</returns>
bool ScenarioClass::Is_Valid_Waypoint(WAYPOINT waypoint) const
{
	return(Get_Waypoint_Cell(waypoint) != CELL_NONE);
}


/// <summary>
/// Lists the numbers of the placed waypoints in ascending order.
/// </summary>
std::vector<WAYPOINT> ScenarioClass::Placed_Waypoints(void) const
{
	std::vector<WAYPOINT> placed;
	for (int index = 0; index < WAYPT_COUNT; index++) {
		if (Waypoint[index] != CELL_NONE) {
			placed.push_back(index);
		}
	}
	for (auto const & entry : ExtraWaypoints) {
		placed.push_back(entry.first);
	}
	return(placed);
}


/// <summary>
/// Reads the waypoint list from an INI database.
/// Keys from 0 to WAYPT_COUNT - 1 are read as Yuri's Revenge reads them. Any higher number is
/// also read, as Phobos reads it, so that scripts and triggers naming it find its cell.
/// No cell is touched, so this may run before the map itself has been read.
/// </summary>
void ScenarioClass::Read_Waypoints(CCINIClass const & ini)
{
	static char const * const WAYNAME = "Waypoints";
	char buf[20];

	for (int i = 0; i < WAYPT_COUNT; i++) {
		snprintf(buf, sizeof(buf), "%d", i);
		int val = ini.Get_Int(WAYNAME, buf, 0);
		if (val == 0) {
			Waypoint[i] = CELL_NONE;
		} else {
			Waypoint[i] = Cell(val % 1000, val / 1000);
		}
	}

	ExtraWaypoints.clear();
	int const count = ini.Entry_Count(WAYNAME);
	for (int index = 0; index < count; index++) {
		char const * entry = ini.Get_Entry(WAYNAME, index);
		char * end = nullptr;
		long const number = std::strtol(entry, &end, 10);
		if (end == entry || number < WAYPT_COUNT) {
			continue;
		}
		int const val = ini.Get_Int(WAYNAME, entry, 0);
		if (val != 0) {
			Set_Waypoint((WAYPOINT)number, Cell(val % 1000, val / 1000));
		}
	}
}


/// <summary>
/// Flags the cell under every placed waypoint so that the editor can display them.
/// </summary>
/// <remarks>Call this once the map's cells exist, since initializing them clears the flags.</remarks>
void ScenarioClass::Flag_Waypoint_Cells(void)
{
	for (WAYPOINT const waypoint : Placed_Waypoints()) {
		Get_Waypoint_CellClass(waypoint)->IsWaypoint = 1;
	}
}


/// <summary>
/// Writes the placed waypoints to an INI database.
/// Waypoints the designer never placed are not recorded.
/// </summary>
void ScenarioClass::Write_Waypoints(CCINIClass & ini) const
{
	static char const * const WAYNAME = "Waypoints";
	char entry[32];

	ini.Clear(WAYNAME);
	for (WAYPOINT const waypoint : Placed_Waypoints()) {
		Cell const cell = Get_Waypoint_Cell(waypoint);
		snprintf(entry, sizeof(entry), "%d", waypoint);
		ini.Put_Int(WAYNAME, entry, cell.Y * 1000 + cell.X);
	}
}


/// <summary>
/// Removes a single waypoint from the scenario.
/// </summary>
void ScenarioClass::Clear_Waypoint(WAYPOINT waypoint)
{
	Set_Waypoint(waypoint, CELL_NONE);
}


/// <summary>
/// Anchors a waypoint to the specified cell, or removes it when the cell is CELL_NONE.
/// A negative number is ignored.
/// </summary>
void ScenarioClass::Set_Waypoint(WAYPOINT waypoint, Cell cell)
{
	if (waypoint < 0) {
		return;
	}
	if (waypoint < WAYPT_COUNT) {
		Waypoint[waypoint] = cell;
		return;
	}
	auto const found = ExtraWaypoints.begin() + (Find_Extra_Waypoint(waypoint) - ExtraWaypoints.cbegin());
	bool const present = found != ExtraWaypoints.end() && found->first == waypoint;
	if (cell == CELL_NONE) {
		if (present) {
			ExtraWaypoints.erase(found);
		}
	} else if (present) {
		found->second = cell;
	} else {
		ExtraWaypoints.insert(found, {waypoint, cell});
	}
}


/// <summary>
/// Fetches the cell object that a waypoint is anchored to.
/// </summary>
/// <returns>Returns with a pointer to the cell the waypoint occupies. A waypoint that is not
/// placed gives the cell Map returns for CELL_NONE.</returns>
CellClass * ScenarioClass::Get_Waypoint_CellClass(WAYPOINT waypoint) const
{
	return(&Map[Get_Waypoint_Cell(waypoint)]);
}


/// <summary>
/// Finds the name of the first waypoint that has not been placed.
/// This routine is used by the editor when it must offer the designer a fresh waypoint.
/// </summary>
/// <returns>Returns with the name of the first unused waypoint, or an empty string if
/// every waypoint has been placed.</returns>
char const * ScenarioClass::First_Unused_Waypoint_Name(void) const
{
	for (int index = 0; index < ARRAY_SIZE(Waypoint); index++) {
		if (!Is_Valid_Waypoint(index)) {
			return(Waypoint_To_Name(index));
		}
	}
	return("");
}
