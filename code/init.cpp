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

/* $Header: /CounterStrike/INIT.CPP 8     3/14/97 5:15p Joe_b $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : INIT.CPP                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : January 20, 1992                                             *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Anim_Init -- Initialize the VQ animation control structure.                               *
 *   Bootstrap -- Perform the initial bootstrap procedure.                                     *
 *   Calculate_CRC -- Calculates a one-way hash from a data block.                             *
 *   Init_Authorization -- Verifies that the player is authorized to play the game.            *
 *   Init_Bootstrap_Mixfiles -- Registers and caches any mixfiles needed for bootstrapping.    *
 *   Init_Bulk_Data -- Initialize the time-consuming mixfile caching.                          *
 *   Init_CDROM_Access -- Initialize the CD-ROM access handler.                                *
 *   Init_Color_Remaps -- Initialize the text remap tables.                                    *
 *   Init_Expansion_Files -- Fetch any override expansion mixfiles.                            *
 *   Init_Fonts -- Initialize all the game font pointers.                                      *
 *   Init_Game -- Main game initialization routine.                                            *
 *   Init_Heaps -- Initialize the game heaps and buffers.                                      *
 *   Init_Keys -- Initialize the cryptographic keys.                                           *
 *   Init_Mouse -- Initialize the mouse system.                                                *
 *   Init_One_Time_Systems -- Initialize internal pointers to the bulk data.                   *
 *   Init_Random -- Initializes the random-number generator                                    *
 *   Init_Secondary_Mixfiles -- Register and cache secondary mixfiles.                         *
 *   Load_Recording_Values -- Loads recording values from recording file                       *
 *   Load_Title_Page -- Load the background art for the title page.                            *
 *   Obfuscate -- Sufficiently transform parameter to thwart casual hackers.                   *
 *   Parse_Command_Line -- Parses the command line parameters.                                 *
 *   Parse_INI_File -- Parses CONQUER.INI for special options                                  *
 *   Play_Intro -- plays the introduction & logo movies                                        *
 *   Save_Recording_Values -- Saves recording values to a recording file                       *
 *   Select_Game -- The game's main menu                                                       *
 *   Load_Prolog_Page -- Loads the special pre-prolog "please wait" page.                      *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "init.h"
#include "phobosupkeep.h"
#include "sidebargrid.h"
#include "superbar.h"
#include "phobosdebug.h"
#include "playerdisplay.h"
#include "rulescheck.h"
#include "rulesreload.h"

#include "_bench.h"
#include "_command.h"
#include "_convert.h"
#include "_deploymentconfig.h"
#include "_font.h"
#include "_keyboar.h"
#include "_logic.h"
#include "_map.h"
#include "_mixfile.h"
#include "_mono.h"
#include "_palette.h"
#include "_pk.h"
#include "_rand.h"
#include "_rect.h"
#include "_rules.h"
#include "_script.h"
#include "_surface.h"
#include "uicolors.h"
#include "viewzoom.h"
#include "_tactica.h"
#include "_theater.h"
#include "_timer.h"
#include "_tooltip.h"
#include "_uicontrol.h"
#include "_vanim.h"
#include "_voxel.h"
#include "abstract.h"
#include "addon.h"
#include "autotest.h"
#include "agentbridge.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "alphashp.h"
#include "anim.h"
#include "armortypes.h"
#include "audio/audioengine.h"
#include "autosave.h"
#include "beacon.h"
#include "bench.h"
#include "bgfxbackend.h"
#include "bitfont.h"
#include "gamefont.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "cameopcx.h"
#include "bullet.h"
#include "bullettype.h"
#include "campaign.h"
#include "campaignname.hh"
#include "cameramoves.h"
#include "ccfile.h"
#include "cctooltip.h"
#include "cdfile.h"
#include "cell.h"
#include "chat.h"
#include "command.h"
#include "conquer.h"
#include "csf.h"
#include "custompalette.h"
#include "data.h"
#include "dbgprint.h"
#include "debugconsole.h"
#include "debugmode.h"
#include "deploymentconfig.h"
#include "dialog.h"
#include "drawpure.h"
#include "dsurface.h"
#include "ebolt.h"
#include "linetrail.h"
#include "hotkeytiming.h"
#include "interfacecommands.h"
#include "keybindings.h"
#include "keybinddefaults.h"
#include "radbeam.h"
#include "egos.h"
#include "empulse.h"
#include "enviro.h"
#include "except.h"
#include "expand.h"
#include "factory.h"
#include "fog.h"
#include "gamedirs.h"
#include "gamedlg.h"
#include "gamewindow.h"
#include "getcpu.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "hudmod.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "intro.h"
#include "ion.h"
#include "ionblast.h"
#include "ipxmgr.h"
#include "keyboard.h"
#include "windowevent.hh"
#include "language/language.h"
#include "laser.h"
#include "light.h"
#include "lightcon.h"
#include "loaddlg.h"
#include "loadprogress.h"
#include "logic.h"
#include "mainopt.h"
#include "misc.h"
#include "mixfile.h"
#include <optional>
#include "cinematic.h"
#include "mods.h"
#include "mono.h"
#include "movie.h"
#include "mplayer.h"
#include "mpload.h"
#include "msgbox.h"
#include "netdlg.h"
#include "netdlg2.h"
#include "newmenu.h"
#include "obscure.h"
#include "opents_build.h"
#include "overlay.h"
#include "overtype.h"
#include "ovrlight.h"
#include "ownrdraw.h"
#include "packcontent.h"
#include "packetlog.h"
#include "partsys.h"
#include "planning.h"
#include "queue.h"
#include "ramfile.h"
#include "rawfile.h"
#include "recordingvalues.h"
#include "revent.h"
#include "rndstraw.h"
#include "rules.h"
#include "saveload.h"
#include "savemgr.h"
#include "savever.h"
#include "startupfail.h"
#include "startuptrace.h"
#include "scenario.h"
#include "scheme.h"
#include "script.h"
#include "sdl/sdlwindow.h"
#include "session.h"
#include "shellmap.h"
#include "replay.h"
#include "report/reportsend.h"
#include "side.h"
#include "skirmish.h"
#include "slowframe.h"
#include "smudtype.h"
#include "spawner.h"
#include "stimer.h"
#include "strutil.h"
#include "suprtype.h"
#include "tactical.h"
#include "tag.h"
#include "team.h"
#include "techno.h"
#include "terrain.h"
#include "theme.h"
#include "timer.h"
#include "tracker.h"
#include "referrers.h"
#include "trigger.h"
#include "tube.h"
#include "tutorial.h"
#include "unitservice.h"
#include "ui/dev/uiperfoverlay.h"
#include "ui/uimodtheme.h"
#include "ui/screens/campaign/uicampaign.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"
#include "ui/screens/cncnet/uicncnet.h"
#include "updatecheck.h"
#include "ui/screens/cncnetlobby/uicncnetlobby.h"
#include "ui/screens/credits/uicredits.h"
#include "ui/screens/menu/uimenu.h"
#include "ui/screens/movies/uimovies.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "ui/screens/replays/uireplays.h"
#include "ui/screens/stats/uistatspage.h"
#include "ui/screens/version/uiversion.h"
#include "ui/uienginehost.h"
#include "uicontrol.h"
#include "unit.h"
#include "unittype.h"
#include "vein.h"
#include "voc.h"
#include "vox.h"
#include "vqoption.h"
#include "watchhud.h"
#include "wave.h"
#include "waypoint.h"
#include "winstub.h"
#include "wsproto.h"
#include "wspudp.h"
#include "wwfont.h"
#include "xstraw.h"

#include "bench.hh"
#include "scrnsel.hh"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <conio.h>
#include <ctime>
#include <dos.h>
#include <set>
#include <string>
#include <system_error>
#include <unordered_set>
#include <vector>

extern VoxelDataStruct DropPodVoxel;

/**********************************************************************
**	Optional parameter control for special options.
*/

/*
**	Enable the set of limited cheat key options.
*/
#ifdef _DEBUG
#define	PARM_PLAYTEST		static_cast<int>(0xF7DDC227u)		// "PLAYTEST"
#endif

/*
**	Enable the full set of cheat key options.
*/
#ifdef _DEBUG
#ifndef PARM_PLAYTEST
#define	PARM_PLAYTEST		static_cast<int>(0xF7DDC227u)		// "PLAYTEST"
#endif
#endif

#define	PARM_INSTALL		static_cast<int>(0xD95C68A2u)		//	"FROMINSTALL"


/****************************************
**	Function prototypes for this module **
*****************************************/
static void Play_Intro(bool sequenced=false);
static void Init_Color_Remaps(void);
static void Init_Heaps(void);
static bool Init_Expansion_Files(void);
static bool Init_One_Time_Systems(void);
static bool Init_Fonts(void);
static bool Init_Bootstrap_Mixfiles(void);
static bool Init_Secondary_Mixfiles(void);
static bool Mount_Side_Mixfiles(int id, bool required);
static void Init_Mouse(void);
static bool Bootstrap(void);
static bool Init_Bulk_Data(void);
static void Init_Keys(void);
static bool Init_Rules(void);
static bool Load_Rule_Files(CCINIClass & art_ini);
static void Init_Commands(void);
static CampaignType Choose_Campaign(void);

// The menu the title menu comes back on. A player who backs out of a screen that the Single Player or the Multiplayer menu
// opened returns to that menu rather than to the main one.
enum TitleMenuType {
	TITLE_MENU_MAIN,
	TITLE_MENU_SINGLE_PLAYER,
	TITLE_MENU_MULTIPLAYER,
};
static TitleMenuType ReopenMenu = TITLE_MENU_MAIN;

static void Init_Threads(void);
void Version_Dialog(void);

#define ATTRACT_MODE_TIMEOUT	TIMER_MINUTE		// timeout for attract mode

bool Load_Recording_Values(CCFileClass & file);
bool Save_Recording_Values(CCFileClass & file);

struct CheatEntryStruct {
	bool * State;
	char const * CheatString;
	char const * VersionSuffix;	/// Suffix appended to version string
	bool IsAllowedInMP;
};

static CheatEntryStruct CheatEntries[] = {
	{ &VisceroidsAsSnoBees,    "PENGO",    " PG", false },
	{ &Just4Fun,               "THETEAM",  NULL,  false },
};

static void Cheat_Disable(void);
static bool Cheat_Key_Process(char chr);
static void Cheat_Version_Suffix(char * string);
static std::string Version_Text(void);
static void Startup_Notice_Show(void);
static void Startup_Notice_Hide(void);



/// <summary>
/// Reads a base game file and the expansion's counterpart into one database.
/// The expansion's file is read over the base one, and either file on its own is enough, so a
/// deployment may ship the content in whichever of the two it belongs in.
/// </summary>
/// <param name="ini">The database both files are read into.</param>
/// <param name="basename">The name of the base game's file.</param>
/// <param name="expansion">The name of the expansion's file.</param>
/// <returns>bool; Was either file read?</returns>
static bool Read_INI_And_Expansion(CCINIClass & ini, char const * basename, char const * expansion)
{
	char const * const names[] = {basename, expansion};
	bool read = false;

	for (char const * name : names) {
		CCFileClass file(name);

		if (file.Is_Available() == false) {
			continue;
		}

		if (ini.Load(file, false)) {
			read = true;
		} else {
			DebugString("Failed to load %s!\n", name);
		}
	}

	return(read);
}


/// <summary>
/// Makes an [#include] section in any INI file read from here on find its files as the game
/// finds data files, loose in the search folders or inside any mounted archive.
/// </summary>
static void Install_INI_Include_Reader(void)
{
	INIClass::Set_Include_Reader([](char const * name, std::string & text) {
		CCFileClass file(name);
		if (!file.Is_Available()) {
			return(false);
		}

		FileStraw straw(file);
		char block[4096];
		text.clear();
		for (;;) {
			int const got = straw.Get(block, sizeof(block));
			if (got <= 0) {
				break;
			}
			text.append(block, (std::size_t)got);
		}
		return(true);
	});
}


/// <summary>
/// Reads the sound list and the announcer's lines of the configuration in force, in place of the ones read before.
/// </summary>
static bool Read_Sound_Files(void)
{
	DebugString("Reading %s\n", DeploymentConfig.SoundFile.c_str());

	CCINIClass ini;
	if (!Read_INI_And_Expansion(ini, DeploymentConfig.SoundFile.c_str(), DeploymentConfig.SoundExpansionFile.c_str())) {
		DebugString("Failed to read %s or %s!\n", DeploymentConfig.SoundFile.c_str(), DeploymentConfig.SoundExpansionFile.c_str());
		return(false);
	}

	Free_Vocs();
	Init_Vocs(ini);
	Load_Eva();
	return(true);
}


/// <summary>
/// Reads the music list of the configuration in force, in place of the one read before, and looks for its files.
/// </summary>
static bool Read_Theme_File(void)
{
	DebugString("Reading %s\n", DeploymentConfig.ThemeFile.c_str());

	CCINIClass ini;
	if (!Read_INI_And_Expansion(ini, DeploymentConfig.ThemeFile.c_str(), DeploymentConfig.ThemeExpansionFile.c_str())) {
		DebugString("Failed to read %s or %s!\n", DeploymentConfig.ThemeFile.c_str(), DeploymentConfig.ThemeExpansionFile.c_str());
		return(false);
	}

	Theme.Free_Themes();
	Theme.Init_Themes(ini);
	Theme.Scan();
	return(true);
}


static void Read_Tutorial_Text(void)
{
	INIClass ini;
	CCFileClass file(DeploymentConfig.TutorialFile.c_str());
	ini.Load(file);
	TutorialText.Read_Base(ini);
}


static bool Cache_Main_Archives(void)
{
	for (MFCD * mix : {ConquerMix, BaseConquerMix, CameoMix, BaseCameoMix}) {
		if (mix == NULL || !mix->Cache()) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Mounts the archives of a start by the configuration, the file search and the mods in force, and reads the string tables
/// among them. Archives mounted before are mounted again, not read again (see Mount_Startup_Archive).
/// </summary>
bool Mount_Startup_Archives(void)
{
	return(Init_Bootstrap_Mixfiles() && Init_Secondary_Mixfiles() && Cache_Main_Archives());
}


// Fetches the shapes that are fetched once for every game again, for archives that hold others.
static void Fetch_Shared_Shapes(void)
{
	ObjectTypeClass::One_Time();
	UnitTypeClass::One_Time();
	AircraftTypeClass::One_Time();
	Map.Fetch_Shared_Shapes();
}


/// <summary>
/// Reads the rules, art, AI, sounds, music and the other files a start reads once, for the configuration and the archives
/// in force, as they are after a mission pack came into use or went out of it. The types themselves are made again when a
/// scenario starts or a save is loaded, which has to follow before a game runs.
/// </summary>
void Read_Game_Data_Again(void)
{
	FileProbeScope const probes;

	Theme.Stop();
	Stop_All_Sound_Effects();
	Stop_Speaking();

	CCINIClass art_ini;
	if (!Load_Rule_Files(art_ini)) {
		DebugString("The rules files could not all be read.\n");
	}
	Forget_Lobby_Rules();
	Read_Sound_Files();
	Read_Tutorial_Text();
	TheaterClass::Clear();
	Prepare_Theater_Roster();
	Prepare_Side_Roster();
	Read_Theme_File();
	Hud_Mod_Load();

	Forget_PCX_Cameos();
	Forget_Custom_Palettes();
	Fetch_Shared_Shapes();

	// The theater's archives are mounted for the theater that differs from the last one.
	LastTheater = THEATER_NONE;
}


/***********************************************************************************************
 * Init_Game -- Main game initialization routine.                                              *
 *                                                                                             *
 *    Perform all one-time game initializations here. This includes all                        *
 *    allocations and table setups. The intro and other one-time startup                       *
 *    tasks are also performed here.                                                           *
 *                                                                                             *
 * INPUT:   argc,argv   -- Command line arguments.                                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this ONCE!                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *=============================================================================================*/
int Init_Game(int , char * [])
{
	// The start asks for some five hundred files that are optional, each in every search path. Their folders are listed once and
	// the listings go when the start is over, so a file that a menu page or a download adds later is found.
	FileProbeScope const probes;

	DebugString("Init Game\n");
	Scen = new ScenarioClass;

	if (Scen == NULL) {
		DebugString("Failed to instantiate Scenario!\n");
		return(-1);
	}

	Rule = new RulesClass;

	if (Rule == NULL) {
		DebugString("Failed to instantiate Rules!\n");
		return(-1);
	}

	/*
	**	Allocate the benchmark tracking objects in debug builds; no runtime capability check
	**	is needed since the supported minimum hardware always qualifies.
	*/
#ifdef _DEBUG
	DebugString("Creating benchmarks\n");
	Benches = new Benchmark [BENCH_COUNT];
#endif

	/*
	**	Initialize the encryption keys.
	*/
	DebugString("Init Encryption Keys.\n");

	Init_Keys();

	/*
	**	Bootstrap as much as possible before error-prone initializations are
	**	performed. This bootstrap process will enable the error message
	**	handler to function.
	*/
	DebugString("Bootstrap.....");

	if (!Bootstrap()) {
		DebugStringNoPrefix(" ..Failed to bootstrap!\n");
		return(-1);
	}

	DebugStringNoPrefix(" ...OK\n");
	Startup_Mark("bootstrap archives, fonts and palettes");

	/*
	**	Check for an initialize a working mouse pointer. Display error and bail if
	**	no mouse driver is installed.
	*/
	DebugString("Init Mouse\n");

	Init_Mouse();
	Startup_Mark("mouse");

	/*
	**	Register and cache any secondary mixfiles.
	*/
	DebugString("Init Secondary Mixfiles.....");

	if (!Init_Secondary_Mixfiles()) {
		DebugStringNoPrefix(" ...Failed!!!\n");
		return(-1);
	}

	DebugStringNoPrefix(" ...OK\n");
	ScoresPresent = true;
	Theme.Scan();

	Startup_Mark("secondary archives");
	Mount_Side_Mixfiles(0, false);
	Startup_Mark("side archives");

	DebugString("Init Campaigns\n");
	Init_Campaigns();
	Startup_Mark("campaigns");

	/*
	**	Initialize the game object heaps as well as other rules-dependant buffer allocations.
	*/
	DebugString("Init Heaps\n");
	Init_Heaps();

	DebugString("Init Threads\n");
	Init_Threads();

	/*
	**	Read game options, so the GameSpeed is initialized when multiplayer
	**	dialogs are invoked. (GameSpeed must be synchronized between systems.)
	*/
	DebugString("Reading Game Settings\n");
	Options.Load_Settings();
	SaveManager.Autosave.Set_Interval_Minutes(Options.AutoSaveMinutes);
	if (!Spawner_Is_Requested()) {
		SaveManager.Prepare_Save_Files();
	}
	Startup_Mark("heaps, threads and settings");

	/*
	**	Initialize the animation system.
	*/
	DebugString("Init Anim System\n");
	Anim_Init();

	/*
	**	Play the startup animation.
	*/
	if (!Spawner_Is_Requested()) {
		if (Special.IsFromInstall == true) {
			DebugString("Playing first time intro sequence.\n");
			Play_Movie("EVA.VQA", THEME_NONE, false);
		}

		DebugString("Playing startup movies.\n");
		Play_Movie("WWLOGO.VQA", THEME_NONE);
		if (!Get_New_Menu()->MixFile) {
			if (CCFileClass("FS_TITLE.VQA").Is_Available() == true) {
				Play_Movie("FS_TITLE.VQA", THEME_NONE, false);
			} else {
				Play_Movie("STARTUP.VQA", THEME_NONE, false);
			}
		}
	}

	Startup_Mark("movies and animation system");
	Draw_Menu_Background();
	Startup_Notice_Show();
	Call_Back();
	Startup_Mark("loading notice shown");

	/*
	**	Initialize the text remap tables.
	*/
	DebugString("Init Color Remap Tables\n");
	Init_Color_Remaps();

	/*
	**
	*/
	DebugString("Creating TacticalMap\n");

	delete TacticalMap;
	TacticalMap = new Tactical;

	if (TacticalMap == NULL) {
		DebugString("Failed to create TacticalMap!\n");
		return(-1);
	}

	/*
	**	Set the logic page to the seenpage.
	*/
	LogicalSurface = HiddenSurface;

	/*
	**	Initialize the bulk data. This takes the longest time and must be performed once
	**	before the regular game starts.
	*/
	Load_Progress_Step("Loading game data...", 0.05);
	DebugString("Init Bulk Data\n");

	if (!Init_Bulk_Data()) {
		return(-1);
	}
	Startup_Mark("bulk data");

	DebugString("Reading %s\n", DeploymentConfig.UIFile.c_str());
	if (!UIControls.Read_INI_File(DeploymentConfig.UIFile.c_str(), true)) {
		DebugString("%s not found, using the defaults.\n", DeploymentConfig.UIFile.c_str());
	}

	/*
	**
	*/
	if (!Read_Sound_Files()) {
		return(-1);
	}
	Startup_Mark("sounds and voices");

	/*
	**	Find and process any rules for this game.
	*/
	Load_Progress_Step("Reading the rules...", 0.2);
	DebugString("Init Rules\n");

	if (!Init_Rules()) {
		DebugString("Failed to initialize Rules!\n");
		return(-1);
	}

	Startup_Mark("rules");

	// A map names its theater before anything else about it is read.
	Prepare_Theater_Roster();

	// A score's Side= names a side the rules declare, so the roster is built before the scores are read.
	Prepare_Side_Roster();
	Startup_Mark("theater and side rosters");

	Load_Progress_Step("Reading sounds and music...", 0.4);
	if (!Read_Theme_File()) {
		return(-1);
	}
	Startup_Mark("music");

	Session.MaxPlayers = Rule->MaxPlayers;

	GadgetClass::Set_Color_Scheme(DEFAULT_GADGET_SCHEME);


	/*
	**	Initialize the multiplayer score values
	*/
	Session.GamesPlayed = 0;
	Session.NumScores = 0;
	Session.CurGame = 0;
	Session.Score.clear();

	/*
	**	Copy the title screen's palette into the GamePalette & OriginalPalette,
	**	because the options Load routine uses these palettes to set the brightness, etc.
	*/
//	GamePalette = CCPalette;
//	InGamePalette = CCPalette;
//	OriginalPalette = CCPalette;

	Init_Random();

	DebugString("Init Commands\n");
	Init_Commands();

	// The briefing and the credits draw with the owner-draw art, colors and blend masks.
	OwnerDraw::Prepare_Resources();
	Startup_Mark("commands and owner-draw art");
	Pack_Content_Ready();
	Mark_Missions_Of_Game();

	Load_Progress_Step("Preparing the menus...", 0.5);
	DebugString("Game Init Completed.\n");

	return(0);
}


/// <summary>
/// Reads the campaign definitions out of the battle control files.
/// This routine gathers every battle file it can find, along with the expansion's own,
/// so that added campaigns show up in the list beside the ones that shipped.
/// </summary>
void Init_Campaigns(void)
{
	// The lists of the game come from its own files while a mission pack's are in use; a pack's list is read by its path.
	PackFilesScope const own_files{std::string()};

	bool found = false;

	std::vector<ModClass> const packs = Installed_Mission_Packs();

	for (std::string const & name : Search_Files("BATTLE*.INI")) {
		// A battle file a mission pack holds in its folder is the pack's, which it is read as below.
		if (std::any_of(packs.begin(), packs.end(), [&name](ModClass const & pack) {
				std::error_code error;
				return(std::filesystem::is_regular_file(std::filesystem::path(pack.Folder + name), error));
			})) {
			continue;
		}
		CCFileClass file(name.c_str());
		CCINIClass * ini = new CCINIClass;
		ini->Load(file, false);

		if (stricmp(name.c_str(), DeploymentConfig.BattleFile.c_str()) == 0) {
			found = true;
		}

		Read_Battle_INI(*ini);
		delete ini;
	}

	if (!found) {
		CCFileClass file(DeploymentConfig.BattleFile.c_str());
		CCINIClass * ini = new CCINIClass;

		if (ini != NULL) {
			ini->Load(file, false);
			Read_Battle_INI(*ini);
			delete ini;
		}
	}

	CCFileClass file(DeploymentConfig.BattleExpansionFile.c_str());
	if (file.Is_Available() == true) {
		CCINIClass * ini = new CCINIClass;

		if (ini != NULL) {
			ini->Load(file, false);
			Read_Battle_INI(*ini);
			delete ini;
		}
	}

	// Each mission pack's campaigns come from the pack's own battle file, opened by its full path.
	for (ModClass const & pack : packs) {
		if (pack.BattleFile.empty()) {
			continue;
		}
		RawFileClass pack_file(pack.BattleFile.c_str());
		if (!pack_file.Is_Available()) {
			DebugString("[Mods] %s: battle file %s not found.\n", pack.Name.c_str(), pack.BattleFile.c_str());
			continue;
		}
		CCINIClass ini;
		ini.Load(pack_file, false);
		Read_Battle_INI(ini, pack.Folder);
		DebugString("[Mods] %s: campaigns read from %s.\n", pack.Name.c_str(), pack.BattleFile.c_str());
	}

	Read_YR_Campaigns();
	Read_RA2_Campaigns();
	Mark_Missions_Of_Game();
}


/// <summary>
/// Reads the theaters the rules declare, once, before anything can mount one.
/// A theater list replaces the two theaters Tiberian Sun hard-coded rather than adding to
/// them, so a rules file may drop or reorder them; a list naming none leaves those two.
/// Firestorm's theaters are read whenever its rules are installed, not only when its addon
/// is enabled, because a theater's position must not move between games.
/// </summary>
void Prepare_Theater_Roster(void)
{
	bool declared = Rule->Do_Theaters(*RuleINI);

	if (Addon_Installed(ADDON_FIRESTORM)) {
		declared |= Rule->Do_Theaters(FSRuleINI);
	}

	if (!declared) {
		TheaterClass::One_Time();
	}

	for (int index = 0; index < Theaters.Count(); index++) {
		Theaters[index]->Read_INI(*RuleINI);

		if (Addon_Installed(ADDON_FIRESTORM)) {
			Theaters[index]->Read_INI(FSRuleINI);
		}

		DebugString("Theater %d: %s\n", index, Theaters[index]->Name());
	}
}


/// <summary>
/// Reads the countries and the sides they belong to from the rules, so a house's side is
/// known before anything asks for it.
/// </summary>
void Prepare_Side_Roster(void)
{
	Rule->Do_HouseTypes(*RuleINI);
	Rule->Do_Sides(*RuleINI);
	// A launch file is checked before the rules are read in full, and its colors may count the whole list.
	Rule->PhobosKeys.IsUnlimitedColors = RuleINI->Get_Bool("General", "SkirmishUnlimitedColors", false);

	for (int index = 0; index < HouseTypes.Count(); index++) {
		HouseTypes[index]->Read_INI(*RuleINI);
	}
}


/// <summary>
/// Can this campaign be played with the addons that are enabled?
/// A base game campaign is offered only when no addon is running, and an addon's own
/// campaign only when that particular addon is running.
/// </summary>
/// <param name="campaign">The campaign to be tested.</param>
/// <returns>bool; Is the campaign available for the player to select?</returns>
bool Campaign_Available(CampaignClass * campaign)
{
	if (Addon_Enabled(ADDON_ANY) == true) {
		int addon = campaign->RequiredAddon;
		if (addon == ADDON_BASE_GAME) {
			return(false);
		}
		// Addon_Enabled takes only ADDON_ANY or a real addon, so a campaign with any other number is never listed.
		if (addon >= ADDON_ANY && addon < ADDON_COUNT && Addon_Enabled((AddonType)addon)) {
			return(true);
		}
		return(false);
	}

	if (campaign->RequiredAddon == ADDON_BASE_GAME) {
		return(true);
	}

	return(false);
}


/// <summary>
/// Can this campaign's first map be started from a campaign list?
/// The campaign must exist, be available with the addons that are enabled, and name a map rather than a
/// movie sequence or a header line.
/// </summary>
/// <param name="campaign">The campaign to be tested; may be null.</param>
/// <returns>bool; Should the campaign pickers list the campaign?</returns>
bool Campaign_Is_Offered(CampaignClass * campaign)
{
	// A mod's epilogue is watched from the Movies list, so no campaign list offers it as a mission.
	return(campaign != NULL && !campaign->IsOfGame && Campaign_Available(campaign) && Campaign_Is_Mission_File(campaign->ScenarioName)
		&& !Mission_Is_Epilogue(campaign->ScenarioName, campaign->Pack));
}


/// <summary>
/// Asks the player which campaign to play.
/// This routine reads the campaign list first if that has not already happened, and then
/// runs the campaign dialog until the player either commits or backs out.
/// </summary>
/// <returns>Returns with the campaign chosen, or CAMPAIGN_NONE if the player backed out.</returns>
static CampaignType Choose_Campaign(void)
{
	if (Campaigns.Count() == 0) {
		Init_Campaigns();

		if (Campaigns.Count() == 0) {
			return(CAMPAIGN_NONE);
		}
	}

	// The modern menus list the missions in one browser; the classic menus keep their campaign and mission screens.
	if (!Options.IsClassicMenus) {
		std::optional<int> played = UI_Mission_Browser_Dialog();
		return(played.has_value() ? (CampaignType)*played : CAMPAIGN_NONE);
	}

	std::optional<UICampaignEntry> picked = UI_Campaign_Dialog();
	return(picked.has_value() ? (CampaignType)picked->Campaign : CAMPAIGN_NONE);
}


/// <summary>
/// Reads the rules, art and AI files of the configuration in force into their databases, with the mods' overlays over
/// them, in place of what the databases held.
/// </summary>
/// <param name="art_ini">Receives the art expansion file, whose movie list is read apart from the art.</param>
/// <returns>bool; Were the files read? A missing rules file is told by the check of the rules, not here.</returns>
static bool Load_Rule_Files(CCINIClass & art_ini)
{
	for (CCINIClass * ini : {RuleINI, &ArtINI, &FSRuleINI, &MPRuleINI, &FSMPRuleINI, &AIINI, &FSAIINI}) {
		ini->Clear();
	}

	CCFileClass rules_file(DeploymentConfig.RulesFile.c_str());
	RuleINI->Load(rules_file, false);
	Drop_Stock_CraterLevel(*RuleINI);
	Load_Mod_Overlays(ModOverlayType::RULES, *RuleINI);
	Check_Rules_File(DeploymentConfig.RulesFile.c_str(), DeploymentConfig.ArtFile.c_str());

	CCFileClass art_file(DeploymentConfig.ArtFile.c_str());

	if (!ArtINI.Load(art_file, false)) {
		DebugString("Failed to load %s!\n", DeploymentConfig.ArtFile.c_str());
		return(false);
	}
	Load_Mod_Overlays(ModOverlayType::ART, ArtINI);

	CCFileClass art_fs_file(DeploymentConfig.ArtExpansionFile.c_str());

	if (art_fs_file.Is_Available() == true) {
		art_ini.Load(art_fs_file, false);
	}

	if (Addon_Installed(ADDON_FIRESTORM)) {
		CCFileClass rules_fs_file(DeploymentConfig.RulesExpansionFile.c_str());
		if (rules_fs_file.Is_Available() == true) {
			CCINIClass rule_fs;
			if (!FSRuleINI.Load(rules_fs_file, false)) {
				DebugString("Failed to load %s!\n", DeploymentConfig.RulesExpansionFile.c_str());
				return(false);
			}
			Drop_Stock_CraterLevel(FSRuleINI);
		}
	}

	// Unlike the expansion rules above, an unreadable multiplayer file is not fatal; the game
	// starts without that layer.
	CCFileClass rules_mp_file(DeploymentConfig.MultiplayerRulesFile.c_str());

	if (rules_mp_file.Is_Available() == true) {
		if (!MPRuleINI.Load(rules_mp_file, false)) {
			DebugString("Failed to load %s!\n", DeploymentConfig.MultiplayerRulesFile.c_str());
		}
		Drop_Stock_CraterLevel(MPRuleINI);
	}

	if (Addon_Installed(ADDON_FIRESTORM)) {
		CCFileClass rules_mp_fs_file(DeploymentConfig.MultiplayerRulesExpansionFile.c_str());
		if (rules_mp_fs_file.Is_Available() == true) {
			if (!FSMPRuleINI.Load(rules_mp_fs_file, false)) {
				DebugString("Failed to load %s!\n", DeploymentConfig.MultiplayerRulesExpansionFile.c_str());
			}
			Drop_Stock_CraterLevel(FSMPRuleINI);
		}
	}

	CCFileClass ai_file(DeploymentConfig.AIFile.c_str());
	AIINI.Load(ai_file, true);
	Load_Mod_Overlays(ModOverlayType::AI, AIINI);

	if (Addon_Installed(ADDON_FIRESTORM)) {
		CCFileClass ai_fs_file(DeploymentConfig.AIExpansionFile.c_str());
		if (ai_fs_file.Is_Available() == true) {
			CCINIClass ai_fs_ini;
			if (!FSAIINI.Load(ai_fs_file, false)) {
				DebugString("Failed to load %s!\n", DeploymentConfig.AIExpansionFile.c_str());
				return(false);
			}
		}
	}

	return(true);
}


/// <summary>
/// Loads the rules and the art control files.
/// This routine loads the configured rules file, then the art, expansion, multiplayer, AI and
/// language override files, and seeds the multiplayer defaults from the rules just read. The
/// mods' rules, art and AI overlays are read into the same databases as the base files. The
/// addon is chosen later, so the multiplayer expansion file cannot seed them.
/// </summary>
/// <returns>bool; Were the rules loaded successfully?</returns>
static bool Init_Rules(void)
{
	RuleINI = new CCINIClass;
	CCINIClass art_ini;
	if (!Load_Rule_Files(art_ini)) {
		return(false);
	}
	Rule->Color_Schemes(*RuleINI);
	Rule->Do_Movies(ArtINI);
	Rule->Do_Movies(art_ini);
	Movies_Read_RA2_Art();
	Rule->Audio_Visual_Rules(*RuleINI);
	Rule->MPlayer(*RuleINI);
	Rule->MPlayer(MPRuleINI);

	Session.Options.UnitCount = Rule->MPUnitCount;
	BuildLevel = Rule->MPBuildLevel;
	Session.Options.Credits = Rule->MPMoney;
	// A lobby nobody has set up starts from the rules, as the skirmish lobby does.
	Session.Options.GameSpeed = Rule->MPGameSpeed;
	Session.Options.ShortGame = Rule->IsMPShortGame;
	Session.Options.MCVRedeploy = Rule->IsMPMCVRedeploys;
	Session.Options.CrapEngineers = Rule->IsMPMultiEngineer;
	Session.Options.FogOfWar = Rule->IsMPFogOfWar;
	Session.Options.SWAllowed = Rule->IsMPSuperWeapons;
	Session.Options.ComputerAI = Rule->MPComputerAI;
	Session.Options.BuildOffAlly = Rule->IsMPBuildOffAlly;
	// Unlike Yuri's Revenge, whose room starts from AlliesAllowed, a room lets players ally while the rules let alliances change.
	Session.Options.AlliesAllowed = Rule->AllyChangeAllowed;
	Session.Options.BridgeDestruction = Rule->IsMPBridgeDestruction;
	Session.Options.Goodies = Rule->IsMPCrates;
	Session.Options.Bases = Rule->IsMPBasesOn;
	Session.Options.CTF = Rule->IsMPCaptureTheFlag;
	Session.Options.AIPlayers = 0;
	Session.Options.AIDifficulty = DIFF_NORMAL;

	CCFileClass lang_file(DeploymentConfig.LanguageRulesFile.c_str());

	if (lang_file.Is_Available() == true) {
		CCINIClass lang_ini;

		if (lang_ini.Load(lang_file, true) > 1) {
			return(false);
		}

		Rule->Addition(lang_ini);
	}

	return(true);
}


/// <summary>
/// Brings the game's own content back at the main menu after a mission of a mission pack, and the types and rules with it,
/// which the lobbies show before any scenario starts.
/// </summary>
static void Leave_Pack_Content(void)
{
	if (Pack_Content_In_Use().empty()) {
		return;
	}
	Clear_Scenario();
	Pack_Content_Use(std::string());
	Rule->Initialize(*RuleINI);
}


/***********************************************************************************************
 * Select_Game -- The game's main menu                                                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *    fade     if true, will fade the palette in gradually                                     *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *    none.                                                                                    *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *    none.                                                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/05/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
bool Select_Game(bool )
{
	bool gameloaded;				// Has the game been loaded from the menu?
	int selection;					// the default selection
	bool process;					// false = break out of while loop

	static int protocol = -1;

	/// RA2 calls this here, bugfix?
	//Theme.Play_Song(Fetch_Main_Menu_Theme());

	if (Game_Window_Close_Requested()) {
		return(false);
	}

	Show_Mouse();

restart:
	gameloaded = false;
	process = true;

	/*
	**	[Re]set any globals that need it, in preparation for a new scenario
	*/
	GameActive = true;
	Load_Forget_Unplayable();
	Leave_Pack_Content();
	CDFileClass::Use_Received_File("", "");
	Cinematic_Reset();
	PlayerPtr = NULL;
	DoList.clear();
	OutList.clear();
	Frame = 0;
	Scen->MissionTimer = 0;
	Scen->MissionTimer.Stop();
	Scen->CDifficulty = DIFF_NORMAL;
	Scen->Difficulty = DIFF_NORMAL;
	PlayerWins = false;
	PlayerLoses = false;
	PlayerRestarts = false;
	PlayerAborts = false;
	Session.ObiWan = false;
	Session.Forget_Last_Match();
	Options.Give_Back_Game_Speed();
	Debug_Cheats_Reset();
#ifdef _DEBUG
	Debug_Unshroud = false;
#endif
	Map.Set_Cursor_Shape(NULL);
	Map.PendingObjectPtr = 0;
	Map.PendingObject = 0;
	Map.PendingHouse = HOUSE_NONE;

	Session.ProcessTicks = 0;
	Session.ProcessFrames = 0;
	Session.WorstStallTicks = 0;
	Session.PreviousWorstStallTicks = 0;
	Slow_Frame_Stop();
	Packet_Log_Close();
	Session.DesiredFrameRate = 30;
	NewMaxAheadFrame1 = 0;
	NewMaxAheadFrame2 = 0;

	/*
	**	Init multiplayer game scores.  Let Wins accumulate; just init the current
	**	Kills for this game.  Kills of -1 means this player didn't play this round.
	*/
	for (MPlayerScoreType & score : Session.Score) {
		score.Kills[Session.CurGame] = -1;
	}

	/*
	**	Set default mouse shape
	*/
	Map.Set_Default_Mouse(MOUSE_NORMAL, false);

	if (ToolTips != NULL) {
		ToolTips->Activate(false);
	}

	/*
	**	If the last game we played was a multiplayer game, jump right to that
	**	menu by pre-setting 'selection'.
	*/
	if (Session.Type == GAME_NORMAL) {
		selection = SEL_NONE;
	} else {
		selection = SEL_MULTIPLAYER_GAME;
	}
	if (Session.Type != GAME_IPX) {
		Net2_Forget_Room();
	}

	/*
	**	Main menu processing; only do this if we're not in editor mode.
	*/
	if (!Debug_Map) {

		/*
		**	Menu selection processing loop
		*/
		Theme.Play_Song(Fetch_Main_Menu_Theme());

		/*
		**	If we're playing back a recording, load all pertinent values & skip
		**	the menu loop.  Hide the now-useless mouse pointer.
		*/
		if (Session.Play && Session.RecordFile.Is_Available()) {
			if (Session.RecordFile.Open(FileClass::READ) && Load_Recording_Values(Session.RecordFile)) {
				process = false;
				Theme.Stop(true);
			} else {
				Session.RecordFile.Close();
				Session.Play = false;
			}
		}

		/*
		 * A launch replaces the menu once. An ended match or a refusal answers false, so the
		 * process exits and the client sees it go.
		 */
		if (Spawner_Is_Requested()) {
			if (!Spawner_Prepare(gameloaded)) {
				return(false);
			}
			process = false;
			Theme.Stop(true);
		}

		while (process) {

			/*
			**	Display menu and fetch selection from player.
			*/
			if (PacketTransport) {
				Ipx.Shutdown();
			}

			if ((selection == SEL_NONE) && !Debug_ForceScenario) {
				if (Get_New_Menu()->MixFile) {
					selection = New_Main_Menu();
				} else {
					selection = Main_Menu(ATTRACT_MODE_TIMEOUT);
				}
			}

			if (Debug_ForceScenario) {
				selection = SEL_CAMPAIGN_GAME;
			}

			Call_Back();

			switch (selection) {

				case SEL_NEW_SCENARIO:
					new (&Environment) EnvironmentClass;
					Expansion_Dialog();
					Theme.Stop(true);
					Session.Type = GAME_NORMAL;
					process = false;
					break;

				/*
				 * SEL_CAMPAIGN_GAME: Play the game
				 */
				case SEL_CAMPAIGN_GAME: {
					new (&Environment) EnvironmentClass;

					// The Movies list can ask for a campaign's map to be watched as a cinematic, in place of the choice.
					int cinematic_campaign = CAMPAIGN_NONE;
					Scen->Campaign = Cinematic_Take_Request(cinematic_campaign) ? (CampaignType)cinematic_campaign : Choose_Campaign();
					if (Scen->Campaign == CAMPAIGN_NONE) {
						process = true;
						selection = SEL_NONE;
						ReopenMenu = TITLE_MENU_SINGLE_PLAYER;
						break;
					}

					Theme.Stop(true);

					int timeout = (TickCount + 5 * TIMER_SECOND);

					while (Theme.Still_Playing() && (timeout > TickCount)) {
						Call_Back();
					}

					Theme.Stop();
					Session.Type = GAME_NORMAL;
					process = false;
					break;
				}

				/*
				**	Load a saved game.
				*/
				case SEL_LOAD_GAME:
					if (LoadOptionsClass().Load()) {
						Theme.Stop();
						IonStormClass::Restart_Audio();
						process = false;
						gameloaded = true;
					} else {
						// What the failed load left behind is not the game that starts next.
						Load_Forget_Unplayable();
						selection = SEL_NONE;
						ReopenMenu = TITLE_MENU_SINGLE_PLAYER;
					}

					break;

				/*
				**	SEL_MULTIPLAYER_GAME: set 'Session.Type' to network play.
				*/
				case SEL_MULTIPLAYER_GAME: {
						Session.Read_MultiPlayer_Settings();
						Prepare_Side_Roster();

						Session.Suspended = 0;

						switch (Session.Type) {
							/*
							**	If 'Session.Type' isn't already set up for a multiplayer game,
							**	we must prompt the user for which type of multiplayer game
							**	they want.
							*/
						case GAME_NORMAL:
							if (Get_New_Menu()->MixFile == NULL) {
								Session.Type = Select_MPlayer_Game();
								Session.IsWDT = false;
								if (Session.Type == GAME_NORMAL) {
									selection = SEL_NONE;
								}
								if (Session.Type == GAME_SKIRMISH) {
									continue;
								}
							} else {
								selection = SEL_NONE;
								continue;
							}
							break;

						case GAME_SKIRMISH:
							if (!Skirmish_Mode_Dialog()) {
								Session.Type = GAME_NORMAL;
								selection = SEL_NONE;
								ReopenMenu = TITLE_MENU_SINGLE_PLAYER;
							}
							break;

						}
					}
					switch (Session.Type) {
						/*
						**	Internet
						*/
						case GAME_INTERNET:
						case GAME_SKIRMISH:
							Theme.Stop(true);
							process = false;
							break;

						/*
						**	Network: start a new local network game.
						*/
						case GAME_IPX: {
							Cheat_Disable();
							Session.Read_MultiPlayer_Settings();
							Prepare_Side_Roster();

							Session.Type = GAME_IPX;
							Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;

							Ipx.Configure_LAN();

							/*
							**	Init network system & remote-connect
							*/
							Draw_Menu_Background();

							if (Net2Init_Network() && Net2Remote_Connect()) {
								process = false;
								Theme.Stop(true);
							} else {
								// user hit cancel, or init failed
								Session.Type = GAME_NORMAL;
								selection = SEL_NONE;
								ReopenMenu = TITLE_MENU_MULTIPLAYER;

								Ipx.Shutdown();

								std::string host;
								unsigned short port = 0;
								if (Net2Take_Watched_Game(host, port) && Spawner_Watch_Live(host, port, gameloaded)) {
									process = false;
									Theme.Stop(true);
								}
							}
						}
						break;
					}
					break;

				/*
				**	Play a VQ
				*/
				case SEL_INTRO:
					Theme.Stop();
					if (Debug_Flag) {
						Play_Intro(Debug_Flag);
					} else if (CCFileClass("RENEGADE.BIK").Is_Available()) {
						// Yuri's Revenge shows one sneak peek, the Renegade trailer.
						Play_Movie("RENEGADE.BIK");
					} else {
						Choose_Side();
						Clear_Option(OPTION_PLAY_FROM_MIXFILE);
						Play_Movie("SIZZLE1.VQA");
						Set_Option(OPTION_PLAY_FROM_MIXFILE);
					}
					Theme.Queue_Song(Fetch_Main_Menu_Theme());
					selection = SEL_NONE;
					break;

				case SEL_OPTIONS:
					selection = SEL_NONE;
					Main_Options_Dialog();
					break;

				case SEL_VERSION: {
					selection = SEL_NONE;
					Version_Dialog();
					break;
				}

				/*
				**	Play a recorded skirmish. A replay that cannot start leaves the menu as it was.
				*/
				case SEL_REPLAYS: {
					selection = SEL_NONE;
					std::string file;
					if (UI_Replays_Dialog(file) && Spawner_Play_Replay(file.c_str(), gameloaded)) {
						process = false;
						Theme.Stop(true);
					}
					break;
				}

				case SEL_VIEW_CREDITS: {
						selection = SEL_NONE;
						Show_Who_Was_Responsible();
						Theme.Queue_Song(Fetch_Main_Menu_Theme());
					}
					break;

				/*
				**	Exit to DOS.
				*/
				case SEL_EXIT: {
						Theme.Stop(true);

						int timeout = (TickCount + 50 * TIMER_SECOND);

						while (Theme.Still_Playing() && Is_Speaking() && (timeout > TickCount)) {
							Call_Back();
						}

						Theme.Stop();

						return(false);
					}

				/*
				**	Display the hall of fame.
				*/
				case SEL_FAME:
					break;

				case SEL_TIMEOUT: {
						if (Session.Attract && Session.RecordFile.Is_Available()) {
							Session.Play = true;

							if (Session.RecordFile.Open(FileClass::READ) && Load_Recording_Values(Session.RecordFile)) {
								process = false;
								Theme.Stop(true);
							} else {
								Session.RecordFile.Close();
								Session.Play = false;
								selection = SEL_NONE;
							}
						} else {
							selection = SEL_NONE;
						}
					}
					break;

				default:
					break;
			}
		}
	} else {

		/*
		** For Debug_Map (editor) mode to load scenario
		*/
		//Scen.Set_Scenario_Name("SCG01EA.INI");
	}

	Startup_Notice_Hide();

	/*
	**	Don't carry stray keystrokes into game.
	*/
	Keyboard->Clear();
	SaveManager.Reset_Multiplayer_Save_State();

	/*
	**	Initialize the random number generator(s)
	*/
	// A loaded game keeps the generator its save holds. gamemd (0x52E61E) reseeds it here
	// after a single-player load, so the game went on differently from where it was saved.
	if (!gameloaded) {
		Init_Random();
	}

	// The planning hints show again for each game, as gamemd's Select_Game resets them (0x52E61E).
	Map.Reset_Planning_Hints();

	/*
	**	Load the scenario.
	*/
	if (!gameloaded && !Session.LoadGame) {
		DebugString("About to load a %d player game.\n",Session.Players.Count());

		/*
		**	Start_Scenario() changes the palette; so, fade out & clear the screen
		**	before calling it.
		*/
		Hide_Mouse();

		if (selection != SEL_CAMPAIGN_GAME) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(HiddenSurface);
		}

		Show_Mouse();

		if (Session.Type != GAME_NORMAL) {
			Session.PlayerHouse = (HousesType)Session.Players[0]->Player.House;
		}

		Replay_Note_Menu_Match();

		// The menu sets the difficulty pair on every path but a client launch, which chose it.
		if (!Spawner_Is_Active()) {
			Session.CampaignDifficulty = (DiffType)Options.Difficulty;
			Session.CampaignCDifficulty = (DiffType)Opposite_Difficulty(Options.Difficulty);
		}

		// A launched game whose scenario cannot be read has shown its error, and ends here. A restart
		// would reach the same exit, but only after it started the menu music again.
		if (Session.Type != GAME_NORMAL || Debug_ForceScenario || Session.Play || Spawner_Is_Active()) {
			if (!Start_Scenario(Scen->ScenarioName, true, Spawner_Is_Active() ? Scen->Campaign : CAMPAIGN_NONE)) {
				if (Debug_Map || Spawner_Is_Active()) {
					return(false);
				} else {
					goto restart;
				}
			}
		} else {
			// A cinematic has no briefing, loading movies or objectives page.
			if (!Start_Scenario(Campaigns[Scen->Campaign]->ScenarioName, !Cinematic_Active(), Scen->Campaign)) {
				if (Debug_Map || Spawner_Is_Active()) {
					return(false);
				} else {
					goto restart;
				}
			}
		}

		// The mission read clears these, so a launch file's carried-over flags are set after it.
		if (Spawner_Is_Active() && Session.Type == GAME_NORMAL) {
			for (int index = 0; index < ARRAY_SIZE(Environment.Globals); index++) {
				Scen->Set_Variable(true, index, Environment.Globals[index]);
			}
		}

		// A cinematic is not a match, so no replay is recorded for it.
		if (!Cinematic_Active() && !Replay_Begin()) {
			return(false);
		}

		/*
		**	Save initialization values if we're recording this game.
		*/
		if (Session.Record) {
			if (!Session.RecordFile.Open(FileClass::WRITE) || !Save_Recording_Values(Session.RecordFile)) {
				Session.RecordFile.Close();
				Session.Record = false;
			}
		}

		if (Special.IsFromInstall == true) {
			Show_Mouse();
		}

		Special.IsFromInstall = false;
	}

	DebugString("IsTGrowth = %d\n", Special.IsTGrowth);
	DebugString("IsTSpread = %d\n", Special.IsTSpread);

	if (Session.Has_Peers()) {
		if (!Spawner_Verify_Peers()) {
			return(false);
		}
		Session.Create_Connections();
		Spawner_Announce_Master();
		SaveManager.Multiplayer_Saves_Begin_Match(gameloaded || Session.LoadGame);

		if (Session.Type == GAME_IPX) {
			Ipx.Set_Timing(std::max<unsigned>(TIMER_SECOND / 4, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND);

			Ipx.Set_External_Timing(std::max<unsigned>(TIMER_SECOND, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND);
		} else {
			if (Session.Type == GAME_INTERNET) {

				Ipx.Set_Timing(std::max<unsigned>(TIMER_SECOND, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND);
			}
		}
	} else if (Session.Play && (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET)) {
		Session.Reset_Network_Timing(Frame >= 0 ? static_cast<unsigned int>(Frame) : 0u);
	}

	/*
	**	Hide the SeenPage; force the map to render one frame.  The caller can
	**	then fade the palette in.
	**	(If we loaded a game, this step will fade out the title screen.  If we
	**	started a scenario, Start_Scenario() will have played a couple of VQ
	**	movies, which will have cleared the screen to black already.)
	*/
	Call_Back();
	Hide_Mouse();

	HiddenSurface->Fill(0);
	Update_Visible_Surface(HiddenSurface);
	Show_Mouse();
	LogicalSurface = HiddenSurface;
	Map.Override_Mouse_Shape(MOUSE_NO_MOVE);
	Map.Revert_Mouse_Shape();

	/*
	**	Sidebar is always active in hi-res.
	*/
	if (!Debug_Map) {
		Map.Activate(1);
	}

	Map.Flag_To_Redraw();
	Call_Back();

	Hide_Mouse();

	return(true);
}


/***********************************************************************************************
 * Play_Intro -- plays the introduction & logo movies                                          *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *    none.                                                                                    *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *    none.                                                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/06/1995 BRR : Created.                                                                 *
 *   05/08/1996 JLB : Modified for Red Alert and direction control.                            *
 *=============================================================================================*/
static void Play_Intro(bool sequenced)
{
	static VQType _counter = VQ_FIRST;

	//Keyboard->Clear();
	if (sequenced) {
		if (_counter <= VQ_FIRST) _counter = (VQType)Movies_Yuri_Count();
		if (_counter == Movies_Yuri_Count()) _counter--;
		//Hide_Mouse();
		//VisiblePage.Clear();
		//Show_Mouse();
		Play_Movie(VQType(_counter--), THEME_NONE);

//		Show_Mouse();
	} else {
		//Hide_Mouse();
		//VisiblePage.Clear();
		//Show_Mouse();
		//Play_Movie(VQ_TITLE, THEME_NONE, false);
	}
}


/***********************************************************************************************
 * Anim_Init -- Initialize the VQ animation control structure.                                 *
 *                                                                                             *
 *    VQ animations are controlled by a structure passed to the VQ player. This routine        *
 *    initializes the structure to values required by C&C.                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only need to call this routine once at the beginning of the game.               *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/20/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void Anim_Init(void)
{
	Initialize_Options();
	Set_Option(OPTION_PLAY_FROM_MIXFILE);
}


// Returns the text after prefix when string starts with it, ignoring case, else NULL. The text is taken
// from original, the copy of the argument that kept its case; an option read in upper case passes string again.
template<class Char>
static Char * Option_Value(char const * string, Char * original, char const * prefix)
{
	std::size_t const length = strlen(prefix);
	return(strnicmp(string, prefix, length) == 0 ? original + length : NULL);
}


static bool Parse_Directory_Option(char const * string, char * original)
{
	if (char * value = Option_Value(string, original, "-DATADIR=")) {
		Set_Data_Directory(value);
		return(true);
	}

	if (char * value = Option_Value(string, original, "-USERDIR=")) {
		Set_User_Directory(value);
		return(true);
	}

	if (char * value = Option_Value(string, original, "-MOD=")) {
		Add_Command_Line_Mod(value);
		return(true);
	}
	return(false);
}


static bool Parse_Launch_Option(char const * string, char * original)
{
	if (char const * script = Option_Value(string, original, "-AUTOTEST=")) {
		if (AutoTest_Load(script)) {
			GameInFocus = true;
		} else {
			DebugString("AUTOTEST: cannot read %s\n", script);
		}
		return(true);
	}

	if (stricmp(string, "-AUTOTEST-UNCAPPED") == 0) {
		AutoTest_Set_Uncapped();
		return(true);
	}

	// The INI options of Phobos.
	if (stricmp(string, "-INCLUDE") == 0) {
		INIClass::Set_Dollar_Includes(true);
		return(true);
	}

	if (stricmp(string, "-INHERITANCE") == 0) {
		INIClass::Set_Inheritance(true);
		return(true);
	}

	if (stricmp(string, "-AUTOTEST-STOP-AFTER-STEPS") == 0) {
		AutoTest_Set_Stop_After_Steps();
		return(true);
	}

	if (AgentBridge_Parse_Option(string)) {
		return(true);
	}

	if (char const * interval = Option_Value(string, original, "-DRAWPURECHECK=")) {
		DrawPure_Set_Check(atoi(interval));
		return(true);
	}

	// A client asking the game to launch what SPAWN.INI describes.
	if (stricmp(string, "-SPAWN") == 0) {
		Spawner_Request();
		return(true);
	}

	// Plays a recorded skirmish in place of the launch file's match.
	if (char const * recording = Option_Value(string, original, "-REPLAY=")) {
		Replay_Request_Playback(recording);
		Spawner_Request();
		return(true);
	}

	// Watches a running match that the CnCNet lobby brings to a port of this machine, as <port>,<name of the spectator>.
	if (char const * watch = Option_Value(string, original, "-WATCH=")) {
		char const * const name = std::strchr(watch, ',');
		Replay_Request_Live("127.0.0.1", static_cast<std::uint16_t>(std::clamp(atoi(watch), 0, 65535)), name != nullptr ? name + 1 : "");
		Spawner_Request();
		return(true);
	}
	return(false);
}


// -TIME= and -MPDEBUG set their globals and leave the argument for the options after them.
static bool Parse_Network_Option(char const * string)
{
	if (memcmp(string, "-TIME=", 6) == 0) {
		sscanf(&string[6], "%d", &TournamentTime);
	}

	if (strstr(string, "-MPDEBUG")) {
		Session.ShowInternetDebug = true;
		Session.DrawMPDebugStats = true;
	}

	/*
	**	Set the Net Stealth option
	*/
	if (strstr(string, "-STEALTH")) {
		Session.NetStealth = true;
		return(true);
	}

	/*
	**	Allow "attract" mode
	*/
	if (strstr(string, "-ATTRACT")) {
		Session.Attract = true;
		return(true);
	}
	return(false);
}


static bool Parse_Screen_Option(char const * string)
{
	if (isdigit((unsigned char)string[1])) {
		sscanf(string, "-%dX%d", &Options.ScreenWidth, &Options.ScreenHeight);
		return(true);
	}

	/*
	**	Set screen to 640x480 instead of 640x400
	*/
	if (strcmp(string, "-480") == 0) {
		Options.ScreenHeight = 480;
		return(true);
	}

	if (stricmp(string, "-WIN") == 0) {
		WindowedMode = true;
		return(true);
	}
	return(false);
}


static bool Parse_Debug_Option(char const * string)
{
	if (stricmp(string, "-MULTIINSTANCE") == 0) {
		Debug_MultipleInstances = true;
		return(true);
	}

	/*
	 * A copy the game started to restart itself waits for the copy that started it to go.
	 */
	if (strnicmp(string, "-WAITPID=", strlen("-WAITPID=")) == 0) {
		Debug_WaitForProcess = (unsigned)strtoul(string + strlen("-WAITPID="), NULL, 10);
		return(true);
	}

	/*
	 * Writes the frame check value to the debug log on every game frame, for comparing two copies.
	 */
	if (stricmp(string, "-SYNCLOG") == 0) {
		Debug_SyncLog = true;
		return(true);
	}

	/*
	 * The crash options of Phobos. The crash handler is up before the command line is parsed, so except.cpp reads them itself.
	 */
	if (strnicmp(string, "-EXCEPTIONHANDLER", strlen("-EXCEPTIONHANDLER")) == 0 || strnicmp(string, "-FULLCRASHDUMP", strlen("-FULLCRASHDUMP")) == 0) {
		return(true);
	}

	/*
	 * Records when each packet, frame and wait of a network match happens, for scripts/packet_waits.py.
	 */
	if (stricmp(string, "-PACKETLOG") == 0) {
		Debug_PacketLog = true;
		return(true);
	}

	/*
	 * Arms a deliberate fault; the mode decides where it is raised later.
	 */
	if (char const * mode = Option_Value(string, string, "-EXCEPTIONTEST=")) {
		Exception_Set_Test_Mode(mode);
		return(true);
	}

	/*
	 * Arms one deliberate checksum mismatch, so that the out-of-sync path can be
	 * exercised without waiting for a real desynchronization.
	 */
	if (char const * frame = Option_Value(string, string, "-DESYNCTEST=")) {
		Session.ForceDesyncFrame = atoi(frame);
		return(true);
	}
#ifdef _DEBUG
	/*
	**	Specify the random number seed (for debugging)
	*/
	if (strstr(string, "-SEED")) {
		CustomSeed = (unsigned short)(atoi(string + strlen("-SEED")));
		return(true);
	}
#endif
	return(false);
}


// Applies each debug letter after -X. At the first unknown letter, prints the invalid-option text and returns false;
// letters before it stay applied.
static bool Parse_Switch_Letters(char const * letters)
{
	while (*letters) {
		char code = *letters++;
		switch (toupper((unsigned char)code)) {

#ifdef _DEBUG

			/*
			**	Monochrome debug screen enable.
			*/
			case 'M':
				MonoClass::Enable();
				break;

			/*
			**	Inert weapons -- no units take damage.
			*/
			case 'I':
				Special.IsInert = true;
				Debug_Inert = true;
				break;

			/*
			**	Hussled recharge timer.
			*/
			case 'H':
				Special.IsSpeedBuild = true;
				Debug_SpeedBuild = true;
				break;

			/*
			**	"Record" a multi-player game
			*/
			case 'X':
				Session.Record = 1;
				break;

			/*
			**	"Play Back" a multi-player game
			*/
			case 'Y':
				Session.Play = 1;
				break;

			/*
			**	Print lots of debug stuff about events & packets
			*/
			case 'P':
				Debug_Print_Events = true;
				break;
#endif

			/*
			 * Enable debug output to a console.
			 */
			case 'C':
				Debug_Console = true;
				Debug_Init_Console();
				break;

			/*
			**	Quiet mode override control.
			*/
			case 'Q':
				Debug_Quiet = true;
				break;

			default:
				puts(Fetch_String(TXT_INVALID));
				return(false);
		}
	}
	return(true);
}


/***********************************************************************************************
 * Parse_Command_Line -- Parses the command line parameters.                                   *
 *                                                                                             *
 *    This routine should be called before the graphic mode is initialized. It examines the    *
 *    command line parameters and sets the appropriate globals. If there is an error, then     *
 *    it outputs a command summary and then returns false.                                     *
 *                                                                                             *
 * INPUT:   argc  -- The number of command line arguments.                                     *
 *                                                                                             *
 *          argv  -- Pointer to character string array that holds the individual arguments.    *
 *                                                                                             *
 * OUTPUT:  bool; Was the command line parsed successfully?                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/18/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool Parse_Command_Line(int argc, char * argv[])
{
	/*
	**	Parse the command line and set globals to reflect the parameters
	**	passed in.
	*/
	//Whom = HOUSE_GOOD;
	Special.Init();

	Debug_Map = false;
#ifdef _DEBUG
	Debug_Unshroud = false;
#endif

	for (int index = 1; index < argc; index++) {
		char arg_string[512];
		char * string = arg_string;		// Pointer to argument.

		// Quotes are dropped on the way in so a quoted argument matches like an unquoted one.
		char * dest = arg_string;
		for (char * src = argv[index]; *src != '\0' && dest < &arg_string[sizeof(arg_string) - 1]; src++) {
			if (*src != '"') {
				*dest++ = *src;
			}
		}
		*dest = '\0';

		// Matching is done on an upper case copy, so that an option carrying a directory
		// can still take it in the case it was written.
		char original[512];
		strcpy(original, arg_string);
		strupr(string);

		/*
		**	Print usage text only if requested.
		*/
		if (stricmp("/?", string) == 0 || stricmp("-?", string) == 0 || stricmp("-h", string) == 0 || stricmp("/h", string) == 0) {
			/*
			**	Unrecognized command line parameter... Display usage
			**	and then exit.
			*/
			puts(Fetch_String(TXT_OPTION_HELP_01));
			puts(Fetch_String(TXT_OPTION_HELP_02));
			puts(Fetch_String(TXT_OPTION_HELP_03));
			puts(Fetch_String(TXT_OPTION_HELP_04));
			puts(Fetch_String(TXT_OPTION_HELP_05));
			puts(Fetch_String(TXT_OPTION_HELP_06));
			return(false);
		}


		bool processed = true;
		int ob = Obfuscate(string);

#ifdef _DEBUG
		Debug_Playtest = true;
		Debug_Flag = true;
#endif

		switch (ob) {

#ifdef _DEBUG
			case PARM_PLAYTEST:
				Debug_Playtest = true;
				break;
#endif

			/*
			**	Special flag - is C&C being run from the install program?
			*/
			case PARM_INSTALL:
				Special.IsFromInstall = true;
// If uncommented, will disable the <ESC> key during the first movie run.
//				BreakoutAllowed = false;
				break;

			default:
				processed = false;
				break;
		}
		if (processed) continue;


#ifdef _DEBUG
		/*
		**	Scenario Editor Mode
		*/
		if (stricmp(string, "-CHECKMAP") == 0) {
			Debug_Check_Map = true;
			continue;
		}

#endif

		if (Parse_Directory_Option(string, original) || Parse_Launch_Option(string, original)) {
			continue;
		}

		if (Parse_Network_Option(string) || Parse_Screen_Option(string) || Parse_Debug_Option(string)) {
			continue;
		}

		/*
		**	Special command line control parsing.
		*/
		if (strnicmp(string, "-X", strlen("-O")) == 0) {
			if (!Parse_Switch_Letters(string + strlen("-X"))) {
				return(false);
			}
			continue;
		}
	}
	return(true);
}


/***************************************************************************
 * Init_Random -- Initializes the random-number generator                  *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/04/1995 BRR : Created.                                             *
 *=========================================================================*/
void Init_Random(void)
{
	DebugString("Init random number\n");
	/*
	**	Do nothing if we've loaded a multiplayer game, or we're playing back
	**	a recording; the random number generator is initialized by loading
	**	the game.
	*/
	if (Session.LoadGame) {
		return;
	}

	if (Session.Play) {
		Scen->RandomNumber = Seed;
		NonCriticalRandomNumber = Seed;
		DebugString("Seed is %08x\n", Seed);
		return;
	}

	/*
	**	Initialize the random number Seed.  For multiplayer, this will have been done
	**	in the connection dialogs.  For single-player games, AND if we're not playing
	**	back a recording, init the Seed to a random value.
	*/
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {

	#ifdef WIN32
		/*
		**	Gather some "random" bits from the system timer. Actually, only the
		**	low order millisecond bits are secure. The other bits could be
		**	easily guessed from the system clock (most clocks are fairly accurate
		**	and thus predictable).
		*/
		SYSTEMTIME t;
		GetSystemTime(&t);
		CryptRandom.Seed_Byte(t.wMilliseconds);
		CryptRandom.Seed_Bit(t.wSecond);
		CryptRandom.Seed_Bit(t.wSecond>>1);
		CryptRandom.Seed_Bit(t.wSecond>>2);
		CryptRandom.Seed_Bit(t.wSecond>>3);
		CryptRandom.Seed_Bit(t.wSecond>>4);
		CryptRandom.Seed_Bit(t.wMinute);
		CryptRandom.Seed_Bit(t.wMinute>>1);
		CryptRandom.Seed_Bit(t.wMinute>>2);
		CryptRandom.Seed_Bit(t.wMinute>>3);
		CryptRandom.Seed_Bit(t.wMinute>>4);
		CryptRandom.Seed_Bit(t.wHour);
		CryptRandom.Seed_Bit(t.wDay);
		CryptRandom.Seed_Bit(t.wDayOfWeek);
		CryptRandom.Seed_Bit(t.wMonth);
		CryptRandom.Seed_Bit(t.wYear);
	#else

		/*
		**	Gather some "random" bits from the DOS mode timer.
		*/
		struct timeb t;
		ftime(&t);
		CryptRandom.Seed_Byte(t.millitm);
		CryptRandom.Seed_Byte(t.time);
	#endif

		/*
		**	Set the optional user-specified seed
		*/
		if (Replay_Is_Playing()) {
			CustomSeed = Replay_Seed();
		}
		if (CustomSeed != 0) {
			Seed = CustomSeed;
		} else if (AutoTest_Active()) {
			// A scripted run starts every match from the same seed, as a launch file's Seed=1 does.
			Seed = 1;
		} else {
			CryptRandom.Get(&Seed, sizeof(Seed));
			Seed = GetTickCount();
			//srand(time(NULL));
			//Seed = rand();
		}
	}

	/*
	**	Initialize the random-number generators
	*/
	DebugString("Seed is %08x\n", Seed);
	Scen->RandomNumber = Seed;
	NonCriticalRandomNumber = Seed;
}


/***********************************************************************************************
 * Load_Title_Page -- Load the background art for the title page.                              *
 *                                                                                             *
 *    This routine will load the background art in a machine independent format. There is      *
 *    different art required for the hi-res and lo-res versions of the game.                   *
 *                                                                                             *
 * INPUT:   visible  -- Should the title page art be copied to the visible page by this        *
 *                      routine?                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Be sure the mouse is hidden if the image is to be copied to the visible page.   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void Load_Title_Page(const char * name, bool visible)
{
	HiddenSurface->Fill(0);
	Load_Title_Screen(name, HiddenSurface, &CCPalette);
	if (visible)
		Update_Visible_Surface(HiddenSurface);
}


/***********************************************************************************************
 * Init_Color_Remaps -- Initialize the text remap tables.                                      *
 *                                                                                             *
 *    There are various color scheme remap tables that are dependant upon the color remap      *
 *    information embedded within the palette control file. This routine will fetch that       *
 *    data and build the text remap tables as indicated.                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static void Init_Color_Remaps(void)
{
	GadgetClass::Set_Color_Scheme(DEFAULT_GADGET_SCHEME);
}


/***********************************************************************************************
 * Init_Heaps -- Initialize the game heaps and buffers.                                        *
 *                                                                                             *
 *    This routine will allocate the game heaps and buffers. The rules file has already been   *
 *    processed by the time that this routine is called.                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static void Init_Heaps(void)
{
}


/***********************************************************************************************
 * Init_Expansion_Files -- Fetch any override expansion mixfiles.                              *
 *                                                                                             *
 *    This routine will search for and register/cache any override mixfiles found.             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_Expansion_Files(void)
{
#ifdef _DEMO
	HANDLE handle;
	WIN32_FIND_DATA ff;
	MFCD * ptr;

	/*
	**	Before all else, cache any additional mixfiles.
	*/
	handle = FindFirstFile("ECACHE*.MIX", &ff);

	while (handle != INVALID_HANDLE_VALUE) {
		if ((ff.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {

			ptr = new MFCD(ff.cFileName, &FastKey);

			ExpandMix.Add(ptr);
			ptr->Cache();
		}

		if (FindNextFile(handle, &ff) == false) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	handle = FindFirstFile("ELOCAL*.MIX", &ff);

	while (handle != INVALID_HANDLE_VALUE) {
		if ((ff.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {

			ptr = new MFCD(ff.cFileName, &FastKey);

			ExpandMix.Add(ptr);
		}

		if (FindNextFile(handle, &ff) == false) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}
#endif
	return(true);
}


/***********************************************************************************************
 * Init_One_Time_Systems -- Initialize internal pointers to the bulk data.                     *
 *                                                                                             *
 *    This performs the one-time processing required after the bulk data has been cached but   *
 *    before the game actually starts. Typically, this routine extracts pointers to all the    *
 *    embedded data sub-files within the main game data mixfile. This routine must be called   *
 *    AFTER the bulk data has been cached.                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Call this routine AFTER the bulk data has been cached.                          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_One_Time_Systems(void)
{
	Call_Back();

	Map.One_Time();
	Logic.One_Time();
	Options.One_Time();
	Session.One_Time();
	ObjectTypeClass::One_Time();
	BuildingTypeClass::One_Time();
	BulletTypeClass::One_Time();
//	HouseTypeClass::One_Time();
	OverlayTypeClass::One_Time();
	SmudgeTypeClass::One_Time();
//	TerrainTypeClass::One_Time();
	UnitTypeClass::One_Time();
	InfantryTypeClass::One_Time();
	AnimTypeClass::One_Time();
	AircraftTypeClass::One_Time();
	HouseClass::One_Time();
	SpotLightClass::One_Time();
	IonBlastClass::One_Time();

	CCFileClass dropvxl("DPOD.VXL");
	DropPodVoxel.VoxLib = new VoxelLibrary(dropvxl);

	if (DropPodVoxel.VoxLib == NULL) {
		DebugString("Failed to create VoxLib!\n");
		return(false);
	}

	CCFileClass dropmot("DPOD.HVA");
	DropPodVoxel.MotLib = new MotionLibrary(dropmot);

	if (DropPodVoxel.MotLib == NULL) {
		DebugString("Failed to create MotLib!\n");
		return(false);
	}

	return(true);
}


/***********************************************************************************************
 * Init_Fonts -- Initialize all the game font pointers.                                        *
 *                                                                                             *
 *    This routine is used to fetch pointers to the game fonts. The mixfile containing these   *
 *    fonts must have been previously cached. This routine is a necessary prerequisite to      *
 *    displaying any dialogs or printing any text.                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_Fonts(void)
{
	const void * ptr;

	/*
	**	Yuri's Revenge draws all of its text with the one Unicode font.
	*/
	std::vector<unsigned char> image;
	std::string source;
	if (Read_Game_Font(image, source)) {
		std::shared_ptr<BitFontData const> data = BitFontData::Parse(image.data(), image.size());
		if (data != NULL) {
			DebugString("Game font: GAME.FNT from %s, original game font %s%s, ASCII widths %d.\n", source.c_str(),
				Original_Game_Font_In_Force() ? "on" : "off", Original_Game_Font_Forced() ? " (forced by a mod)" : "",
				data->Ascii_Width_Sum());
			DebugString("Game font: glyph fallback %s%s.\n", Glyph_Fallback_In_Force() ? "on" : "off", Glyph_Fallback_Forced() ? " (forced by a mod)" : "");
			std::shared_ptr<GlyphFallbackClass> fallback = Make_Glyph_Fallback(data->Height());
			Metal12FontPtr = new BitFontClass(data, fallback);
			MapFontPtr = new BitFontClass(data, fallback);
			Font6Ptr = new BitFontClass(data, fallback);
			EditorFont = new BitFontClass(data, fallback);
			Font8Ptr = new BitFontClass(data, fallback);
			GradFont6Ptr = new BitFontClass(data, fallback);
			return(true);
		}
		DebugString("GAME.FNT is not a usable font; using the older fonts.\n");
	}

	ptr = MFCD::Retrieve("12METFNT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	Metal12FontPtr = new WWFontClass(ptr);
	Metal12FontPtr->Set_XSpacing(1);

	ptr = MFCD::Retrieve("KIA6PT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	MapFontPtr = new WWFontClass(ptr);
	MapFontPtr->Set_XSpacing(1);

	ptr = MFCD::Retrieve("6POINT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	Font6Ptr = new WWFontClass(ptr, true);
	Font6Ptr->Set_XSpacing(1);

	ptr = MFCD::Retrieve("EDITFNT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	EditorFont = new WWFontClass(ptr, true);
	EditorFont->Set_XSpacing(1);

	ptr = MFCD::Retrieve("8POINT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	Font8Ptr = new WWFontClass(ptr, true);
	Font8Ptr->Set_XSpacing(1);

	ptr = MFCD::Retrieve("GRAD6FNT.FNT");
	if (ptr == NULL) {
		return(false);
	}
	GradFont6Ptr = new WWFontClass(ptr, true);
	GradFont6Ptr->Set_XSpacing(2);

	return(true);
}


/// <summary>
/// Mounts a named expansion mixfile straight off the disk.
/// The archive must be a loose file. Unlike its cached counterpart, this routine will not
/// find one that is buried inside another mixfile.
/// </summary>
/// <param name="name">The filename of the mixfile to mount.</param>
/// <returns>bool; Was the mixfile found and mounted?</returns>
static bool Add_Raw_Expansion_Mix(const char *name)
{
	if (RawFileClass(name).Is_Available()) {
		MFCD * expand = Mount_Startup_Archive(name);

		ExpandMix.Add(expand);
		DebugStringNoPrefix(" %s", name);
		return(true);
	}
	return(false);
}


/// <summary>
/// Mounts a named expansion mixfile and caches its contents.
/// The archive is looked for through the game's own file system, so it may itself be
/// buried inside another mixfile.
/// </summary>
/// <param name="name">The filename of the mixfile to mount.</param>
/// <returns>bool; Was the mixfile found and mounted?</returns>
static bool Add_CC_Expansion_Mix(const char *name)
{
	if (CCFileClass(name).Is_Available()) {
		MFCD * expand = Mount_Startup_Archive(name);

		ExpandMix.Add(expand);
		DebugStringNoPrefix(" %s", name);
		expand->Cache();
		return(true);
	}
	return(false);
}


/// <summary>
/// Mounts a named expansion mixfile that is a loose file in any of the game's folders.
/// Unlike the cached variant, it never finds one buried inside another mixfile.
/// </summary>
/// <param name="name">The filename of the mixfile to mount.</param>
/// <param name="resident">Are its members fetched from memory?</param>
static void Add_Disk_Expansion_Mix(const char *name, bool resident = false)
{
	if (CDFileClass(name).Is_Available()) {
		MFCD * expand = Mount_Startup_Archive(name);
		expand->Set_Resident_Members(resident);
		ExpandMix.Add(expand);
		DebugStringNoPrefix(" %s", name);
	}
}


/// <summary>
/// Returns a newly mounted mixfile, or NULL if the game cannot find it.
/// </summary>
static MFCD * Mount_If_Available(const char *name)
{
	if (CCFileClass(name).Is_Available()) {
		return(Mount_Startup_Archive(name));
	}
	return(NULL);
}


/// <summary>
/// Notes the game file as missing, for the message the player gets if the start fails, unless Yuri's Revenge's
/// file or the Red Alert 2 file it falls back to can be found.
/// </summary>
/// <param name="name">Yuri's Revenge's archive.</param>
/// <param name="base">Red Alert 2's archive of the pair.</param>
static void Note_Archive_Missing(char const * name, char const * base)
{
	if (!CCFileClass(name).Is_Available() && !CCFileClass(base).Is_Available()) {
		Startup_Failure_Missing(name);
	}
}


/// <summary>
/// Mounts the numbered expansion mixfiles.
/// This routine brings in the loose expansion archives and the cached ones, which is how
/// added content gets to override what the game ships with.
/// </summary>
static void Init_Expand_Mixfiles(void)
{
	char name[64];

	// The prefixes come from the deployment and from the active mods, so a mod can bring
	// archives such as EXPANDMO99.MIX ahead of the game's EXPANDMD01.MIX.
	for (std::string const & prefix : Parse_Mod_List(DeploymentConfig.ExpandPrefixes.c_str())) {
		for (int index = 99; index >= 0; index--) {
			snprintf(name, sizeof(name), "%s%02d.MIX", prefix.c_str(), index);
			// A mod's archives are too big to cache, yet its files are fetched from memory.
			Add_Disk_Expansion_Mix(name, !Active_Mods().empty());
		}
	}

	for (std::string const & prefix : Parse_Mod_List(DeploymentConfig.CachePrefixes.c_str())) {
		for (int index = 99; index >= 0; index--) {
			snprintf(name, sizeof(name), "%s%02d.MIX", prefix.c_str(), index);
			Add_CC_Expansion_Mix(name);
		}
	}
}


/// <summary>
/// Mounts the patch mixfiles.
/// This routine brings in the patch archives, which is how a released fix replaces files
/// that the game already shipped with.
/// </summary>
static void Init_Patch_Mixfiles(void)
{
	// As with the expansion archives, found loose in any of the game's folders but never
	// inside another archive.
	Add_Disk_Expansion_Mix("PATCH.MIX");
	Add_CC_Expansion_Mix("PCACHE.MIX");
}


/// <summary>
/// Reads a palette out of the mounted archives and expands it to the game's color range.
/// </summary>
/// <param name="palette">The palette to fill, left unchanged if the file is not there.</param>
/// <param name="name">The palette file to read.</param>
static void Read_Palette(PaletteClass & palette, char const * name)
{
	void const * data = MFCD::Retrieve(name);

	if (data == NULL) {
		DebugString("%s not found; leaving that palette unchanged.\n", name);
		return;
	}

	palette = Widen_Six_Bit_Palette(data);
}


/// <summary>
/// Reads the string table named, with its extension replaced by .CSF as Yuri's Revenge does,
/// into StringTable. Returns false when the file is missing or is not a string table.
/// </summary>
static bool Load_String_Table(char const * filename)
{
	std::string name = filename;
	std::size_t const dot = name.find('.');
	if (dot != std::string::npos) {
		name.resize(dot);
	}
	name += ".CSF";

	// Read whole, as the table's reader asks for a few bytes at a time.
	CCFileClass file(name.c_str());
	std::vector<unsigned char> bytes;
	if (!file.Is_Available() || !Read_File_Bytes(file, bytes)) {
		return(false);
	}
	BufferStraw straw(bytes.data(), (int)bytes.size());
	if (!StringTable.Load(straw)) {
		return(false);
	}
	DebugString("String table %s: %d labels\n", name.c_str(), StringTable.Count());
	return(true);
}


/// <summary>
/// Adds the extra string tables STRINGTABLE00.CSF to STRINGTABLE99.CSF to StringTable, in that
/// order, as Ares does: each adds its labels and takes over the ones already loaded. A table is
/// found wherever the game finds a data file, so it may be loose or in any archive mounted by now.
/// A table in another language than the main one is skipped unless it is language-neutral.
/// </summary>
static void Load_Extra_String_Tables(void)
{
	for (int index = 0; index < 100; index++) {
		char name[32];
		sprintf(name, "STRINGTABLE%02d.CSF", index);

		CCFileClass file(name);
		if (!file.Is_Available()) {
			continue;
		}
		std::vector<unsigned char> bytes;
		Read_File_Bytes(file, bytes);
		BufferStraw straw(bytes.data(), (int)bytes.size());
		CSFClass table;
		if (!table.Load(straw)) {
			DebugString("String table %s: not a string table, skipped\n", name);
		} else if (!StringTable.Merge(table)) {
			DebugString("String table %s: language %d is not the main table's %d, skipped\n", name, table.Language(), StringTable.Language());
		} else {
			DebugString("String table %s added: %d read, %d labels in all\n", name, table.Count(), StringTable.Count());
		}
	}
}


/***********************************************************************************************
 * Init_Bootstrap_Mixfiles -- Registers and caches any mixfiles needed for bootstrapping.      *
 *                                                                                             *
 *    This routine will register the initial mixfiles that are required to display error       *
 *    messages and get input from the player.                                                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Be sure to call this routine before any dialogs would be displayed to the       *
 *             player.                                                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_Bootstrap_Mixfiles(void)
{
	//int index;
	//char name[64];
	//MFCD * expand;

	Install_INI_Include_Reader();

	// With a mod active its archives are mounted ahead of the language archives, so that the main
	// string table and the other language files can come from the mod. Without one the language
	// archives are searched ahead of every other startup archive.
	bool const modded = !Active_Mods().empty();
	if (modded) {
		Init_Patch_Mixfiles();
		Init_Expand_Mixfiles();
	}

	// The language archives hold localised content such as CAMEOMD.MIX, which the secondary
	// archives need.
	Note_Archive_Missing("LANGMD.MIX", "LANGUAGE.MIX");
	LanguageMix = Mount_Startup_Archive("LANGMD.MIX");
	BaseLanguageMix = Mount_Startup_Archive("LANGUAGE.MIX");

	if (!Load_String_Table("RA2MD.STR")) {
		Startup_Failure_Missing("RA2MD.CSF");
		DebugString("Unable to read the string table RA2MD.CSF\n");
		return(false);
	}

	if (!modded) {
		Init_Patch_Mixfiles();
		Init_Expand_Mixfiles();
	}


#ifndef _DEMO
	if (!Pack_Content_Is_Ready()) {
		Detect_Addons();
	}

	// Registration order is search order, so Yuri's Revenge's archive of each pair comes first.
	Note_Archive_Missing("RA2MD.MIX", "RA2.MIX");
	GameMix = Mount_Startup_Archive("RA2MD.MIX");
	BaseGameMix = Mount_Startup_Archive("RA2.MIX");
#endif

	/*
	**	Bootstrap enough of the system so that the error dialog box can successfully
	**	be displayed.
	*/
	CacheMix = Mount_Startup_Archive("CACHEMD.MIX");

	if (MFCD::Cache("CACHEMD.MIX") == false) {
		Startup_Failure_Missing("CACHEMD.MIX");
		return(false);
	}

	DebugStringNoPrefix(" CACHEMD.MIX");

	BaseCacheMix = Mount_Startup_Archive("CACHE.MIX");

	if (MFCD::Cache("CACHE.MIX") == false) {
		Startup_Failure_Missing("CACHE.MIX");
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");

	LocalMix = Mount_Startup_Archive("LOCALMD.MIX");
	BaseLocalMix = Mount_Startup_Archive("LOCAL.MIX");

	DebugStringNoPrefix(" LOCAL.MIX");

	// Once every startup archive is mounted, so that a mod's archives can carry them.
	Load_Extra_String_Tables();

	return(true);
}


/***********************************************************************************************
 * Init_Secondary_Mixfiles -- Register and cache secondary mixfiles.                           *
 *                                                                                             *
 *    This routine is used to register the mixfiles that are needed for main menu processing.  *
 *    Call this routine before the main menu is display and processed.                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_Secondary_Mixfiles(void)
{
	// Each pair mounts Yuri's Revenge's archive before Red Alert 2's, so YR's copy of a
	// file is found first.
	ConquerMix = Mount_If_Available("CONQMD.MIX");

	DebugStringNoPrefix(" CONQMD.MIX");

	if (ConquerMix == NULL) {
		Startup_Failure_Missing("CONQMD.MIX");
		return(false);
	}

	GenericMix = Mount_Startup_Archive("GENERMD.MIX");
	GenericMix->Cache();
	BaseGenericMix = Mount_Startup_Archive("GENERIC.MIX");
	BaseGenericMix->Cache();
	// Building art is read with Retrieve, which returns nothing from an uncached archive unless resident.
	IsoGenericMix = Mount_Startup_Archive("ISOGENMD.MIX");
	IsoGenericMix->Set_Resident_Members(true);
	BaseIsoGenericMix = Mount_Startup_Archive("ISOGEN.MIX");
	BaseIsoGenericMix->Set_Resident_Members(true);

	BaseConquerMix = Mount_If_Available("CONQUER.MIX");

	DebugStringNoPrefix(" CONQUER.MIX");

	if (BaseConquerMix == NULL) {
		Startup_Failure_Missing("CONQUER.MIX");
		return(false);
	}

	CameoMix = Mount_If_Available("CAMEOMD.MIX");

	DebugStringNoPrefix(" CAMEOMD.MIX");

	if (CameoMix == NULL) {
		return(false);
	}

	BaseCameoMix = Mount_If_Available("CAMEO.MIX");

	DebugStringNoPrefix(" CAMEO.MIX");

	if (BaseCameoMix == NULL) {
		return(false);
	}

	MFCD * mix;

	{
		// The map and multiplayer archives are not required. A deployment may keep the maps
		// and the multiplayer content loose or in archives of its own.
		std::vector<std::string> maps = Search_Files("MAPSMD*.MIX");

		for (std::string const & found : Search_Files("MAPS*.MIX")) {
			if (_strnicmp(found.c_str(), "MAPSMD", 6) != 0) {
				maps.push_back(found);
			}
		}

		for (unsigned int index = 0; index < maps.size(); index++) {
			char const * found = maps[index].c_str();
			DebugStringNoPrefix(" %s", found);

			// The first archive found is the game's own; the rest are whatever else is
			// installed alongside it.
			if (index == 0) {
				MapsMix = Mount_Startup_Archive(found);
				continue;
			}

			mix = Mount_Startup_Archive(found);

			MapsMixLocal.Add(mix);
		}
	}

#ifndef _DEMO

	MultiMix = Mount_If_Available("MULTIMD.MIX");
	if (MultiMix != NULL) {
		DebugStringNoPrefix(" MULTIMD.MIX");
	}

#endif

	if (!DeploymentConfig.ThemeArchive.empty()) {
		ModThemeMix = Mount_If_Available(DeploymentConfig.ThemeArchive.c_str());
	}

	ThemeMix = Mount_If_Available("THEMEMD.MIX");

	BaseThemeMix = Mount_If_Available("THEME.MIX");

	DebugStringNoPrefix(" THEME.MIX");

	{
		std::vector<std::string> movies = Search_Files("MOVMD*.MIX");

		for (std::string const & found : Search_Files("MOVIES*.MIX")) {
			movies.push_back(found);
		}

		for (unsigned int index = 0; index < movies.size(); index++) {
			char const * found = movies[index].c_str();
			DebugStringNoPrefix(" %s", found);

			if (index == 0) {
				MoviesMix = Mount_Startup_Archive(found);
				continue;
			}

			mix = Mount_Startup_Archive(found);

			MoviesMixLocal.Add(mix);
		}
	}

	// The sample archive holds AUDIO.IDX and AUDIO.BAG. Only one of the two is mounted.
	char const * const audio = CCFileClass("AUDIOMD.MIX").Is_Available() ? "AUDIOMD.MIX" : "AUDIO.MIX";
	AudioMix = Mount_Startup_Archive(audio);
	DebugStringNoPrefix(" %s", audio);

	return(true);
}


/***********************************************************************************************
 * Bootstrap -- Perform the initial bootstrap procedure.                                       *
 *                                                                                             *
 *    This routine will load and initialize the game engine such that a dialog box could be    *
 *    displayed. Because this is very critical, call this routine before any other game        *
 *    initialization code.                                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Bootstrap(void)
{
	// Handles the messages waiting. The start does not wait for the window's focus.
	Keyboard->Check();

	/*
	**	Perform any special debug-only processing. This includes preparing the
	**	monochrome screen.
	*/
	Mono_Clear_Screen();

	/*
	**	Register and make resident all local mixfiles with particular emphasis
	**	on the mixfiles that are necessary to display and error messages and
	**	process further initialization.
	*/

	if (!Init_Bootstrap_Mixfiles()) {
		DebugString("Failed to initialize bootstrap mixfiles!\n");
		return(false);
	}

	/*
	**	Initialize the resident font pointers.
	*/
	Startup_Mark("bootstrap archives");
	if (!Init_Fonts()) {
		DebugString("Failed to initialize fonts!\n");
		return(false);
	}
	Startup_Mark("fonts");

	/*
	**	Setup the keyboard processor in preparation for the game.
	*/
	Keyboard->Clear();

	/*
	**	Fetch the language text from the hard drive first. If it cannot be
	**	found on the hard drive, then look for it in the mixfile.
	*/
//	SystemStrings = (char const *)MFCD::Retrieve("CONQUER.ENG");
//	DebugStrings = (char const *)MFCD::Retrieve("DEBUG.ENG");

	/*
	 * House specific scheme palette initialization.
	 */
	Read_Palette(SchemePalette, DeploymentConfig.SchemePaletteFile.c_str());

	/*
	**	Default palette initialization.
	*/
	Read_Palette(GamePalette, DeploymentConfig.GamePaletteFile.c_str());

	OriginalPalette = GamePalette;
	CCPalette = GamePalette;
	WhitePalette[0] = BlackPalette[0];

	Read_Palette(WaypointPalette, "WAYPOINT.PAL");

	/*
	 * Voxel system initialization.
	 */
	CCFileClass vplfile("voxels.vpl");
	int vplres = VoxelDrawSystem::Load_VPL_File(vplfile);
	assert(vplres == 0);

	for (int i = 0; i < ARRAY_SIZE(VoxelRGBColors); i++) {
		VoxelPalette[i] = RGBClass(VoxelRGBColors[i].Red, VoxelRGBColors[i].Green, VoxelRGBColors[i].Blue);
	}

	UseVoxelCache = true;
	Set_Voxel_Camera_Angle(DefaultCameraAngle);
	Set_Voxel_Light_Angle(DefaultLightAngle);
	VoxelDrawSystem::Enable_Lighting();
	VoxelDrawSystem::Disable_ZBuffer();

	Init_Voxel_Matrices();

	/*
	 * Drawer system initialization.
	 */
	TerrainDrawer = new ConvertClass(GamePalette, GamePalette, *VisibleSurface, NUM_INTENSITY_LEVELS);

	PaletteClass pal = BlackPalette;

	Read_Palette(pal, "ANIM.PAL");
	AnimDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, NUM_INTENSITY_LEVELS);
	Remember_Drawer_Palette(AnimDrawer, pal);

	Read_Palette(pal, "PALETTE.PAL");
	NormalDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, NUM_INTENSITY_LEVELS);
	UITextColorScope::Set_Palette(pal);

	Read_Palette(pal, DeploymentConfig.SchemePaletteFile.c_str());
	VoxelDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, NUM_INTENSITY_LEVELS);

	Read_Palette(pal, "CAMEO.PAL");
	CameoDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, NUM_INTENSITY_LEVELS);

	Read_Palette(pal, "MOUSEPAL.PAL");
	MouseDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface);

	/*
	**	The mission caption art (GRFXTXT.SHP) has a palette of its own, and the caption falls
	**	back to plain text without it, as gamemd's Init_Game (0x52ba60) does.
	*/
	if (MFCD::Retrieve("GRFXTXT.PAL") != NULL) {
		Read_Palette(pal, "GRFXTXT.PAL");
		GrfxTxtDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface);
	}

	TiberiumDrawer = VoxelDrawer;

	/*
	**	Initialize expansion files (if present). Expansion files must be located
	**	in the current directory.
	*/
	Init_Expansion_Files();
	Startup_Mark("palettes and voxel tables");

	return(true);
}


/***********************************************************************************************
 * Init_Mouse -- Initialize the mouse system.                                                  *
 *                                                                                             *
 *    This routine will ensure that a valid mouse driver is present and a working mouse        *
 *    pointer can be displayed. The mouse is hidden when this routine exits.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void Init_Mouse(void)
{
	/*
	**	Since there is no mouse shape currently available we need
	**	to set one of our own.
	*/
	//ShowCursor(false);

	/// The menus run on the Windows cursor. The real game cursor is not loaded and assigned
	/// until play begins -- see MouseClass::One_Time, where these shapes are loaded again.
	ShapeSet const * temp_mouse_shapes = (ShapeSet const *)MFCD::Retrieve("MOUSE.SHA");

	if (temp_mouse_shapes) {
		Hide_Mouse();
		Point2D pt = Point2D(0, 0);
		Set_Mouse_Cursor(pt, temp_mouse_shapes, 0);

		while (Get_Mouse_State() < 0) Show_Mouse();

		Hide_Mouse();
		Show_Mouse();
	}

	Map.Set_Default_Mouse(MOUSE_NORMAL, false);
	//Show_Mouse();
	while (Get_Mouse_State() < 0) Show_Mouse();
	Call_Back();
	Hide_Mouse();
}


/***********************************************************************************************
 * Init_Bulk_Data -- Initialize the time-consuming mixfile caching.                            *
 *                                                                                             *
 *    This routine is called to handle the time consuming process of game initialization.      *
 *    The title page will be displayed when this routine is called.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine will take a very long time.                                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static bool Init_Bulk_Data(void)
{
	/*
	**	Cache the main game data. This operation can take a very long time.
	*/
	if (!Cache_Main_Archives()) {
		return(false);
	}
	Startup_Mark("main archives cached");

	Call_Back();

	Read_Tutorial_Text();
	Startup_Mark("tutorial text");

	/*
	**	Perform one-time game system initializations.
	*/
	return(Init_One_Time_Systems());
}


/***********************************************************************************************
 * Init_Keys -- Initialize the cryptographic keys.                                             *
 *                                                                                             *
 *    This routine will initialize the fast cryptographic key. It will also initialize the     *
 *    slow one if this is a scenario editor version of the game.                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static void Init_Keys(void)
{
	DebugString("Init_Keys - declarations\n");
	RAMFileClass file((void *)Keys, strlen((char *)Keys));
	INIClass ini;
	DebugString("Init_Keys - Load\n");
	ini.Load(file);

	DebugString("Init_Keys - Init fast key\n");
	FastKey = ini.Get_PKey(true);
#ifdef _DEBUG
	DebugString("Init_Keys - Init slow key\n");
	SlowKey = ini.Get_PKey(false);
#endif
}


/***************************************************************************
 * Save_Recording_Values -- Saves multiplayer-specific values              *
 *                                                                         *
 * This routine saves multiplayer values that need to be restored for a    *
 * save game.  In addition to saving the random # seed for this scenario,  *
 * it saves the contents of the actual random number generator; this       *
 * ensures that the random # sequencer will pick up where it left off when *
 * the game was saved.                                                     *
 * This routine also saves the header for a Recording file, so it must     *
 * save some data not needed specifically by a save-game file (ie Seed).   *
 *                                                                         *
 * INPUT:                                                                  *
 *      file      file to save to                                          *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = success, false = failure                                    *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   09/28/1995 BRR : Created.                                             *
 *=========================================================================*/
bool Save_Recording_Values(CCFileClass & file)
{
	//Session.Save(file);
	DebugString("Saving recording values for scenario : %s\n", Scen->ScenarioName);
	RecordingValues::ValuesType values;
	values.BuildLevel = BuildLevel;
	values.Unshroud = Debug_Unshroud;
	values.Seed = Seed;
	values.Scenario = Scen->Scenario;
	values.ScenarioName = Scen->ScenarioName;
	values.Whom = Whom;
	values.Special = Special;
	values.GameSpeed = Options.GameSpeed;
	values.Difficulty = Options.Difficulty;
	std::vector<std::uint8_t> const bytes = RecordingValues::Encode(values);
	return(file.Write(bytes.data(), static_cast<int>(bytes.size())) == static_cast<int>(bytes.size()));
}


/***************************************************************************
 * Load_Recording_Values -- Loads multiplayer-specific values              *
 *                                                                         *
 * INPUT:                                                                  *
 *      file         file to load from                                     *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = success, false = failure                                    *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   09/28/1995 BRR : Created.                                             *
 *=========================================================================*/
bool Load_Recording_Values(CCFileClass & file)
{
	static_assert(RecordingValues::GAME_SPEED_COUNT == OptionsClass::MAX_SPEED_SETTING, "a recording checks the game speeds the options offer");
	static_assert(RecordingValues::DIFFICULTY_COUNT == DIFF_COUNT, "a recording checks the difficulties the game defines");
	//Session.Load(file);
	RecordingValues::ValuesType values;
	RecordingValues::LoadResult const result = RecordingValues::Read(values, HouseTypes.Count(), [&file](void * buffer, std::size_t size) {
		return(file.Read(buffer, static_cast<int>(size)) == static_cast<int>(size));
	});
	if (result != RecordingValues::LoadResult::OK) {
		DebugString("Recording %s refused: %s\n", file.File_Name(),
			result == RecordingValues::LoadResult::OTHER_REVISION ? "another revision" : "not a recording or damaged");
		return(false);
	}

	BuildLevel = values.BuildLevel;
#if defined(_DEBUG)
	Debug_Unshroud = values.Unshroud;
#endif
	Seed = values.Seed;
	Scen->Scenario = values.Scenario;
	std::snprintf(Scen->ScenarioName, sizeof(Scen->ScenarioName), "%s", values.ScenarioName.c_str());
	Whom = static_cast<HousesType>(values.Whom);
	Special = values.Special;
	Options.GameSpeed = values.GameSpeed;
	Options.Difficulty = values.Difficulty;
	DebugString("Loaded recording values for scenario : %s\n", Scen->ScenarioName);
	return(true);
}


/// <summary>
/// Appends the code letters of the active cheats to the version string.
/// This routine is used by the version text so that the corner of the screen betrays
/// which cheats are switched on.
/// </summary>
/// <param name="string">The version string to append the cheat letters to.</param>
/// <remarks>Be sure that the string has room enough for the extra characters.</remarks>
void Cheat_Version_Suffix(char * string)
{
	for (int c = 0; c < ARRAY_SIZE(CheatEntries); c++) {
		if (*CheatEntries[c].State == true && CheatEntries[c].VersionSuffix != NULL) {
			strcat(string, CheatEntries[c].VersionSuffix);
		}
	}
}


/// <summary>
/// Turns off every cheat that is not allowed in multiplay.
/// This routine is used before a network game begins, so that nobody can carry a single
/// player indulgence into a game where it would be noticed.
/// </summary>
static void Cheat_Disable(void)
{
	for (int c = 0; c < ARRAY_SIZE(CheatEntries); c++) {
		if (!CheatEntries[c].IsAllowedInMP) {
			*CheatEntries[c].State = false;
		}
	}
}


/// <summary>
/// Feeds a typed character to the cheat code recognizer.
/// This routine gathers up alphanumeric keystrokes and toggles a cheat the moment its code
/// appears in what has been typed so far. Anything else the player types wipes the slate.
/// </summary>
/// <param name="chr">The character that the player just typed.</param>
/// <returns>bool; Was a cheat toggled by this character?</returns>
bool Cheat_Key_Process(char chr)
{
	static char _buffer[32] = "";

	if (!isalnum((unsigned char)chr) || chr == '~') {
		memset(_buffer, 0, sizeof(_buffer));
		return(false);
	}

	char tmp[2];
	tmp[0] = chr;
	tmp[1] = 0;
	DebugStringNoPrefix("%s", tmp);

	int len = strlen(_buffer);

	if (len >= ARRAY_SIZE(_buffer)-1) {
		len = 0;
		_buffer[0] = 0;
	}

	_buffer[len] = toupper((unsigned char)chr);

	for (int c = 0; c < ARRAY_SIZE(CheatEntries); c++) {
		if (strstr(_buffer, CheatEntries[c].CheatString) != NULL) {
			*CheatEntries[c].State = !(*CheatEntries[c].State);
			memset(_buffer, 0, sizeof(_buffer));
			return(true);
		}
	}

	return(false);
}


/// <summary>
/// Shows the version information and returns once the player closes it.
/// </summary>
void Version_Dialog(void)
{
	UI_Version_Dialog();
}


// Title screen menu choices that lead to another menu or set up a game type before the
// selection is made.
static int const MENU_SINGLE_PLAYER = 100;
static int const MENU_MOVIES = 101;
static int const MENU_NETWORK = 102;
static int const MENU_SKIRMISH = 103;
static int const MENU_BACK = 104;
static int const MENU_PLAY_MOVIES = 105;
static int const MENU_CNCNET = 106;
static int const MENU_CNCNET_LOBBY = 107;
static int const MENU_REPLAYS = 108;
static int const MENU_MULTIPLAYER = 109;
static int const MENU_CREDITS = 110;
static int const MENU_STATISTICS = 111;


static int MainMenuKeyResult = SEL_NONE;


static bool Main_Menu_Keys(void)
{
	// The menu closes for a moment so that the result of a report shows over the title screen.
	if (Report_Result_Waiting()) {
		MainMenuKeyResult = MENU_BACK;
		return(true);
	}

	if (!Keyboard->Check()) {
		return(false);
	}

	KeyNumType input = Keyboard->Get();
	switch ((unsigned int)input) {
		case (KN_V | KN_CTRL_BIT):
			Version_Dialog();
			break;

		case VK_C | KN_CTRL_BIT | KN_ALT_BIT:
			MainMenuKeyResult = SEL_VIEW_CREDITS;
			return(true);

		default:
			if ((input & KN_RLSE_BIT) == 0 && Cheat_Key_Process((char)input) == true) {
				Sound_Effect(Rule->OptionsChanged);
				Title_Screen_Restore(true);
			}
			break;
	}

	return(false);
}


// The button that leaves a sub-menu: Yuri's Revenge's "Main Menu", or "Back" in the modern style.
static UIMenuItemType Back_Item(void)
{
	if (Options.IsClassicMenus) {
		return(UIMenuItemType{StringTable.Find_UTF8("GUI:MainMenu", "Main Menu"), MENU_BACK, true});
	}
	return(UIMenuItemType{StringTable.Find_UTF8("GUI:Back", "Back"), MENU_BACK, true});
}


// The modern style shows the player's name and the version on every title menu; the classic style shows neither.
// Both styles end the game when the player presses Update in the offer panel.
static void Show_Title_Badges(UIMenuState & menu)
{
	menu.UpdateExitChoice = SEL_EXIT;
	if (!Options.IsClassicMenus) {
		std::string const mods = Active_Mod_Titles();
		menu.Version = mods.empty() ? Version_Text() : Version_Text() + "  |  " + mods;
		menu.Profile = (Session.Handle[0] != 0) ? Session.Handle : Fetch_String(TXT_NONAME);
	}
}


// The action the UI file's [UISettings] gives a title menu button, unless the deployment turns the actions off.
static UIMenuActionType Button_Action(UIMenuButtonType button)
{
	return(DeploymentConfig.FollowMenuButtons ? UIControls.MenuButtonActions[button] : UI_ACTION_DEFAULT);
}


// A stock label that is reworded gives way to the fallback; a translation and a mod's own text stay.
static std::string Reworded(char const * label, char const * fallback, char const * stock)
{
	std::string const text = StringTable.Find_UTF8(label, fallback);
	return(stock != nullptr && text == stock ? std::string(fallback) : text);
}


// Adds a title menu button unless its action hides it, and shows it disabled when its action disables it.
static void Add_Button(UIMenuState & menu, UIMenuButtonType button, char const * label, char const * fallback, int selection, bool enabled, char const * hint = "", char const * stock = nullptr)
{
	UIMenuActionType const action = Button_Action(button);
	if (action == UI_ACTION_HIDE) {
		return;
	}
	menu.Items.push_back(UIMenuItemType{Reworded(label, fallback, stock), selection, enabled && action != UI_ACTION_DISABLE, hint});
}


// Carries out the action a button was given when the player picks it. A message button shows its text and
// returns SEL_NONE so that the same menu shows again; the credits and sneak peek buttons start those movies.
static int Button_Choice(UIMenuButtonType button, char const * message_label, int choice)
{
	switch (Button_Action(button)) {
		case UI_ACTION_MESSAGE: {
			std::string const text = StringTable.Find_UTF8(message_label);
			WWMessageBox().Process(text.empty() ? message_label : text.c_str(), TXT_OK);
			return(SEL_NONE);
		}

		case UI_ACTION_CREDITS:
			return(SEL_VIEW_CREDITS);

		case UI_ACTION_SNEAK_PEEK:
			return(SEL_INTRO);

		default:
			return(choice);
	}
}


// Shows the Credits screen, which also offers the game's own credit roll. Returns SEL_VIEW_CREDITS when the player asks
// for the roll, else SEL_NONE.
static int Credits_Screen(void)
{
	UIMenuActionType const roll = Button_Action(UI_BUTTON_VIEW_CREDITS);
	if (!UI_Credits_Dialog(roll != UI_ACTION_HIDE, roll != UI_ACTION_DISABLE)) {
		return(SEL_NONE);
	}
	return(Button_Choice(UI_BUTTON_VIEW_CREDITS, "TXT_VIEWCREDITSBUTTON_MSG", SEL_VIEW_CREDITS));
}


// Escape goes back one menu at a time, so one press too many on the title menu asks before it ends the game.
static bool Escape_Exits(void)
{
	std::string const exit = StringTable.Find_UTF8("GUI:ExitGame", "Exit Game");
	return(UI_Message_Box("Do you want to exit the game?", 1, exit.c_str(), Fetch_String(TXT_CANCEL), nullptr) == 0);
}


static int Single_Player_Menu(void)
{
	while (true) {
		UIMenuState menu;
		menu.Kind = UI_MENU_SINGLE_PLAYER;
		menu.Title = StringTable.Find_UTF8("GUI:SinglePlayerMenu", "Single Player");
		Add_Button(menu, UI_BUTTON_CAMPAIGN, "GUI:NewCampaign", "Campaign", SEL_CAMPAIGN_GAME, true, "", "New Campaign");
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:LoadSavedGame", "Load Saved Game"), SEL_LOAD_GAME, LoadOptionsClass().Files_Present()});
		Add_Button(menu, UI_BUTTON_SKIRMISH, "GUI:Skirmish", "Skirmish", MENU_SKIRMISH, true);
		menu.Items.push_back(Back_Item());
		Show_Title_Badges(menu);
		UI_Menu_Place(menu);

		int choice = UI_Menu_Dialog(menu, MENU_BACK);
		if (choice == SEL_CAMPAIGN_GAME) {
			choice = Button_Choice(UI_BUTTON_CAMPAIGN, "TXT_CAMPAIGNBUTTON_MSG", choice);
		} else if (choice == MENU_SKIRMISH) {
			choice = Button_Choice(UI_BUTTON_SKIRMISH, "TXT_SKIRMISHBUTTON_MSG", choice);
		}
		if (choice != SEL_NONE) {
			return(choice);
		}
	}
}


// The Multiplayer menu holds every way into a game with other players: the built-in CnCNet lobby, the CnCNet client page and a
// local network game. It returns the selection Select_Game acts on, MENU_BACK to show the main menu again, or SEL_NONE after
// a message button to show this menu again.
static int Multiplayer_Menu(void)
{
	while (true) {
		UIMenuState menu;
		menu.Kind = UI_MENU_TITLE_MULTIPLAYER;
		menu.Title = StringTable.Find_UTF8("GUI:Multiplayer", "Multiplayer");
		if (UI_CnCNet_Lobby_Enabled()) {
			menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:OnlineLobby", "Online lobby"), MENU_CNCNET_LOBBY, true, "Play others online (experimental)"});
		}
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:CnCNetClient", "CnCNet client"), MENU_CNCNET, true, "Use if you have the CnCNet client"});
		Add_Button(menu, UI_BUTTON_NETWORK, "GUI:LocalNetwork", "Local network (LAN)", MENU_NETWORK, true, "Use for players on one network");
		menu.Items.push_back(Back_Item());
		Show_Title_Badges(menu);
		UI_Menu_Place(menu);

		int choice = UI_Menu_Dialog(menu, MENU_BACK);
		if (choice == MENU_NETWORK) {
			choice = Button_Choice(UI_BUTTON_NETWORK, "TXT_NETWORKBUTTON_MSG", choice);
		}
		if (choice == MENU_CNCNET_LOBBY) {
			// The lobby returns to this menu.
			UI_CnCNet_Lobby_Dialog();
			continue;
		}
		if (choice == MENU_CNCNET) {
			// Starting CnCNet from its page ends this game, as Exit Game does; leaving the page returns to this menu.
			if (UI_CNCNet_Dialog()) {
				return(SEL_EXIT);
			}
			continue;
		}
		if (choice != SEL_NONE) {
			return(choice);
		}
	}
}


static int Movies_Menu(void)
{
	while (true) {
		UIMenuState menu;
		menu.Kind = UI_MENU_MOVIES;
		// The modern title menu has its own Credits entry, so there this menu holds movies only.
		menu.Title = Reworded("GUI:MoviesAndCredits", Options.IsClassicMenus ? "Movies & Credits" : "Movies", "Movies & Credits");
		Add_Button(menu, UI_BUTTON_SNEAK_PEEKS, "GUI:SneakPeeks", "Sneak Peeks", SEL_INTRO, true);
		Add_Button(menu, UI_BUTTON_PLAY_MOVIES, "GUI:PlayMovies", "Play Movies", MENU_PLAY_MOVIES, true);
		if (Options.IsClassicMenus) {
			menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Credits", "Credits"), MENU_CREDITS, true});
		}
		menu.Items.push_back(Back_Item());
		Show_Title_Badges(menu);
		UI_Menu_Place(menu);

		int choice = UI_Menu_Dialog(menu, MENU_BACK);
		if (choice == SEL_INTRO) {
			choice = Button_Choice(UI_BUTTON_SNEAK_PEEKS, "TXT_SNEAKPEEKSBUTTON_MSG", choice);
		} else if (choice == MENU_PLAY_MOVIES) {
			choice = Button_Choice(UI_BUTTON_PLAY_MOVIES, "TXT_PLAYMOVIESBUTTON_MSG", choice);
			if (choice == MENU_PLAY_MOVIES) {
				std::optional<int> const cinematic = UI_Movies_Dialog();
				if (cinematic.has_value()) {
					// An epilogue that is a map: start it as a game that only plays.
					Cinematic_Request(*cinematic);
					return(SEL_CAMPAIGN_GAME);
				}
			}
			continue;
		} else if (choice == MENU_CREDITS) {
			choice = Credits_Screen();
		}
		if (choice != SEL_NONE) {
			return(choice);
		}
	}
}


/// <summary>
/// Turns a title screen menu choice into the selection Select_Game acts on. Network and
/// skirmish set the game type first, so Select_Game goes straight to that game's setup.
/// </summary>
/// <returns>The selection, or SEL_NONE to show the main menu again.</returns>
static int Menu_Selection(int choice)
{
	switch (choice) {
		case MENU_BACK:
			return(SEL_NONE);

		case MENU_REPLAYS:
			return(SEL_REPLAYS);

		case MENU_CREDITS:
			return(Credits_Screen());

		case MENU_STATISTICS:
			UI_Stats_Page_Dialog();
			return(SEL_NONE);

		case MENU_NETWORK:
		case MENU_SKIRMISH:
			Session.Type = (choice == MENU_NETWORK) ? GAME_IPX : GAME_SKIRMISH;
			Session.IsWDT = false;
			Session.Read_Scenario_Descriptions();
			return(SEL_MULTIPLAYER_GAME);

		default:
			return(choice);
	}
}


/***************************************************************************
 * Main_Menu -- Menu processing                                            *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      index of item selected, -1 if time out                             *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/17/1995 BRR : Created.                                             *
 *=========================================================================*/
int Main_Menu(unsigned int timeout)
{
	int retval = SEL_NONE;

	timeout = 0;

	// A style picked during the last game takes effect on the way back to the menu.
	Apply_Interface_Choice();

	if (Options.IsClassicMenus) {
		char * background = Get_New_Menu()->Background;
		Load_Title_Screen(background, HiddenSurface, &CCPalette);
		Update_Visible_Surface();
	} else {
		Draw_Menu_Background();
	}

	// The modern menus' loading notice stays up while the battle loads behind the menu.
	{
		StartupSpanClass span("menu battle");
		Shellmap_Start();
	}
	Startup_Notice_Hide();
	Startup_Trace_End("title menu stands");
	Startup_Mods_Done();
	Update_Check_Begin();

	while (retval == SEL_NONE) {
		MainMenuKeyResult = SEL_NONE;
		Report_Tell_Result();

		UIMenuState menu;
		menu.Kind = UI_MENU_MAIN;
		menu.Title = StringTable.Find_UTF8("GUI:MainMenu", "Main Menu");
		Add_Button(menu, UI_BUTTON_SINGLE_PLAYER, "GUI:SinglePlayer", "Single Player", MENU_SINGLE_PLAYER, true);
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Multiplayer", "Multiplayer"), MENU_MULTIPLAYER, true});
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Replays", "Replays"), MENU_REPLAYS, true});
		if (!Options.IsClassicMenus) {
			menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Statistics", "Statistics"), MENU_STATISTICS, true});
		}
		Add_Button(menu, UI_BUTTON_MOVIES_AND_CREDITS, "GUI:MoviesAndCredits", Options.IsClassicMenus ? "Movies & Credits" : "Movies", MENU_MOVIES, true, "", "Movies & Credits");
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Options", "Options"), SEL_OPTIONS, true});
		if (!Options.IsClassicMenus) {
			menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:Credits", "Credits"), MENU_CREDITS, true});
		}
		menu.Items.push_back(UIMenuItemType{StringTable.Find_UTF8("GUI:ExitGame", "Exit Game"), SEL_EXIT, true});
		if (Options.IsClassicMenus) {
			std::string const mods = Active_Mod_Titles();
			if (!mods.empty()) {
				menu.Stamp.push_back(mods);
			}
			menu.Stamp.push_back(Version_Text());
		}
		Show_Title_Badges(menu);
		menu.Stamp.push_back(Fetch_String(TXT_COPYRIGHT));
		UI_Menu_Place(menu);

		int choice = SEL_NONE;
		if (Cinematic_Take_Reopen()) {
			// A cinematic ended: back to the movies menu, where it was started from.
			choice = MENU_MOVIES;
		} else if (ReopenMenu == TITLE_MENU_SINGLE_PLAYER) {
			choice = MENU_SINGLE_PLAYER;
		} else if (ReopenMenu == TITLE_MENU_MULTIPLAYER) {
			choice = MENU_MULTIPLAYER;
		} else {
			choice = UI_Menu_Dialog(menu, SEL_NONE, Main_Menu_Keys);
			if (choice == SEL_NONE) {
				choice = (MainMenuKeyResult != SEL_NONE) ? MainMenuKeyResult : Escape_Exits() ? SEL_EXIT : MENU_BACK;
			}
		}
		ReopenMenu = TITLE_MENU_MAIN;

		if (choice == MENU_SINGLE_PLAYER) {
			choice = Button_Choice(UI_BUTTON_SINGLE_PLAYER, "TXT_SINGLEPLAYERBUTTON_MSG", choice);
			if (choice == MENU_SINGLE_PLAYER) {
				choice = Single_Player_Menu();
			}
		} else if (choice == MENU_MULTIPLAYER) {
			choice = Multiplayer_Menu();
		} else if (choice == MENU_MOVIES) {
			choice = Button_Choice(UI_BUTTON_MOVIES_AND_CREDITS, "TXT_MOVIESANDCREDITSBUTTON_MSG", choice);
			if (choice == MENU_MOVIES) {
				choice = Movies_Menu();
			}
		}

		retval = Menu_Selection(choice);
	}

	SYSTEMTIME stamp;
	GetSystemTime(&stamp);
	CryptRandom.Seed_Byte(stamp.wMilliseconds);

	Main_Window_Take_Focus();
	return(retval);
}


/// <summary>
/// Redraws the title screen if the display surfaces have been lost.
/// The menu dialogs call this routine from their message loops, so that the background
/// comes back after the display has been taken away and handed back to the game.
/// </summary>
/// <param name="force">Should the title screen be redrawn even if nothing was lost?</param>
void Title_Screen_Restore(bool force)
{
	if (Shellmap_Running()) {
		Shellmap_Service();
		return;
	}

	if (force == true) {
		if (Options.IsClassicMenus) {
			HiddenSurface->Fill(0);
			char *menu = Get_New_Menu()->Background;
			Load_Title_Screen(menu, HiddenSurface, &CCPalette);
			Update_Visible_Surface(HiddenSurface);
		} else {
			Draw_Menu_Background();
		}
	}
}


// The modern menus show the loading notice over their backdrop from the start of the data load until the
// title menu stands, so the wait is not a bare screen.
static bool StartupNoticeShown = false;


static void Startup_Notice_Show(void)
{
	if (!StartupNoticeShown) {
		StartupNoticeShown = true;
		Load_Progress_Begin("Loading...", true);
	}
}


static void Startup_Notice_Hide(void)
{
	if (StartupNoticeShown) {
		StartupNoticeShown = false;
		Load_Progress_End();
	}
}


// Returns the version the title screen shows, with the suffixes of any cheats in force.
static std::string Version_Text(void)
{
	char version[128];
	strcpy(version, Version_Name());
	Cheat_Version_Suffix(version);
	return(std::string(version));
}


/// <summary>
/// Draws the version and copyright text onto the surface.
/// This routine is used to stamp the bottom right corner of the title screen. It does
/// nothing at all until the color schemes have been loaded.
/// </summary>
/// <param name="surface">The surface to print the version text upon.</param>
void Draw_Version_Text(Surface * surface)
{
	Rect rect;

	if (Fetch_Scheme_By_Name("Green") == NULL) {
		return;
	}

	std::string const version = Version_Text();

	rect = surface->Get_Rect();

	Fancy_Text_Print(
		version.c_str(),
		*surface,
		rect,
		Point2D(rect.X + rect.Width - 2, rect.Y + rect.Height - 20),
		Fetch_Scheme_By_Name("Green"),
		TBLACK,
		(TextPrintType)(TPF_EFNT|TPF_NOSHADOW|TPF_RIGHT)
	);

	Fancy_Text_Print(
		Fetch_String(TXT_COPYRIGHT),
		*surface,
		rect,
		Point2D(rect.X + rect.Width - 2, rect.Y + rect.Height - 10),
		Fetch_Scheme_By_Name("Green"),
		TBLACK,
		(TextPrintType)(TPF_EFNT|TPF_NOSHADOW|TPF_RIGHT)
	);
}


// A team command builds its names from its number. Each instance keeps its own copies,
// because one shared buffer cannot answer two of these accessors at once.
static char const * Team_Command_String(std::string & cache, char const * format, int team)
{
	if (cache.empty()) {
		char buffer[128];
		snprintf(buffer, sizeof(buffer), format, team);
		cache = buffer;
	}
	return(cache.c_str());
}


static bool Is_Team_Member(TechnoClass const * obj, int team)
{
	return obj != NULL && !obj->IsInLimbo && obj->Group == team - 1 && obj->House->Is_Player_Control();
}


/// <summary>
/// Reports whether any player-controlled object that is not in limbo belongs to the team.
/// </summary>
bool Team_Has_Members(int team)
{
	for (int i = 0; i < Technos.Count(); i++) {
		if (Is_Team_Member(Technos[i], team)) {
			return(true);
		}
	}
	return(false);
}


static void Select_Team_Members(int team)
{
	// The first member selected speaks (gamemd's team select, 0x7311C0, clears MoveFeedback after it).
	SelectionVoiceScope voice;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * obj = Technos[i];
		if (Is_Team_Member(obj, team)) {
			if (!obj->IsSelected) {
				voice.Select(obj);
			}
		}
	}
}


static void Assign_Selection_To_Team(int team)
{
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * obj = Technos[i];
		if (obj && !obj->IsInLimbo && obj->House->Is_Player_Control()) {
			if (obj->Group == team - 1) {
				obj->Group = -1;
			}
			if (obj->IsSelected) {
				obj->Group = team - 1;
			}
		}
	}
}



// Refuses an order during planning mode, showing the message, and returns true so the caller issues nothing.
// gamemd's TechnoClass::ClickedEvent (0x6FFE39) refuses stop, deploy and scatter the same way.
static bool Refused_In_Planning(char const * label)
{
	if (!Map.IsPlanningMode) {
		return(false);
	}
	Planning_Refusal(label);
	return(true);
}


class CreateTeamCommandClass : public CommandClass
{
	public:
		CreateTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "TeamCreate_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, Fetch_String(TXT_CREATE_TEAM), Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_TEAM)));
		}
		virtual char const * Get_Description(void) const {
			return(Team_Command_String(Description, Fetch_String(TXT_CREATE_TEAM_DESC), Team));
		}

		virtual void Execute(void) const {
			Assign_Selection_To_Team(Team);
		}

	private:
		int Team;

		mutable std::string UniqueName;
		mutable std::string DisplayName;
		mutable std::string Description;
};


class SelectTeamCommandClass : public CommandClass
{
	public:
		SelectTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "TeamSelect_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, Fetch_String(TXT_SELECT_TEAM), Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_TEAM)));
		}
		virtual char const * Get_Description(void) const {
			return(Team_Command_String(Description, Fetch_String(TXT_SELECT_TEAM_DESC), Team));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(true);

			bool already = CurrentObject.Count() > 0 && CurrentObject[0]->Is_Foot() && ((FootClass *)CurrentObject[0])->Group == (Team - 1);
			if (CurrentObject.Count() > 0 && !already) {
				Unselect_All();
			}
			Select_Team_Members(Team);
			TechnoClass::Reset_Action_Line_Timer();

			// A second press within half a second brings a team that was already selected into view.
			int now = TickCount;
			bool repeat = already && LastTeam == Team && LastTick >= 0 && now - LastTick < TIMER_SECOND / 2;
			LastTeam = Team;
			LastTick = now;
			if (repeat && CurrentObject.Count() > 0) {
				Point2D pixel;
				if (!TacticalMap->Coord_To_Pixel(CurrentObject[0]->Center_Coord(), pixel)) {
					Map.Center_Map();
					Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
				}
			}
		}

	private:
		int Team;

		mutable std::string UniqueName;
		mutable std::string DisplayName;
		mutable std::string Description;

		inline static int LastTeam = -1;
		inline static int LastTick = -1;
};


class AddTeamCommandClass : public CommandClass
{
	public:
		AddTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "TeamAddSelect_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, Fetch_String(TXT_ADD_SELECT_TEAM), Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_TEAM)));
		}
		virtual char const * Get_Description(void) const {
			return(Team_Command_String(Description, Fetch_String(TXT_ADD_SELECT_TEAM_DESC), Team));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(true);

			Select_Team_Members(Team);
		}

	private:
		int Team;

		mutable std::string UniqueName;
		mutable std::string DisplayName;
		mutable std::string Description;
};


class AddToTeamCommandClass : public CommandClass
{
	public:
		AddToTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "TeamAddTo_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, Fetch_String(TXT_ADD_TO_TEAM), Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_TEAM)));
		}
		virtual char const * Get_Description(void) const {
			return(Team_Command_String(Description, Fetch_String(TXT_ADD_TO_TEAM_DESC), Team));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(true);

			// The team joins the selection first, or the assignment would drop its existing members.
			Select_Team_Members(Team);
			Assign_Selection_To_Team(Team);
		}

	private:
		int Team;

		mutable std::string UniqueName;
		mutable std::string DisplayName;
		mutable std::string Description;
};


class CenterTeamCommandClass : public CommandClass
{
	public:
		CenterTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "TeamCenter_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, Fetch_String(TXT_CENTER_TEAM), Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_TEAM)));
		}
		virtual char const * Get_Description(void) const {
			return(Team_Command_String(Description, Fetch_String(TXT_CENTER_TEAM_DESC), Team));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(true);

			if (CurrentObject.Count() && (!CurrentObject[0]->Is_Foot() || ((TechnoClass *)CurrentObject[0])->Group != Team - 1)) {
				Unselect_All();
			}

			Select_Team_Members(Team);

			Map.Center_Map();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
			AllowVoice = true;
		}

	private:
		int Team;

		mutable std::string UniqueName;
		mutable std::string DisplayName;
		mutable std::string Description;
};


class PrevObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("PreviousObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_PREV_OBJECT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_PREV_OBJECT_DESC));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(false);

			ObjectClass * obj = Map.Prev_Object(CurrentObject.Count() ? CurrentObject[0] : NULL);

			if (obj != NULL && !PlayerPtr->Is_Watching()) {
				Unselect_All();
				obj->Select();
				Map.Center_Map();
				Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
			}
		}
};


class StopCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("StopObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_STOP_OBJECT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_STOP_OBJECT_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() > 0) {
				if (Refused_In_Planning(PLANNING_MSG_NO_STOP)) {
					return;
				}
				for (int index = 0; index < CurrentObject.Count(); index++) {
					ObjectClass const * tech = CurrentObject[index];

					if (tech != NULL && (tech->Can_Player_Move() || tech->Can_Player_Fire())) {
						OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::IDLE, TargetClass(tech)));
					}
				}
				Sound_Effect(Rule->StopSound);
			}
		}
};


// Returns the soldier when it has Deployer=yes, the only soldiers the deploy command's mixed-selection check counts.
static InfantryClass const * Deployer_Soldier(ObjectClass const * obj)
{
	if (obj != NULL && obj->Is_Infantry() && static_cast<InfantryClass const *>(obj)->Class->IsDeployer) {
		return(static_cast<InfantryClass const *>(obj));
	}
	return(NULL);
}


// Whether the object is a soldier or vehicle that switches between a deployed and a mobile state.
static bool Switches_By_Deploying(ObjectClass const * obj)
{
	return(Deployer_Soldier(obj) != NULL
		|| (obj != NULL && obj->RTTI == RTTI_UNIT && static_cast<UnitClass const *>(obj)->Class->IsSimpleDeployer));
}


// Whether such an object is deployed, a vehicle in its deploy animation included.
static bool Stands_Deployed(ObjectClass const * obj)
{
	if (InfantryClass const * soldier = Deployer_Soldier(obj)) {
		return(soldier->Is_Deployed());
	}
	UnitClass const * unit = static_cast<UnitClass const *>(obj);
	return(unit->IsSimpleDeployed || unit->SimpleDeployFrame != -1);
}


class DeployCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DeployObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEPLOY_OBJECT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEPLOY_OBJECT_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() > 0) {
				if (Refused_In_Planning(PLANNING_MSG_NO_DEPLOY)) {
					return;
				}
				// Matches the mixed-selection test in gamemd's deploy command (FUN_00730AF0, 0x730AF0): with
				// deployed and mobile soldiers or simple deployers selected, the deployed ones get no deploy event.
				bool deployed = false;
				bool mobile = false;
				for (int index = 0; index < CurrentObject.Count(); index++) {
					if (Switches_By_Deploying(CurrentObject[index])) {
						(Stands_Deployed(CurrentObject[index]) ? deployed : mobile) = true;
					}
				}
				bool const mixed = deployed && mobile;
				DeployFilterClass const filter;

				bool done = false;
				AllowVoice = true;
				for (int index = 0; index < CurrentObject.Count(); index++) {
					ObjectClass * obj = CurrentObject[index];
					BuildingClass const * garrison = (obj != NULL && obj->RTTI == RTTI_BUILDING) ? (BuildingClass const *)obj : NULL;
					bool evacuate = garrison != NULL && garrison->House->Is_Player_Control() && (garrison->Occupants.Count() > 0
						|| garrison->Holds_Absorbed());
					if (obj != NULL && (obj->Can_Player_Move() || obj->Can_Player_Fire() || evacuate)) {
						if (mixed && Switches_By_Deploying(obj) && Stands_Deployed(obj)) {
							continue;
						}
						TechnoClass * tech = dynamic_cast<TechnoClass *>(obj);
						if (tech == NULL || (tech->Can_Attack_Now() && tech->Can_Deploy_Now() && !filter.Is_Left_Out(*tech))) {
							OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::DEPLOY, TargetClass(obj)));
							done = true;
							AllowVoice = false;
						}
					}
				}
				AllowVoice = true;
				if (done == true) {
					Sound_Effect(Rule->DeploySound);
				}
			}
		}
};


class AllToCheerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("AllToCheer");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_ALL_TO_CHEER));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_ALL_TO_CHEER_DESC));
		}

		/// <summary>Sends the all-cheer event, so every machine in the game makes the player's infantry cheer together. A watching house sends nothing, and so does a player who cheered within the last MaximumCheerRate frames.</summary>
		virtual void Execute(void) const {
			if (PlayerPtr->Is_Watching() || Frame <= LastCheerFrame + Rule->MaximumCheerRate) {
				return;
			}
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::ALL_CHEER));
			LastCheerFrame = Frame;
		}
};


class GuardCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("GuardObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_GUARD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_GUARD_DESC));
		}

		virtual void Execute(void) const {
			// Planning mode refuses guard before it reads the selection (gamemd's guard command, 0x730D60).
			if (Refused_In_Planning(PLANNING_MSG_NO_GUARD_AREA)) {
				return;
			}
			if (CurrentObject.Count() > 0) {
				AllowVoice = true;
				for (int index = 0; index < CurrentObject.Count(); index++) {
					TechnoClass * tech = dynamic_cast<TechnoClass *>(CurrentObject[index]);/// should be CurrentObject[index]->As_TechnoClass() but causes regswaps
					if (tech == NULL || !tech->Can_Player_Move()) {
						continue;
					}

					// An unarmed harvester cannot guard, so the key sends it back to work unless it is unloading.
					UnitClass * unit = (tech->RTTI == RTTI_UNIT) ? static_cast<UnitClass *>(tech) : NULL;
					if (unit != NULL && (unit->Class->IsToHarvest || unit->Class->IsToVeinHarvest)) {
						if (unit->Get_Mission() != MISSION_UNLOAD && !unit->IsDumping) {
							unit->Player_Assign_Mission(MISSION_HARVEST);
							AllowVoice = false;
						}
						continue;
					}

					if (tech->Can_Player_Fire()) {
						// Without an anchor cell the object guards where it stands instead of walking to its destination.
						tech->Player_Assign_Mission(MISSION_GUARD_AREA);
						AllowVoice = false;
					}
				}
				Sound_Effect(Rule->GuardSound);
				AllowVoice = true;
			}
		}
};


class ScatterCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScatterObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCATTER));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCATTER_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() > 0) {
				if (Refused_In_Planning(PLANNING_MSG_NO_SCATTER)) {
					return;
				}
				for (int index = 0; index < CurrentObject.Count(); index++) {
					ObjectClass const * tech = CurrentObject[index];

					if (tech != NULL && tech->Can_Player_Move()) {
						OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SCATTER, TargetClass(tech)));
					}
				}
				Sound_Effect(Rule->ScatterSound);
			}
		}
};


class CenterViewCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("CenterView");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_CENTER_VIEW));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_CENTER_VIEW_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() > 0) {
				Map.Center_Map();
				Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
			}
		}
};


class CenterBaseCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("CenterBase");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_CENTER_BASE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_CENTER_BASE_DESC));
		}

		virtual void Execute(void) const {

			// Walks the lists from the back, as gamemd does (0x7315A0): of several yards the earliest one
			// listed wins, and the base center the house keeps beats any other structure.
			Coord conyard_coord = COORD_NONE;
			Coord any_building_coord = COORD_NONE;

			for (int index = Buildings.Count() - 1; index >= 0; index--) {
				BuildingClass * building = Buildings[index];

				if (building == NULL || building->IsInLimbo || building->House != PlayerPtr) {
					continue;
				}
				if (building->Class->IsConstructionYard) {
					conyard_coord = building->Center_Coord();
					if (building->IsLeader) {
						break;
					}
				} else if (any_building_coord == COORD_NONE) {
					any_building_coord = building->Center_Coord();
				}
			}

			if (conyard_coord == COORD_NONE && any_building_coord == COORD_NONE && PlayerPtr->CurUnits) {
				for (int index = Units.Count() - 1; index >= 0; index--) {
					UnitClass * unit = Units[index];
					if (unit != NULL && !unit->IsInLimbo && unit->House->Is_Player_Control() && Rule->BaseUnit.Is_In_List(unit->Class)) {
						conyard_coord = unit->Center_Coord();
						break;
					}
				}
			}

			Coord const base_center = PlayerPtr->Starting_Coord_Or_Default();
			if (base_center != COORD_NONE) {
				any_building_coord = base_center;
			}

			Camera_Note_Jump();
			if (conyard_coord != COORD_NONE) {
				TacticalMap->Set_Tactical_Position(conyard_coord);
			} else if (any_building_coord != COORD_NONE) {
				TacticalMap->Set_Tactical_Position(any_building_coord);
			}

			if (Map.PendingObject) {
				Map.Set_Cursor_Pos();
			}

			Map.Break_Follow_Mode();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
};


class AllianceCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ToggleAlliance");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_ALLIANCE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_CONTROL)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_ALLIANCE_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count()) {
				Queue_Alliance(CurrentObject[0]->Owner_HouseClass());
			}
		}
};


class SelectViewCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SelectView");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SELECT_VIEW));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SELECT_VIEW_DESC));
		}

		virtual void Execute(void) const {
			TacticalMap->Select_These(TacticalRect);
//			TacticalMap->Select_These(TacticalMap->Pixel_To_Coord(TacticalRect.Top_Left()), TacticalMap->Pixel_To_Coord(TacticalRect.Bottom_Right()));
		}
};


class ToggleRepairCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ToggleRepair");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_REPAIR_MODE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_REPAIR_MODE_DESC));
		}

		virtual void Execute(void) const {
			Map.Press_Repair();
		}
};


class ToggleSellCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ToggleSell");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SELL_MODE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SELL_MODE_DESC));
		}

		virtual void Execute(void) const {
			Map.Sell_Mode_Control(-1);
		}
};


class TogglePowerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("TogglePower");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_POWER_MODE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_POWER_MODE_DESC));
		}

		virtual void Execute(void) const {
			Map.Power_Mode_Control(-1);
		}
		virtual bool Is_Listed(void) const {
			return(Rule != NULL && Rule->IsTogglePowerAllowed);
		}
};


class CenterREventCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("CenterOnRadarEvent");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RADAR_EVENT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RADAR_EVENT_DESC));
		}

		virtual void Execute(void) const {
			Cell cell = Next_Radar_Event_Jump_Cell(timeGetTime());

			if (cell != Cell(0,0)) {
				Coord coord = cell;
				int h = (Map[coord].Height * CELL_LEPTON);
				coord -= Coord(h / 2, h / 2);
				Camera_Note_Jump();
				TacticalMap->Set_Tactical_Position(coord);

				if (Map.PendingObject != NULL) {
					Map.Set_Cursor_Pos();
				}
			}
		}
};


class ToggleRadarCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ToggleRadar");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RADAR_TOGGLE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RADAR_TOGGLE_DESC));
		}

		virtual void Execute(void) const {
			Map.Zoom_Mode_Control();
		}
};


class SidebarUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SidebarUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SIDEBAR_UP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SIDEBAR_UP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(true, -1);
		}
};


class LSidebarUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("LeftSidebarUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_LSIDEBAR_UP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_LSIDEBAR_UP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(true, 0);
		}
};


class RSidebarUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RightSidebarUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RSIDEBAR_UP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RSIDEBAR_UP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(true, 1);
		}
};


class SidebarPageUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SidebarPageUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SIDEBAR_PGUP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SIDEBAR_PGUP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(true, -1);
		}
};


class LSidebarPageUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("LeftSidebarPageUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_LSIDEBAR_PGUP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_LSIDEBAR_PGUP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(true, 0);
		}
};


class RSidebarPageUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RightSidebarPageUp");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RSIDEBAR_PGUP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RSIDEBAR_PGUP_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(true, 1);
		}
};


class SidebarDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SidebarDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SIDEBAR_DOWN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SIDEBAR_DOWN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(false, -1);
		}
};


class LSidebarDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("LeftSidebarDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_LSIDEBAR_DOWN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_LSIDEBAR_DOWN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(false, 0);
		}
};


class RSidebarDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RightSidebarDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RSIDEBAR_DOWN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RSIDEBAR_DOWN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Scroll(false, 1);
		}
};


class SidebarPageDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SidebarPageDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SIDEBAR_PGDN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SIDEBAR_PGDN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(false, -1);
		}
};


class LSidebarPageDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("LeftSidebarPageDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_LSIDEBAR_PGDN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_LSIDEBAR_PGDN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(false, 0);
		}
};


class RSidebarPageDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RightSidebarPageDown");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_RSIDEBAR_PGDN));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_RSIDEBAR_PGDN_DESC));
		}

		virtual void Execute(void) const {
			Map.SidebarClass::Page(false, 1);
		}
};


/// <summary>
/// Shows one sidebar tab, in tab order: structures, defenses, infantry, vehicles. A tab with nothing in it
/// is left as it is.
/// </summary>
/// <remarks>gamemd: SetStructureTab, SetDefenseTab, SetInfantryTab and SetUnitTab Execute, at 0x535d90, 0x535e50, 0x535f10 and 0x535fa0.</remarks>
static void Show_Sidebar_Tab(int tab)
{
	if (Map.Column[tab].BuildableCount > 0) {
		Map.Set_Tab(tab);

		// Only the structure and defense tabs hold a completed building to place.
		if (tab < 2) {
			Map.Place_Completed_Building(tab);
		}
	}
}


class StructureTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("StructureTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_STRUCTURE_TAB));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_STRUCTURE_TAB_DESC));
		}

		virtual void Execute(void) const {
			Show_Sidebar_Tab(0);
		}
};


class DefenseTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DefenseTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEFENSE_TAB));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEFENSE_TAB_DESC));
		}

		virtual void Execute(void) const {
			Show_Sidebar_Tab(1);
		}
};


class InfantryTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("InfantryTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_INFANTRY_TAB));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_INFANTRY_TAB_DESC));
		}

		virtual void Execute(void) const {
			Show_Sidebar_Tab(2);
		}
};


class UnitTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("UnitTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_UNIT_TAB));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_UNIT_TAB_DESC));
		}

		virtual void Execute(void) const {
			Show_Sidebar_Tab(3);
		}
};


// Shows the support powers tab, when the modern sidebar has one.
class SupportPowersTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SupportPowersTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Support powers tab");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return("Shows the sidebar tab that lists superweapons and support powers.");
		}

		virtual void Execute(void) const {
			if (SidebarClass::Tab_Visible(SidebarClass::SUPPORT_TAB)) {
				Show_Sidebar_Tab(SidebarClass::SUPPORT_TAB);
			}
		}
};

class OptionsCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Options");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_OPTIONS));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_OPTIONS_DESC));
		}

		virtual void Execute(void) const {
			Queue_Options();
		}
};


// Shows the next sidebar tab after the one shown that has something to build. Nothing happens when no other tab has.
class NextSidebarTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("NextSidebarTab");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Next sidebar tab");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return("Shows the next sidebar tab that has something to build.");
		}

		virtual void Execute(void) const {
			for (int step = 1; step < SidebarClass::COLUMNS; step++) {
				int const tab = (Map.ActiveTab + step) % SidebarClass::COLUMNS;
				if (Map.Column[tab].BuildableCount > 0) {
					Show_Sidebar_Tab(tab);
					return;
				}
			}
		}
};


// Arms an attack-move: the next left release on the map orders the selected units to attack-move to where it is.
class AttackMoveCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("AttackMove");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Attack move");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return("Makes the next click on the ground an attack-move order for the selected units. While the key is held, every click on the ground is one.");
		}

		virtual void Execute(void) const {
			// gamemd arms the order only when every selected object can attack-move, and says so when none is selected or one cannot (0x731AF0).
			if (CurrentObject.Count() == 0) {
				Post_Player_Message("No units are selected.", TICKS_PER_SECOND * 4);
			} else if (!All_Selected_Can_Attack_Move()) {
				Post_Player_Message("A selected unit cannot attack-move.", TICKS_PER_SECOND * 4);
				return;
			}
			AttackMoveArmed = true;
		}
};


// A modifier the player holds. The mouse commands test whether its key is down, so the binding does nothing when it runs.
class HeldModifierCommandClass : public CommandClass
{
	public:
		HeldModifierCommandClass(char const * name, char const * display, char const * description) :
			Name(name),
			Display(display),
			Description(description)
		{
		}

		virtual char const * Get_Unique_Name(void) const {
			return(Name);
		}
		virtual char const * Get_Display_Name(void) const {
			return(Display);
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Description);
		}
		virtual void Execute(void) const {
		}

	private:
		char const * Name;
		char const * Display;
		char const * Description;
};


// Fires the weapon at a place of the superweapon sidebar's list. Listed only while the rules enable the keys.
class SuperBarFireCommandClass : public CommandClass
{
	public:
		SuperBarFireCommandClass(char const * name, char const * display, char const * description) :
			Name(name),
			Display(display),
			Description(description)
		{
		}

		virtual char const * Get_Unique_Name(void) const {
			return(Name);
		}
		virtual char const * Get_Display_Name(void) const {
			return(Display);
		}
		// The name ends in the weapon's place, counted from 1: SuperWeaponSidebarFire3 fires the third.
		virtual void Execute(void) const {
			if (Is_Listed()) {
				Super_Bar_Fire(std::atoi(Name + std::strlen("SuperWeaponSidebarFire")) - 1);
			}
		}
		virtual bool Is_Listed(void) const {
			return(Rule != NULL && Rule->IsSuperBarKeys);
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return(Description);
		}

	private:
		char const * Name;
		char const * Display;
		char const * Description;
};


// Hides or shows the superweapon sidebar's cameos. Listed only while the rules enable the key.
class SuperBarToggleCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ToggleSuperWeaponSidebar");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Toggle superweapon sidebar");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_INTERFACE));
		}
		virtual char const * Get_Description(void) const {
			return("Hides or shows the cameos of the superweapon sidebar.");
		}
		virtual void Execute(void) const {
			if (Is_Listed() && Super_Bar_Enabled()) {
				Super_Bar_Toggle();
			}
		}
		virtual bool Is_Listed(void) const {
			return(Rule != NULL && Rule->IsSuperBarToggleKey);
		}
};


class ScrollNCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollNorth");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_N));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_N_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_N, distance, true);
		}
};


class ScrollSCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollSouth");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_S));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_S_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_S, distance, true);
		}
};


class ScrollECommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollEast");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_E));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_E_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_E, distance, true);
		}
};


class ScrollWCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollWest");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_W));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_W_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_W, distance, true);
		}
};


class ScrollNECommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollNorthEast");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_NE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_NE_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_NE, distance, true);
		}
};


class ScrollSECommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollSouthEast");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_SE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_SE_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_SE, distance, true);
		}
};


class ScrollSWCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollSouthWest");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_SW));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_SW_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_SW, distance, true);
		}
};


class ScrollNWCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScrollNorthWest");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCROLL_NW));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCROLL_NW_DESC));
		}

		virtual void Execute(void) const {
			int distance = 34;
			Map.Scroll_Map(FACING_NW, distance, true);
		}
};


/// <summary>
/// Scrolls the view as far as it goes in one direction.
/// </summary>
static void Jump_Camera(FacingType facing)
{
	// The tactical position is clamped to the map, so any distance of at least the map size lands on its edge.
	int distance = Cell_To_Lepton(std::max(Map.PlayRect.Width, Map.PlayRect.Height));
	Map.Scroll_Map(facing, distance, true);
}


class JumpCameraWCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("JumpCameraWest");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_W));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_W_DESC));
		}

		virtual void Execute(void) const {
			Jump_Camera(FACING_W);
		}
};


class JumpCameraECommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("JumpCameraEast");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_E));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_E_DESC));
		}

		virtual void Execute(void) const {
			Jump_Camera(FACING_E);
		}
};


class JumpCameraNCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("JumpCameraNorth");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_N));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_N_DESC));
		}

		virtual void Execute(void) const {
			Jump_Camera(FACING_N);
		}
};


class JumpCameraSCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("JumpCameraSouth");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_S));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_JUMP_CAMERA_S_DESC));
		}

		virtual void Execute(void) const {
			Jump_Camera(FACING_S);
		}
};


static void Show_View_Bookmark(int index)
{
	Camera_Note_Jump();
	Coord coord(Scen->Views[index]);
	coord.Z = Map.Get_Height_GL(coord);
	TacticalMap->Set_Tactical_Position(coord);
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos();
	}
}


class View1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("View1");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK1));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK1_DESC));
		}

		virtual void Execute(void) const {
			Show_View_Bookmark(0);
		}
};


class View2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("View2");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK2));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK2_DESC));
		}

		virtual void Execute(void) const {
			Show_View_Bookmark(1);
		}
};


class View3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("View3");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK3));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK3_DESC));
		}

		virtual void Execute(void) const {
			Show_View_Bookmark(2);
		}
};


class View4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("View4");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK4));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VIEW_BOOKMARK4_DESC));
		}

		virtual void Execute(void) const {
			Show_View_Bookmark(3);
		}
};


class SetView1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SetView1");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK1));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK1_DESC));
		}

		virtual void Execute(void) const {
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[0] = TacticalMap->Pixel_To_Cell(pixel);
		}
};


class SetView2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SetView2");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK2));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK2_DESC));
		}

		virtual void Execute(void) const {
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[1] = TacticalMap->Pixel_To_Cell(pixel);
		}
};


class SetView3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SetView3");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK3));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK3_DESC));
		}

		virtual void Execute(void) const {
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[2] = TacticalMap->Pixel_To_Cell(pixel);
		}
};


class SetView4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SetView4");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK4));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SET_BOOKMARK4_DESC));
		}

		virtual void Execute(void) const {
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[3] = TacticalMap->Pixel_To_Cell(pixel);
		}
};


class ReloadRulesCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReloadRules");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Reload rules");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Reads rulesmd.ini, art.ini and the map's rule overrides again (single-player and skirmish only).");
		}

		virtual void Execute(void) const {
			char const * text = Reload_Rules() ? "Rules reloaded." : "Rules can only be reloaded in single-player and skirmish games.";
			Post_Player_Message(text, 300);
			Map.Flag_To_Redraw();
		}
};


// Whether an Ares debug command may run. When [GlobalControls] DebugKeysEnabled=no, shows TXT_COMMAND_DISABLED in the White
// colour scheme instead, with its first %s replaced by the command's name.
static bool Debug_Command_Allowed(char const * name)
{
	if (Rule == NULL || Rule->IsDebugKeysEnabled) {
		return(true);
	}
	std::string text = StringTable.Find_UTF8("TXT_COMMAND_DISABLED", "%s is disabled.");
	size_t const at = text.find("%s");
	if (at != std::string::npos) {
		text.replace(at, 2, name);
	}
	int scheme = Fetch_Scheme_Index_By_Name("White");
	if (scheme < 0) {
		scheme = PlayerPtr != NULL ? House_Display_Scheme(PlayerPtr) : 3;
	}
	Session.Messages.Add_Message(NULL, 0, text.c_str(), scheme, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), TICKS_PER_SECOND * 5);
	return(false);
}


class DumpTypesCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DumpTypes");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Dump Types");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Writes the type counts and the current weight of every AI trigger to the debug log.");
		}

		virtual void Execute(void) const {
			if (!Debug_Command_Allowed(Get_Display_Name())) {
				return;
			}
			DebugString("Dump Types: %d BuildingTypes, %d VehicleTypes, %d InfantryTypes, %d AircraftTypes, %d AITriggerTypes\n",
				BuildingTypes.Count(), UnitTypes.Count(), InfantryTypes.Count(), AircraftTypes.Count(), AITriggerTypes.Count());
			for (int index = 0; index < AITriggerTypes.Count(); index++) {
				DebugString("Dump Types: AI trigger %s weight %.3f\n", AITriggerTypes[index]->Name(), AITriggerTypes[index]->Get_Current_Weight());
			}
		}
};


class DumpAIBasePlanCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DumpAIBasePlan");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Dump AI Base Plan");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Writes each computer player's base plan, node by node, to the debug log.");
		}

		virtual void Execute(void) const {
			if (!Debug_Command_Allowed(Get_Display_Name())) {
				return;
			}
			for (int house_index = 0; house_index < Houses.Count(); house_index++) {
				HouseClass * house = Houses[house_index];
				if (house->Is_Human_Player() || house->Base.Nodes.Count() == 0) {
					continue;
				}
				DebugString("Dump AI Base Plan: %s, %d nodes\n", house->Class->Name(), house->Base.Nodes.Count());
				for (int node = 0; node < house->Base.Nodes.Count(); node++) {
					BaseNodeClass const & entry = house->Base.Nodes[node];
					char const * name = entry.Type >= STRUCT_FIRST && entry.Type < BuildingTypes.Count() ? BuildingTypes[entry.Type]->Name() : "none";
					DebugString("Dump AI Base Plan: %s node %d %s at %d,%d %s\n", house->Class->Name(), node, name, entry.CellID.X, entry.CellID.Y, house->Base.Is_Built(node) ? "built" : "not built");
				}
			}
		}
};


// The first snapshot_NNNN.map in the user directory that does not exist yet, or empty when all 10000 do.
static std::string Next_Snapshot_Name(void)
{
	for (int number = 0; number < 10000; number++) {
		char name[32];
		std::snprintf(name, sizeof(name), "snapshot_%04d.map", number);
		std::string const path = User_File_Write_Name(name);
		if (!RawFileClass(path.c_str()).Is_Available()) {
			return(path);
		}
	}
	return(std::string());
}


class MapSnapshotCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("MapSnapshot");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Map Snapshot");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Saves the game as it stands as a map file, snapshot_NNNN.map in the user folder, for a map editor.");
		}

		virtual void Execute(void) const {
			if (!Debug_Command_Allowed(Get_Display_Name())) {
				return;
			}
			std::string const path = Next_Snapshot_Name();
			if (path.empty()) {
				Post_Player_Message("Map snapshot not saved: snapshot_0000.map to snapshot_9999.map all exist.", TICKS_PER_SECOND * 5);
				return;
			}
			// Written as a single-player map, so the houses and the player's house are kept.
			Write_Scenario_INI(path.c_str(), false);
			DebugString("Map Snapshot: %s\n", path.c_str());
			std::string const text = "Map snapshot saved as " + std::string(Base_Name(path)) + ".";
			Post_Player_Message(text.c_str(), TICKS_PER_SECOND * 5);
		}
};


// The commands of Phobos for mod makers. They keep its names, so that a keyboard file made for it works here too.
class DamageNumbersCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Display Damage Numbers");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Display Damage Dealt");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Shows the damage and the repair that each unit and structure takes as a number over it, in a game without other players.");
		}

		virtual void Execute(void) const {
			if (Debug_Command_Allowed(Get_Display_Name())) {
				Toggle_Damage_Numbers();
			}
		}
};


class ObjectInfoCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Dump ObjectInfo");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Dump Object Info");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Shows what the object under the mouse or the selected one is doing and writes it to the debug log, in a game without other players.");
		}

		virtual void Execute(void) const {
			if (Debug_Command_Allowed(Get_Display_Name())) {
				Dump_Object_Info();
			}
		}
};


class SaveVariablesCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Save Variables to File");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Save Variables to File");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Writes the local and global variables of the map to locals.ini and globals.ini in the user folder.");
		}

		virtual void Execute(void) const {
			if (Debug_Command_Allowed(Get_Display_Name())) {
				Save_Variables_To_Files();
				Post_Player_Message("Variables saved.", TICKS_PER_SECOND * 5);
			}
		}
};


class FrameByFrameCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("FrameByFrame");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Toggle Frame By Frame");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Stops the game between frames, or lets it run again, in a game without other players.");
		}

		virtual void Execute(void) const {
			if (Debug_Command_Allowed(Get_Display_Name())) {
				Toggle_Frame_Step();
			}
		}
};


class FrameStepCommandClass : public CommandClass
{
	public:
		FrameStepCommandClass(char const * name, char const * title) : Name(name), Title(title) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Name);
		}
		virtual char const * Get_Display_Name(void) const {
			return(Title);
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Lets that many frames run while the game stands still between frames.");
		}

		virtual void Execute(void) const {
			if (Debug_Command_Allowed(Get_Display_Name())) {
				// The number of frames stands in the name.
				Step_Frames(std::atoi(Name + std::strcspn(Name, "0123456789")));
			}
		}

	private:
		char const * Name;
		char const * Title;
};


class FollowCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Follow");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_FOLLOW));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_FOLLOW_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() != 0 && Map.Object_To_Follow() == NULL) {
				Map.Set_To_Follow(CurrentObject[0]);
			} else {
				Map.Break_Follow_Mode();
			}
		}
};


class NextObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("NextObject");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_NEXT_OBJECT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_NEXT_OBJECT_DESC));
		}

		virtual void Execute(void) const {
			Map.Cancel_Order_Modes(false);

			ObjectClass * obj = Map.Next_Object(CurrentObject.Count() ? CurrentObject[0] : NULL);

			if (obj != NULL && !PlayerPtr->Is_Watching()) {
				Unselect_All();
				obj->Select();
				Map.Center_Map();
				Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
			}
		}
};

/*
 * Toggles waypoint mode
 */
class WaypointCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("WaypointMode");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_WAYPOINTMODE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_WAYPOINTMODE_DESC));
		}
		virtual void Execute(void) const {
			Map.Waypoint_Mode_Control(-1);
		}
};

/*
 * Starts planning mode while the bound key is held; releasing the key commits the plan.
 */
class PlanningModeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("PlanningMode");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Planning Mode");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Hold to plan orders for the selected units, then release to carry them out.");
		}
		virtual void Execute(void) const {
			// The hold key is the bound key that is down, as the command can have several, or the first one when none is; a button
			// press passes -1 instead.
			int hold_key = -1;
			for (int index = 0; index < HotkeyCommands.Count(); index++) {
				if (HotkeyCommands.Fetch_By_Position(index) == this) {
					int const bound_key = HotkeyCommands.Fetch_ID_By_Position(index) & 0xFF;
					if (Keyboard->Down(KeyNumType(bound_key))) {
						hold_key = bound_key;
						break;
					}
					if (hold_key < 0) {
						hold_key = bound_key;
					}
				}
			}
			Map.Planning_Mode_Control(1, hold_key);
		}
};

/// <summary>
/// Saves the window as the presenter shows it to a PNG file, with the map that only the GPU may hold. Waits for the file.
/// </summary>
/// <returns>bool; Was there a renderer to ask? The file is missing when it could not be written.</returns>
static bool Save_Window_Picture(std::string const & name)
{
	unsigned int const WAIT_MS = 5000;

	// The request keeps the path's address until a frame is shown.
	static std::string path;
	path = name;
	if (!Backend_Request_Window_Capture(path.c_str())) {
		return(false);
	}
	unsigned int const started = timeGetTime();
	do {
		Video_Present();
		Sleep(1);
	} while (Backend_Window_Capture_Pending() && timeGetTime() - started < WAIT_MS);
	return(true);
}


/*
 * Saves the window to the next free SCRNnnnn.png in the Screenshots folder.
 */
class ScreenCaptureCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ScreenCapture");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SCRNCAP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SCRNCAP_DESC));
		}
		virtual void Execute(void) const {
			// Only the Screenshots folder is searched for a free number.
			char fname[128];
			std::string path;
			int index = -1;

			do {
				index++;
				sprintf(fname, "SCRN%04d.png", index);
				path = Screenshot_Name(fname);
			} while (RawFileClass(path.c_str()).Is_Available());

			if (!Save_Window_Picture(path) || !RawFileClass(path.c_str()).Is_Available()) {
				DebugString("Failed to write screen capture %s!\n", path.c_str());
				Post_Player_Message("Screenshot failed: the file could not be written.", TICKS_PER_SECOND * 4);
			} else {
				Post_Player_Message((std::string("Screenshot saved: ") + fname).c_str(), TICKS_PER_SECOND * 4);
			}
		}
};


/// <summary>
/// Plays the nearest allowed track in the given direction and names it on screen.
/// </summary>
static void Step_Theme(int step)
{
	int count = Theme.Max_Themes();
	if (count <= 0) {
		return;
	}

	ThemeType theme = Theme.What_Is_Playing();
	if (theme < THEME_FIRST || theme >= count) {
		theme = (step > 0) ? ThemeType(count - 1) : THEME_FIRST;
	}

	for (int tries = 0; tries < count; tries++) {
		theme = ThemeType((theme + step + count) % count);
		if (!Theme.Is_Allowed(theme)) {
			continue;
		}
		// Stopping first keeps the queue from fading the current track out or refusing the request while one is pending.
		Theme.Stop();
		Theme.Queue_Song(theme);
		char buffer[128];
		snprintf(buffer, sizeof(buffer), Fetch_String(TXT_NOW_PLAYING), Theme.Full_Name(theme));
		Post_Player_Message(buffer, TICKS_PER_SECOND * 4);
		return;
	}
}


class PrevThemeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("PrevTheme");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_PREV_THEME));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_PREV_THEME_DESC));
		}

		virtual void Execute(void) const {
			Step_Theme(-1);
		}
};


class NextThemeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("NextTheme");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_NEXT_THEME));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_NEXT_THEME_DESC));
		}

		virtual void Execute(void) const {
			Step_Theme(1);
		}
};


class SelectSameTypeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SelectType");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SELECT_TYPE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SELECT_TYPE_DESC));
		}

		virtual void Execute(void) const {
			// A second press within half a second widens the sweep from the view to the whole map.
			int now = TickCount;
			bool widen = (LastTick >= 0) && (now - LastTick < TIMER_SECOND / 2);
			LastTick = now;
			Select_Same_Types(widen);
		}

		// Selects the objects whose types match the selection, across the view or the whole map.
		static void Select_Same_Types(bool widen)
		{
			SoughtTypes.clear();
			for (int i = 0; i < CurrentObject.Count(); i++) {
				ObjectClass * obj = CurrentObject[i];
				if (!obj->Is_Techno() || !((TechnoClass *)obj)->House->Is_Player_Control()) {
					continue;
				}
				TechnoTypeClass const * type = obj->TClass;
				SoughtTypes.insert(Select_Group_Of(*(TechnoClass *)obj));
				// Under Ares rules a type's deployed and undeployed forms are selected with it (TypeSelectUseDeploy).
				if (Are_Ares_Rules() && Rule->IsTypeSelectUseDeploy) {
					if (type->DeploysInto != NULL) {
						SoughtTypes.insert(type->DeploysInto->Select_Group());
					}
					if (type->UndeploysInto != NULL) {
						SoughtTypes.insert(type->UndeploysInto->Select_Group());
					}
				}
			}

			if (SoughtTypes.empty()) {
				return;
			}

			// Selecting every object of the same types is silent, like gamemd's type select.
			SelectionVoiceScope const quiet(false);
			if (widen) {
				for (int i = 0; i < Technos.Count(); i++) {
					TechnoClass * techno = Technos[i];
					if (techno != NULL && techno->IsActive && techno->IsDown && Map.In_Radar(techno->Center_Coord())) {
						Select_Callback(techno);
					}
				}
			} else {
				TacticalMap->Select_These(TacticalRect, Select_Callback);
			}
		}

	private:
		/// <summary>
		/// Selects the object if it is one of the types being hunted for.
		/// This routine is handed to Select_These, and is called directly for the whole-map
		/// sweep, so that every object of a sought type under the player's control joins the
		/// selection.
		/// </summary>
		/// <param name="obj">The object being considered for selection.</param>
		/// <remarks>SoughtTypes must hold the desired types before calling this routine.</remarks>
		static void Select_Callback(ObjectClass * obj)
		{
			if (obj != NULL && obj->Is_Techno() && obj->IsDown && !obj->IsSelected && SoughtTypes.contains(Select_Group_Of(*(TechnoClass *)obj)) && ((TechnoClass *)obj)->House->Is_Player_Control()) {
				obj->Select();
			}
		}

		inline static std::unordered_set<std::string> SoughtTypes;
		inline static int LastTick = -1;
};


// The remembered objects that are still the player's and on the map.
static std::vector<TechnoClass *> Resolve_Own_Technos(std::vector<TargetClass> const & targets)
{
	std::vector<TechnoClass *> list;
	for (TargetClass const & target : targets) {
		TechnoClass * techno = target.As_Techno();
		if (techno != NULL && techno->IsActive && !techno->IsInLimbo && techno->House->Is_Player_Control()) {
			list.push_back(techno);
		}
	}
	return(list);
}


/// <summary>
/// Narrows a mixed selection to one tier at a time. The selection the filter started from is
/// remembered, so repeated presses cycle through its tiers and the add-lower form grows it back.
/// </summary>
class SelectionFilterClass
{
	public:
		typedef int (*TierFunction)(TechnoClass const * techno);

		SelectionFilterClass(TierFunction tier) : Tier(tier) {}

		void Execute(bool add_lower);
		void Reset(void) { LastFull.clear(); }

	private:
		typedef std::vector<TechnoClass *> TechnoList;

		static bool Same_Set(TechnoList a, TechnoList b);
		static bool Is_Union(TechnoList const & current, TechnoList const & a, TechnoList const & b);

		TierFunction Tier;
		std::vector<TargetClass> LastFull;
};


void SelectionFilterClass::Execute(bool add_lower)
{
	// Nothing can be selected while a building is being placed.
	if (Map.PendingObject != NULL) {
		return;
	}

	TechnoList current;
	TechnoList current_tiers[3];
	int best = 3;
	int worst = -1;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		ObjectClass * obj = CurrentObject[index];
		if (obj == NULL || !obj->Is_Techno()) {
			continue;
		}
		TechnoClass * techno = (TechnoClass *)obj;
		if (!techno->House->Is_Player_Control()) {
			continue;
		}
		int tier = Tier(techno);
		current.push_back(techno);
		current_tiers[tier].push_back(techno);
		best = std::min(best, tier);
		worst = std::max(worst, tier);
	}
	if (current.empty()) {
		return;
	}

	TechnoList last_full = Resolve_Own_Technos(LastFull);
	TechnoList last_tiers[3];
	for (TechnoClass * techno : last_full) {
		last_tiers[Tier(techno)].push_back(techno);
	}

	bool continuing = !last_full.empty() && (Same_Set(current, last_full)
		|| Same_Set(current, last_tiers[0]) || Same_Set(current, last_tiers[1]) || Same_Set(current, last_tiers[2])
		|| Is_Union(current, last_tiers[0], last_tiers[1]) || Is_Union(current, last_tiers[0], last_tiers[2]) || Is_Union(current, last_tiers[1], last_tiers[2]));

	if (!continuing) {
		// A fresh selection starts a filter at its best tier; there is nothing to add back to yet.
		if (add_lower || best == worst) {
			return;
		}
		LastFull.clear();
		for (TechnoClass * techno : current) {
			LastFull.push_back(TargetClass(techno));
		}
		for (int tier = best + 1; tier < 3; tier++) {
			for (TechnoClass * techno : current_tiers[tier]) {
				techno->Unselect();
			}
		}
		// One reply answers the group, the first of the tier kept.
		if (!current_tiers[best].empty()) {
			current_tiers[best].front()->Response_Select();
		}
		return;
	}

	int next = worst;
	if (best != worst) {
		next = Same_Set(current, last_full) ? best : ((best + worst) * 2) % 3;
	} else {
		for (int tries = 0; tries < 3; tries++) {
			next = (next + 1) % 3;
			if (!last_tiers[next].empty()) {
				break;
			}
		}
	}
	if (last_tiers[next].empty()) {
		return;
	}

	if (!add_lower) {
		for (TechnoClass * techno : current) {
			techno->Unselect();
		}
	}
	SelectionVoiceScope voice;
	for (TechnoClass * techno : last_tiers[next]) {
		voice.Select(techno);
	}
}


bool SelectionFilterClass::Same_Set(TechnoList a, TechnoList b)
{
	std::sort(a.begin(), a.end());
	std::sort(b.begin(), b.end());
	return(a == b);
}


bool SelectionFilterClass::Is_Union(TechnoList const & current, TechnoList const & a, TechnoList const & b)
{
	if (a.empty() || b.empty() || current.size() != a.size() + b.size()) {
		return(false);
	}
	TechnoList joined(a);
	joined.insert(joined.end(), b.begin(), b.end());
	return(Same_Set(current, joined));
}


static int Veterancy_Tier(TechnoClass const * techno)
{
	if (techno->Veterancy.Is_Elite()) {
		return(0);
	}
	if (techno->Veterancy.Is_Veteran()) {
		return(1);
	}
	return(2);
}


static int Health_Tier(TechnoClass const * techno)
{
	double ratio = techno->Get_Health_Ratio();
	if (ratio <= Rule->ConditionRed) {
		return(0);
	}
	if (ratio <= Rule->ConditionYellow) {
		return(1);
	}
	return(2);
}


class VeterancyFilterCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("VeterancyFilter");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VETERANCY_FILTER));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VETERANCY_FILTER_DESC));
		}

		virtual void Execute(void) const {
			Filter.Execute(false);
		}

		inline static SelectionFilterClass Filter{&Veterancy_Tier};
};


class VeterancyFilterAddLowerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("VeterancyFilterAddLower");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_VETERANCY_FILTER_ADD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_VETERANCY_FILTER_ADD_DESC));
		}

		virtual void Execute(void) const {
			VeterancyFilterCommandClass::Filter.Execute(true);
		}
};


class HealthFilterCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("HealthFilter");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_HEALTH_FILTER));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_HEALTH_FILTER_DESC));
		}

		virtual void Execute(void) const {
			Filter.Execute(false);
		}

		inline static SelectionFilterClass Filter{&Health_Tier};
};


class HealthFilterAddLowerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("HealthFilterAddLower");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_HEALTH_FILTER_ADD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_HEALTH_FILTER_ADD_DESC));
		}

		virtual void Execute(void) const {
			HealthFilterCommandClass::Filter.Execute(true);
		}
};


class SelectOneLessCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("SelectOneLess");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_SELECT_ONE_LESS));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_SELECT_ONE_LESS_DESC));
		}

		virtual void Execute(void) const {
			if (CurrentObject.Count() > 0) {
				CurrentObject[CurrentObject.Count() - 1]->Unselect();
			}
		}
};


class ManualPlaceCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ManualPlace");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_MANUAL_PLACE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_MANUAL_PLACE_DESC));
		}

		virtual void Execute(void) const {
			// The structure factory is tried first; the defense factory may hold the finished building instead.
			FactoryClass * factory = PlayerPtr->Fetch_Factory(RTTI_BUILDING, BUILDCAT_DONTCARE, false);
			if (factory == NULL || !factory->Has_Completed()) {
				factory = PlayerPtr->Fetch_Factory(RTTI_BUILDING, BUILDCAT_COMBAT, false);
			}
			if (factory == NULL || !factory->Has_Completed()) {
				return;
			}

			TechnoClass * pending = factory->Get_Object();
			if (pending == NULL || pending->RTTI != RTTI_BUILDING) {
				return;
			}

			if (Map.PendingObjectPtr == pending) {
				return;
			}

			BuildingClass * builder = pending->Who_Can_Build_Me(false, false);
			if (builder == NULL) {
				return;
			}

			// Drop any superweapon cursor, so that placing the building does not return to it.
			Map.IsTargettingMode = SUPER_NONE;

			PlayerPtr->Manual_Place(builder, (BuildingClass *)pending);
		}
};


/// <summary>
/// Queues another of the last completed item of one kind while the sidebar still offers it.
/// Structures do not queue, so one already under way or waiting to be placed refuses.
/// </summary>
static void Repeat_Last_Production(RTTIType type, int id)
{
	if (id < 0 || !Map.Is_On_Sidebar(type, id)) {
		return;
	}

	if (type == RTTI_BUILDINGTYPE) {
		FactoryClass * factory = PlayerPtr->Fetch_Factory(type, id);
		if (factory != NULL && factory->Get_Object() != NULL) {
			if (factory->Is_Building() || factory->Has_Production_Target()) {
				Speak(VOX_NO_FACTORY);
			}
			return;
		}
	}

	Queue_Produce(type, id);
}


class RepeatLastBuildingCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RepeatLastBuilding");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_BUILDING));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_BUILDING_DESC));
		}

		virtual void Execute(void) const {
			Repeat_Last_Production(RTTI_BUILDINGTYPE, PlayerPtr->JustBuiltStructure);
		}
};


class RepeatLastInfantryCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RepeatLastInfantry");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_INFANTRY));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_INFANTRY_DESC));
		}

		virtual void Execute(void) const {
			Repeat_Last_Production(RTTI_INFANTRYTYPE, PlayerPtr->JustBuiltInfantry);
		}
};


class RepeatLastUnitCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RepeatLastUnit");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_UNIT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_UNIT_DESC));
		}

		virtual void Execute(void) const {
			Repeat_Last_Production(RTTI_UNITTYPE, PlayerPtr->JustBuiltUnit);
		}
};


class RepeatLastAircraftCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("RepeatLastAircraft");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_AIRCRAFT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_REPEAT_LAST_AIRCRAFT_DESC));
		}

		virtual void Execute(void) const {
			Repeat_Last_Production(RTTI_AIRCRAFTTYPE, PlayerPtr->JustBuiltAircraft);
		}
};


class QuickSaveCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("QuickSave");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_QUICK_SAVE));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_QUICK_SAVE_DESC));
		}
		virtual bool Is_Listed(void) const {
			return(Rule == NULL || Rule->InterfaceKeys.Commands.IsQuickSave);
		}

		virtual void Execute(void) const {
			if (!Is_Listed()) {
				return;
			}
			if (SaveManagerClass::Quick_Save_Allowed()) {
				SaveManager.Request_Quick_Save();
			} else {
				DebugString("Quick save refused\n");
				SaveManager.Post_Save_Notice(TXT_CANNOT_SAVE_NOW);
			}
		}
};


class QuickLoadCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("QuickLoad");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_QUICK_LOAD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_QUICK_LOAD_DESC));
		}

		virtual void Execute(void) const {
			if (!SaveManagerClass::Quick_Save_Allowed()) {
				DebugString("Quick load refused\n");
				SaveManager.Post_Save_Notice(TXT_CANNOT_LOAD_NOW);
				return;
			}

			std::string const file = SaveManager.Quick_Save_File();
			SaveVersionInfo info;
			if (!Get_Savefile_Info(file.c_str(), &info) || !info.Is_Expected_Version(ExpectedGameVersion)) {
				SaveManager.Post_Save_Notice(TXT_NO_QUICKSAVE);
				return;
			}
			if (!info.Is_Readable_Revision()) {
				DebugString("Not loading %s: it holds game state revision %d, and this build reads revision %d\n",
					file.c_str(), info.Get_Revision(), SaveVersionInfo::REVISION);
				SaveManager.Post_Save_Notice(TXT_SAVE_INCOMPATIBLE);
				return;
			}

			// The load has to wait until the frame is over, where the menu dialogs run.
			SpecialDialog = SDLG_QUICKLOAD;
		}
};


class ReplayPauseCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplayPause");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Pause replay");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Pauses and resumes a replay. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Replay_Toggle_Pause();
		}
};


class ReplayFastCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplayFast");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Fast replay");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Plays a replay without the frame limit of the game speed, and back at the game speed on the next press. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Replay_Toggle_Fast();
		}
};


class ReplayBackOneCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplayBackOne");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Back 1 minute");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Goes back 1 minute in a replay, or takes 1 minute off a skip that runs. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Watch_Hud_Press_Skip(WatchSkip::BACK);
		}
};


class ReplaySkipOneCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplaySkipOne");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Skip 1 minute");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Skips 1 minute ahead in a replay, or adds 1 minute to a skip that runs. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Watch_Hud_Press_Skip(WatchSkip::ONE);
		}
};


class ReplaySkipFiveCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplaySkipFive");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Skip 5 minutes");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Skips 5 minutes ahead in a replay, or adds 5 minutes to a skip that runs. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Watch_Hud_Press_Skip(WatchSkip::FIVE);
		}
};


class ReplayGoToCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ReplayGoTo");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Go to time");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Asks for a time of the match and goes to it in a replay. While a skip runs it cancels the skip. It does nothing in any other game.");
		}

		virtual void Execute(void) const {
			Watch_Hud_Press_Skip(WatchSkip::TIME);
		}
};


class PerfOverlayCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("PerfOverlay");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Performance overlay");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Shows the performance overlay with the frame rates and frame-time graphs, then also the time of each part of a frame, then hides it.");
		}

		virtual void Execute(void) const {
			Perf_Overlay_Cycle();
		}
};


class ChatToAllCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ChatToAll");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_CHAT_TO_ALL));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_CHAT));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_CHAT_TO_ALL_DESC));
		}

		virtual void Execute(void) const {
			// With the local player's beacon selected, the line writes that beacon's message instead.
			if (!Beacon_Text_Begin()) {
				Chat_Begin(ChatScopeType::Everyone);
			}
		}
};


class ChatToAlliesCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("ChatToAllies");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_CHAT_TO_ALLIES));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_CHAT));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_CHAT_TO_ALLIES_DESC));
		}

		virtual void Execute(void) const {
			// With the local player's beacon selected, Backspace writes its message, as Enter does.
			if (Beacon_Text_Begin()) {
				return;
			}
			// An observer holds no allies; its team is the other observers.
			Chat_Begin(PlayerPtr->IsObserver ? ChatScopeType::Observers : ChatScopeType::Allies);
		}
};


class DeleteWaypointCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DeleteWaypoint");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEL_WAYPOINT));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEL_WAYPOINT_DESC));
		}

		virtual void Execute(void) const {
			WaypointClass * waypoint = Map.DraggedWaypoint;
			bool held = (waypoint != NULL);

			// With nothing picked up, the selected path loses its last waypoint.
			if (!held) {
				if (PlayerPtr->SelectedPath == PATH_NONE) {
					return;
				}
				WaypointPathClass * path = PlayerPtr->Ensure_Path(PlayerPtr->SelectedPath);
				waypoint = path->Get_Waypoint(path->Waypoint_Count() - 1);
				if (waypoint == NULL) {
					return;
				}
			}

			char waypoint_id;
			PathType path_type = PATH_NONE;
			PlayerPtr->Fetch_Waypoint_Data(waypoint, path_type, waypoint_id);
			PlayerPtr->Ensure_Path(path_type);
			PlayerPtr->Paths[path_type]->Delete_Waypoint((int)waypoint_id);

			for (int i = Feet.Count() - 1; i >= 0; i--) {
				FootClass *foot = Feet[i];
				if (foot->House == PlayerPtr && foot->CurrentPath == path_type && foot->NextWaypoint > waypoint_id) {
					foot->NextWaypoint--;
				}
			}

			if (held) {
				Map.DraggedWaypoint = NULL;
				Show_Mouse();
			}
		}
};


class DebugInfiniteMoneyCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugInfiniteMoney");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_INFINITE_MONEY));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_INFINITE_MONEY_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::INFINITE_MONEY);
		}
};


class DebugUnlockAllCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugUnlockAll");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_UNLOCK_ALL));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_UNLOCK_ALL_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::UNLOCK_ALL);
		}
};


class DebugInstantBuildCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugInstantBuild");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_INSTANT_BUILD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_INSTANT_BUILD_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::INSTANT_BUILD);
		}
};


class DebugRevealMapCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugRevealMap");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_REVEAL_MAP));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_REVEAL_MAP_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::REVEAL_MAP);
		}
};


class DebugFullPowerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugFullPower");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_FULL_POWER));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_FULL_POWER_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::FULL_POWER);
		}
};


class DebugInvulnerableCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugInvulnerable");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_INVULNERABLE_UNITS));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_INVULNERABLE_UNITS_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::INVULNERABLE_UNITS);
		}
};


class DebugWinMissionCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugWinMission");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_WIN_MISSION));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_WIN_MISSION_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::WIN_MISSION);
		}
};


class DebugLoseMissionCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugLoseMission");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_LOSE_MISSION));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_LOSE_MISSION_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::LOSE_MISSION);
		}
};


class DebugChargeSuperweaponsCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugChargeSuperweapons");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_CHARGE_SUPERWEAPONS));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_CHARGE_SUPERWEAPONS_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::CHARGE_SUPERWEAPONS);
		}
};


class DebugHealSelectedCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugHealSelected");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_HEAL_SELECTED));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_HEAL_SELECTED_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::HEAL_SELECTED);
		}
};


class DebugPromoteSelectedCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugPromoteSelected");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_PROMOTE_SELECTED));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_PROMOTE_SELECTED_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::PROMOTE_SELECTED);
		}
};


class DebugDestroySelectedCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugDestroySelected");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_DESTROY_SELECTED));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_DESTROY_SELECTED_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Run(DebugCheat::DESTROY_SELECTED);
		}
};


class DebugFastForwardCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugFastForward");
		}
		virtual char const * Get_Display_Name(void) const {
			return(Fetch_String(TXT_DEBUG_FAST_FORWARD));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return(Fetch_String(TXT_DEBUG_FAST_FORWARD_DESC));
		}

		virtual void Execute(void) const {
			Debug_Cheat_Toggle(DebugCheat::FAST_FORWARD);
		}
};


/// <summary>
/// Opens or closes the debug console window. It opens only while Debug mode is on.
/// </summary>
class DebugConsoleCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("DebugConsole");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Debug console");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return("Opens or closes the debug console window, which holds the debug cheats. Works only with Debug mode on.");
		}

		virtual void Execute(void) const {
			Debug_Console_Toggle();
		}
};


/// <summary>
/// Shows or hides the network diagnostics display. The display is drawn only in an IPX or
/// Internet game, and the command only changes whether it is drawn.
/// </summary>
class MultiplayerDebugCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("MultiplayerDebug");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Multiplayer debug info");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_DEBUG_CATEGORY));
		}
		virtual char const * Get_Description(void) const {
			return("Turns the multiplayer debug display on or off.");
		}

		virtual void Execute(void) const {
			Session.DrawMPDebugStats = !Session.DrawMPDebugStats;
		}
};


/// <summary>
/// Selects the player's combatants on screen, or every combatant on the map once the ones on
/// screen are all selected already.
/// </summary>
class CombatantSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("CombatantSelect");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Select Combatants");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return("Selects the combatants on screen. When they are all selected already, selects every combatant on the map.");
		}

		virtual void Execute(void) const {
			if (PlayerPtr->Is_Watching()) {
				return;
			}

			InView.clear();
			TacticalMap->Select_These(TacticalRect, Add_In_View);

			bool unselected = false;
			for (TechnoClass const * techno : InView) {
				unselected = unselected || !techno->IsSelected;
			}

			std::vector<TechnoClass *> chosen = InView;
			if (InView.empty() || !unselected) {
				chosen.clear();
				for (int i = 0; i < Technos.Count(); i++) {
					TechnoClass * techno = Technos[i];
					if (techno != NULL && techno->IsActive && techno->IsDown && Is_Combatant(techno)) {
						chosen.push_back(techno);
					}
				}
			}

			if (chosen.empty()) {
				return;
			}

			Unselect_All();
			SelectionVoiceScope voice;
			for (TechnoClass * techno : chosen) {
				voice.Select(techno);
			}
		}

	private:
		static void Add_In_View(ObjectClass * obj)
		{
			if (obj != NULL && obj->Is_Techno() && obj->IsDown && Is_Combatant((TechnoClass *)obj)) {
				InView.push_back((TechnoClass *)obj);
			}
		}

		static bool Is_Combatant(TechnoClass * techno)
		{
			// As gamemd's combatant test (0x7325C0): a unit, not a structure, whose type has IsSelectableCombatant and that can be selected now.
			return(techno->House->Is_Player_Control() && techno->What_Am_I() != RTTI_BUILDING && techno->TClass->IsSelectableCombatant
				&& techno->SlaveOwner == NULL && !techno->IsDeactivated);
		}

		inline static std::vector<TechnoClass *> InView;
};


/// <summary>
/// Cycles the player's units through tiers 0, 1 and 2 on each press, selecting the units of
/// the next tier that has any. The units a cycle starts from stay the source while the
/// selection still holds the cycle's last result.
/// </summary>
class TierNavigationClass
{
	public:
		typedef int (*TierFunction)(TechnoClass const * techno);

		explicit TierNavigationClass(TierFunction tier) : Tier(tier) {}

		void Reset(void)
		{
			Source.clear();
			Shown.clear();
			Next_Tier = 0;
		}

		void Select_Next_Tier(void)
		{
			if (PlayerPtr->Is_Watching()) {
				return;
			}

			if (!Shows_Last_Result()) {
				Source.clear();
				for (int i = 0; i < CurrentObject.Count(); i++) {
					ObjectClass * obj = CurrentObject[i];
					if (obj->Is_Techno() && ((TechnoClass *)obj)->House->Is_Player_Control()) {
						Source.push_back(TargetClass((TechnoClass *)obj));
					}
				}
				if (Source.empty()) {
					for (int i = 0; i < Technos.Count(); i++) {
						TechnoClass * techno = Technos[i];
						if (techno != NULL && techno->IsActive && techno->IsDown && techno->House->Is_Player_Control()) {
							Source.push_back(TargetClass(techno));
						}
					}
				}
			}

			std::vector<TechnoClass *> const source = Resolve_Own_Technos(Source);
			for (int attempt = 0; attempt < 3; attempt++) {
				int const wanted = Next_Tier;
				Next_Tier = (Next_Tier + 1) % 3;

				std::vector<TechnoClass *> matches;
				for (TechnoClass * techno : source) {
					if (Tier(techno) == wanted) {
						matches.push_back(techno);
					}
				}

				if (!matches.empty()) {
					Unselect_All();
					SelectionVoiceScope voice;
					Shown.clear();
					for (TechnoClass * techno : matches) {
						voice.Select(techno);
						Shown.push_back(TargetClass(techno));
					}
					return;
				}
			}
		}

	private:
		bool Shows_Last_Result(void) const
		{
			std::vector<TechnoClass *> const shown = Resolve_Own_Technos(Shown);
			if (shown.empty() || CurrentObject.Count() != (int)shown.size()) {
				return(false);
			}
			for (int i = 0; i < CurrentObject.Count(); i++) {
				if (std::find(shown.begin(), shown.end(), CurrentObject[i]) == shown.end()) {
					return(false);
				}
			}
			return(true);
		}

		TierFunction Tier;
		int Next_Tier = 0;
		std::vector<TargetClass> Source;
		std::vector<TargetClass> Shown;
};


/// <summary>
/// Selects the player's units in the next health band: red, then yellow, then green.
/// </summary>
class HealthNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("HealthNav");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Select By Health");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return("Selects the units in the next health band: red, then yellow, then green. Bands with no unit are skipped.");
		}

		virtual void Execute(void) const {
			Navigator.Select_Next_Tier();
		}

		inline static TierNavigationClass Navigator{&Health_Tier};
};


/// <summary>
/// Selects the player's units in the next veterancy rank: elite, then veteran, then green.
/// </summary>
class VeterancyNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("VeterancyNav");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Select By Veterancy");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return("Selects the units in the next rank: elite, then veteran, then green. Ranks with no unit are skipped.");
		}

		virtual void Execute(void) const {
			Navigator.Select_Next_Tier();
		}

		inline static TierNavigationClass Navigator{&Veterancy_Tier};
};


/// <summary>
/// Forgets the selections the veterancy and health filters and navigators were started from.
/// </summary>
void Reset_Selection_Filters(void)
{
	VeterancyFilterCommandClass::Filter.Reset();
	HealthFilterCommandClass::Filter.Reset();
	VeterancyNavCommandClass::Navigator.Reset();
	HealthNavCommandClass::Navigator.Reset();
}


// The keys bound to TypeSelect, read as held by a click on the map.
static KeyNumType TypeSelectKeys[HOTKEY_SLOT_COUNT] = { KN_NONE, KN_NONE };


/// <summary>
/// Selects the player's units whose types match the selection, on a tap of the key. The first tap
/// takes the matching units on screen. When none of them is left unselected, the tap takes every
/// matching unit on the map, and later taps do the same until the selection changes. A press held
/// for half a second or more does nothing by itself; see Type_Select_Click for the clicks made meanwhile.
/// </summary>
class TypeSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("TypeSelect");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Select Type On Screen");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_SELECTION)));
		}
		virtual char const * Get_Description(void) const {
			return("Tap to select the units on screen whose types match the selection. When they are all selected already, selects every such unit on the map. Hold the key and click a unit or structure to select all of its type on screen.");
		}

		virtual void Execute(void) const {
			if (!Held) {
				Held = true;
				Pressed_At = Monotonic_Milliseconds();
			}
		}

		virtual void Release(void) const {
			if (!Held) {
				return;
			}
			Held = false;
			// gamemd treats a press released in under 0x1F5 (501) milliseconds as a tap (TypeSelectCommandClass::Stop, 0x732CC0).
			bool const tap = Monotonic_Milliseconds() - Pressed_At < 501;
			if (tap) {
				Select_Matching_Types();
			}
		}

		// Selects or unselects the player's objects on screen in the type-select group of the picked one, structures included
		// (Game::UICommands_TypeSelect, 0x7327D0, and 0x732600). gamemd covers the whole map instead when the last tap widened to it.
		static void Select_Alike(TechnoClass const & picked, bool select)
		{
			std::vector<TechnoClass *> chosen;
			for (Tactical::Selectable const & entry : Tactical::SelectableObjects) {
				TechnoClass * techno = Player_Techno(entry.Object);
				if (techno != NULL && std::string(techno->TClass->Select_Group()) == picked.TClass->Select_Group()) {
					chosen.push_back(techno);
				}
			}
			SelectionVoiceScope const quiet(false);
			for (TechnoClass * techno : chosen) {
				if (select) {
					techno->Select();
				} else {
					techno->Unselect();
				}
			}
		}

	private:
		// The groups the selection sought: that of each selected type (GroupAs, or the type's own name), and those of the types
		// it deploys into or undeploys from (0x732D10). Under Ares rules TypeSelectUseDeploy=no leaves the deploy forms out.
		static std::set<std::string> Sought_Types(void)
		{
			bool const use_deploy = !Are_Ares_Rules() || Rule->IsTypeSelectUseDeploy;
			std::set<std::string> names;
			for (int index = 0; index < CurrentObject.Count(); index++) {
				ObjectClass const * obj = CurrentObject[index];
				if (obj == NULL || !obj->Is_Techno()) {
					continue;
				}
				TechnoTypeClass const * type = obj->TClass;
				names.insert(Select_Group_Of(*(TechnoClass const *)obj));
				if (use_deploy && type->DeploysInto != NULL) {
					names.insert(type->DeploysInto->Select_Group());
				}
				if (use_deploy && type->UndeploysInto != NULL) {
					names.insert(type->UndeploysInto->Select_Group());
				}
			}
			return(names);
		}

		// A sought group matches a unit that can be selected now, or a structure that undeploys (0x732C30). gamemd never
		// counts another structure as selectable here (BuildingClass::CanBeSelectedNow, 0x459C00); with
		// BuildingTypeSelectable (Phobos) every structure that can be selected matches.
		static bool Matches(TechnoClass const * techno, std::set<std::string> const & sought)
		{
			if (sought.count(Select_Group_Of(*techno)) == 0) {
				return(false);
			}
			bool const can_select = techno->Transporter == NULL && !techno->IsAttackedByLocomotor && techno->Class_Of()->IsSelectable;
			if (techno->What_Am_I() == RTTI_BUILDING) {
				return(techno->TClass->UndeploysInto != NULL || (Rule->IsBuildingTypeSelectable && can_select));
			}
			return(can_select);
		}

		static TechnoClass * Player_Techno(ObjectClass * obj)
		{
			if (obj == NULL || !obj->IsActive || !obj->Is_Techno()) {
				return(NULL);
			}
			TechnoClass * techno = (TechnoClass *)obj;
			return(techno->House->Is_Player_Control() ? techno : NULL);
		}

		// The screen pass and the map pass (0x732950). The screen pass is what the clickable list holds.
		static void Select_Matching_Types(void)
		{
			if (PlayerPtr->Is_Watching()) {
				return;
			}
			if (!TypeSelectCycle) {
				Widen = false;
			}

			std::set<std::string> const sought = Sought_Types();
			std::vector<TechnoClass *> chosen;
			if (!Widen) {
				for (Tactical::Selectable const & entry : Tactical::SelectableObjects) {
					TechnoClass * techno = Player_Techno(entry.Object);
					if (techno != NULL) {
						chosen.push_back(techno);
					}
				}
				bool unselected = false;
				for (TechnoClass const * techno : chosen) {
					unselected = unselected || (!techno->IsSelected && Matches(techno, sought));
				}
				Widen = !unselected;
			}
			if (Widen) {
				chosen.clear();
				for (int index = 0; index < Technos.Count(); index++) {
					TechnoClass * techno = Player_Techno(Technos[index]);
					if (techno != NULL) {
						chosen.push_back(techno);
					}
				}
			}

			// Type select is silent: gamemd clears MoveFeedback for the whole selection (Game::UICommands_TypeSelect, 0x7327D0).
			{
				SelectionVoiceScope const quiet(false);
				for (TechnoClass * techno : chosen) {
					if (Matches(techno, sought)) {
						techno->Select();
					}
				}
			}

			char const * label = CurrentObject.Count() == 0 ? "MSG:NothingSelected" : (Widen ? "MSG:SelAcrossMap" : "MSG:SelAcrossScreen");
			// gamemd shows the message for 240 ticks (TypeSelect apply, 0x732BD5).
			Post_Player_Message(Fetch_String_UTF8(label).c_str(), TICKS_PER_SECOND * 16);
			TypeSelectCycle = true;
		}

		inline static bool Held = false;
		inline static std::int64_t Pressed_At = 0;
		inline static bool Widen = false;
};


bool Type_Select_Click(ObjectClass * object, bool select)
{
	bool held = false;
	for (KeyNumType key : TypeSelectKeys) {
		held = held || (key != KN_NONE && Keyboard->Down(key));
	}
	if (!held || object == NULL || !object->Is_Techno() || !object->Owner_HouseClass()->Is_Player_Control()) {
		return(false);
	}
	TypeSelectCommandClass::Select_Alike(*static_cast<TechnoClass *>(object), select);
	return(true);
}


/// <summary>
/// Plays a taunt in multiplayer games. Taunts are not in this build yet, so the command says so.
/// </summary>
class TauntCommandClass : public CommandClass
{
	public:
		explicit TauntCommandClass(int taunt) : Team(taunt) {}

		virtual char const * Get_Unique_Name(void) const {
			return(Team_Command_String(UniqueName, "Taunt_%d", Team));
		}
		virtual char const * Get_Display_Name(void) const {
			return(Team_Command_String(DisplayName, "Taunt %d", Team));
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String(TXT_CHAT));
		}
		virtual char const * Get_Description(void) const {
			return("Plays this taunt in a multiplayer game. Not available in this build yet.");
		}

		virtual void Execute(void) const {
			if (Session.Type != GAME_NORMAL) {
				Post_Player_Message("Taunts are not available in this build.", 300);
			}
		}

	private:
		int Team;
		mutable std::string UniqueName;
		mutable std::string DisplayName;
};


/*
 * Starts beacon placement mode in a multiplayer game; the next map click places a beacon.
 */
class PlaceBeaconCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("PlaceBeacon");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Place Beacon");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Places a beacon on the next cell you click in a multiplayer game.");
		}

		virtual void Execute(void) const {
			Map.Place_Beacon_Mode_Control(-1);
		}
};


class BeaconDeleteCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const {
			return("Delete");
		}
		virtual char const * Get_Display_Name(void) const {
			return("Delete Beacon");
		}
		virtual char const * Get_Category(void) const {
			return(Fetch_String((TXT_INTERFACE)));
		}
		virtual char const * Get_Description(void) const {
			return("Deletes the selected beacon of yours in a multiplayer game.");
		}

		virtual void Execute(void) const {
			Beacon_Delete_Selected();
		}
};


/// <summary>
/// Gives a command a key when the keyboard file bound neither the command nor the key.
/// </summary>
static void Claim_Free_Key(KeyNumType key, CommandClass const * command)
{
	std::string const name = command->Get_Unique_Name();
	for (HotkeyEntry const & entry : HotkeyBindings) {
		if (entry.Key == key || entry.Command == name) {
			return;
		}
	}
	HotkeyBindings.push_back(HotkeyEntry{ name, key, 0, HOTKEY_PRESS });
}


/// <summary>
/// Claims the Ctrl+Shift chord of the letter for a debug cheat, under the rule of Claim_Free_Key.
/// </summary>
static void Claim_Debug_Key(KeyNumType letter, CommandClass const * command)
{
	Claim_Free_Key((KeyNumType)(letter | KN_CTRL_BIT | KN_SHIFT_BIT), command);
}


/// <summary>
/// Builds the list of every command the player may invoke.
/// This routine is called once during startup to populate the command list, and then binds
/// the hotkeys to it. The delete and escape keys are claimed afterwards, so that no
/// keyboard file can take them away from the player; the chat keys are claimed only when
/// the file left them free.
/// </summary>
static void Init_Commands(void)
{
	AllCommands.Add(new FollowCommandClass);
	AllCommands.Add(new DumpTypesCommandClass);
	AllCommands.Add(new DumpAIBasePlanCommandClass);
	AllCommands.Add(new MapSnapshotCommandClass);
	Add_Interface_Commands();
	AllCommands.Add(new DamageNumbersCommandClass);
	AllCommands.Add(new ObjectInfoCommandClass);
	AllCommands.Add(new SaveVariablesCommandClass);
	AllCommands.Add(new FrameByFrameCommandClass);
	AllCommands.Add(new FrameStepCommandClass("Step1Frames", "Step Forward 1 Frame"));
	AllCommands.Add(new FrameStepCommandClass("Step5Frames", "Step Forward 5 Frames"));
	AllCommands.Add(new FrameStepCommandClass("Step10Frames", "Step Forward 10 Frames"));
	AllCommands.Add(new FrameStepCommandClass("Step15Frames", "Step Forward 15 Frames"));
	AllCommands.Add(new FrameStepCommandClass("Step30Frames", "Step Forward 30 Frames"));
	AllCommands.Add(new FrameStepCommandClass("Step60Frames", "Step Forward 60 Frames"));
	CommandClass * reloadcmd = new ReloadRulesCommandClass;
	AllCommands.Add(reloadcmd);

	AllCommands.Add(new View1CommandClass);
	AllCommands.Add(new View2CommandClass);
	AllCommands.Add(new View3CommandClass);
	AllCommands.Add(new View4CommandClass);

	AllCommands.Add(new SetView1CommandClass);
	AllCommands.Add(new SetView2CommandClass);
	AllCommands.Add(new SetView3CommandClass);
	AllCommands.Add(new SetView4CommandClass);

	const CommandClass * optcmd = new OptionsCommandClass;
	AllCommands.Add(optcmd);

	AllCommands.Add(new ScrollNCommandClass);
	AllCommands.Add(new ScrollSCommandClass);
	AllCommands.Add(new ScrollECommandClass);
	AllCommands.Add(new ScrollWCommandClass);

	AllCommands.Add(new ScrollNECommandClass);
	AllCommands.Add(new ScrollSECommandClass);
	AllCommands.Add(new ScrollSWCommandClass);
	AllCommands.Add(new ScrollNWCommandClass);

	AllCommands.Add(new JumpCameraWCommandClass);
	AllCommands.Add(new JumpCameraECommandClass);
	AllCommands.Add(new JumpCameraNCommandClass);
	AllCommands.Add(new JumpCameraSCommandClass);

	AllCommands.Add(new SidebarUpCommandClass);
	AllCommands.Add(new LSidebarUpCommandClass);
	AllCommands.Add(new RSidebarUpCommandClass);

	AllCommands.Add(new SidebarDownCommandClass);
	AllCommands.Add(new LSidebarDownCommandClass);
	AllCommands.Add(new RSidebarDownCommandClass);

	AllCommands.Add(new SidebarPageUpCommandClass);
	AllCommands.Add(new LSidebarPageUpCommandClass);
	AllCommands.Add(new RSidebarPageUpCommandClass);

	AllCommands.Add(new SidebarPageDownCommandClass);
	AllCommands.Add(new LSidebarPageDownCommandClass);
	AllCommands.Add(new RSidebarPageDownCommandClass);

	AllCommands.Add(new StructureTabCommandClass);
	AllCommands.Add(new NextSidebarTabCommandClass);
	AllCommands.Add(new SupportPowersTabCommandClass);
	AllCommands.Add(new AttackMoveCommandClass);
	AllCommands.Add(new HeldModifierCommandClass("ForceFire", "Force fire", "Hold to fire on a unit or the ground."));
	AllCommands.Add(new HeldModifierCommandClass("ForceMove", "Force move", "Hold to move onto an occupied cell."));
	AllCommands.Add(new HeldModifierCommandClass("SelectModifier", "Add to selection", "Hold to add or remove units from the selection."));
	AllCommands.Add(new HeldModifierCommandClass("QueueMove", "Queue move", "Hold to queue a move after the current order."));
	AllCommands.Add(new HeldModifierCommandClass("GridBuildModifier", "Grid build modifier", "Hold, then press Q W E R, A S D F or Z X C V to start the sidebar cameos in that order."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire1", "Fire superweapon 1", "Fires superweapon 1 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire2", "Fire superweapon 2", "Fires superweapon 2 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire3", "Fire superweapon 3", "Fires superweapon 3 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire4", "Fire superweapon 4", "Fires superweapon 4 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire5", "Fire superweapon 5", "Fires superweapon 5 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire6", "Fire superweapon 6", "Fires superweapon 6 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire7", "Fire superweapon 7", "Fires superweapon 7 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire8", "Fire superweapon 8", "Fires superweapon 8 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire9", "Fire superweapon 9", "Fires superweapon 9 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarFireCommandClass("SuperWeaponSidebarFire10", "Fire superweapon 10", "Fires superweapon 10 of the superweapon sidebar."));
	AllCommands.Add(new SuperBarToggleCommandClass);
	AllCommands.Add(new DefenseTabCommandClass);
	AllCommands.Add(new InfantryTabCommandClass);
	AllCommands.Add(new UnitTabCommandClass);

	AllCommands.Add(new CenterREventCommandClass);

	AllCommands.Add(new ToggleRadarCommandClass);
	AllCommands.Add(new TogglePowerCommandClass);
	AllCommands.Add(new ToggleSellCommandClass);
	AllCommands.Add(new ToggleRepairCommandClass);

	AllCommands.Add(new SelectViewCommandClass);

	AllCommands.Add(new AllianceCommandClass);

	AllCommands.Add(new CenterBaseCommandClass);
	AllCommands.Add(new CenterViewCommandClass);

	AllCommands.Add(new ScatterCommandClass);
	AllCommands.Add(new GuardCommandClass);
	AllCommands.Add(new StopCommandClass);
	AllCommands.Add(new DeployCommandClass);
	CommandClass * cheercmd = new AllToCheerCommandClass;
	AllCommands.Add(cheercmd);

	AllCommands.Add(new PrevObjectCommandClass);
	AllCommands.Add(new NextObjectCommandClass);

	AllCommands.Add(new CreateTeamCommandClass(1));
	AllCommands.Add(new CreateTeamCommandClass(2));
	AllCommands.Add(new CreateTeamCommandClass(3));
	AllCommands.Add(new CreateTeamCommandClass(4));
	AllCommands.Add(new CreateTeamCommandClass(5));
	AllCommands.Add(new CreateTeamCommandClass(6));
	AllCommands.Add(new CreateTeamCommandClass(7));
	AllCommands.Add(new CreateTeamCommandClass(8));
	AllCommands.Add(new CreateTeamCommandClass(9));
	AllCommands.Add(new CreateTeamCommandClass(10));

	AllCommands.Add(new SelectTeamCommandClass(1));
	AllCommands.Add(new SelectTeamCommandClass(2));
	AllCommands.Add(new SelectTeamCommandClass(3));
	AllCommands.Add(new SelectTeamCommandClass(4));
	AllCommands.Add(new SelectTeamCommandClass(5));
	AllCommands.Add(new SelectTeamCommandClass(6));
	AllCommands.Add(new SelectTeamCommandClass(7));
	AllCommands.Add(new SelectTeamCommandClass(8));
	AllCommands.Add(new SelectTeamCommandClass(9));
	AllCommands.Add(new SelectTeamCommandClass(10));

	AllCommands.Add(new AddTeamCommandClass(1));
	AllCommands.Add(new AddTeamCommandClass(2));
	AllCommands.Add(new AddTeamCommandClass(3));
	AllCommands.Add(new AddTeamCommandClass(4));
	AllCommands.Add(new AddTeamCommandClass(5));
	AllCommands.Add(new AddTeamCommandClass(6));
	AllCommands.Add(new AddTeamCommandClass(7));
	AllCommands.Add(new AddTeamCommandClass(8));
	AllCommands.Add(new AddTeamCommandClass(9));
	AllCommands.Add(new AddTeamCommandClass(10));

	AllCommands.Add(new AddToTeamCommandClass(1));
	AllCommands.Add(new AddToTeamCommandClass(2));
	AllCommands.Add(new AddToTeamCommandClass(3));
	AllCommands.Add(new AddToTeamCommandClass(4));
	AllCommands.Add(new AddToTeamCommandClass(5));
	AllCommands.Add(new AddToTeamCommandClass(6));
	AllCommands.Add(new AddToTeamCommandClass(7));
	AllCommands.Add(new AddToTeamCommandClass(8));
	AllCommands.Add(new AddToTeamCommandClass(9));
	AllCommands.Add(new AddToTeamCommandClass(10));

	AllCommands.Add(new CenterTeamCommandClass(1));
	AllCommands.Add(new CenterTeamCommandClass(2));
	AllCommands.Add(new CenterTeamCommandClass(3));
	AllCommands.Add(new CenterTeamCommandClass(4));
	AllCommands.Add(new CenterTeamCommandClass(5));
	AllCommands.Add(new CenterTeamCommandClass(6));
	AllCommands.Add(new CenterTeamCommandClass(7));
	AllCommands.Add(new CenterTeamCommandClass(8));
	AllCommands.Add(new CenterTeamCommandClass(9));
	AllCommands.Add(new CenterTeamCommandClass(10));

	AllCommands.Add(new WaypointCommandClass);

	AllCommands.Add(new ScreenCaptureCommandClass);

	AllCommands.Add(new PrevThemeCommandClass);
	AllCommands.Add(new NextThemeCommandClass);

	AllCommands.Add(new SelectSameTypeCommandClass);

	AllCommands.Add(new TypeSelectCommandClass);
	AllCommands.Add(new CombatantSelectCommandClass);
	AllCommands.Add(new HealthNavCommandClass);
	AllCommands.Add(new VeterancyNavCommandClass);
	AllCommands.Add(new TauntCommandClass(1));
	AllCommands.Add(new TauntCommandClass(2));
	AllCommands.Add(new TauntCommandClass(3));
	AllCommands.Add(new TauntCommandClass(4));
	AllCommands.Add(new TauntCommandClass(5));
	AllCommands.Add(new TauntCommandClass(6));
	AllCommands.Add(new TauntCommandClass(7));
	AllCommands.Add(new TauntCommandClass(8));
	AllCommands.Add(new PlaceBeaconCommandClass);
	AllCommands.Add(new BeaconDeleteCommandClass);

	AllCommands.Add(new VeterancyFilterCommandClass);
	AllCommands.Add(new VeterancyFilterAddLowerCommandClass);
	AllCommands.Add(new HealthFilterCommandClass);
	AllCommands.Add(new HealthFilterAddLowerCommandClass);
	AllCommands.Add(new SelectOneLessCommandClass);

	AllCommands.Add(new ManualPlaceCommandClass);

	AllCommands.Add(new RepeatLastBuildingCommandClass);
	AllCommands.Add(new RepeatLastInfantryCommandClass);
	AllCommands.Add(new RepeatLastUnitCommandClass);
	AllCommands.Add(new RepeatLastAircraftCommandClass);

	AllCommands.Add(new QuickSaveCommandClass);
	AllCommands.Add(new QuickLoadCommandClass);

	AllCommands.Add(new ReplayPauseCommandClass);
	AllCommands.Add(new ReplayFastCommandClass);
	AllCommands.Add(new ReplayBackOneCommandClass);
	AllCommands.Add(new ReplaySkipOneCommandClass);
	AllCommands.Add(new ReplaySkipFiveCommandClass);
	AllCommands.Add(new ReplayGoToCommandClass);

	AllCommands.Add(new PerfOverlayCommandClass);

	const CommandClass * chatallcmd = new ChatToAllCommandClass;
	AllCommands.Add(chatallcmd);

	const CommandClass * chatteamcmd = new ChatToAlliesCommandClass;
	AllCommands.Add(chatteamcmd);

	const CommandClass * delwpcmd = new DeleteWaypointCommandClass;
	AllCommands.Add(delwpcmd);

	AllCommands.Add(new PlanningModeCommandClass);

	CommandClass * debugmoneycmd = new DebugInfiniteMoneyCommandClass;
	AllCommands.Add(debugmoneycmd);
	CommandClass * debugunlockcmd = new DebugUnlockAllCommandClass;
	AllCommands.Add(debugunlockcmd);
	CommandClass * debuginstantcmd = new DebugInstantBuildCommandClass;
	AllCommands.Add(debuginstantcmd);
	CommandClass * debugrevealcmd = new DebugRevealMapCommandClass;
	AllCommands.Add(debugrevealcmd);
	CommandClass * debugfullpowercmd = new DebugFullPowerCommandClass;
	AllCommands.Add(debugfullpowercmd);
	CommandClass * debuginvulnerablecmd = new DebugInvulnerableCommandClass;
	AllCommands.Add(debuginvulnerablecmd);
	CommandClass * debugwincmd = new DebugWinMissionCommandClass;
	AllCommands.Add(debugwincmd);
	CommandClass * debuglosecmd = new DebugLoseMissionCommandClass;
	AllCommands.Add(debuglosecmd);
	CommandClass * debugchargecmd = new DebugChargeSuperweaponsCommandClass;
	AllCommands.Add(debugchargecmd);
	CommandClass * debughealcmd = new DebugHealSelectedCommandClass;
	AllCommands.Add(debughealcmd);
	CommandClass * debugpromotecmd = new DebugPromoteSelectedCommandClass;
	AllCommands.Add(debugpromotecmd);
	CommandClass * debugdestroycmd = new DebugDestroySelectedCommandClass;
	AllCommands.Add(debugdestroycmd);
	CommandClass * debugfastforwardcmd = new DebugFastForwardCommandClass;
	AllCommands.Add(debugfastforwardcmd);

	CommandClass * debugconsolecmd = new DebugConsoleCommandClass;
	AllCommands.Add(debugconsolecmd);

	AllCommands.Add(new MultiplayerDebugCommandClass);

	Init_Hotkeys();

	// The delete and escape keys are claimed afterwards, so that no keyboard file can take them away from the player.
	Hotkey_Assign(HotkeyBindings, "DeleteWaypoint", 0, KN_DELETE, HOTKEY_PRESS, true);
	Hotkey_Assign(HotkeyBindings, "Options", 0, KN_ESC, HOTKEY_PRESS, true);

	Claim_Free_Key(KN_RETURN, chatallcmd);
	Claim_Free_Key((KeyNumType)(KN_R | KN_CTRL_BIT | KN_SHIFT_BIT), reloadcmd);
	Claim_Free_Key(KN_BACKSPACE, chatteamcmd);
	Claim_Free_Key((KeyNumType)(KN_C | KN_CTRL_BIT), cheercmd);

	// The debug cheats do nothing unless the Debug mode setting is on, so their keys are harmless otherwise.
	Claim_Debug_Key(KN_I, debugmoneycmd);
	Claim_Debug_Key(KN_U, debugunlockcmd);
	Claim_Debug_Key(KN_B, debuginstantcmd);
	Claim_Debug_Key(KN_V, debugrevealcmd);
	Claim_Debug_Key(KN_O, debugfullpowercmd);
	Claim_Debug_Key(KN_G, debuginvulnerablecmd);
	Claim_Debug_Key(KN_W, debugwincmd);
	Claim_Debug_Key(KN_L, debuglosecmd);
	Claim_Debug_Key(KN_K, debugchargecmd);
	Claim_Debug_Key(KN_H, debughealcmd);
	Claim_Debug_Key(KN_E, debugpromotecmd);
	Claim_Debug_Key(KN_D, debugdestroycmd);
	Claim_Debug_Key(KN_F, debugfastforwardcmd);
	Claim_Debug_Key(KN_C, debugconsolecmd);

	Apply_Hotkeys();
}


// The timing of the Double, Hold and Held triggers, and the bindings they fire.
static HotkeyTimingClass HotkeyTiming;

// The keys the grid build modifier is bound to, one for each slot; KN_NONE when a slot has none.
static KeyNumType GridModifierKeys[HOTKEY_SLOT_COUNT] = { KN_NONE, KN_NONE };


/// <summary>
/// Returns the HotkeyTriggered index of the key with the trigger.
/// </summary>
int Hotkey_Trigger_Index(int key, HotkeyTrigger trigger)
{
	return(key * 4 + (int)trigger);
}


/// <summary>
/// Returns the command with the unique name, or NULL when no command has it.
/// </summary>
static CommandClass const * Command_Named(std::string const & name)
{
	for (int index = 0; index < AllCommands.Count(); index++) {
		if (name == AllCommands[index]->Get_Unique_Name()) {
			return(AllCommands[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// Returns whether any binding, of any trigger, uses the key.
/// </summary>
static bool Key_Has_Binding(int key)
{
	return(HotkeyCommands.Is_Present(key)
		|| HotkeyTriggered.Is_Present(Hotkey_Trigger_Index(key, HOTKEY_DOUBLE))
		|| HotkeyTriggered.Is_Present(Hotkey_Trigger_Index(key, HOTKEY_HOLD))
		|| HotkeyTriggered.Is_Present(Hotkey_Trigger_Index(key, HOTKEY_HELD)));
}


/// <summary>
/// Returns whether a replay in play refuses the command: the commands that order the selection, set an
/// order mode or save and load the game. Selection, view and interface commands work as usual.
/// </summary>
static bool Replay_Refuses_Command(CommandClass const * command)
{
	if (!Replay_Is_Playing()) {
		return(false);
	}

	static char const * const refused[] = {
		"ToggleRepair", "ToggleSell", "PlanningMode", "WaypointMode", "DeleteWaypoint", "AttackMove", "PlaceBeacon", "Delete",
		"RepeatLastBuilding", "RepeatLastInfantry", "RepeatLastUnit", "RepeatLastAircraft", "ManualPlace", "QuickSave", "QuickLoad",
		"ChatToAll", "ChatToAllies",
	};
	char const * name = command->Get_Unique_Name();
	for (char const * entry : refused) {
		if (strcmp(name, entry) == 0) {
			return(true);
		}
	}
	return(strcmp(command->Get_Category(), Fetch_String(TXT_CONTROL)) == 0);
}


/// <summary>
/// Runs the command of each fired binding, in the order given.
/// </summary>
static void Run_Hotkey_Fires(std::vector<HotkeyTimingClass::Fire> const & fires)
{
	for (HotkeyTimingClass::Fire const & fire : fires) {
		CommandClass const * command = (fire.Trigger == HOTKEY_PRESS) ? HotkeyCommands[fire.Key] : HotkeyTriggered[Hotkey_Trigger_Index(fire.Key, fire.Trigger)];
		if (command != NULL && !Replay_Refuses_Command(command)) {
			command->Execute();
		}
	}
}


/// <summary>
/// Gives the keyboard identifier of the held binding in the slot, or KN_NONE when the command has none there.
/// </summary>
static KeyNumType Held_Key_Of(char const * command, int slot)
{
	int const key = Hotkey_Held_Key(HotkeyBindings, command, slot);
	return((key != 0) ? (KeyNumType)key : KN_NONE);
}


/// <summary>
/// Gives the keyboard identifier of the command's binding in the slot with any trigger, or KN_NONE when it has none there.
/// </summary>
static KeyNumType Bound_Key_Of(char const * command, int slot)
{
	for (HotkeyEntry const & entry : HotkeyBindings) {
		if (entry.Command == command && entry.Slot == slot) {
			return((KeyNumType)entry.Key);
		}
	}
	return(KN_NONE);
}


/// <summary>
/// Sets both slots of a modifier pair from the keys bound in them. A key bound in one slot only serves both slots.
/// </summary>
static void Pair_Modifier_Keys(KeyNumType & slot_1, KeyNumType & slot_2, KeyNumType key_1, KeyNumType key_2)
{
	slot_1 = (key_1 != KN_NONE) ? key_1 : key_2;
	slot_2 = (key_2 != KN_NONE) ? key_2 : key_1;
}


/// <summary>
/// Turns the keyboard bindings into the tables the game reads: the press and trigger commands, the
/// trigger timing, and the modifier keys the mouse commands test. A binding whose command does not
/// exist is skipped.
/// </summary>
void Apply_Hotkeys(void)
{
	struct KeyTriggers
	{
		bool Press = false;
		bool Doubled = false;
		bool Hold = false;
		bool Held = false;
	};

	std::map<int, KeyTriggers> keys;
	HotkeyCommands.Clear();
	HotkeyTriggered.Clear();

	for (HotkeyEntry const & entry : HotkeyBindings) {
		CommandClass const * command = Command_Named(entry.Command);
		if (command == NULL) {
			continue;
		}

		// A modifier-only binding never arrives as a press, so the commands read it as held state instead.
		if (Hotkey_Is_Modifier_Only(entry.Key)) {
			continue;
		}

		KeyTriggers & triggers = keys[entry.Key];
		switch (entry.Trigger) {
			case HOTKEY_DOUBLE:
				HotkeyTriggered.Add_Index(Hotkey_Trigger_Index(entry.Key, HOTKEY_DOUBLE), command);
				triggers.Doubled = true;
				break;

			case HOTKEY_HOLD:
				HotkeyTriggered.Add_Index(Hotkey_Trigger_Index(entry.Key, HOTKEY_HOLD), command);
				triggers.Hold = true;
				break;

			case HOTKEY_HELD:
				HotkeyTriggered.Add_Index(Hotkey_Trigger_Index(entry.Key, HOTKEY_HELD), command);
				triggers.Held = true;
				break;

			default:
				HotkeyCommands.Add_Index(entry.Key, command);
				triggers.Press = true;
				break;
		}
	}

	HotkeyTiming.Clear();
	HotkeyTiming.Set_Timing(HotkeyDoublePressMs, HotkeyHoldMs, HOTKEY_HELD_REPEAT_MS);
	for (std::map<int, KeyTriggers>::const_iterator entry = keys.begin(); entry != keys.end(); ++entry) {
		// Selecting a group does no harm before its centring, so it does not wait, and the next order goes to the group.
		bool const at_once = entry->second.Press && entry->second.Doubled
			&& std::string_view(HotkeyCommands[entry->first]->Get_Unique_Name()).starts_with("TeamSelect_")
			&& std::string_view(HotkeyTriggered[Hotkey_Trigger_Index(entry->first, HOTKEY_DOUBLE)]->Get_Unique_Name()).starts_with("TeamCenter_");
		HotkeyTiming.Set_Triggers(entry->first, entry->second.Press, entry->second.Doubled, entry->second.Hold, entry->second.Held, at_once);
	}

	// The held modifiers are read from the options, which Keyboard->Down tests.
	KeyNumType const attack_1 = Held_Key_Of("ForceFire", 0);
	KeyNumType const attack_2 = Held_Key_Of("ForceFire", 1);
	Pair_Modifier_Keys(Options.KeyForceAttack1, Options.KeyForceAttack2, attack_1, attack_2);

	KeyNumType const move_1 = Held_Key_Of("ForceMove", 0);
	KeyNumType const move_2 = Held_Key_Of("ForceMove", 1);
	Pair_Modifier_Keys(Options.KeyForceMove1, Options.KeyForceMove2, move_1, move_2);

	KeyNumType const select_1 = Held_Key_Of("SelectModifier", 0);
	KeyNumType const select_2 = Held_Key_Of("SelectModifier", 1);
	Pair_Modifier_Keys(Options.KeySelect1, Options.KeySelect2, select_1, select_2);

	KeyNumType const queue_1 = Held_Key_Of("QueueMove", 0);
	KeyNumType const queue_2 = Held_Key_Of("QueueMove", 1);
	Pair_Modifier_Keys(Options.KeyQueueMove1, Options.KeyQueueMove2, queue_1, queue_2);

	// The attack-move key is read as held, whatever its trigger, so holding it keeps attack-move on for the clicks made meanwhile.
	KeyNumType const attack_move_1 = Bound_Key_Of("AttackMove", 0);
	KeyNumType const attack_move_2 = Bound_Key_Of("AttackMove", 1);
	Pair_Modifier_Keys(Options.KeyAttackMove1, Options.KeyAttackMove2, attack_move_1, attack_move_2);

	for (int slot = 0; slot < HOTKEY_SLOT_COUNT; slot++) {
		GridModifierKeys[slot] = Held_Key_Of("GridBuildModifier", slot);
		// Read as held whatever its trigger, for the clicks made meanwhile.
		TypeSelectKeys[slot] = Bound_Key_Of("TypeSelect", slot);
	}
}


/// <summary>
/// Returns whether the grid build modifier is held down through one of its keys.
/// </summary>
static bool Grid_Modifier_Held(void)
{
	for (KeyNumType key : GridModifierKeys) {
		if (key != KN_NONE && (HotkeyTiming.Is_Held(key) || (Hotkey_Is_Modifier_Only(key) && Keyboard->Down(key)))) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Shows the grid keys on the sidebar cameos for as long as the grid build modifier is held.
/// </summary>
static void Sync_Grid_Labels(void)
{
	Map.Set_Grid_Labels(Grid_Modifier_Held());
}


/// <summary>
/// Starts the sidebar cameo of a grid key while the grid build modifier is held. Such a key runs no other binding.
/// </summary>
/// <param name="key">The key the queue reports, with its modifier bits.</param>
/// <returns>bool; Did the key start a grid build?</returns>
bool Hotkey_Grid_Press(int key)
{
	if (!Grid_Modifier_Held()) {
		return(false);
	}
	int const index = Sidebar_Grid_Index(key);
	if (index < 0) {
		return(false);
	}
	Map.Grid_Build(index);
	return(true);
}


/// <summary>
/// Runs the press of a key that has a binding, through the trigger timing, and reports whether it has one.
/// A press that waits for its double-press window runs later, from Hotkey_Poll.
/// </summary>
/// <param name="key">The key the queue reports, with its modifier bits.</param>
/// <returns>bool; Does the key have a binding?</returns>
bool Hotkey_Route(int key)
{
	// Ctrl with Shift gives attack-moves, so the planning key also works while they are held, unless that combination has a binding.
	int const plain = key & ~(WWKEY_SHIFT_BIT|WWKEY_ALT_BIT|WWKEY_CTRL_BIT);
	if (!Key_Has_Binding(key)) {
		CommandClass const * const command = HotkeyCommands[plain];
		if (command == NULL || std::string_view(command->Get_Unique_Name()) != "PlanningMode") {
			return(false);
		}
		key = plain;
	}
	Run_Hotkey_Fires(HotkeyTiming.Press(key, timeGetTime()));
	Sync_Grid_Labels();
	return(true);
}


/// <summary>
/// Runs the bindings that a key release completes, such as a hold that ends as a tap.
/// </summary>
/// <param name="key">The key whose press was released, with or without its modifier bits.</param>
void Hotkey_Release(int key)
{
	Run_Hotkey_Fires(HotkeyTiming.Release(key));
	Sync_Grid_Labels();
}


/// <summary>
/// Locked input drops every binding. The quick save and load keys still run their commands, which then say that they cannot.
/// </summary>
/// <param name="key">The key pressed, with its modifier bits.</param>
void Hotkey_Run_Locked(int key)
{
	CommandClass const * const command = HotkeyCommands[(KeyNumType)key];
	if (command == NULL) {
		return;
	}

	std::string_view const name = command->Get_Unique_Name();
	if (name == "QuickSave" || name == "QuickLoad") {
		command->Execute();
	}
}


/// <summary>
/// Runs the bindings that fall due now: a press whose double-press window has ended, a hold that
/// reached its time, and a held key that repeats. The game calls it every frame it reads input.
/// While input is locked, nothing fires and the pending presses and held keys are dropped.
/// </summary>
void Hotkey_Poll(void)
{
	if (Scen != NULL && Scen->IsInputLocked) {
		Hotkey_Reset_Pending();
		return;
	}
	Run_Hotkey_Fires(HotkeyTiming.Poll(timeGetTime()));
}


/// <summary>
/// Drops the presses that wait and the keys that are down, for when the game stops reading input.
/// </summary>
void Hotkey_Reset_Pending(void)
{
	HotkeyTiming.Reset();
	Sync_Grid_Labels();
}


/// <summary>
/// Runs the binding of a mouse wheel step with the modifiers held, when one exists. The wheel's built-in
/// action runs only when no binding takes the step.
/// </summary>
/// <param name="delta">Positive for a step up, negative for a step down.</param>
/// <param name="modifiers">The window's modifier bits, WINDOW_MOD_SHIFT and the rest.</param>
/// <returns>bool; Did a binding take the step?</returns>
bool Hotkey_Wheel(int delta, int modifiers)
{
	int key = (delta > 0) ? VK_WHEEL_UP : VK_WHEEL_DOWN;
	key |= Key_Bits_From_Window(modifiers);
	if (!Key_Has_Binding(key)) {
		return(false);
	}
	Hotkey_Route(key);
	Hotkey_Release(key);
	return(true);
}


static std::vector<HotkeyFileSection> Keyboard_Sections(CCINIClass const & ini)
{
	std::vector<HotkeyFileSection> sections;
	for (char const * name : { "Defaults", "Hotkey", "Hotkey2", "HotkeyTrigger", "HotkeyTrigger2" }) {
		HotkeyFileSection section;
		section.Name = name;
		for (int index = 0; index < ini.Entry_Count(name); index++) {
			std::string const entry = ini.Get_Entry(name, index);
			section.Lines.push_back({ entry, ini.Get_String(name, entry.c_str(), "") });
		}
		sections.push_back(section);
	}
	return(sections);
}


/// <summary>
/// Reads the bindings from the keyboard file, KEYBOARDMD.INI by default. A file that cannot be loaded
/// gives the Classic bindings. A file from an older build is upgraded to the defaults of its scheme in
/// memory, and the file is rewritten only when the keyboard dialog saves it. Apply_Hotkeys builds the
/// tables from the result.
/// </summary>
/// <returns>bool; Was the keyboard file loaded?</returns>
/// <remarks>The command list must already be built before the bindings are applied.</remarks>
bool Init_Hotkeys(void)
{
	CCINIClass ini;
	CCFileClass file(DeploymentConfig.KeyboardFile.c_str());
	bool const loaded = ini.Load(file, false);

	if (!loaded) {
		DebugString("Unable to load %s\n", DeploymentConfig.KeyboardFile.c_str());
		HotkeyScheme = KEYBOARD_SCHEME_CLASSIC;
		HotkeyDoublePressMs = HOTKEY_DOUBLE_PRESS_MS;
		HotkeyHoldMs = HOTKEY_HOLD_MS;
		HotkeyBindings = Default_Hotkeys();
		return(false);
	}

	HotkeyFile const read = Hotkey_File_Read(Keyboard_Sections(ini));
	HotkeyScheme = read.Scheme;
	HotkeyDoublePressMs = read.DoublePressMs;
	HotkeyHoldMs = read.HoldMs;
	HotkeyBindings = read.Entries;
	Upgrade_Hotkeys(HotkeyBindings, read.Version, HotkeyScheme);
	return(true);
}


static void Put_Hotkeys(CCINIClass & ini, HotkeyFile const & keys)
{
	for (HotkeyFileSection const & section : Hotkey_File_Sections(keys.Entries, keys.Scheme, keys.DoublePressMs, keys.HoldMs)) {
		for (HotkeyFileLine const & line : section.Lines) {
			ini.Put_String(section.Name.c_str(), line.Name.c_str(), line.Value.c_str());
		}
	}
}


/// <summary>
/// Writes the bindings, the scheme and the timings to the keyboard file with the current defaults
/// version, so a command the file omits stays unbound when the file is read again. A save that fails keeps the old file.
/// </summary>
/// <returns>bool; Was the file written?</returns>
bool Save_Hotkeys(void)
{
	CCINIClass ini;
	Put_Hotkeys(ini, { .Scheme = HotkeyScheme, .DoublePressMs = HotkeyDoublePressMs, .HoldMs = HotkeyHoldMs, .Entries = HotkeyBindings });

	return(ini.Save_Replacing(DeploymentConfig.KeyboardFile.c_str(), false));
}


/// <summary>
/// Writes key bindings to a file for the player to keep or pass on. A file already at the path is replaced only once the
/// new one is written whole.
/// </summary>
/// <returns>bool; Was the file written?</returns>
bool Export_Hotkeys(char const * path, HotkeyFile const & keys)
{
	CCINIClass ini;
	Put_Hotkeys(ini, keys);
	return(ini.Save_Replacing(path, false));
}


/// <summary>
/// Reads key bindings from a file, which may come from another player, a build before this one or Yuri's Revenge. The
/// game's own bindings stay as they are.
/// </summary>
/// <param name="path">The file.</param>
/// <param name="keys">Receives the bindings, brought up to the current defaults; unchanged when the file is refused.</param>
/// <returns>Why the file is refused, as a sentence for the player, or an empty string.</returns>
std::string Import_Hotkeys(char const * path, HotkeyFile & keys)
{
	static int const LARGEST = 256 * 1024;
	RawFileClass file(path);
	if (!file.Is_Available()) {
		return("The file is missing.");
	}
	CCINIClass ini;
	if (file.Size() > LARGEST || !ini.Load(file, false)) {
		return("It is not a key bindings file.");
	}

	std::vector<std::string> commands;
	for (int index = 0; index < AllCommands.Count(); index++) {
		commands.push_back(AllCommands[index]->Get_Unique_Name());
	}
	std::vector<HotkeyFileSection> const sections = Keyboard_Sections(ini);
	std::string const problem = Hotkey_File_Problem(sections, commands);
	if (problem.empty()) {
		keys = Hotkey_File_Read(sections);
		Upgrade_Hotkeys(keys.Entries, keys.Version, keys.Scheme);
	}
	return(problem);
}


/// <summary>
/// Executes the command that goes by the specified unique name.
/// Use this routine where a command must be triggered by name rather than by the key it
/// happens to be bound to. A name that matches no command is quietly ignored.
/// </summary>
/// <param name="name">The unique name of the command to execute.</param>
void Execute_Command(char const * name)
{
	for (int command = 0; command < AllCommands.Count(); command++) {
		if (strcmp(AllCommands[command]->Get_Unique_Name(), name) == 0) {
			AllCommands[command]->Execute();
			break;
		}
	}
}


/// <summary>
/// Allocates the game's drawing surfaces.
/// This routine releases whatever surfaces are already in hand and builds a fresh set to
/// the dimensions given. A rectangle that is not valid means that surface is not wanted.
/// The composite and tile surfaces must share the same kind of memory as each other, so
/// both are pushed into system memory if the video card cannot hold the pair.
/// </summary>
/// <param name="hidden_rect">The dimensions for the hidden and alternate surfaces.</param>
/// <param name="composite_rect">The dimensions for the composite surface.</param>
/// <param name="tile_rect">The dimensions for the tile surface.</param>
/// <param name="sidebar_rect">The dimensions for the sidebar surface.</param>
/// <param name="hidden_first">Should the hidden surface get first claim on video memory?</param>
/// <returns>bool; Were the surfaces allocated?</returns>
bool Allocate_Surfaces(const Rect & hidden_rect, const Rect & composite_rect, const Rect & tile_rect, const Rect & sidebar_rect, bool hidden_first)
{
	bool success = true;

	DebugString("Allocating new surfaces\n");

	if (AlternateSurface != NULL) {
		DebugString("Deleting AlternateSurface\n");
		delete AlternateSurface;
		AlternateSurface = NULL;
	}

	if (HiddenSurface != NULL) {
		DebugString("Deleting HiddenSurface\n");
		delete HiddenSurface;
		HiddenSurface = NULL;
	}

	if (CompositeSurface != NULL) {
		DebugString("Deleting CompositeSurface\n");
		delete CompositeSurface;
		CompositeSurface = NULL;
	}

	if (TileSurface != NULL) {
		DebugString("Deleting TileSurface\n");
		delete TileSurface;
		TileSurface = NULL;
	}

	if (SidebarSurface != NULL) {
		DebugString("Deleting SidebarSurface\n");
		delete SidebarSurface;
		SidebarSurface = NULL;
	}

	if (hidden_first && hidden_rect.Is_Valid()) {
		HiddenSurface = new DSurface(hidden_rect.Width, hidden_rect.Height);
		assert(HiddenSurface != NULL);
		HiddenSurface->Fill(0);

		DebugString("HiddenSurface (%dx%d)\n", hidden_rect.Width, hidden_rect.Height);
	}

	if (composite_rect.Is_Valid()) {
		CompositeSurface = new DSurface(composite_rect.Width, composite_rect.Height, true);
		CompositeSurface->Fill(0);

		DebugString("CompositeSurface (%dx%d)\n", composite_rect.Width, composite_rect.Height);
	}

	if (tile_rect.Is_Valid()) {
		TileSurface = new DSurface(tile_rect.Width, tile_rect.Height, true, true);
		TileSurface->Fill(0);

		DebugString("TileSurface (%dx%d)\n", tile_rect.Width, tile_rect.Height);
	}

	if (sidebar_rect.Is_Valid()) {
		SidebarSurface = new DSurface(sidebar_rect.Width, sidebar_rect.Height);
		SidebarSurface->Fill(0);

		DebugString("SidebarSurface (%dx%d)\n", sidebar_rect.Width, sidebar_rect.Height);
	}

	if (!hidden_first && hidden_rect.Is_Valid()) {
		HiddenSurface = new DSurface(hidden_rect.Width, hidden_rect.Height);
		HiddenSurface->Fill(0);

		DebugString("HiddenSurface (%dx%d)\n", hidden_rect.Width, hidden_rect.Height);
	}

	if (hidden_rect.Is_Valid()) {
		AlternateSurface = new DSurface(hidden_rect.Width, hidden_rect.Height);
		assert(AlternateSurface != NULL);
		AlternateSurface->Fill(0);

		DebugString("AlternateSurface (%dx%d)\n", hidden_rect.Width, hidden_rect.Height);
	}


	return(success);
}


/// <summary>
/// Allocates the drawing surfaces for the tactical view the interface currently has.
/// The hidden surface covers the visible area, while the composite and tile surfaces are as wide as the tactical
/// view and the sidebar surface as wide as the sidebar. The caller sets the map's view dimensions afterwards.
/// </summary>
/// <returns>Rect; The tactical view rectangle the surfaces were sized for.</returns>
Rect Allocate_Tactical_Surfaces(void)
{
	Rect view = Tactical_View_Rect();

	Allocate_Surfaces(VisibleRect, Rect(0, 0, view.Width, VisibleRect.Height), Rect(0, 0, view.Width, VisibleRect.Height), Rect(0, 0, Sidebar_Surface_Width(), VisibleRect.Height));

	return(view);
}


/// <summary>
/// Initializes the game's threading support.
/// There are no worker threads to start -- the game runs entirely off the main thread.
/// </summary>
static void Init_Threads(void)
{
	//nothing
}


/// <summary>
/// Deletes every game object and object type in existence.
/// This routine is used when tearing a scenario down so that the next one may start from a
/// clean slate. Everything from bullets through houses to the tactical map itself is
/// released, and the cell array goes with them.
/// </summary>
/// <remarks>The game logic must not be running -- there is nothing left for it to run
/// upon.</remarks>
void Delete_All_Objects(void)
{
	ObjectTeardown const teardown;
	ScenarioInit++;

	ObjectsToDelete.Clear();

	while (TargetTracker.Count()) {
		AbstractClass * ptr = TargetTracker.Fetch_By_Position(0);
		delete ptr;
	}
	Process_Deferred_Deletion();
	while (Bullets.Count()) {
		delete Bullets[0];
	}
	Process_Deferred_Deletion();
	while (Objects.Count()) {
		delete Objects[0];
	}
	Process_Deferred_Deletion();
	while (Tags.Count()) {
		delete Tags[0];
	}
	Process_Deferred_Deletion();
	while (Triggers.Count()) {
		delete Triggers[0];
	}
	Process_Deferred_Deletion();
	while (Tubes.Count()) {
		delete Tubes[0];
	}
	Process_Deferred_Deletion();
	while (BuildingLights.Count()) {
		delete BuildingLights[0];
	}
	Process_Deferred_Deletion();
	while (Overlays.Count()) {
		delete Overlays[0];
	}
	Process_Deferred_Deletion();
	while (ParticleSystems.Count()) {
		delete ParticleSystems[0];
	}
	Process_Deferred_Deletion();
	while (Waves.Count()) {
		delete Waves[0];
	}
	Process_Deferred_Deletion();
	while (Factories.Count()) {
		delete Factories[0];
	}
	Process_Deferred_Deletion();
	while (Sides.Count()) {
		delete Sides[0];
	}
	Process_Deferred_Deletion();
	while (Teams.Count()) {
		delete Teams[0];
	}
	Process_Deferred_Deletion();
	while (Houses.Count()) {
		delete Houses[0];
	}
	Process_Deferred_Deletion();
	while (Anims.Count()) {
		delete Anims[0];
	}
	Process_Deferred_Deletion();
	while (Scripts.Count()) {
		delete Scripts[0];
	}
	Process_Deferred_Deletion();
	while (LightSources.Count()) {
		delete LightSources[0];
	}
	Process_Deferred_Deletion();
	while (EMPulseClass::EMPulses.Count()) {
		delete EMPulseClass::EMPulses[0];
	}
	Process_Deferred_Deletion();
	while (SpotLights.Count()) {
		delete SpotLights[0];
	}
	Process_Deferred_Deletion();
	while (FoggedObjectClass::FoggyObjects.Count()) {
		delete FoggedObjectClass::FoggyObjects[0];
	}
	Process_Deferred_Deletion();
	while (AlphaShapes.Count()) {
		delete AlphaShapes[0];
	}
	Process_Deferred_Deletion();

	while (Terrains.Count()) {
		delete Terrains[0];
	}
	Process_Deferred_Deletion();

	IonBlastClass::Delete_All();
	LaserDrawClass::All_Clear();
	EBoltClass::All_Clear();
	LineTrailClass::All_Clear();
	RadBeamClass::All_Clear();

	{
		TypeTeardown const teardown;
		while (AbstractTypes.Count()) {
			delete AbstractTypes[0];
		}
	}
	Process_Deferred_Deletion();

	delete TacticalMap;
	TacticalMap = NULL;
	Map.Free_Cells();
	Process_Deferred_Deletion();

	VeinholeMonsterClass::Reset();
	VeinholeMonsterClass::Clear_Global_Data();

	ScenarioInit--;

	/*
	 * Check if all deletions succeeded before leaving.
	 */
	assert(AbstractTypes.Count() == 0);
	assert(SpotLights.Count() == 0);
	assert(EMPulseClass::EMPulses.Count() == 0);
	assert(FoggedObjectClass::FoggyObjects.Count() == 0);
	assert(LightSources.Count() == 0);
	assert(Scripts.Count() == 0);
	assert(TargetTracker.Count() == 0);
	assert(Bullets.Count() == 0);
	assert(Objects.Count() == 0);
	assert(Tags.Count() == 0);
	assert(Triggers.Count() == 0);
	assert(Tubes.Count() == 0);
	assert(BuildingLights.Count() == 0);
	assert(Overlays.Count() == 0);
	assert(Particles.Count() == 0);
	assert(ParticleSystems.Count() == 0);
	assert(Waves.Count() == 0);
	assert(Factories.Count() == 0);
	assert(Sides.Count() == 0);
	assert(Teams.Count() == 0);
	assert(Houses.Count() == 0);
	assert(Anims.Count() == 0);
}


/// <summary>
/// Lets go of every game object a failed load left behind, without destroying any of them.
/// A load that fails partway has built objects whose pointers nothing resolved, and their
/// destructors read those pointers, so the next Clear_Scenario would fault on the first object
/// whose type is missing. Each object is leaked instead: every heap, layer and tracker is
/// emptied here, and Clear_Scenario then finds nothing of the failed load to tear down. The
/// types stay, with the trackers that tell one type that another it names is deleted, and
/// Clear_Scenario or Delete_All_Objects deletes them as it does for any game.
/// </summary>
void Forget_Failed_Load_Objects(void)
{
	ObjectsToDelete.Clear();
	TargetTracker.Clear();

	for (LayerType layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		DisplayClass::Layer[layer].Init();
	}
	Logic.Init();

	Technos.Clear();
	Feet.Clear();
	CurrentObject.Clear();
	Bullets.Clear();
	BulletClass::Forget_Scalable();
	VoxelAnims.Clear();
	WaypointPaths.Clear();
	GasSystem = NULL;
	AnimClass::Forget_Loaded_Drawers();
	Objects.Clear();
	Infantry.Clear();
	Units.Clear();
	Buildings.Clear();
	Aircraft.Clear();
	Smudges.Clear();
	Particles.Clear();
	Terrains.Clear();
	Overlays.Clear();
	Anims.Clear();
	Tags.Clear();
	Triggers.Clear();
	Tubes.Clear();
	BuildingLights.Clear();
	ParticleSystems.Clear();
	Waves.Clear();
	Factories.Clear();
	Sides.Clear();
	Teams.Clear();
	Houses.Clear();
	// Each house deletes its own super weapons, so the global list would keep the failed load's unresolved ones.
	SuperWeapons.Clear();
	Scripts.Clear();
	LightSources.Clear();
	SpotLights.Clear();
	AlphaShapes.Clear();
	EMPulseClass::EMPulses.Clear();
	FoggedObjectClass::FoggyObjects.Clear();

	// The holders and pointees the lists name were among the objects let go.
	Forget_Object_Holders();
	// The tag, trigger, animation and tile type trackers and the event and action tracker hold only what stays. Without them
	// a trigger type would be deleted a second time by a tag type that was not told of the first.
	for (int index = AbstractTypePtrTracker.Count() - 1; index >= 0; index--) {
		if (AbstractTypePtrTracker[index]->As_AbstractTypeClass() == NULL) {
			AbstractTypePtrTracker.Delete_Index(index);
		}
	}
	TagPtrTracker.Clear();
	TriggerPtrTracker.Clear();
	AnimPtrTracker.Clear();
	FactoryPtrTracker.Clear();
	WaypointPathPtrTracker.Clear();
	TeamPtrTracker.Clear();
	HousePtrTracker.Clear();
	NeuronPtrTracker.Clear();
	Referrers_Cleared();
}


/***********************************************************************************************
 * DisplayClass::Init_Theater -- Performs theater-specific initialization (mixfiles, etc)      *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      theater         new theater                                                            *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/17/1995 BRR : Created.                                                                 *
 *   05/07/1996 JLB : Added translucent tables.                                                *
 *=============================================================================================*/
void Init_Theater(TheaterType theater)
{
	TheaterClass const & data = TheaterClass::As_Reference(theater);

	char			fullname[_MAX_PATH];
	char			shortname[_MAX_PATH];
	char			isofullname[_MAX_PATH];

	/*
	**	Unload old mixfiles, and cache the new ones
	*/
	snprintf(fullname, sizeof(fullname), "%s.MIX", data.Root.c_str());
	snprintf(isofullname, sizeof(isofullname), "%s.MIX", data.IsoRoot.c_str());
	snprintf(shortname, sizeof(shortname), "%s.MIX", data.Suffix.c_str());

	DebugString("Init theater %s\n", data.Name());
	StartupSpanClass span("theater %s", data.Name());

	/*
	**	Save the new theater value
	*/
	Scen->Theater = theater;
	Session.Update_Progress(8);

	if (Scen->Theater != LastTheater) {
		// Yuri's Revenge's copy of each theater archive is mounted first, so it is searched first.
		delete TheaterExpansionData;
		TheaterExpansionData = NULL;
		char expansion[_MAX_PATH];
		snprintf(expansion, sizeof(expansion), "%sMD.MIX", data.Root.c_str());
		if (CCFileClass(expansion).Is_Available()) {
			TheaterExpansionData = new MFCD(expansion, &FastKey);
			TheaterExpansionData->Cache();
		}

		if (TheaterData != NULL) {
			delete TheaterData;
		}
		TheaterData = new MFCD(fullname, &FastKey);

		if (TheaterDat != NULL) {
			delete TheaterDat;
		}
		TheaterDat = new MFCD(shortname, &FastKey);
		TheaterDat->Cache();

		TheaterData->Cache();
		Session.Update_Progress(6);

		delete IsometricExpansionData;
		snprintf(expansion, sizeof(expansion), "ISO%sMD.MIX", data.Suffix.c_str());
		// Building art is read with Retrieve, which returns nothing from an uncached archive unless resident.
		IsometricExpansionData = new MFCD(expansion, &FastKey);
		IsometricExpansionData->Set_Resident_Members(true);

		if (IsometricTheaterData != NULL) {
			delete IsometricTheaterData;
		}
		IsometricTheaterData = new MFCD(isofullname, &FastKey);
		IsometricTheaterData->Set_Resident_Members(true);

		Session.Update_Progress(12);

		/*
		**	Load the custom palette associated with this theater.
		**	The fading palettes will have to be generated as well.
		*/
		snprintf(fullname, sizeof(fullname), "%s.PAL", data.Root.c_str());

		unsigned char * ptr = (unsigned char *)MFCD::Retrieve(fullname);

		assert(ptr != NULL);
		if (ptr != NULL) {
			for (int color = 0; color < PaletteClass::COLOR_COUNT; color++) {
				unsigned char r = (unsigned char)((*ptr++)<<2);
				unsigned char g = (unsigned char)((*ptr++)<<2);
				unsigned char b = (unsigned char)((*ptr++)<<2);
				GamePalette[color] = RGBClass(r, g, b);
			}
		} else {
			for (int color = 0; color < PaletteClass::COLOR_COUNT; color++) {
				GamePalette[color] = RGBClass(color, 255 - color, ((color << 2) & 0xff));
			}
		}

		OriginalPalette = GamePalette;

		PaletteClass * unitpal = NULL;

		if (!data.Suffix.empty()) {
			char palname[_MAX_PATH];
			snprintf(palname, sizeof(palname), "UNIT%s.PAL", data.Suffix.c_str());
			unitpal = (PaletteClass *)MFCD::Retrieve(palname);
		}

		Call_Back();

		if (unitpal != NULL) {
			SchemePalette = *unitpal;
		}

		SchemePalette = Widen_Six_Bit_Palette(&SchemePalette[0]);

		int last_percent = 12;
		int prog_step = ColorSchemes.Count() / (25 - 12);
		for (int s = 0; s < ColorSchemes.Count(); s++) {
			ColorSchemes[s]->Build_Light_Converters(SchemePalette, GamePalette);
			int percent = (std::min(12 + (s / prog_step),25));
			if (percent != last_percent) {
				Session.Update_Progress(percent);
				last_percent = percent;
			}
			Call_Back();
		}

		Session.Update_Progress(25);

		Map.Reload_Sidebar();

		Session.Update_Progress(28);
	}
}


static void Release_Side_Mixfiles(void)
{
	if (SideCMDMix != NULL) {
		DebugString("     Releasing %s\n", SideCMDMix->Filename);
		delete SideCMDMix;
		SideCMDMix = NULL;
	}

	if (SideCMix != NULL) {
		DebugString("     Releasing %s\n", SideCMix->Filename);
		delete SideCMix;
		SideCMix = NULL;
	}

	if (SideNCMix != NULL) {
		DebugString("     Releasing %s\n", SideNCMix->Filename);
		delete SideNCMix;
		SideNCMix = NULL;
	}

	if (SideCDMix != NULL) {
		DebugString("     Releasing %s\n", SideCDMix->Filename);
		delete SideCDMix;
		SideCDMix = NULL;
	}

	while (ExpandSideMix.Count() > 0) {
		delete ExpandSideMix[0];
		ExpandSideMix.Delete_Index(0);
	}
}


/// <summary>
/// Mounts the cached and uncached side archives numbered id, with the expansions' copies.
/// </summary>
/// <param name="id">The side's number in the archive names; 0 names the archives used outside a match.</param>
/// <param name="required">Whether a missing SIDEC archive stops the mounting.</param>
/// <returns>bool; False when a required SIDEC archive is missing, leaving the later archives unmounted.</returns>
static bool Mount_Side_Mixfiles(int id, bool required)
{
	char name[64];

	if (Addon_Enabled(ADDON_ANY) == true) {
		for (int index = 99; index >= 0; index--) {
			sprintf(name, "E%02dSC%02d.MIX", index, id);

			if (CCFileClass(name).Is_Available()) {

				DebugString("     Initializing %s\n", name);
				MFCD * mix = new MFCD(name, &FastKey);
				ExpandSideMix.Add(mix);
				mix->Cache();
			}
		}
	}

	// Yuri's Revenge's copy of the side's cached archive, searched first where it exists.
	sprintf(name, "SIDEC%02dMD.MIX", id);
	if (CCFileClass(name).Is_Available()) {
		DebugString("     Initializing %s\n", name);
		SideCMDMix = new MFCD(name, &FastKey);
		SideCMDMix->Cache();
	}

	sprintf(name, "SIDEC%02d.MIX", id);
	DebugString("     Initializing %s\n", name);

	if (CCFileClass(name).Is_Available()) {
		SideCMix = new MFCD(name, &FastKey);
	}

	if (SideCMix != NULL) {
		SideCMix->Cache();
	} else if (required) {
		DebugString("     FAILED!\n");
		return(false);
	} else {
		DebugString("     Not found\n");
	}

	if (Addon_Enabled(ADDON_ANY) == true) {
		for (int index = 99; index >= 0; index--) {
			sprintf(name, "E%02dSNC%02d.MIX", index, id);

			if (CCFileClass(name).Is_Available()) {

				DebugString("     Initializing %s\n", name);
				MFCD *mix = new MFCD(name, &FastKey);
				ExpandSideMix.Add(mix);
			}
		}
	}

	sprintf(name, "SIDENC%02d.MIX", id);
	DebugString("     Initializing %s\n", name);

	if (CCFileClass(name).Is_Available()) {
		SideNCMix = new MFCD(name, &FastKey);
	}

	return(true);
}


static SideType PreparedSide = SIDE_NONE;
static bool IsPreparedSideYuriNamed = false;


/// <summary>
/// Mounts the archives used outside a match, SIDEC00.MIX and SIDENC00.MIX with the expansions'
/// copies, in place of any side's. Every one of them is optional. The interface drops the side's
/// style sheet and reads its files again.
/// </summary>
void Prep_For_No_Side(void)
{
	DebugString("Preparing Mixfiles for no side.\n");

	// The sidebar and the cameos point into the side's cached archive until it is prepared again.
	Map.Clear_For_House();
	for (int index = 0; index < TechnoTypes.Count(); index++) {
		TechnoTypes[index]->CameoData = NULL;
	}
	for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
		SuperWeaponTypes[index]->CameoData = NULL;
	}

	Release_Side_Mixfiles();
	PreparedSide = SIDE_NONE;
	Mount_Side_Mixfiles(0, false);

	UIControls.Read_INI_File(DeploymentConfig.UIFile.c_str(), true);
	UI_On_Archives_Change(SIDE_NONE);
}


/// <summary>
/// Fetches the side whose archives Prep_For_Side mounted last, or SIDE_NONE for the archives used outside a match.
/// </summary>
SideType Prepared_Side(void)
{
	return(PreparedSide);
}


/// <returns>bool; Does the side Prep_For_Side mounted last draw its radar logo from the Yuri files (SideClass::Uses_Yuri_File_Names)?</returns>
bool Prepared_Side_Uses_Yuri_Names(void)
{
	return(PreparedSide != SIDE_NONE && IsPreparedSideYuriNamed);
}


/// <summary>
/// Finds the number that names a side's sidebar archives, and whether its radar logo comes from the Yuri files.
/// </summary>
static int Side_Archive_Keys(SideType side, bool & yuri_names)
{
	if (side >= 0 && side < Sides.Count()) {
		// The rules are read for the scenario after this, so the archive keys are read ahead of it. The side is the
		// local player's, so nothing here may draw an object ID.
		if (RuleINI != NULL) {
			Sides[side]->Read_Presentation_INI(*RuleINI);
		}
		yuri_names = Sides[side]->Uses_Yuri_File_Names();
		return(Sides[side]->Sidebar_Archive_Number());
	}

	// A load prepares the side before the sides of the save are in, so the keys come from the rules.
	yuri_names = side == SIDE_THIRD;
	int id = (side == SIDE_THIRD ? (int)SIDE_NOD : (int)side) + 1;
	if (RuleINI != NULL && side >= 0 && side < RuleINI->Entry_Count("Sides")) {
		char const * const name = RuleINI->Get_Entry("Sides", side);
		int const named = RuleINI->Get_Int(name, "Sidebar.MixFileIndex", 0);
		if (named > 0) {
			id = named;
		}
		yuri_names = RuleINI->Get_Bool(name, "Sidebar.YuriFileNames", yuri_names);
	}
	return(id);
}


/// <summary>
/// Prepares the art and data mixfiles for the specified side.
/// This routine is called whenever the side being played changes. It releases the previous
/// side's archives, mounts the cached, uncached and CD archives belonging to the new one,
/// and then lets the map rebuild whatever it keeps on a per house basis.
/// </summary>
/// <param name="side">The side whose archives should be made available.</param>
/// <returns>bool; Was the side's SIDEC archive found?</returns>
bool Prep_For_Side(SideType side)
{
	char name[64];

	DebugString("Preparing Mixfiles for Side %02d.\n", side);

	Release_Side_Mixfiles();
	PreparedSide = side;

	// The third side, Yuri, uses the second side's archives, as in Yuri's Revenge, unless the side's
	// section numbers its own archives.
	int const id = Side_Archive_Keys(side, IsPreparedSideYuriNamed);

	if (!Mount_Side_Mixfiles(id, true)) {
		return(false);
	}

	if (Session.Type == GAME_NORMAL) {

		if (Addon_Enabled(ADDON_ANY) == true) {
			sprintf(name, "E%02dSCD%02d.MIX", Get_Required_Addon(), id);

			DebugString("     Initializing %s\n", name);
			if (CCFileClass(name).Is_Available()) {
				SideCDMix = new MFCD(name, &FastKey);
			}
		}

		// An installation may keep the expansion's copies in the base archive instead.
		if (SideCDMix == NULL) {
			sprintf(name, "SIDECD%02d.MIX", id);

			DebugString("     Initializing %s\n", name);
			if (CCFileClass(name).Is_Available()) {
				SideCDMix = new MFCD(name, &FastKey);
			}
		}

		if (SideCDMix == NULL) {
			DebugString("     Not found\n");
		}
	}

	UIControls.Read_INI_File(DeploymentConfig.UIFile.c_str(), true);
	UI_On_Archives_Change(side);

	Map.Init_For_House();

	return(true);
}


/// <summary>
/// Prepares the speech mixfiles for the specified side.
/// This routine releases whatever voices are currently mounted and brings in the archive
/// belonging to the new side, along with any expansion voices that apply to it.
/// </summary>
/// <param name="side">The side whose speech should be made available.</param>
/// <returns>bool; Was the speech archive for the side found and mounted?</returns>
bool Prep_Speech_For_Side(SideType side)
{
	int id;
	char name[64];

	if (side == SIDE_NONE) {
		return(false);
	}

	// A line still streaming from the old archive must be closed before it goes.
	Stop_Speaking();
	Set_Eva_Side(side);

	if (SpeechMix != NULL) {
		DebugString("     Releasing %s\n", SpeechMix->Filename);
		delete SpeechMix;
		SpeechMix = NULL;
	}

	while (ExpandSpeechMix.Count() > 0) {
		delete ExpandSpeechMix[0];
		ExpandSpeechMix.Delete_Index(0);
	}

	id = (int)side + 1;

	for (AddonType addon = ADDON_COUNT; addon > 0; --addon) {
		if (Addon_Enabled(addon) == true) {
			sprintf(name, "E%02dVOX%02d.MIX", addon, id);

			if (CCFileClass(name).Is_Available()) {
				MFCD *mix = new MFCD(name, &FastKey);
				ExpandSpeechMix.Add(mix);
				DebugStringNoPrefix(" %s", name);
			}
		}
	}

	sprintf(name, "SPEECH%02d.MIX", id);
	DebugString("     Initializing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		SpeechMix = new MFCD(name, &FastKey);
	}

	// Yuri's Revenge keeps its announcer's lines in the sample bag and has no speech archive,
	// so a missing one is not an error.
	if (SpeechMix == NULL) {
		DebugString("     Not found\n");
	}

	return(true);
}


/// <summary>
/// Prepares a side's art and interface archives, or the first side's when that side has none.
/// </summary>
/// <returns>Returns with the side prepared, or SIDE_NONE when neither could be.</returns>
SideType Prep_For_Side_Or_First(SideType side)
{
	if (Prep_For_Side(side)) {
		return(side);
	}
	if (side != SIDE_FIRST && Prep_For_Side(SIDE_FIRST)) {
		return(SIDE_FIRST);
	}
	return(SIDE_NONE);
}


/// <summary>
/// Prepares a side's speech archives, or the first side's when that side has none.
/// </summary>
/// <returns>Returns with the side prepared, or SIDE_NONE when neither could be.</returns>
SideType Prep_Speech_For_Side_Or_First(SideType side)
{
	if (Prep_Speech_For_Side(side)) {
		return(side);
	}
	if (side != SIDE_FIRST && Prep_Speech_For_Side(SIDE_FIRST)) {
		return(SIDE_FIRST);
	}
	return(SIDE_NONE);
}


/// <summary>
/// Fetches the theme to play behind the main menu.
/// </summary>
/// <returns>Returns with the theme to play, favoring the expansion's own music while the
/// expansion is running.</returns>
ThemeType Fetch_Main_Menu_Theme(void)
{
	UIModTheme const * modtheme = UI_Mod_Theme();
	if (modtheme != nullptr && !modtheme->MenuMusic.empty()) {
		ThemeType const theme = Theme.From_Name(modtheme->MenuMusic.c_str());
		if (theme != THEME_NONE) {
			return(theme);
		}
		DebugString("[MenuTheme] The theme %s is not in the theme files, so the game's menu theme plays.\n", modtheme->MenuMusic.c_str());
	}
	if (Addon_Enabled(ADDON_FIRESTORM)) {
		ThemeType theme = Theme.From_Name("FSMENU");
		if (theme != THEME_NONE) {
			return(theme);
		}
	}
	return(Theme.From_Name("INTRO"));
}


/// <summary>
/// Fetches the theme to play over the map selection screen.
/// </summary>
/// <returns>Returns with the theme to play, favoring the expansion's own music whenever the
/// expansion is installed.</returns>
ThemeType Fetch_Map_Select_Theme(void)
{
	if (Addon_Installed(ADDON_FIRESTORM)) {
		ThemeType theme = Theme.From_Name("MAPS");
		if (theme != THEME_NONE) {
			return(theme);
		}
	}
	return(Theme.From_Name("INTRO"));
}


/// <summary>
/// Fetches the most interesting object out of the current selection.
/// This routine is used wherever a single object must stand in for the whole selection.
/// An armed and mobile combatant outranks a defensive building, and anything that cannot
/// move under its own power ranks lowest of all.
/// </summary>
/// <returns>Returns with a pointer to the best object selected. Otherwise, NULL is
/// returned.</returns>
ObjectClass * Best_Selected_Object(void)
{
	ObjectClass *best_obj = NULL;
	int best_value = -1;

	if (CurrentObject.Count() > 0) {
		for (int index = 0; index < CurrentObject.Count(); index++) {
			ObjectClass * obj = CurrentObject[index];

			int value = 0;

			if (obj->Is_Techno()) {
				value = 2;
				TechnoClass * tech = (TechnoClass *)obj;
				if (tech->Is_Immobilized()) {
					value = 1;
				} else if (tech->Is_Weapon_Equipped()) {
					value = 3;
					if (tech->RTTI != RTTI_BUILDING) {
						value = 4;
						if (tech->Combat_Damage() > 0) {
							value = 5;
						}
					}
				}
			}

			if (value > best_value) {
				best_value = value;
				best_obj = obj;
			}
		}
	}
	return(best_obj);
}


/// <summary>
/// Handles one pass through the new front end menu.
/// This routine lets NewMenuClass gather the player's choice, sets up the session for
/// whichever flavor of multiplay was picked, and hands control back to the old menu if
/// the player asked for it.
/// </summary>
/// <returns>Returns with the SEL_ selection that the game loop should act upon.</returns>
int New_Main_Menu(void)
{
	NewMenuClass * newmenu = Get_New_Menu();

	Session.Type = GAME_NORMAL;
	Session.IsWDT = false;

	int selection = newmenu->Process_Game_Select();

	if (selection == NSEL_OLD_MENU) {
		return(Main_Menu(TIMER_MINUTE));
	}

	switch (selection) {
		case NSEL_START_NEW_GAME:
			return(SEL_CAMPAIGN_GAME);

		case NSEL_LOAD_MISSION:
			return(SEL_LOAD_GAME);

		case NSEL_LAN:
			Session.Type = GAME_IPX;
			break;

		case NSEL_SKIRMISH:
			Session.Type = GAME_SKIRMISH;
			break;

		case NSEL_OPTIONS:
			return(SEL_OPTIONS);

		case NSEL_INTRO:
			return(SEL_INTRO);

		case NSEL_VERSION:
			return(SEL_VERSION);

		case NSEL_VIEW_CREDITS:
			return(SEL_VIEW_CREDITS);

		case NSEL_EXIT:
			return(SEL_EXIT);

		default:
			break;
	}

	if (Session.Type != GAME_NORMAL) {
		Session.Read_MultiPlayer_Settings();
		Prepare_Side_Roster();
		Session.Suspended = false;
		Session.Read_Scenario_Descriptions();
		return(SEL_MULTIPLAYER_GAME);
	}

	return(SEL_NONE);
}
