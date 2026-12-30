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

/* $Header: /counterstrike/STARTUP.CPP 6     3/15/97 7:18p Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : STARTUP.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : October 3, 1994                                              *
 *                                                                                             *
 *                  Last Update : September 30, 1996 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Prog_End -- Cleans up library systems in prep for game exit.                              *
 *   main -- Initial startup routine (preps library systems).                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "restart.h"
#include "simmath.h"
#include "always.h"

#include "_alpha.h"
#include "_command.h"
#include "_convert.h"
#include "_deploymentconfig.h"
#include "_font.h"
#include "_keyboar.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_ui.h"
#include "_zbuffer.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "alphashp.h"
#include "anim.h"
#include "animtype.h"
#include "audio/audioengine.h"
#include "audio/audiotrace.h"
#include "autotest.h"
#include "blight.h"
#include "brain.h"
#include "bsurface.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "campaign.h"
#include "cell.h"
#include "classfactory.h"
#include "command.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "drive.h"
#include "droppod.h"
#include "dsurface.h"
#include "empulse.h"
#include "except.h"
#include "factory.h"
#include "fly.h"
#include "fog.h"
#include "gamedirs.h"
#include "gamewindow.h"
#include "hangwatch.h"
#include "hudlayout.h"
#include "globals.h"
#include "goptions.h"
#include "optionsettings.h"
#include "house.h"
#include "houstype.h"
#include "hover.h"
#include "hud.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "ionblast.h"
#include "ipxmgr.h"
#include "isotype.h"
#include "jumpjet.h"
#include "language/language.h"
#include "levitate.h"
#include "light.h"
#include "lightcon.h"
#include "mech.h"
#include "misc.h"
#include "mixfile.h"
#include "hudmod.h"
#include "modinstall.h"
#include "mods.h"
#include "movie.h"
#include "msgloop.h"
#include "netdlg.h" // for Shutdown_Network.
#include "overlay.h"
#include "overtype.h"
#include "ovrlight.h"
#include "particle.h"
#include "partsys.h"
#include "psystype.h"
#include "ptype.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "script.h"
#include "sdl/sdlwindow.h"
#include "startupfail.h"
#include "startuptrace.h"
#include "session.h"
#include "shapememory.h"
#include "shapeset.h"
#include "rocket.h"
#include "ship.h"
#include "side.h"
#include "sidebar.h"
#include "smudge.h"
#include "smudtype.h"
#include "spawner.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "surface.h"
#include "tactical.h"
#include "taction.h"
#include "tag.h"
#include "tagtype.h"
#include "taskforc.h"
#include "team.h"
#include "teamtype.h"
#include "teleport.h"
#include "terrain.h"
#include "terrtype.h"
#include "tevent.h"
#include "theme.h"
#include "tiberium.h"
#include "trigger.h"
#include "trigtype.h"
#include "trim.h"
#include "tube.h"
#include "tunnel.h"
#include "tutorial.h"
#include "ui/hud/uihud.h"
#include "ui/uishell.h"
#include "ui/uitheme.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vanimtype.h"
#include "vector.h"
#include "video.h"
#include "viewzoom.h"
#include "vidscale.h"
#include "walk.h"
#include "warhead.h"
#include "wave.h"
#include "waypoint.h"
#include "weapon.h"
#include "win.h"
#include "winstub.h"
#include "wwfont.h"
#include "wwmouse.h"
#include "zbuffer.h"

#include <algorithm>
#include <cfloat>
#include <lzo/lzoconf.h>
#include <shellapi.h>
#include <string>
#include <vector>

extern	HINSTANCE LanguageResources;

#define APP_GUID "29e3bb2a-2f36-11d3-a72c-0090272fa661"
#define AUTOPLAY_GUID "b350c6d2-2f36-11d3-a72c-0090272fa661"


HANDLE AppMutex;
HANDLE AutoPlayMutex;

//WinTimerClass * WinTimer;

/// <summary>
/// Destroys the drawing surfaces and drops the video mode.
/// This routine is used on the way out of the game so that the display is handed back to
/// Windows in a sane state, rather than left sitting in the game's own video mode.
/// </summary>
/// <remarks>It is safe to call this routine more than once; only the first call does any
/// work, since several shutdown paths lead here.</remarks>
void Reset_Surfaces(void)
{
	static bool surfaces_reset = false;

	if (!surfaces_reset) {
		if (HiddenSurface) {
			delete HiddenSurface;
			HiddenSurface = NULL;
		}
		if (AlternateSurface) {
			delete AlternateSurface;
			AlternateSurface = NULL;
		}
		if (TileSurface) {
			delete TileSurface;
			TileSurface = NULL;
		}
		if (SidebarSurface) {
			delete SidebarSurface;
			SidebarSurface = NULL;
		}
		if (CompositeSurface) {
			delete CompositeSurface;
			CompositeSurface = NULL;
		}
		if (VisibleSurface) {
			delete VisibleSurface;
			VisibleSurface = NULL;
		}

		UIHud.Shutdown();
		UIShell.Shutdown();
		Video_Shutdown();

		surfaces_reset = true;
	}
}

/// <summary>
/// Registers every class a saved game or a unit type can name by class identifier.
/// This runs during startup, before anything that lives in the object database can be
/// created.
/// </summary>
static void RegisterClasses(void)
{
	#define REGISTER_CLASS(_class, _clsid) Register_Class<_class>(_clsid);

	REGISTER_CLASS(WaveClass, ClassID_WaveClass);
	REGISTER_CLASS(TerrainTypeClass, ClassID_TerrainTypeClass);
	REGISTER_CLASS(TerrainClass, ClassID_TerrainClass);
	REGISTER_CLASS(SuperWeaponTypeClass, ClassID_SuperWeaponTypeClass);
	REGISTER_CLASS(SuperClass, ClassID_SuperWeaponClass);
	REGISTER_CLASS(Tactical, ClassID_TacticalMapClass);
	REGISTER_CLASS(CellClass, ClassID_CellClass);
	REGISTER_CLASS(EMPulseClass, ClassID_EMPulseClass);
	REGISTER_CLASS(LightSourceClass, ClassID_LightSource);
	REGISTER_CLASS(SideClass, ClassID_SideClass);
	REGISTER_CLASS(TiberiumClass, ClassID_TiberiumClass);
	REGISTER_CLASS(TubeClass, ClassID_TubeClass);
	REGISTER_CLASS(CampaignClass, ClassID_CampaignClass);
	REGISTER_CLASS(BuildingLightClass, ClassID_BuildingLightClass);
	REGISTER_CLASS(WaypointPathClass, ClassID_WaypointPath);
	REGISTER_CLASS(TEventClass, ClassID_EventClass);
	REGISTER_CLASS(VoxelAnimTypeClass, ClassID_VoxelAnimTypeClass);
	REGISTER_CLASS(VoxelAnimClass, ClassID_VoxelAnimClass);
	REGISTER_CLASS(TActionClass, ClassID_ActionClass);
	REGISTER_CLASS(TriggerClass, ClassID_TriggerClass);
	REGISTER_CLASS(TriggerTypeClass, ClassID_TriggerTypeClass);
	REGISTER_CLASS(ScriptClass, ClassID_ScriptClass);
	REGISTER_CLASS(ScriptTypeClass, ClassID_ScriptTypeClass);
	REGISTER_CLASS(TagClass, ClassID_TagClass);
	REGISTER_CLASS(TagTypeClass, ClassID_TagTypeClass);
	REGISTER_CLASS(TeamClass, ClassID_TeamClass);
	REGISTER_CLASS(TeamTypeClass, ClassID_TeamTypeClass);
	REGISTER_CLASS(TaskForceClass, ClassID_TaskForceClass);
	REGISTER_CLASS(UnitTypeClass, ClassID_UnitTypeClass);
	REGISTER_CLASS(BuildingTypeClass, ClassID_BuildingTypeClass);
	REGISTER_CLASS(AircraftTypeClass, ClassID_AircraftTypeClass);
	REGISTER_CLASS(InfantryTypeClass, ClassID_InfantryTypeClass);
	REGISTER_CLASS(BulletTypeClass, ClassID_BulletTypeClass);
	REGISTER_CLASS(IsometricTileTypeClass, ClassID_IsometricTileTypeClass);
	REGISTER_CLASS(OverlayTypeClass, ClassID_OverlayTypeClass);
	REGISTER_CLASS(SmudgeTypeClass, ClassID_SmudgeTypeClass);
	REGISTER_CLASS(UnitClass, ClassID_UnitClass);
	REGISTER_CLASS(BuildingClass, ClassID_BuildingClass);
	REGISTER_CLASS(AircraftClass, ClassID_AircraftClass);
	REGISTER_CLASS(InfantryClass, ClassID_InfantryClass);
	REGISTER_CLASS(AnimClass, ClassID_AnimClass);
	REGISTER_CLASS(AnimTypeClass, ClassID_AnimTypeClass);
	REGISTER_CLASS(HouseTypeClass, ClassID_HouseTypeClass);
	REGISTER_CLASS(HouseClass, ClassID_HouseClass);
	REGISTER_CLASS(DriveLocomotionClass, ClassID_DriveLocomotion);
	REGISTER_CLASS(JumpjetLocomotionClass, ClassID_JumpjetLocomotion);
	REGISTER_CLASS(HoverLocomotionClass, ClassID_HoverLocomotion);
	REGISTER_CLASS(TunnelLocomotionClass, ClassID_TunnelLocomotion);
	REGISTER_CLASS(WalkLocomotionClass, ClassID_WalkLocomotion);
	REGISTER_CLASS(DropPodLocomotionClass, ClassID_BallisticLocomotion);
	REGISTER_CLASS(FlyLocomotionClass, ClassID_FlyerLocomotion);
	REGISTER_CLASS(TeleportLocomotionClass, ClassID_TeleportLocomotion);
	REGISTER_CLASS(MechLocomotionClass, ClassID_MechLocomotion);
	REGISTER_CLASS(LevitateLocomotionClass, ClassID_LevitateLocomotion);
	REGISTER_CLASS(ShipLocomotionClass, ClassID_ShipLocomotion);
	REGISTER_CLASS(RocketLocomotionClass, ClassID_RocketLocomotion);
	REGISTER_CLASS(BulletClass, ClassID_BulletClass);
	REGISTER_CLASS(FactoryClass, ClassID_FactoryClass);
	REGISTER_CLASS(WarheadTypeClass, ClassID_WarheadTypeClass);
	REGISTER_CLASS(WeaponTypeClass, ClassID_WeaponTypeClass);
	REGISTER_CLASS(ParticleClass, ClassID_ParticleClass);
	REGISTER_CLASS(ParticleTypeClass, ClassID_ParticleTypeClass);
	REGISTER_CLASS(ParticleSystemClass, ClassID_ParticleSystemClass);
	REGISTER_CLASS(ParticleSystemTypeClass, ClassID_ParticleSystemTypeClass);
	REGISTER_CLASS(AITriggerTypeClass, ClassID_AITriggerTypeClass);
	REGISTER_CLASS(NeuronClass, ClassID_NeuronClass);
	REGISTER_CLASS(FoggedObjectClass, ClassID_FoggedObjectClass);
	REGISTER_CLASS(AlphaShapeClass, ClassID_AlphaShapeClass);
}

/// <summary>
/// Builds the argument list the game parses from the command line the shell handed over.
/// The shell's own quoting decides where one argument ends and the next begins, so a
/// directory whose name holds spaces arrives as the single argument it was written as.
/// </summary>
/// <param name="path_to_exe">Full path to the running executable, which becomes the first
/// argument the way a DOS program received it.</param>
/// <param name="argv">Receives the argument array, which lasts as long as the process.</param>
/// <returns>The number of arguments, which is never less than one.</returns>
static int Build_Arguments(char const * path_to_exe, char ** & argv)
{
	static std::vector<std::string> arguments;
	static std::vector<char *> pointers;

	arguments.clear();
	pointers.clear();
	arguments.push_back(path_to_exe);

	int wide_count = 0;
	LPWSTR * wide_argv = CommandLineToArgvW(GetCommandLineW(), &wide_count);

	if (wide_argv != NULL) {
		// Index zero names the executable, which the caller has already established.
		for (int index = 1; index < wide_count; index++) {
			int length = WideCharToMultiByte(CP_ACP, 0, wide_argv[index], -1, NULL, 0, NULL, NULL);
			if (length <= 1) continue;

			std::string argument(length - 1, '\0');
			WideCharToMultiByte(CP_ACP, 0, wide_argv[index], -1, argument.data(), length, NULL, NULL);
			arguments.push_back(argument);
		}

		LocalFree(wide_argv);
	}

	for (std::string & argument : arguments) {
		pointers.push_back(argument.data());
	}

	argv = pointers.data();
	return((int)pointers.size());
}


/// <summary>
/// Makes the player's mods the mods in force. A menu start marks itself first; when the last start with
/// mods did not reach the title menu, the player is offered a start without them, which turns them off.
/// </summary>
static void Init_Player_Mods(std::string list)
{
	// A launch file's start has no title menu to reach, and its client chooses the mods.
	if (Spawner_Is_Requested()) {
		Init_Mods(list.c_str());
		return;
	}

	std::vector<std::string> names = Parse_Mod_List(list.c_str());
	names.insert(names.end(), Command_Line_Mods().begin(), Command_Line_Mods().end());
	std::vector<std::string> present;
	for (std::string const & name : names) {
		std::error_code error;
		if (!Trimmed(name, TRIM_SPACE_TAB).empty() && std::filesystem::is_directory(Mod_Folder_Name(name, Data_Directory()), error)) {
			present.push_back(Mod_Folder_Own_Name(name));
		}
	}

	std::string const mark = User_File_Write_Name("ModStart.txt");
	std::vector<std::string> const failed = Startup_Mods_Marked(mark);
	for (std::string const & name : failed) {
		DebugString("[Mods] The last start with %s did not finish.\n", name.c_str());
	}
	if (!present.empty() && !failed.empty()
		&& Main_Window_Confirm_Box("OpenYR", Startup_Mods_Offer_Message(failed).c_str(), "Start without mods", "Keep mods")) {
		DebugString("[Mods] The last start did not finish; the player turned the mods off.\n");
		Put_Mod_List(ConfigINI, "");
		ConfigINI.Save_Replacing(DeploymentConfig.SettingsFile.c_str(), false);
		Clear_Command_Line_Mods();
		list.clear();
		present.clear();
	}

	// The mark is written before the mods are read, and again with the names the mods give themselves.
	Startup_Mods_Mark(mark, present);
	Init_Mods(list.c_str());
	present.clear();
	for (ModClass const & mod : Active_Mods()) {
		present.push_back(mod.Name);
	}
	Startup_Mods_Mark(mark, present);
}


/// <summary>
/// Claims the mutexes that keep a second copy of the game from running.
/// When another copy already holds them, its window is brought to the front instead.
/// </summary>
/// <returns>bool; Were the mutexes claimed? False means another copy is running.</returns>
static bool Claim_Single_Instance(void)
{
	/*
	 * Create a mutex with a unique name to TibSun in order to determine if
	 * our app is already running.
	 *
	 * WARNING: DO NOT use this number for any other application except TibSun
	 */
	AppMutex = ::CreateMutex (NULL, FALSE, APP_GUID);

	//
	// Is there already an instance of this app somewhere?
	//
	if (::GetLastError () == ERROR_ALREADY_EXISTS) {
		bool const shown = Main_Window_Show_Other_Copy();
		if (AppMutex != NULL) {
			CloseHandle(AppMutex);
			AppMutex = NULL;
		}
		DebugString("TibSun is already running...Bail!\n");
		Main_Window_Error_Box("OpenYR", Startup_Already_Running_Message(shown).c_str());
		return(false);
	} else {

		DebugString("Create AppMutex okay.\n");

		//
		// Obtain the mutex unique to the Renegade AutoPlay application.
		//
		// WARNING: DO NOT use this number for any other application except Renegade AutoPlay
		//
		do
		{
			//
			// Attempt to open the mutex
			//
			AutoPlayMutex = ::OpenMutex (MUTEX_ALL_ACCESS, FALSE, AUTOPLAY_GUID);
			if (AutoPlayMutex != NULL) {
				DebugString( "Waiting for Autoplay to quit!\n");
				if (::WaitForSingleObject (AutoPlayMutex, 30000) == WAIT_FAILED) {
					DebugString ("Failed waiting for AutoPlayMutex\n");
					::CloseHandle (AutoPlayMutex);
					AutoPlayMutex = NULL;
				}
			}

			/*
			 * Create a mutex with a name unique to the TibSun AutoPlay application.
			 * This prevents the autoplay from running since it cannot get the mutex.
			 * TibSun needs both of these mutexs before it is allowed to run.
			 */
			if (AutoPlayMutex == NULL) {
				AutoPlayMutex = CreateMutex (NULL, FALSE, AUTOPLAY_GUID);
				if (GetLastError () == ERROR_ALREADY_EXISTS) {
					CloseHandle (AutoPlayMutex);
					AutoPlayMutex = NULL;
					Sleep (2500);
				} else {
					DebugString("Create AutoPlayMutex.\n");
				}
			}
		} while (AutoPlayMutex == NULL);

		DebugString ("Got AutoPlayMutex okay.\n");
	}

	return(true);
}


/*
 * The game's own OPENTS.INI can name the data directory and the user directory, so a copy
 * installed apart from its data finds the data. Each one applies only where the command line
 * named none. A data directory named there makes the file beside the game the deployment's file.
 */
static bool Deployment_Beside_Game = false;


static void Read_Beside_Game_Directories(void)
{
	DeploymentConfigClass beside;
	if (!beside.Read_File("")) {
		return;
	}

	if (Data_Directory().empty() && !beside.DataDirectory.empty()) {
		Set_Data_Directory(beside.DataDirectory.c_str());
		Deployment_Beside_Game = true;
	}

	if (User_Directory().empty() && !beside.UserDirectory.empty()) {
		Set_User_Directory(beside.UserDirectory.c_str());
	}
}


/***********************************************************************************************
 * main -- Initial startup routine (preps library systems).                                    *
 *                                                                                             *
 *    This is the routine that is first called when the program starts up. It basically        *
 *    handles the command line parsing and setting up library systems.                         *
 *                                                                                             *
 * INPUT:   argc  -- Number of command line arguments.                                         *
 *                                                                                             *
 *          argv  -- Pointer to array of command line argument strings.                        *
 *                                                                                             *
 * OUTPUT:  Returns with execution failure code (if any).                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int CALLBACK WinMain ( HINSTANCE instance , HINSTANCE , char * , int )
{
	int		argc;       //Command line argument count
	char **	argv;       //Pointers to command line arguments
	char	path_to_exe[MAX_PATH];
	char	buffer[512];

	double const entered = Startup_Milliseconds();
	Startup_Trace_Begin();

	// Does not return in a copy that a stalled or crashed game started to write its minidump.
	Exception_Run_Dump_Writer();

	// Before everything else, so that it is covered, including the rest of this function.
	Install_Exception_Handler();

	// Round toward zero for the whole run, as gamemd does (WinMain 0x006BBFC1; _ftol 0x007C5F00
	// re-asserts it). On x64 this sets the MXCSR rounding field, which all floating-point code uses.
	unsigned int fp_control = 0;
	_controlfp_s(&fp_control, _RC_CHOP, _MCW_RC);

	// Same trigonometry on every CPU: the C runtime's FMA3 variants differ in the last bit.
	Sim_Math_Init();

	ProgramInstance = instance;

	Debug_Init();
	DebugString("STARTUP WinMain entered at %.1f ms\n", entered);
	Startup_Mark("debug log open");

	// Handed over now because the exception path may not ask the logger for anything: the
	// thread that crashed may be the one holding the logger's lock.
	Exception_Register_Log_File(Debug_Log_File_Name());

	// LZO asks for this before any codec call. It validates rather than initializes, and a
	// vendored static build cannot fail it, but thirdparty/lzo is upgraded in place and a
	// later release may expect the call.
	int const lzo_status = lzo_init();
	if (lzo_status != LZO_E_OK) {
		DebugString("lzo_init failed with %d.\n", lzo_status);
		Main_Window_Error_Box("OpenYR", "The compression library failed its startup check. Install OpenYR again.");
		return(EXIT_FAILURE);
	}

	atexit(Prog_End);

	if (!Init_Language_Resources(true)) {
		return(EXIT_SUCCESS);
	}

	RegisterClasses();
	Startup_Mark("language resources");

	/*
	**	Get the full path to the .EXE
	*/
	GetModuleFileName (instance, &path_to_exe[0], sizeof(path_to_exe));

	/*
	**	Get pointers to command line arguments just like if we were in DOS
	**
	*/
	argc = Build_Arguments(path_to_exe, argv);

	/*
	**	Change directory to the where the executable is located. Handle the
	**	case where there is no path attached to argv[0].
	*/
	char drive[_MAX_DRIVE];
	char path[_MAX_PATH];
	char dir[_MAX_DIR];
	_splitpath(argv[0], drive, dir, NULL, NULL);
	_makepath(path, drive, dir, NULL, NULL);
	SetCurrentDirectory(path);

	int error_code = EXIT_FAILURE;

	bool const command_line_ok = Parse_Command_Line(argc, argv);
	if (command_line_ok) {
		Read_Beside_Game_Directories();
	}

	if (command_line_ok && Apply_Game_Directories()) {

		if (Debug_WaitForProcess != 0) {
			Restart_Wait_For_Parent(Debug_WaitForProcess);
		}

		if (!Debug_MultipleInstances && !Claim_Single_Instance()) {
			return(EXIT_SUCCESS);
		}

		Exception_Run_Immediate_Test();
		Startup_Mark("command line and folders");

		/*
		 * Before anything is read, so that every file the game goes on to open is looked
		 * for where this deployment actually keeps it: the directories are applied, then
		 * the deployment's own file is read, then the folders it names are installed, then the
		 * player's settings are read and the mods they or the deployment name are installed.
		 */
		DeploymentConfig.Read_File(Deployment_Beside_Game ? "" : Data_Directory().c_str());
		Init_Search_Folders(DeploymentConfig.SearchPaths.c_str());

		// The player's settings are read before the mods are installed, so that their Mods= is
		// known and no mod can supply a settings file of its own.
		CDFileClass *cfile = new CDFileClass(DeploymentConfig.SettingsFile.c_str());
		ConfigINI.Load(*cfile, false);
		Init_Player_Mods(ConfigINI.Get_String("Options", "Mods", DeploymentConfig.Mods.c_str()));
		// A mod with no Type in its mod.ini takes the kind the data files give it, which the campaign lists need.
		if (std::any_of(Active_Mods().begin(), Active_Mods().end(), [](ModClass const & mod) { return(!mod.Declared); })) {
			Apply_Mod_Kinds(Mod_Kinds());
		}
		Apply_Mod_Files(DeploymentConfig);
		Hud_Mod_Load();
		Startup_Mark("settings and mods");

		std::string uidirectory = Terminate_Path(path) + "ui\\";
		CDFileClass::Add_Search_Drive(uidirectory.c_str());
		UI_Theme_Set_Directory(uidirectory);

		// The recording's name was settled during static initialization, before there was
		// anywhere for a player's files to go. Naming it again settles it where it belongs.
		Session.RecordFile.Set_Name("RECORD.BIN");

		Options.ScreenWidth = ConfigINI.Get_Int("Video", "ScreenWidth", Options.ScreenWidth);
		Options.ScreenHeight = ConfigINI.Get_Int("Video", "ScreenHeight", Options.ScreenHeight);
		Options.Load_Menu_Style();
		Options.Load_Interface_Scale();
		Options.Load_HDR_Output();
		Options.Load_Interface_Style();

		/*
		 * These are wanted before the window and the renderer exist, which is well
		 * before the rest of the settings are read.
		 */
		Options.Fullscreen = ConfigINI.Get_Bool("Video", "Fullscreen", Options.Fullscreen);
		Options.WindowWidth = ConfigINI.Get_Int("Video", "WindowWidth", Options.WindowWidth);
		Options.WindowHeight = ConfigINI.Get_Int("Video", "WindowHeight", Options.WindowHeight);
		Options.VSync = ConfigINI.Get_Bool("Video", "VSync", Options.VSync);
		Settings_Load_Before_Renderer(Option_Settings(), ConfigINI, Options);
		Options.FrameRateLimit = ConfigINI.Get_Int("Video", "FrameRateLimit", Options.FrameRateLimit);
		Options.Renderer = ConfigINI.Get_Int("Video", "Renderer", Options.Renderer);

		/*
		 * The command line asks for a window regardless of what the settings say.
		 */
		if (!WindowedMode) {
			WindowedMode = !Options.Fullscreen;
		}

		Keyboard = new KeyboardClass();

		/*
		**	If there is not enough disk space free, don't allow the product to run.
		*/
		if (Disk_Space_Available() < INIT_FREE_DISK_SPACE) {
			snprintf(buffer, sizeof(buffer), Fetch_String(TXT_CRITICALLY_LOW), (INIT_FREE_DISK_SPACE) / (1024 * 1024));
			if (!Main_Window_Confirm_Box(Fetch_String(TXT_SHORT_TITLE), buffer, Fetch_String(TXT_YES), Fetch_String(TXT_NO))) {
				Startup_Mods_Done();
				return(EXIT_FAILURE);
			}
		}

		// The display can be read only once SDL is running, and the window would start SDL later.
		if (Options.ScreenWidth == -1 || Options.ScreenHeight == -1) {
			int desktopwidth = 640;
			int desktopheight = 480;
			Main_Window_Start();
			Main_Window_Desktop_Size(desktopwidth, desktopheight);
			if (Options.ScreenWidth == -1) {
				Options.ScreenWidth = desktopwidth;
			}
			if (Options.ScreenHeight == -1) {
				Options.ScreenHeight = desktopheight;
			}
		}

		/*
		 * The screen's size is the window's, and the interface is drawn in a frame smaller than it
		 * by the interface scale, which the presenter enlarges to fill the window.
		 */
		int framewidth = 0;
		int frameheight = 0;
		Resolve_Interface_Scale(Options.ScreenWidth, Options.ScreenHeight, framewidth, frameheight);
		Reset_View_Zoom();

		VisibleRect = Rect(0, 0, framewidth, frameheight);
		VideoModeWidth = framewidth;
		VideoModeHeight = frameheight;

		Startup_Mark("opening the window");
		if (!Game_Window_Open(Options.ScreenWidth, Options.ScreenHeight)) {
			Main_Window_Error_Box(Fetch_String(TXT_SHORT_TITLE), Fetch_String(TXT_VIDEO_ERROR));
			exit(EXIT_FAILURE);
		}

		Exception_Run_Post_Window_Test();
		Startup_Mark("window open");

		AudioEngine.Init();
		AudioTrace.Set_Frame_Source(&Frame);
		Startup_Mark("audio engine");

		// A scripted test plays silently whatever volumes its steps set, since it runs unattended.
		if (AutoTest_Active()) {
			AudioEngine.Set_Master_Gain(0.0f);
		}

		int drawablewidth = 0;
		int drawableheight = 0;
		int refreshrate = Main_Window_Refresh_Rate();
		NativeWindow nativewindow = Main_Window_Native();
		if (!Main_Window_Drawable_Size(drawablewidth, drawableheight)
			|| !Video_Init(nativewindow, drawablewidth, drawableheight, refreshrate)) {
			Main_Window_Error_Box(Fetch_String(TXT_SHORT_TITLE), Fetch_String(TXT_VIDEO_ERROR));
			exit(EXIT_FAILURE);
		}

		Startup_Mark("renderer");
		VisibleSurface = DSurface::Create_Primary();
		if (VisibleSurface == NULL) {
			Main_Window_Error_Box(Fetch_String(TXT_SHORT_TITLE), Fetch_String(TXT_VIDEO_ERROR));
			exit(EXIT_FAILURE);
		}

		UIShell.Init();
		Hud_Register_Setting_Previews();
		Startup_Mark("interface shell");

		// The data loads whether or not the window has the focus; the main loop pauses input while it lacks it.
		Windows_Message_Handler();
		Startup_Mark("window opened");

		VisibleSurface->Fill(0);

		Rect sidebar_rect(0,0,Sidebar_Surface_Width(),VisibleRect.Height);
		Rect tile_rect(0,0,Tactical_View_Rect().Width, VisibleRect.Height);
		Rect composite_rect(0,0,Tactical_View_Rect().Width, VisibleRect.Height);

		Allocate_Surfaces(VisibleRect, composite_rect, tile_rect, sidebar_rect, false);
		LogicalSurface = HiddenSurface;
		Update_Visible_Surface(HiddenSurface);
		Startup_Mark("first frame presented");

		DepthBuffer = new ZBuffer(Rect(TacticalRect.X, TacticalRect.Y, 480, 480 - TacticalRect.Y));
		DepthBuffer->Set_Scroll(ZBUFFER_MAX);

		AlphaBuffer = new ABuffer(Rect(TacticalRect.X, TacticalRect.Y, 480, 480 - TacticalRect.Y));

		MouseCursor = new WWMouseClass();
		MouseCursor->Capture_Mouse();

		/*
		**	Check for forced intro movie run disabling. If the conquer
		**	configuration file says "no", then don't run the intro.
		*/
		if (!Special.IsFromInstall && !Spawner_Is_Requested()) {
			Special.IsFromInstall = ConfigINI.Get_Bool("Intro", "PlayIntro", true);
		}

		/*
		**	Regardless of whether we should run it or not, here we're
		**	gonna change it to say "no" in the future.
		*/
		if (Special.IsFromInstall == true && !Spawner_Is_Requested()) {
			ConfigINI.Put_Bool("Intro", "PlayIntro", false);

			ConfigINI.Save_Replacing(DeploymentConfig.SettingsFile.c_str(), false);
		}

		cfile->Close();
		delete cfile;

		DebugString("Main_Game\n");

		Main_Game(argc, argv);

		Hang_Watchdog_Stop();

		HiddenSurface->Fill(0);
		Update_Visible_Surface(HiddenSurface);

		AudioEngine.End();

		Windows_Message_Handler();

		Game_Window_Begin_Shutdown();

		error_code = EXIT_SUCCESS;

	} else {

		/*
		 * A startup this early has no window of its own, and may have been given no console
		 * either, so a directory the game cannot use is reported where it will be seen.
		 */
		if (*Game_Directory_Error() != '\0') {
			Main_Window_Error_Box(Fetch_String(TXT_SHORT_TITLE), Game_Directory_Error());
		}

		// The help and the invalid option message are of no use if the console closes with
		// the process a moment later.
		Debug_Console_Hold();
	}


	return(error_code);
}

// Deletes the object and leaves the pointer NULL. Deleting a NULL pointer does nothing.
template <typename T>
static void Delete_And_Clear(T *& pointer)
{
	delete pointer;
	pointer = NULL;
}


/***********************************************************************************************
 * Prog_End -- Cleans up library systems in prep for game exit.                                *
 *                                                                                             *
 *    This routine should be called before the game terminates. It handles cleaning up         *
 *    library systems so that a graceful return to the host operating system is achieved.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void __cdecl Prog_End(void)
{
	int i;

	GameActive = false;

	Session.Free_Scenario_Descriptions();

	while (ColorSchemes.Count()) {
		delete ColorSchemes[0];
	}
	ColorSchemes.Clear();

	// The theaters outlive every scenario, so they are not released with its objects.
	TheaterClass::Clear();

	Delete_All_Objects();

	while (Movies.Count()) {
		free((void *)Movies[0]);
		Movies.Delete_Index(0);
	}
	Movies.Clear();

	for (i = 0; i < AllCommands.Count(); i++) {
		delete AllCommands[i];
	}
	AllCommands.Clear();

	Theme.Free_Themes();

	Delete_And_Clear(RuleINI);
	AIINI.Clear();
	ArtINI.Clear();
	FSRuleINI.Clear();
	FSAIINI.Clear();
	MPRuleINI.Clear();
	FSMPRuleINI.Clear();
	EditorINI.Clear();
	ConfigINI.Clear();
	ConfigINI.Clear();

	SpotLightClass::Clear_All();
	IonBlastClass::Clear_All();

	Delete_And_Clear(MouseCursor);

	Map.Free_Cells();
	Map.Clear_Radar();

	Reset_Surfaces();

	Delete_And_Clear(DepthBuffer);
	Delete_And_Clear(AlphaBuffer);

	Delete_And_Clear(Metal12FontPtr);
	Delete_And_Clear(MapFontPtr);
	Delete_And_Clear(Font6Ptr);
	Delete_And_Clear(EditorFont);
	Delete_And_Clear(Font8Ptr);
	Delete_And_Clear(GradFont6Ptr);

	Delete_And_Clear(TerrainDrawer);
	Delete_And_Clear(AnimDrawer);
	Delete_And_Clear(NormalDrawer);
	Delete_And_Clear(VoxelDrawer);
	Delete_And_Clear(MouseDrawer);
	Delete_And_Clear(GrfxTxtDrawer);
	Delete_And_Clear(SidebarDrawer);
	Delete_And_Clear(CameoDrawer);
	Delete_And_Clear(EightBitDrawer);
	Delete_And_Clear(EightBitSurface);

	Delete_And_Clear(CloakingSurface);

	if (BuildingTypeClass::BuildingZShape != NULL) {
		Shape_Memory_Retire(BuildingTypeClass::BuildingZShape);
		delete (void *)BuildingTypeClass::BuildingZShape;
		BuildingTypeClass::BuildingZShape = NULL;
	}

	Map.Shutdown();

	for (i = 0; i < TileDrawers.Count(); i++) {
		delete TileDrawers[i];
	}
	TileDrawers.Clear();

	Delete_And_Clear(TheaterData);
	Delete_And_Clear(TheaterDat);
	Delete_And_Clear(IsometricTheaterData);
	Delete_And_Clear(TheaterExpansionData);
	Delete_And_Clear(IsometricExpansionData);

	Delete_And_Clear(IsometricTileTypeClass::CellShadowShapes);

	for (ShapeSet *& slope : SlopeZShapes) {
		// Read_Slope_Z_Shape allocates each one as a char array.
		delete [] (char *)slope;
		slope = NULL;
	}

	Delete_And_Clear(PreviewSurface);

	Delete_And_Clear(MoviesMix);
	while (MoviesMixLocal.Count() > 0) {
		delete MoviesMixLocal[0];
		MoviesMixLocal.Delete_Index(0);
	}
	Delete_And_Clear(ConquerMix);
	for (MFCD ** mix : {&BaseConquerMix, &GenericMix, &BaseGenericMix, &IsoGenericMix, &BaseIsoGenericMix,
			&CameoMix, &BaseCameoMix, &ModThemeMix, &ThemeMix, &BaseThemeMix, &LanguageMix, &BaseLanguageMix, &AudioMix}) {
		delete *mix;
		*mix = NULL;
	}

	while (ExpandSideMix.Count() > 0) {
		delete ExpandSideMix[0];
		ExpandSideMix.Delete_Index(0);
	}
	while (ExpandSpeechMix.Count() > 0) {
		delete ExpandSpeechMix[0];
		ExpandSpeechMix.Delete_Index(0);
	}
	while (ExpandMix.Count() > 0) {
		delete ExpandMix[0];
		ExpandMix.Delete_Index(0);
	}
	Delete_And_Clear(CacheMix);
	Delete_And_Clear(LocalMix);
	Delete_And_Clear(BaseCacheMix);
	Delete_And_Clear(BaseLocalMix);
	Delete_And_Clear(SpeechMix);
	Delete_And_Clear(MapsMix);
	while (MapsMixLocal.Count() > 0) {
		delete MapsMixLocal[0];
		MapsMixLocal.Delete_Index(0);
	}
	Delete_And_Clear(MultiMix);
	Delete_And_Clear(SideCMix);
	Delete_And_Clear(SideCMDMix);
	Delete_And_Clear(SideNCMix);
	Delete_And_Clear(SideCDMix);
	Delete_And_Clear(GameMix);
	Delete_And_Clear(BaseGameMix);

	Delete_And_Clear(TacticalMap);

	Free_Vocs();

	CDFileClass::Clear_Search_Drives();

	Delete_And_Clear(Keyboard);

	Shutdown_Network();

	Delete_And_Clear(UnkBuffer);

	Delete_And_Clear(Rule);

	Delete_And_Clear(Scen);

	Unregister_Classes();

	if (LanguageResources) {
		FreeLibrary(LanguageResources);
	}

	if (AutoPlayMutex != NULL) {
		CloseHandle(AutoPlayMutex);
		AutoPlayMutex = NULL;
	}
	if (AppMutex != NULL) {
		CloseHandle(AppMutex);
		AppMutex = NULL;
	}

	// The renderer let go of the window when the surfaces were reset above.
	Game_Window_Close();
}

/***********************************************************************************************
 * Emergency_Exit -- Function to call when we want to exit unexpectedly.                       *
 *                   Use this function instead of exit(n) so everything is properly cleaned up.*
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Code to return to the OS                                                          *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *    3/13/97 1:32AM ST : Created                                                              *
 *=============================================================================================*/
void Emergency_Exit(void)
{
	Hang_Watchdog_Stop();

	AudioEngine.End();

	Windows_Message_Handler();

	Game_Window_Begin_Shutdown();


	if (MouseCursor) {
		MouseCursor->Release_Mouse();
		delete MouseCursor;
	}
	MouseCursor = NULL;

	Shutdown_Network();

	Prog_End();
}
