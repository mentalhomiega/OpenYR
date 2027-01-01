/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The step list is in docs/AUTOTEST.md. The handler table maps each command name to its handler.

#include "always.h"
#include "cinematic.h"

#include "aitrig.h"
#include "astar.h"
#include "_astar.h"
#include "collectedsave.h"
#include "custompalette.h"
#include "autotest.h"
#include "cinematic.h"
#include "autotestgate.h"
#include "agentbridge.h"
#include "isotype.h"
#include "theater.h"
#include "mainloop.h"
#include "netglobal.h"
#include "netshare.h"
#include "nettiming.h"
#include "netsemantic.h"
#include "chat.h"
#include "combat.h"
#include "ebolt.h"
#include "heldmessages.h"
#include "keptground.h"
#include "laser.h"
#include "lobbycolor.h"
#include "monotonic.h"
#include "perfstat.h"
#include "slowdraw.h"
#include "sdl/sdlwindow.h"
#include "playerdisplay.h"
#include "sendfile.h"
#include "session.h"
#include "shellmap.h"
#include "swizzle.h"
#include "replay.h"
#include "spawner.h"
#include "spawnpeers.h"
#include "statehash.h"
#include "rulescheck.h"
#include "rulesreload.h"

#include "_command.h"
#include "_keyboar.h"
#include "init.h"
#include "_map.h"
#include "_mixfile.h"
#include "beacon.h"
#include "interfaceoverlay.h"
#include "messageboard.h"
#include "queue.h"
#include "rocket.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "audio/audioengine.h"
#include "audio/audiotrace.h"
#include "audio/audiowav.h"
#include "advancedai/advancedai.h"
#include "advancedai/style.h"
#include "aircraft.h"
#include "airctype.h"
#include "animtype.h"
#include "_font.h"
#include "bitfont.h"
#include "building.h"
#include "utf8.h"
#include "factory.h"
#include "flyingtext.h"
#include "framepipe.h"
#include "ccfile.h"
#include "ccini.h"
#include "data.h"
#include "diskfile.h"
#include "autosave.h"
#include "drawpure.h"
#include "rendercheck.h"
#include "renderscene.h"
#include "lcwstraw.h"
#include "xstraw.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "campaign.h"
#include "cdfile.h"
#include "cell.h"
#include "command.h"
#include "conquer.h"
#include "crate.hh"
#include "dbgprint.h"
#include "event.h"
#include "gapshroud.h"
#include "globals.h"
#include "ui/hud/uihud.h"
#include "loadscreen.h"
#include "png.h"
#include "goptions.h"
#include "gscreen.h"
#include "inline.h"
#include "playerdisplay.h"
#include "gpudraw.h"
#include "gpulayer.h"
#include "gpumap.h"
#include "hangwatch.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "keybindings.h"
#include "gamewindow.h"
#include "keyboard.h"
#include "loco.h"
#include "phobosdrawrules.h"
#include "phobostechno.h"
#include "movie.h"
#include "logic.h"
#include "fly.h"
#include "hover.h"
#include "jumpjet.h"
#include "teleport.h"
#include "tactical.h"
#include "tiberium.h"
#include "scheme.h"
#include "side.h"
#include "revent.h"
#include "rules.h"
#include "savefile.h"
#include "saveload.h"
#include "savemgr.h"
#include "savever.h"
#include "smudge.h"
#include "syncrechook.h"
#include "scenario.h"
#include "fnv.h"
#include "ramp.hh"
#include "shapeset.h"
#include "script.h"
#include "super.h"
#include "sidebar.h"
#include "_tooltip.h"
#include "cctooltip.h"
#include "sidecounters.h"
#include "superbar.h"
#include "_uicontrol.h"
#include "csf.h"
#include "debugconsole.h"
#include "debugmode.h"
#include "hud.h"
#include "hudart.h"
#include "hudlayout.h"
#include "ui/uitheme.h"
#include "ui/uisettingpreview.h"
#include "linetrail.h"
#include "ambient.h"
#include "suprtype.h"
#include "taskforc.h"
#include "teamtype.h"
#include "terrain.h"
#include "taction.h"
#include "ion.h"
#include "ionblast.h"
#include "lstorm.h"
#include "psydom.h"
#include "lightcon.h"
#include "_convert.h"
#include "trigger.h"
#include "trigtype.h"
#include "tag.h"
#include "tagtype.h"
#include "tevent.h"
#include "tracker.h"
#include "need.hh"
#include "reinf.h"
#include "team.h"
#include "overlay.h"
#include "overtype.h"
#include "smudtype.h"
#include "terrtype.h"
#include "vein.h"
#include "alphashp.h"
#include "anim.h"
#include "voc.h"
#include "uicontrol.h"
#include "unit.h"
#include "viewzoom.h"
#include "modsync.h"
#include "mods.h"
#include "msgloop.h"
#include "vidscale.h"
#include "video.h"
#include "bgfxbackend.h"
#include "gamedirs.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"
#include "loaddlg.h"
#include "hexformat.h"
#include "littleendian.h"
#include "theme.h"
#include "_rect.h"
#include "vox.h"
#include "_voxel.h"
#include "_vanim.h"
#include "vanim.h"
#include "vanimtype.h"
#include "voxlib.h"
#include "motlib.h"
#include "mixfile.h"
#include "mouse.h"
#include "_pk.h"
#include "particle.h"
#include "ptype.h"
#include "partsys.h"
#include "psystype.h"
#include "pcx.h"
#include "planning.h"
#include "preview.h"
#include "ui/dev/uiperfoverlay.h"
#include "ui/rml/rmlimage.h"
#include "ui/screens/waitbox/uiwaitbox.h"
#include "unittype.h"
#include "light.h"
#include "warhead.h"
#include "_warhead.h"
#include "radbeam.h"
#include "rawfile.h"
#include "armortypes.h"
#include "cameopcx.h"
#include "empulse.h"
#include "mapgen.h"
#include "matchtime.h"
#include "strutil.h"
#include "emissive.h"
#include "surface.h"
#include "dsurface.h"
#include "packcontent.h"
#include "truecolour.h"
#include "weapon.h"
#include "waypoint.h"
#include "watchhud.h"
#include "watchlive.h"
#include "watchstats.h"
#include "watchview.h"
#include "ui/uiscript.h"
#include "windowevent.hh"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <crtdbg.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>


// Where the pointer rests, in window pixels.
static int Pointer_X = 200;
static int Pointer_Y = 200;

// What each house has finished producing: units, infantry, aircraft and structures.
struct ProducedTallyStruct {
	int Count[4];
};
static std::map<HouseClass const *, ProducedTallyStruct> Produced_Tally;

// The folder of the script being read, absolute and ending in a separator. Empty before a script is read.
static std::string AutoTest_Script_Folder;
namespace { static bool Load_Input_Ini(char const * label, std::string const & argument, CCINIClass & ini); }

// The folder of a script file as an absolute path with a trailing separator; empty when that cannot be worked out.
static std::string AutoTest_Folder_Of(char const * filename)
{
	std::error_code error;
	std::string folder = std::filesystem::absolute(filename, error).parent_path().string();
	if (error) {
		return std::string();
	}
	return Terminate_Path(folder);
}

// A path that a step reads from disk: a relative one is taken from the script's folder, a rooted one is kept as written.
std::string AutoTest_Input_Path(std::string const & path)
{
	std::filesystem::path const given(path);
	if (AutoTest_Script_Folder.empty() || given.has_root_name() || given.has_root_directory()) {
		return path;
	}
	return AutoTest_Script_Folder + path;
}

void AutoTest_Note_Built(HouseClass const * house, int rtti)
{
	int slot = -1;
	if (rtti == RTTI_UNIT) slot = 0;
	else if (rtti == RTTI_INFANTRY) slot = 1;
	else if (rtti == RTTI_AIRCRAFT) slot = 2;
	else if (rtti == RTTI_BUILDING) slot = 3;
	if (slot >= 0) {
		Produced_Tally[house].Count[slot]++;
	}
}


namespace {

struct StepType
{
	int Frame;
	std::string Command;
	std::string Argument;
	int X;
	int Y;
	// The line as written, without trailing white space, for the wait messages.
	std::string Line;
	// The words of Line from Line_Words, split once at load so a step does not split its line again.
	std::vector<std::string> Words;

	// The argument as a decimal number, 0 when it does not start with one, as std::atoi reads it.
	int Argument_Int(void) const {return(std::atoi(Argument.c_str()));}
	// The cell with the argument as x and X as y, for steps whose line is "<x> <y>" after the command.
	Cell Argument_Cell(void) const {return(Cell(Argument_Int(), X));}
};


// The cell of an object's centre, or Cell(-1, -1) when there is no object.
Cell Cell_Or_None(AbstractClass const * object)
{
	return(object != NULL ? object->Center_Coord().As_Cell() : Cell(-1, -1));
}


// The rank a log line writes for an object's veterancy: 2 for elite, 1 for veteran, 0 otherwise.
int Rank_Of(VeterancyClass const & veterancy)
{
	return(veterancy.Rank());
}


bool Active = false;
bool DetailLogging = true;
// The AUTOTEST_LOG lines a run writes before they stop on their own. A long mission's area warheads write a blast line per
// object hit, which would otherwise fill the 64 MB log before the outcome is written; no test comes close to the limit.
constexpr int DETAIL_LINE_BUDGET = 150000;
int DetailLineBudget = DETAIL_LINE_BUDGET;
int DetailLinesLeft = DETAIL_LINE_BUDGET;

// Set by -AUTOTEST-UNCAPPED; the unattended run then plays without the frame limit.
bool Uncapped = false;
// Set by -AUTOTEST-STOP-AFTER-STEPS; the run then ends once the last step has run, for a script that never ends its own game.
bool StopAfterSteps = false;

// The keys a script holds with hold and lets go with release. An unattended run reads the held keys from here,
// so Keyboard->Down sees the keys the script holds.
bool ScriptHeldKeys[256];
std::vector<StepType> Steps;
std::size_t Next = 0;

// Frames between the screenshots of a recording, or 0 when not recording.
int RecordInterval = 0;
// The pictures the film step sends of each game frame, or 0 when not filming, and how many it sent.
int FilmPictures = 0;
unsigned int FilmCount = 0;
int HashInterval = 0;
int StateCRCInterval = 0;
// The frames between the hashcheck step's lines, and the state hash it took at each frame, kept through loads and new games.
int HashCheckInterval = 0;
std::map<int, unsigned int> CheckedHashes;
// The frames played again with the same state hash and with another one.
int CheckedSame = 0;
int CheckedDiffering = 0;

// The type the speed probe logs, empty when it is off, and the frames between its logs (0 logs once).
std::string SpeedProbeType;
int SpeedProbeInterval = 0;

// The types the sample step logs and the frames between its logs, 0 when it is off.
std::vector<std::string> SampleTypes;
int SampleInterval = 0;

// The frames between the sampleprod step's logs, 0 when it is off.
int ProductionSampleInterval = 0;

// The frames between the samplevet step's logs, 0 when it is off.
int VeterancySampleInterval = 0;

// The frames between the samplesuper step's logs, 0 when it is off.
int SuperSampleInterval = 0;

// The frames between the samplebullets step's logs, 0 when it is off.
int BulletSampleInterval = 0;

// The frames between the sampleslaves step's logs, 0 when it is off.
int SlaveSampleInterval = 0;

// The frames between the samplecrates step's logs, 0 when it is off.
int CrateSampleInterval = 0;

// The frames between the sampleai step's logs, 0 when it is off.
int AiSampleInterval = 0;

// The frames between the sampleharvest step's logs, 0 when it is off, and the block of cells whose tiberium it counts.
int HarvestSampleInterval = 0;
Rect HarvestSampleBlock;

// The frames between the sampletrace step's logs, 0 when it is off.
int TraceSampleInterval = 0;
// The frames between the sampletarget step's logs, 0 when it is off.
int TargetSampleInterval = 0;
// The frames between the samplevisible step's logs, 0 when it is off, and the house whose sensors it reports (empty for the local player).
int VisibleSampleInterval = 0;
std::string VisibleObserver;

// What the samplechanges step logs of one object, and what it last logged of each object by object number.
struct ObjectSampleType {
	std::string Type;
	std::string House;
	int X, Y, Z;
	int Health;
	int Mission;
	int Facing, Turret;
	float Experience;
	int Stunned;
	int Cloak;
	int Curtained;

	bool operator == (ObjectSampleType const &) const = default;
};
std::map<int, ObjectSampleType> ChangeSamples;
// The frames between the logs of the samplechanges step, 0 when it is off.
int ChangeSampleInterval = 0;

// The types whose spawns the spawntrack step logs each frame while they return; empty when it is off.
std::vector<std::string> SpawnTrackTypes;

// The type the view keeps centred on, or empty when it stays put.
std::string FollowType;

// The soldier type the soldierwatch step logs on every frame, or empty when it is off.
std::string SoldierWatchType;

// The name loading screen captures are saved under, or empty when none are taken.
std::string LoadShotName;
int LoadShotCount = 0;

// Set by hirestage: the high-resolution loading pictures to put in the user directory while a loading screen looks for them, by file
// name stem and size, and by loadhires: whether the screen's high-resolution check is logged.
struct HiresStageType {
	std::string Stem;
	int Width;
	int Height;
};
std::vector<HiresStageType> HiresStages;
bool LogLoadHires = false;

// Set by loadsteps: each step of the loading notice is logged, and saved as a picture under StepShotName unless it is empty.
bool LogLoadSteps = false;
// Set by typesread: log the type checksums after each scenario's rules are read.
static bool LogTypesRead = false;
std::string StepShotName;
int StepShotCount = 0;

// Set by framedump: every present, or every present at least 1000/fps ms after the last one saved, is saved as <name>-<index>.tga in the
// screenshots folder, and <name>-times.txt lists each file with the ms since the dump began that it was presented.
// FrameDumpFps is -1 while off, 0 for every present.
static int FrameDumpFps = -1;
static std::string FrameDumpName;
static int FrameDumpCount = 0;
static int FrameDumpSkipped = 0;
static unsigned int FrameDumpStart = 0;
static unsigned int FrameDumpLast = 0;
static std::FILE * FrameDumpTimes = nullptr;
// Set by loadpace: each step of the loading notice is held this many ms, presenting frames, so the progress can be filmed.
static unsigned int LoadPaceMs = 0;

// Set by a continuewin step; a won mission then carries on instead of ending the run.
bool ContinueAfterWin = false;
// Set by a continuelose line; a lost game then carries on to its score screen instead of ending the run.
bool ContinueAfterLose = false;
// Set by a keepscore line; the score window then stays open until the script answers it.
bool KeepScore = false;
bool BoxAnswer = false;
// Set when a won or lost game carries on past AutoTest_Game_Over; AutoTest_Post_Win reads it.
bool PostGameContinue = false;
// Set by a requirera2 line; the run then ends if the mission was read without Red Alert 2 house numbering.
bool RequireRA2 = false;
// The files named by requirefile lines; the run ends as skipped when one of them is not installed.
std::vector<std::string> RequiredFiles;

// Frames a wait step waits for its condition when its line gives no timeout.
int const Wait_Default_Timeout = 3000;

// A wait's steps run this many frames after their authored frames. It grows each time a wait ends,
// so a line keeps its spacing from the wait line.
int WaitShift = 0;

// The index of the step whose arguments were last checked, so a wait's problems are logged once.
std::size_t WaitChecked = static_cast<std::size_t>(-1);

// The frame the wait at the front of the script began waiting. A wait whose authored frame has passed
// (steps listed before it ran late) times out from here, not from its authored frame.
int WaitBegan = 0;

// The text a waitlog step waits for, empty while none does, and whether a line has held it since.
std::string WaitText;
bool IsWaitTextSeen = false;

// Whether each trigger spring is logged, and how many times each trigger type has sprung this run.
bool TriggerLog = false;
std::map<TriggerTypeClass const *, int> TriggerSprings;

// Where the script stands: the next step, the waits so far and how often each trigger has sprung, by the trigger type's ID.
struct ScriptPlaceType {
	std::size_t Next = 0;
	int WaitShift = 0;
	std::size_t WaitChecked = 0;
	int WaitBegan = 0;
	// The sidebar tab in view, which a save leaves out and a later click on a cameo needs.
	int Tab = 0;
	std::map<std::string, int> Springs;
};

// A savetrip line: play is saved at the frame, goes on for the span, and is played again from the save.
struct SaveTripType {
	enum class PhaseType {WAITING, PLAYED, LOADING, AGAIN};

	std::string Name;
	int Frame = 0;
	int Span = 0;
	int ExtraDump = 0;
	PhaseType Phase = PhaseType::WAITING;
	bool IsResumed = false;
	ScriptPlaceType Place;
	std::vector<SimStateHash> Hashes;
	int Differing = 0;
	int FirstDiffering = 0;
	bool IsTargetsOnly = false;
};
std::deque<SaveTripType> SaveTrips;
// Set by a "matchload" line: the script goes on once the match's save is loaded.
bool IsMatchLoadAwaited = false;
// Set by "savetrip quit": the run ends once every savetrip is done.
bool QuitAfterSaveTrips = false;

// How many springs of one trigger type are written to the log. waittrigger and triggercoverage count them all.
int const MAX_LOGGED_SPRINGS = 10000;


// The first type in the list whose name matches, ignoring case, or NULL.
template<class T>
static TechnoTypeClass const * Find_Type_In(DynamicVectorClass<T *> const & types, std::string const & name)
{
	for (int index = 0; index < types.Count(); index++) {
		if (stricmp(types[index]->Name(), name.c_str()) == 0) return(types[index]);
	}
	return(NULL);
}


// Buildings are searched first, then units, infantry and aircraft; a name that two kinds share resolves to the first.
TechnoTypeClass const * Find_Type(std::string const & name)
{
	TechnoTypeClass const * type = Find_Type_In(BuildingTypes, name);
	if (type == NULL) type = Find_Type_In(UnitTypes, name);
	if (type == NULL) type = Find_Type_In(InfantryTypes, name);
	if (type == NULL) type = Find_Type_In(AircraftTypes, name);
	return(type);
}


// The place in Houses of the person the steps act as, or -1 for the local player (seat step).
static int SeatHouse = -1;


// While a step runs, the local player is the house the seat step named, so its orders are that person's. A step can load a
// game, which replaces every house and sets the player itself, so the scope keeps the places of the houses.
class SeatScope
{
	public:
		SeatScope(void) : Player(Houses.ID(PlayerPtr)), Seat(SeatHouse < Houses.Count() ? SeatHouse : -1)
		{
			if (Seat >= 0) PlayerPtr = Houses[Seat];
		}
		~SeatScope(void)
		{
			if (Seat >= 0 && Player >= 0 && Player < Houses.Count() && Houses.ID(PlayerPtr) == Seat) PlayerPtr = Houses[Player];
		}
		SeatScope(SeatScope const &) = delete;
		SeatScope & operator = (SeatScope const &) = delete;

	private:
		int Player;
		int Seat;
};


// Whether the object belongs to the player's own house.
static bool Is_Player_Object(TechnoClass const * techno)
{
	return(techno->House == PlayerPtr);
}


// Whether the object belongs to the player's house or to a house the map marks PlayerControl=yes.
static bool Is_Player_Or_Control_Object(TechnoClass const * techno)
{
	return(techno->House == PlayerPtr || techno->House->Is_Player_Control());
}


// Whether the object belongs to the player's own house and is of the type with that ID, on the map or not.
static bool Is_Player_Object_Named(TechnoClass const * techno, std::string const & name)
{
	return(Is_Player_Object(techno) && stricmp(techno->TClass->Name(), name.c_str()) == 0);
}


// Whether the object is on the map, belongs to the player's own house and is of the type with that ID.
// A house the map marks PlayerControl=yes does not count here.
static bool Is_Player_Techno_Named(TechnoClass const * techno, std::string const & name)
{
	return(!techno->IsInLimbo && Is_Player_Object_Named(techno, name));
}


// Whether the object is of the type with that ID, whoever owns it and on the map or not.
static bool Is_Techno_Named(TechnoClass const * techno, std::string const & name)
{
	return(stricmp(techno->TClass->Name(), name.c_str()) == 0);
}


// Whether the object is on the map and is of the type with that ID, whoever owns it.
static bool Is_Techno_On_Map_Named(TechnoClass const * techno, std::string const & name)
{
	return(!techno->IsInLimbo && Is_Techno_Named(techno, name));
}


// Whether the object is on the map, belongs to the player's own house and stands in the cell.
static bool Is_Player_Techno_At(TechnoClass const * techno, Cell const & cell)
{
	return(Is_Player_Object(techno) && !techno->IsInLimbo && techno->Get_Cell() == cell);
}


// Whether the soldier or vehicle is on the map, is of the type with that ID, and belongs to the player's house or to a
// house the map marks PlayerControl=yes.
static bool Is_Player_Or_Control_Foot_Named(TechnoClass const * techno, std::string const & name)
{
	return(techno->Is_Foot() && Is_Player_Or_Control_Object(techno) && !techno->IsInLimbo && stricmp(techno->TClass->Name(), name.c_str()) == 0);
}


// Runs the action on every techno the filter accepts, in list order. The count is read again on every pass, so
// an action that adds or removes technos is handled as the hand-written loops did. Each step supplies its own filter.
template<class Filter, class Action>
static void For_Technos(Filter filter, Action action)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (filter(techno)) {
			action(techno);
		}
	}
}


// Runs the action on every pair of technos where the outer one passes the outer filter and the other one passes the
// pair filter, in list order. The pair filter is given both technos. A techno is never paired with itself.
template<class OuterFilter, class PairFilter, class Action>
static void For_Techno_Pairs(OuterFilter outer_filter, PairFilter pair_filter, Action action)
{
	For_Technos(
		outer_filter,
		[&](TechnoClass * techno) {
			For_Technos(
				[&](TechnoClass * other) {return(other != techno && pair_filter(techno, other));},
				[&](TechnoClass * other) {action(techno, other);});
		});
}


// Runs the action on every building on the map, of any owner, whose type has that ID, in list order.
template<class Action>
static void For_Placed_Buildings_Named(std::string const & name, Action action)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (!building->IsInLimbo && stricmp(building->Class->Name(), name.c_str()) == 0) {
			action(building);
		}
	}
}


template<class T>
void For_Player_Objects(DynamicVectorClass<T *> & list, std::string const & name, void (*action)(T *))
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		// A house the map marks PlayerControl=yes takes orders as the player's own do, so its objects count too.
		if (object != NULL && Is_Player_Or_Control_Object(object) && !object->IsInLimbo && stricmp(object->TClass->Name(), name.c_str()) == 0) {
			action(object);
		}
	}
}


// Whether one of the player's objects of that type is on the map within radius cells of the cell,
// measured as a straight line between the two cells.
template<class T>
bool Player_Object_Within(DynamicVectorClass<T *> & list, std::string const & name, Cell const & cell, int radius)
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		if (object == NULL || object->IsInLimbo || !Is_Player_Or_Control_Object(object) || stricmp(object->TClass->Name(), name.c_str()) != 0) {
			continue;
		}
		Cell const at = object->Get_Cell();
		int const dx = at.X - cell.X;
		int const dy = at.Y - cell.Y;
		if (dx * dx + dy * dy <= radius * radius) {
			return(true);
		}
	}
	return(false);
}


// Whether other people's copies of the game take part. Their orders then go through the event queue, as a
// player's orders do, so every copy applies them. Direct state changes would leave the other copies behind.
bool Network_Game(void)
{
	return(Session.Type == GAME_IPX || Session.Type == GAME_INTERNET);
}


// Gives the objects of that type in one list that the player can select a mission as a queued event, as a click's
// order is given. These include the objects of a house the map marks PlayerControl=yes.
template<class T>
void Queue_Player_Missions(DynamicVectorClass<T *> & list, std::string const & name, MissionType mission, AbstractClass * target, AbstractClass * destination)
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		if (object != NULL && Is_Player_Or_Control_Object(object) && !object->IsInLimbo && stricmp(object->TClass->Name(), name.c_str()) == 0) {
			object->Player_Assign_Mission(mission, target, destination);
		}
	}
}


// Selects the player's objects of the type, in every list, and leaves the current selection in place.
static void Select_Add_Type(std::string const & name)
{
	For_Player_Objects<UnitClass>(Units, name, [](UnitClass * object) {object->Select();});
	For_Player_Objects<InfantryClass>(Infantry, name, [](InfantryClass * object) {object->Select();});
	For_Player_Objects<BuildingClass>(Buildings, name, [](BuildingClass * object) {object->Select();});
	For_Player_Objects<AircraftClass>(Aircraft, name, [](AircraftClass * object) {object->Select();});
}


void Select_Type(std::string const & name)
{
	Unselect_All();
	Select_Add_Type(name);
}


// Whether the player can place the building type on the cell now: the cell is on the local radar and passes both placement checks.
static bool Placement_Legal(BuildingTypeClass const * building, Cell const & cell)
{
	// An upgrade goes onto a structure, as the placement click checks it.
	if (!building->PowersUpBuilding.empty()) {
		BuildingClass const * const host = Map[cell].Cell_Building();
		return(host != NULL && host->Can_Upgrade(building, PlayerPtr));
	}
	return(Map.In_Local_Radar(cell) && building->Legal_Placement(cell, PlayerPtr)
		&& Map.Passes_Proximity_Check(building, PlayerPtr->Class->House, building->Occupy_List(true), cell));
}


// Queues the player's PLACE event for the building type on the cell.
static void Queue_Place(BuildingTypeClass const * building, Cell const & cell)
{
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PLACE, RTTI_BUILDINGTYPE, building->Fetch_Heap_ID(), cell));
}


// The first cell around the player's first construction yard where the structure can legally go, searched in growing rings.
// A mission that gives the player a stand-in base building without a yard flag (a placement-only dummy) is searched around that building instead.
static bool Near_Yard_Cell(BuildingTypeClass const * building, Cell & found)
{
	Cell center;
	if (PlayerPtr->ConYards.Count() > 0) {
		center = PlayerPtr->ConYards[0]->Get_Cell();
	} else {
		BuildingClass const * base = NULL;
		for (int index = 0; index < Buildings.Count() && base == NULL; index++) {
			BuildingClass const * candidate = Buildings[index];
			if (candidate->IsActive && !candidate->IsInLimbo && candidate->House == PlayerPtr && candidate->Class->IsBase) base = candidate;
		}
		if (base == NULL) return(false);
		center = base->Get_Cell();
	}
	for (int radius = 1; radius < 24; radius++) {
		for (int dy = -radius; dy <= radius; dy++) {
			for (int dx = -radius; dx <= radius; dx++) {
				if (std::abs(dx) != radius && std::abs(dy) != radius) continue;
				Cell const cell = center + Cell(dx, dy);
				if (!Placement_Legal(building, cell)) continue;
				found = cell;
				return(true);
			}
		}
	}
	return(false);
}


static void Place_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	TechnoTypeClass const * type = Find_Type(name);
	if (type != NULL && type->Fetch_RTTI() != RTTI_BUILDINGTYPE) {
		// A finished vehicle, aircraft or infantry leaves its factory on the sidebar's no-cell placement.
		RTTIType const kind = type->Fetch_RTTI() == RTTI_UNITTYPE ? RTTI_UNIT : type->Fetch_RTTI() == RTTI_AIRCRAFTTYPE ? RTTI_AIRCRAFT : RTTI_INFANTRY;
		DebugString("AUTOTEST place %s: leaves its factory\n", name.c_str());
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PLACE, kind, type->Fetch_Heap_ID(), CELL_NONE));
		return;
	}
	if (type == NULL || type->Fetch_RTTI() != RTTI_BUILDINGTYPE) {
		DebugString("AUTOTEST place %s: no structure type\n", name.c_str());
		return;
	}

	BuildingTypeClass const * building = (BuildingTypeClass const *)type;
	Cell cell;
	if (Near_Yard_Cell(building, cell)) {
		DebugString("AUTOTEST place %s at %d,%d\n", name.c_str(), cell.X, cell.Y);
		Queue_Place(building, cell);
		return;
	}
	DebugString("AUTOTEST place %s: no legal cell found\n", name.c_str());
}


// Queues the placement event for a finished structure on the given cell, as Place does for the cell it finds.
static void Placeat_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	int const x = step.X;
	int const y = step.Y;
	TechnoTypeClass const * type = Find_Type(name);
	if (type == NULL || type->Fetch_RTTI() != RTTI_BUILDINGTYPE) {
		DebugString("AUTOTEST placeat %s: no structure type\n", name.c_str());
		return;
	}
	BuildingTypeClass const * building = (BuildingTypeClass const *)type;
	Cell const cell(x, y);
	bool const legal = Placement_Legal(building, cell);
	DebugString("AUTOTEST placeat %s at %d,%d: %s\n", name.c_str(), x, y, legal ? "queued" : "not legal");
	if (legal) {
		Queue_Place(building, cell);
	}
}


// Returns false, after logging the refusal, when the game's placement check fails for the foundation that a building
// type would cover at cell and a structure stands on one of its cells. A unit or terrain alone does not refuse.
bool Footprint_Free(char const * command, TechnoTypeClass const * type, Cell const & cell, HouseClass * house)
{
	if (type->Fetch_RTTI() != RTTI_BUILDINGTYPE) return(true);
	BuildingTypeClass const * building = (BuildingTypeClass const *)type;
	if (building->Legal_Placement(cell, house)) return(true);
	// An upgrade goes onto the structure it powers up, which Unlimbo then installs it in.
	BuildingClass const * host = Map[cell].Cell_Building();
	if (!building->PowersUpBuilding.empty() && host != NULL && building->Is_Upgrade_For(*host->Class)) return(true);
	for (Cell const * offset = building->Occupy_List(true); *offset != REFRESH_EOL; offset++) {
		Cell const covered = cell + *offset;
		BuildingClass const * other = Map[covered].Cell_Building();
		if (other != NULL) {
			DebugString("AUTOTEST %s %s at %d,%d: refused: footprint overlaps %s at %d,%d\n", command, type->Name(), cell.X, cell.Y, other->Class->Name(), covered.X, covered.Y);
			return(false);
		}
	}
	return(true);
}


// Creates an object of the type for the owner and puts it on the cell facing north, as the scenario reader does,
// without the runtime placement tests. Returns NULL when the object could not be created or placed.
static TechnoClass * Place_New(TechnoTypeClass const * type, HouseClass * owner, Cell const & cell)
{
	TechnoClass * object = static_cast<TechnoClass *>(type->Create_One_Of(owner));
	bool placed;
	{
		ScenarioInitScope const scope;
		placed = object != NULL && object->Unlimbo(Map[cell].Center_Coord(), DIR_N);
	}
	return(placed ? object : NULL);
}


enum CreateOutcome {
	CREATE_REFUSED,		// The footprint check failed and logged its own reason.
	CREATE_FAILED,
	CREATE_PLACED
};


// Places a new object of the type for the owner once the footprint check passes, and puts it on Guard
// when guard is set. The caller logs CREATE_PLACED and CREATE_FAILED.
static CreateOutcome Create_Step_Object(char const * command, TechnoTypeClass const * type, HouseClass * owner, Cell const & cell, bool guard)
{
	if (!Footprint_Free(command, type, cell, owner)) {
		return(CREATE_REFUSED);
	}
	TechnoClass * object = Place_New(type, owner, cell);
	if (object == NULL) {
		return(CREATE_FAILED);
	}
	if (guard) {
		object->Assign_Mission(MISSION_GUARD);
	}
	return(CREATE_PLACED);
}


// Moves the pointer to a window pixel as the mouse does, and returns the move event for a press at the same pixel.
static WindowEvent Move_Pointer(int x, int y)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_MOUSE_MOVE;
	event.X = x;
	event.Y = y;
	Pointer_X = event.X;
	Pointer_Y = event.Y;
	Game_Window_Handle_Event(event);
	return(event);
}


void Move(std::string const & name, int x, int y)
{
	Select_Type(name);
	Cell const cell(x, y);
	PlanningRecordScope const recording(Map.IsPlanningMode);
	Queue_Player_Missions(Units, name, MISSION_MOVE, NULL, &Map[cell]);
	Queue_Player_Missions(Infantry, name, MISSION_MOVE, NULL, &Map[cell]);
	Queue_Player_Missions(Aircraft, name, MISSION_MOVE, NULL, &Map[cell]);
}


// moveonto <TypeID> x y: a forced move of the player's objects of that type onto the first object on that cell, which is
// their destination itself, as a click on it gives.
static void Moveonto_Step(StepType const & step)
{
	ObjectClass * const target = Map[Cell(step.X, step.Y)].Cell_Occupier();
	DebugString("AUTOTEST   moveonto %s -> %s\n", step.Argument.c_str(), target != NULL ? target->Class_Of()->Name() : "(none)");
	if (target == NULL) {
		return;
	}
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {techno->Player_Assign_Mission(MISSION_MOVE, NULL, target);});
}


void Order(std::string const & name, int x, int y)
{
	Cell const cell(x, y);
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, name));},
		[&](TechnoClass * techno) {techno->Player_Assign_Mission(MISSION_MOVE, NULL, &Map[cell]);});
}


void Computer_Move(std::string const & name, int x, int y)
{
	Cell const cell(x, y);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Foot() && techno->House != PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), name.c_str()) == 0) {
			FootClass * foot = static_cast<FootClass *>(techno);
			foot->Assign_Destination(&Map[cell]);
			foot->Assign_Mission(MISSION_MOVE);
		}
	}
}


// idle <TypeID>: calls Enter_Idle_Mode on every object of that type, of any house, and logs its mission before and after.
static void Idle_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0);},
		[&](TechnoClass * techno) {
			MissionType const before = techno->Get_Mission();
			techno->Enter_Idle_Mode();
			DebugString("AUTOTEST   idle %s cell %d,%d mission %s then %s ammo %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(before), MissionClass::Mission_Name(techno->Get_Mission()), techno->Ammo);
		});
}


// givemission <TypeID> <Mission> (an underscore stands for a space): queues the mission (Assign_Mission) on every object of that type, of any house, and logs its mission before and after and its queued mission.
static void Givemission_Step(StepType const & step)
{
	// An underscore in the mission name stands for a space, as in Area_Guard.
	std::string name = step.Words.size() > 3 ? step.Words[3] : "";
	std::replace(name.begin(), name.end(), '_', ' ');
	MissionType const mission = MissionClass::Mission_From_Name(name.c_str());
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0);},
		[&](TechnoClass * techno) {
			MissionType const before = techno->Get_Mission();
			techno->Assign_Mission(mission);
			DebugString("AUTOTEST   givemission %s %s cell %d,%d mission %s then %s queued %s\n", techno->TClass->Name(), MissionClass::Mission_Name(mission), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(before), MissionClass::Mission_Name(techno->CurrentMission), MissionClass::Mission_Name(techno->MissionQueue));
		});
}


/// <summary>
/// Puts the computer players' foot objects of that type on the hunt mission, with no target or destination.
/// </summary>
static void Hunt_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Foot() && techno->House != PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), name.c_str()) == 0) {
			FootClass * foot = static_cast<FootClass *>(techno);
			foot->Assign_Target(NULL);
			foot->Assign_Destination(NULL);
			foot->Assign_Mission(MISSION_HUNT);
			if (foot->Ready_To_Commence()) {
				foot->Commence();
			}
		}
	}
}


/// <summary>
/// Puts the player's foot objects of that type on the repair mission, as a harvester with nothing to do is put on it,
/// so UnitClass::Do_MISSION_REPAIR runs its depot search.
/// </summary>
static void Repairmission_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, name));},
		[](TechnoClass * techno) {
			FootClass * foot = static_cast<FootClass *>(techno);
			foot->Assign_Mission(MISSION_REPAIR);
		});
}


// harvestmission <TypeID>: puts the player's foot objects of that type on the Harvest mission, as a harvester placed by a map starts.
static void Harvestmission_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, name));},
		[](TechnoClass * techno) {
			static_cast<FootClass *>(techno)->Assign_Mission(MISSION_HARVEST);
		});
}


// canmove <TypeID>: writes whether each of the player's objects of that type on the map takes a move order from the
// player (TechnoClass::Can_Player_Move).
static void Canmove_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST   canmove %s at %d,%d: %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->Can_Player_Move());
		});
}


/// <summary>
/// Queues the Stop command's idle event for the player's objects of that type that can move or fire.
/// </summary>
static void Stop_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	int sent = 0;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, name) && (techno->Can_Player_Move() || techno->Can_Player_Fire()));},
		[&](TechnoClass * techno) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::IDLE, TargetClass(techno)));
			sent++;
		});
	DebugString("AUTOTEST stop %s: sent to %d\n", name.c_str(), sent);
}


BuildingClass * Nearest_Enemy_Building(void)
{
	if (PlayerPtr->ConYards.Count() == 0) return(NULL);
	Coord const home = PlayerPtr->ConYards[0]->Center_Coord();

	BuildingClass * best = NULL;
	int bestdistance = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		// Only a house that has a base counts; this leaves out the map's civilian and neutral structures.
		if (building->IsInLimbo || building->House == NULL || building->House->Is_Ally(PlayerPtr) || building->House->ConYards.Count() == 0) continue;
		int const distance = ::Distance(home, building->Center_Coord());
		if (best == NULL || distance < bestdistance) {
			best = building;
			bestdistance = distance;
		}
	}
	return(best);
}


static void Attack_Step(StepType const & step)
{
	std::string const & name = step.Argument;
	BuildingClass * target = Nearest_Enemy_Building();
	if (target == NULL) {
		DebugString("AUTOTEST attack: no enemy structure\n");
		return;
	}
	DebugString("AUTOTEST attack %s -> %s at %d,%d\n", name.c_str(), target->Class->Name(), target->Get_Cell().X, target->Get_Cell().Y);

	Select_Type(name);
	PlanningRecordScope const recording(Map.IsPlanningMode);
	Queue_Player_Missions(Units, name, MISSION_ATTACK, target, NULL);
	Queue_Player_Missions(Infantry, name, MISSION_ATTACK, target, NULL);
	Queue_Player_Missions(Aircraft, name, MISSION_ATTACK, target, NULL);
}


bool Strike_Side_Allows(bool naval, std::string const & side)
{
	if (side == "land") return !naval;
	if (side == "naval") return naval;
	return true;
}


// Without an attacker type every armed unit of the player's own house attacks; with one, only objects of that type from the player's
// house or a PlayerControl house do.
bool Strike_Attacker_Allows(TechnoClass const * techno, std::string const & attacker)
{
	if (attacker.empty()) return(Is_Player_Object(techno));
	return(Is_Player_Or_Control_Object(techno) && stricmp(techno->TClass->Name(), attacker.c_str()) == 0);
}


// Is the object of the named type? * stands for any type the house counts as owned, which is what the destroyed-house events read, and
// for any structure with soldiers in it, who count too.
static bool Is_Strike_Type(TechnoClass * techno, std::string const & name)
{
	if (name != "*") return(stricmp(techno->TClass->Name(), name.c_str()) == 0);
	if (techno->RTTI == RTTI_BUILDING && static_cast<BuildingClass *>(techno)->Occupants.Count() > 0) return(true);
	return(!techno->TClass->IsInsignificant && !techno->TClass->IsDontScore && !techno->TClass->IsImmune);
}


// The nearest live object of the type within radius cells of the cell, whoever owns it except the player and its allies.
// With friends, theirs count too. A type of * stands for any type that is not Insignificant, DontScore or Immune, and for any
// structure with soldiers in it.
TechnoClass * Strike_Target(std::string const & name, int x, int y, int radius, bool friends = false)
{
	TechnoClass * target = NULL;
	int bestdistance = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->IsInLimbo || !techno->IsActive) continue;
		if (!friends && (techno->House == PlayerPtr || techno->House->Is_Ally(PlayerPtr))) continue;
		if (!Is_Strike_Type(techno, name)) continue;
		Cell const cell = techno->Get_Cell();
		int const dx = cell.X - x;
		int const dy = cell.Y - y;
		int const distance = dx * dx + dy * dy;
		if (distance > radius * radius) continue;
		if (target == NULL || distance < bestdistance) {
			target = techno;
			bestdistance = distance;
		}
	}
	return(target);
}


// The attack order a click gives. A network game queues it as an event, so every copy applies it.
static void Give_Attack_Order(TechnoClass * techno, AbstractClass * target, bool network)
{
	if (network) {
		techno->Player_Assign_Mission(MISSION_ATTACK, target);
	} else {
		techno->Assign_Target(target);
		techno->Assign_Mission(MISSION_ATTACK);
	}
}


// strikeobj: the nearest live object of the type within radius cells of the cell is the target,
// whoever owns it except the player and its allies. Every armed unit and infantry the player owns
// is ordered to attack it, and aircraft of the attacker type when one is named. A target that moves stays the target, and an object that dies is
// replaced by the next strikeobj line.
void Strike_Object(std::string const & name, int x, int y, int radius, std::string const & side, std::string const & attacker)
{
	if (side != "" && side != "all" && side != "land" && side != "naval") {
		DebugString("AUTOTEST strikeobj %s: side must be land, naval or all, not %s\n", name.c_str(), side.c_str());
		return;
	}
	TechnoClass * target = Strike_Target(name, x, y, radius);
	if (target == NULL) {
		DebugString("AUTOTEST strikeobj %s near %d,%d: no live target within %d cells\n", name.c_str(), x, y, radius);
		return;
	}

	int orders = 0;
	bool const network = Network_Game();
	PlanningRecordScope const recording(Map.IsPlanningMode);
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * unit = Units[index];
		if (Strike_Attacker_Allows(unit, attacker) && !unit->IsInLimbo && unit->Is_Weapon_Equipped() && Strike_Side_Allows(unit->TClass->IsNaval, side)) {
			Give_Attack_Order(unit, target, network);
			orders++;
		}
	}
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * infantry = Infantry[index];
		if (Strike_Attacker_Allows(infantry, attacker) && !infantry->IsInLimbo && infantry->Is_Weapon_Equipped() && Strike_Side_Allows(infantry->TClass->IsNaval, side)) {
			Give_Attack_Order(infantry, target, network);
			orders++;
		}
	}
	// Aircraft attack only when the line names their type.
	for (int index = 0; index < Aircraft.Count() && !attacker.empty(); index++) {
		AircraftClass * aircraft = Aircraft[index];
		if (Strike_Attacker_Allows(aircraft, attacker) && !aircraft->IsInLimbo && aircraft->Is_Weapon_Equipped()) {
			Give_Attack_Order(aircraft, target, network);
			orders++;
		}
	}
	DebugString("AUTOTEST strikeobj %s -> %s at %d,%d: %d orders\n", name.c_str(), target->TClass->Name(), target->Get_Cell().X, target->Get_Cell().Y, orders);
}


// Calls Scatter on the object and returns how many numbers the random generator handed out for it.
static int Scatter_And_Count_Draws(FootClass & foot, Coord const & threat, bool forced, bool nokidding)
{
	int const before = Scen->RandomNumber.Index_1();
	foot.Scatter(threat, forced, nokidding);
	return((Scen->RandomNumber.Index_1() - before + Random2Class::TABLE_SIZE) % Random2Class::TABLE_SIZE);
}


// scatter: Scatter is called on each live soldier or vehicle of the type with the given threat, and the result is written.
// Frames before and after the call show where it sent the object.
void Scatter_Objects(std::string const & name, int x, int y, bool forced, bool nokidding)
{
	Coord const threat = x == -1 ? COORD_NONE : Cell(x, y).As_Coord();
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * soldier = Infantry[index];
		if (soldier->IsInLimbo || !soldier->IsActive || soldier->Strength <= 0 || stricmp(soldier->Class->Name(), name.c_str()) != 0) continue;
		Coord const from = soldier->PositionCoord;
		int const draws = Scatter_And_Count_Draws(*soldier, threat, forced, nokidding);
		Cell const nav = Cell_Or_None(soldier->NavCom);
		DebugString("AUTOTEST   scatter %s of %s at %d,%d (%d,%d) do %d threat %d,%d forced %d nokidding %d: mission %s nav %d,%d draws %d\n", soldier->Class->Name(), soldier->House->Class->Name(), soldier->Get_Cell().X, soldier->Get_Cell().Y,
			from.X & 255, from.Y & 255, (int)soldier->Doing, x, y, (int)forced, (int)nokidding, MissionClass::Mission_Name(soldier->Get_Mission()), nav.X, nav.Y, draws);
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * unit = Units[index];
		if (unit->IsInLimbo || !unit->IsActive || unit->Strength <= 0 || stricmp(unit->Class->Name(), name.c_str()) != 0) continue;
		Cell const from = unit->Get_Cell();
		int const powered = unit->Locomotion->Is_Powered();
		int const teleports = Locomotion_Class_ID(unit->Locomotion.get()) == ClassID_TeleportLocomotion;
		int const deployed = unit->IsSimpleDeployed || unit->SimpleDeployFrame != -1;
		int const draws = Scatter_And_Count_Draws(*unit, threat, forced, nokidding);
		Cell const nav = Cell_Or_None(unit->NavCom);
		DebugString("AUTOTEST   scatter %s of %s at %d,%d teleports %d deployed %d powered %d threat %d,%d forced %d nokidding %d: mission %s nav %d,%d draws %d\n", unit->Class->Name(), unit->House->Class->Name(), from.X, from.Y,
			teleports, deployed, powered, x, y, (int)forced, (int)nokidding, MissionClass::Mission_Name(unit->Get_Mission()), nav.X, nav.Y, draws);
	}
}


static void Enemies_Step(StepType const &)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * object = Buildings[index];
		if (object->House == PlayerPtr || object->IsInLimbo) continue;
		DebugString("AUTOTEST   enemy building %s house %s cell %d,%d strength %d\n", object->Class->Name(), object->House->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y, object->Strength);
	}
	int units = 0;
	int infantry = 0;
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * unit = Units[index];
		if (unit->House == PlayerPtr) continue;
		units++;
		Cell const tar = Cell_Or_None(unit->TarCom);
		DebugString("AUTOTEST   enemy unit %s cell %d,%d height %d layer %d strength %d berzerk %d tar %d,%d\n", unit->Class->Name(), unit->Get_Cell().X, unit->Get_Cell().Y, unit->HeightAGL, (int)unit->In_Which_Layer(), unit->Strength, (int)unit->IsBerzerk, tar.X, tar.Y);
	}
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * soldier = Infantry[index];
		if (soldier->House == PlayerPtr) continue;
		infantry++;
		Cell const nav = Cell_Or_None(soldier->NavCom);
		DebugString("AUTOTEST   enemy infantry %s cell %d,%d strength %d mission %s nav %d,%d limbo %d\n", soldier->Class->Name(), soldier->Get_Cell().X, soldier->Get_Cell().Y, soldier->Strength, MissionClass::Mission_Name(soldier->Get_Mission()), nav.X, nav.Y, (int)soldier->IsInLimbo);
	}
	DebugString("AUTOTEST   enemy units %d infantry %d\n", units, infantry);
}


// Writes each house's base IQ (Control.IQ, the map's IQ= value) and effective IQ, and whether each [IQ] gate is open.
static void Iq_Step(StepType const &)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		DebugString("AUTOTEST iq house %d %s human %d control %d effective %d paranoid %d basebuild %d difficulty %d"
			" sw %d repairsell %d sellback %d production %d harvester %d guardarea %d crush %d scatter %d contentscan %d\n",
			index, house->Class->Name(), (int)house->Is_Human_Player(), house->Control.IQ, house->IQ, (int)house->IsParanoid,
			(int)house->IsBaseBuilding, (int)house->Difficulty,
			(int)(Session.Type != GAME_NORMAL || house->IQ >= Rule->IQSuperWeapons),
			(int)(house->IQ >= Rule->IQRepairSell), (int)(house->Control.IQ >= Rule->IQSellBack),
			(int)(house->IQ >= Rule->IQProduction), (int)(house->IQ >= Rule->IQHarvester),
			(int)(house->IQ >= Rule->IQGuardArea), (int)(house->IQ >= Rule->IQCrush),
			(int)(house->IQ >= Rule->IQScatter), (int)(house->IQ >= Rule->IQContentScan));
	}
}


static void Dump_Step(StepType const &)
{
	DebugString("AUTOTEST dump frame %d credits %d power %d drain %d\n", Frame, PlayerPtr->Available_Money(), PlayerPtr->Power, PlayerPtr->Drain);
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * object = Buildings[index];
		if (object->House != PlayerPtr) continue;
		DebugString("AUTOTEST   building %s cell %d,%d strength %d curtain %d mission %s silo %d\n", object->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y, object->Strength, (int)object->IronCurtainTimer, MissionClass::Mission_Name(object->Get_Mission()), (int)object->Class->IsNukeSilo);
		if (object->Class->IsGattling) {
			DebugString("AUTOTEST     gattling stage %d value %d turret frame %d\n", object->CurrentGattlingStage, object->GattlingValue, object->TurretAnimFrame);
		}
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * object = Units[index];
		if (object->House != PlayerPtr) continue;
		Cell const nav = Cell_Or_None(object->NavCom);
		Cell const tar = Cell_Or_None(object->TarCom);
		ClassID const loco = Locomotion_Class_ID(object->Locomotion.get());
		DebugString("AUTOTEST   unit %s cell %d,%d mission %s status %d nav %d,%d tar %d,%d strength %d moving %d limbo %d loco %08X typeloco %08X speed %d load %d%% ore %d curtain %d\n", object->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y, MissionClass::Mission_Name(object->Get_Mission()), object->Status, nav.X, nav.Y, tar.X, tar.Y, object->Strength, (int)object->Locomotion->Is_Moving(), (int)object->IsInLimbo, (unsigned)loco.Data1, (unsigned)object->Class->Locomotor.Data1, object->Class->MaxSpeed, (int)(object->Tiberium_Load() * 100), (int)object->Get_Cell_Ptr()->Tiberium_Value(), (int)object->IronCurtainTimer);
		if (object->Is_Iron_Curtained()) {
			DebugString("AUTOTEST     tint stage %d light %d\n", object->IronTintStage, object->Apparent_Brightness(1000));
		}
		if (object->Class->IsGattling) {
			DebugString("AUTOTEST     gattling stage %d value %d turret frame %d tar %s\n", object->CurrentGattlingStage, object->GattlingValue, object->TurretAnimFrame, object->TarCom != NULL ? "yes" : "no");
		}
		if (object->ParasiteEatingMe != NULL) {
			DebugString("AUTOTEST     parasite %s inside\n", object->ParasiteEatingMe->TClass->Name());
		}
		if (object->Class->IsGunner || object->Class->IsPassengerTurret) {
			WeaponTypeClass const * weapon = object->Get_Class_Weapon_Data(object->CurrentWeaponNumber)->Weapon;
			DebugString("AUTOTEST     gunner weapon %d (%s) turret %d passengers %d\n", object->CurrentWeaponNumber, weapon != NULL ? weapon->Name() : "none", object->CurrentTurretNumber, object->Cargo.How_Many());
		}
	}
	for (int index = 0; index < Aircraft.Count(); index++) {
		AircraftClass * object = Aircraft[index];
		if (object->House != PlayerPtr) continue;
		TechnoClass const * contact = object->Contact_With_Whom();
		DebugString("AUTOTEST   aircraft %s cell %d,%d height %d mission %s ammo %d limbo %d radio %s slot %d\n", object->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y, object->HeightAGL, MissionClass::Mission_Name(object->Get_Mission()), object->Ammo, (int)object->IsInLimbo, contact != NULL ? contact->TClass->Name() : "-", contact != NULL ? contact->Find_Link_Index(object) : -1);
	}
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * object = Infantry[index];
		if (object->House != PlayerPtr) continue;
		Cell const tar = Cell_Or_None(object->TarCom);
		DebugString("AUTOTEST   infantry %s cell %d,%d mission %s do %d deployed %d strength %d rank %d tar %d,%d opentopped %d lastfire %d height %d speed %d nav %d\n", object->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y, MissionClass::Mission_Name(object->Get_Mission()), (int)object->Doing, (int)object->Is_Deployed(), (int)object->Strength, Rank_Of(object->Veterancy), tar.X, tar.Y, (int)object->IsInOpenToppedTransport, object->LastFireFrame, object->HeightAGL, (int)(object->Speed * 100), object->NavCom != NULL ? 1 : 0);
		if (object->DisguiseType != NULL) {
			DebugString("AUTOTEST     disguised as %s of %s\n", object->DisguiseType->Name(), object->DisguiseHouse != NULL ? object->DisguiseHouse->Class->Name() : "-");
		}
	}
}


template<class T>
void Log_Technos_Parts(char const * kind, DynamicVectorClass<T *> & list)
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		DebugString("AUTOTEST   %s %d %s at %d,%d,%d facing %d strength %d mission %s limbo %d house %d\n",
			kind, index, object->Class->Name(), object->PositionCoord.X, object->PositionCoord.Y, object->PositionCoord.Z,
			object->PrimaryFacing.Current().As_Int(), object->Strength, MissionClass::Mission_Name(object->Get_Mission()),
			(int)object->IsInLimbo, Houses.ID(object->House));
	}
}


/// <summary>
/// Logs each value the state hash covers, one object per line, so two runs whose hashes differ
/// can be compared line by line.
/// </summary>
static void Hashparts_Step(StepType const &)
{
	DebugString("AUTOTEST hashparts frame %d\n", Frame);
	Log_Technos_Parts("building", Buildings);
	Log_Technos_Parts("unit", Units);
	Log_Technos_Parts("aircraft", Aircraft);
	Log_Technos_Parts("infantry", Infantry);
	for (int index = 0; index < Houses.Count(); index++) {
		DebugString("AUTOTEST   house %d credits %d\n", index, Houses[index]->Credits);
	}
	unsigned char const * random = reinterpret_cast<unsigned char const *>(&Scen->RandomNumber);
	std::string bytes;
	for (size_t index = 0; index < sizeof(Scen->RandomNumber); index++) {
		bytes += Hex_Text(random[index], 2, true);
	}
	DebugString("AUTOTEST   random %s\n", bytes.c_str());
}


/// <summary>
/// Logs a hash of the game state that decides play: every building, vehicle, aircraft and soldier
/// (position, facing, strength, mission, limbo, owner), each house's credits and the scenario's
/// random-number state. Two builds given the same script and seed should log the same hashes.
/// Reading the state does not change it.
/// </summary>
void Log_State_Hash(void)
{
	unsigned int const hash = Compute_Sim_State_Hash().State;
	DebugString("AUTOTEST hash frame %d %08X buildings %d units %d aircraft %d infantry %d\n", Frame, hash, Buildings.Count(), Units.Count(), Aircraft.Count(), Infantry.Count());
}


/// <summary>
/// Logs whether the state hash of this frame equals the one this process took at the same frame number before,
/// or that it is the first. The line holds no hash value, so it is the same in runs started from different seeds.
/// </summary>
static void Log_Hash_Check(void)
{
	unsigned int const hash = Compute_Sim_State_Hash().State;
	auto const [entry, first] = CheckedHashes.try_emplace(Frame, hash);
	if (!first) {
		(entry->second == hash ? CheckedSame : CheckedDiffering)++;
	}
	DebugString("AUTOTEST hashcheck frame %d %s\n", Frame, first ? "first" : (entry->second == hash ? "same" : "DIFFERS"));
}


/// <summary>
/// Logs three checksums of the game state: Object_CRCs, which folds in the per-machine state that
/// Heap_CRCs leaves out, Heap_CRCs itself, and the target checksum of Compute_Sim_State_Hash. The
/// multiplayer check compares Compute_Sim_State_Hash (Hash_Now in replay.cpp), not Object_CRCs. Runs
/// with the same script and seed should log the same values. Reading the state does not change it.
/// </summary>
void Log_State_CRC(void)
{
	unsigned int const targets = Compute_Sim_State_Hash().Targets;
	CRCEngine objects = Object_CRCs();
	DebugString("AUTOTEST statecrc frame %d objects %08X heaps %08X targets %08X\n", Frame, (unsigned int)objects(), Heap_CRCs(), targets);
}


/// <summary>
/// Logs the speed of each player object of the probed type. A flying object reports its speed
/// as a fraction of its full speed, a jump-jet object in leptons per frame. Reading the state
/// does not change it.
/// </summary>
void Log_Speed_Probe(void)
{
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, SpeedProbeType));},
		[&](TechnoClass * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			Cell const nav = Cell_Or_None(foot->NavCom);
			FlyLocomotionClass const * fly = dynamic_cast<FlyLocomotionClass const *>(foot->Locomotion.get());
			JumpjetLocomotionClass const * jump = dynamic_cast<JumpjetLocomotionClass const *>(foot->Locomotion.get());
			DebugString("AUTOTEST facing %s frame %d primary %d desired %d loco %d\n", techno->TClass->Name(), Frame, (int)techno->PrimaryFacing.Current().As_Int(), (int)techno->PrimaryFacing.Desired().As_Int(), jump != NULL ? (int)jump->Facing_Current().As_Int() : -1);
			if (fly != NULL) {
				DebugString("AUTOTEST speed %s frame %d kind fly cell %d,%d height %d mission %s nav %d,%d moving %d current %.4f target %.4f\n", techno->TClass->Name(), Frame, techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->HeightAGL, MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y, (int)foot->Locomotion->Is_Moving(), fly->Current_Speed(), fly->Target_Speed());
			} else if (jump != NULL) {
				Cell const head = foot->Locomotion->Head_To_Coord().As_Cell();
				DebugString("AUTOTEST speed %s frame %d kind jump state %s cell %d,%d height %d mission %s nav %d,%d head %d,%d moving %d current %.4f target %.4f\n", techno->TClass->Name(), Frame, jump->State_Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->HeightAGL, MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y, head.X, head.Y, (int)foot->Locomotion->Is_Moving(), jump->Current_Speed(), jump->Target_Speed());
			} else {
				DebugString("AUTOTEST speed %s frame %d kind other cell %d,%d height %d mission %s\n", techno->TClass->Name(), Frame, techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->HeightAGL, MissionClass::Mission_Name(techno->Get_Mission()));
			}
		});
}


// speed <TypeID> [interval]: logs the speed of the player's objects of that type now, and every interval frames
// after when one is given. A line with interval 0 logs once and stops the repeats.
static void Speed_Probe(StepType const & step)
{
	SpeedProbeType = step.Argument;
	SpeedProbeInterval = std::max(0, step.X);
	Log_Speed_Probe();
}


/// <summary>
/// Logs each object on the map that is new or differs from what was last logged of it, and one "gone" line for each logged
/// object that has left the map or died. The Mental Omega comparison harness reads the same fields from gamemd, so the fields
/// and their units must stay as they are.
/// </summary>
static void Log_Sample_Changes(void)
{
	std::map<int, ObjectSampleType> now;
	For_Technos(
		[](TechnoClass * techno) {return(!techno->IsInLimbo && techno->Strength > 0);},
		[&](TechnoClass * techno) {
			Coord const at = techno->Center_Coord();
			ObjectSampleType const sample = {techno->TClass->Name(), techno->House->Class->Name(), at.X, at.Y, at.Z, (int)techno->Strength,
				(int)techno->Get_Mission(), techno->PrimaryFacing.Current().As_Int() & 0xFFFF, techno->SecondaryFacing.Current().As_Int() & 0xFFFF,
				(float)techno->Veterancy.Experience, techno->StunDuration, (int)techno->Cloak, (int)techno->IronCurtainTimer.Value()};
			auto const last = ChangeSamples.find(techno->ID);
			if (last == ChangeSamples.end() || !(last->second == sample)) {
				DebugString("AUTOTEST change frame %d id %d type %s house %s x %d y %d z %d health %d mission %d facing %d turret %d experience %.4f emp %d cloak %d iron %d\n",
					Frame, techno->ID, sample.Type.c_str(), sample.House.c_str(), sample.X, sample.Y, sample.Z, sample.Health, sample.Mission,
					sample.Facing, sample.Turret, sample.Experience, sample.Stunned, sample.Cloak, sample.Curtained);
			}
			now.emplace(techno->ID, sample);
		});
	for (auto const & [id, sample] : ChangeSamples) {
		if (!now.contains(id)) {
			DebugString("AUTOTEST gone frame %d id %d type %s\n", Frame, id, sample.Type.c_str());
		}
	}
	ChangeSamples = std::move(now);
}


// samplechanges <interval>: on every frame that is a multiple of the interval, logs each object on the map whose sampled values changed
// (see Log_Sample_Changes); 0 stops.
static void Samplechanges_Step(StepType const & step)
{
	ChangeSampleInterval = std::max(0, step.Argument_Int());
	ChangeSamples.clear();
}


// Whether the techno is on the map and of a type a sample step named, or any type when it named *.
static bool Is_Sampled(TechnoClass * techno)
{
	return(!techno->IsInLimbo && std::any_of(SampleTypes.begin(), SampleTypes.end(),
		[&](std::string const & name) {return(name == "*" || Is_Techno_Named(techno, name));}));
}


/// <summary>
/// Logs one line for each object of the sampled types on the map, whoever owns it: its exact position in leptons,
/// strength, mission number and raw body and turret facings. The gamemd comparison harness reads the same values
/// from Yuri's Revenge, so the fields and their units must stay as they are. Reading the state does not change it.
/// </summary>
static void Log_Samples(void)
{
	For_Technos(
		Is_Sampled,
		[&](TechnoClass * techno) {
			Coord const at = techno->Center_Coord();
			DebugString("AUTOTEST sample frame %d id %d type %s house %s x %d y %d z %d health %d mission %d facing %d turret %d\n",
				Frame, techno->ID, techno->TClass->Name(), techno->House->Class->Name(), at.X, at.Y, at.Z, (int)techno->Strength,
				(int)techno->Get_Mission(), techno->PrimaryFacing.Current().As_Int() & 0xFFFF,
				techno->SecondaryFacing.Current().As_Int() & 0xFFFF);
		});
}


// sample <TypeID> <interval>: adds the type (or * for every type) to the sampled types, which are logged on every frame that is a multiple
// of the interval. An interval of 0 stops the samples and clears the types.
static void Sample_Step(StepType const & step)
{
	SampleInterval = std::max(0, step.X);
	if (SampleInterval == 0) {
		SampleTypes.clear();
		return;
	}
	SampleTypes.push_back(step.Argument);
}


/// <summary>
/// Logs the mission state and the hover drive of each foot object of the sampled types: its current and queued mission, its
/// NavCom cell, and for a hover drive the destination, the next stop and the throttle asked for, applied and boosted. The gamemd
/// comparison harness reads the same fields from Yuri's Revenge, so the fields and their units must stay as they are.
/// </summary>
static void Log_Trace(void)
{
	For_Technos(
		[&](TechnoClass * techno) {
			return(!techno->IsInLimbo && techno->Is_Foot() && std::any_of(SampleTypes.begin(), SampleTypes.end(),
				[&](std::string const & name) {return(Is_Techno_Named(techno, name));}));
		},
		[&](TechnoClass * techno) {
			FootClass * foot = static_cast<FootClass *>(techno);
			Cell const nav = Cell_Or_None(foot->NavCom);
			HoverLocomotionClass * hover = dynamic_cast<HoverLocomotionClass *>(foot->Locomotion.get());
			Coord const dest = hover != NULL ? hover->Destination() : COORD_NONE;
			Coord const head = hover != NULL ? hover->Head_To_Coord() : COORD_NONE;
			DebugString("AUTOTEST trace frame %d id %d type %s mission %d queued %d nav %d,%d dest %d,%d,%d head %d,%d,%d demand %.4f speed %.4f boost %.4f\n",
				Frame, techno->ID, techno->TClass->Name(), (int)techno->Get_Mission(), (int)techno->MissionQueue, nav.X, nav.Y,
				dest.X, dest.Y, dest.Z, head.X, head.Y, head.Z, hover != NULL ? hover->Throttle_Demand() : 0.0,
				hover != NULL ? hover->Throttle_Applied() : 0.0, hover != NULL ? hover->Throttle_Boost() : 0.0);
		});
}


// sampletrace <interval>: logs the mission state and hover drive of the sampled types on every frame that is a multiple
// of the interval; 0 stops.
static void Sampletrace_Step(StepType const & step)
{
	TraceSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs each object of the sampled types with what it is targeting: its mission, its target's object number and type (0
/// and "-" for none, -1 and "cell" for a cell), the frames left on its rearm timer, its opportunity target flag and its
/// position in leptons. The gamemd comparison harness reads the same fields from Yuri's Revenge, so the fields and their
/// units must stay as they are.
/// </summary>
static void Log_Targets(void)
{
	For_Technos(
		Is_Sampled,
		[&](TechnoClass * techno) {
			Coord const at = techno->Center_Coord();
			TechnoClass * target = techno->TarCom != NULL ? techno->TarCom->As_TechnoClass() : NULL;
			int const targetID = target != NULL ? target->ID : (techno->TarCom != NULL ? -1 : 0);
			char const * targetType = target != NULL ? target->TClass->Name() : (techno->TarCom != NULL ? "cell" : "-");
			DebugString("AUTOTEST target frame %d id %d type %s house %s mission %d tid %d ttype %s rearm %d lose %d x %d y %d\n",
				Frame, techno->ID, techno->TClass->Name(), techno->House->Class->Name(), (int)techno->Get_Mission(), targetID, targetType,
				(int)techno->Arm.Value(), (int)techno->IsOpportunityTarget, at.X, at.Y);
		});
}


// spawntrack <TypeID|off>: on every frame, one line per spawn of the objects of the added types while the spawn is returning to its owner or
// when it docks: the frame, owner and spawn type, node status, the horizontal distance in leptons from the spawn to the owner's centre,
// the spawn's height above the owner's coordinate, and how far each moved since the frame before (step is the spawn's move, in
// leptons, and ownerstep is the owner's). The line with status 6 and unit limbo 1 is the frame the spawn was taken into the owner.
static void Log_Spawn_Track(void)
{
	static std::map<std::pair<int, int>, Coord> last_spawn;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * owner = Technos[index];
		if (!owner->SpawnManager || std::none_of(SpawnTrackTypes.begin(), SpawnTrackTypes.end(), [&](std::string const & name) { return stricmp(owner->TClass->Name(), name.c_str()) == 0; })) continue;
		for (int node = 0; node < owner->SpawnManager->Node_Count(); node++) {
			AircraftClass const * unit = owner->SpawnManager->Node_Unit(node);
			int const status = owner->SpawnManager->Node_Status(node);
			std::pair<int, int> const key(owner->ID, node);
			bool const docked = unit != NULL && unit->IsInLimbo && status == 6 && last_spawn.count(key) != 0;
			if (unit == NULL || (status != 4 && !docked)) {
				last_spawn.erase(key);
				continue;
			}
			Coord const home = owner->Center_Coord();
			Coord const here = unit->Get_Coord();
			int const dist = (int)std::hypot(double(here.X - home.X), double(here.Y - home.Y));
			int const height = here.Z - owner->Get_Coord().Z;
			int step = -1;
			auto const previous = last_spawn.find(key);
			if (previous != last_spawn.end()) {
				step = (int)std::hypot(double(here.X - previous->second.X), double(here.Y - previous->second.Y), double(here.Z - previous->second.Z));
			}
			DebugString("AUTOTEST   spawntrack frame %d %s %s status %d limbo %d dist %d height %d step %d loco %d dest %d,%d\n", Frame, owner->TClass->Name(), unit->Class->Name(), status, (int)unit->IsInLimbo, dist, height, step, unit->Locomotion->Get_Status(), unit->Locomotion->Destination().X, unit->Locomotion->Destination().Y);
			if (docked) {
				last_spawn.erase(key);
			} else {
				last_spawn[key] = here;
			}
		}
	}
}


static HouseClass * Named_House(std::string name);

// samplevisible <interval> [house]: logs how the local player is shown the sampled types on every frame that is a multiple of the interval; 0 stops.
// With a house (as the steps that take one write it), the sensed column reports that house's sensors instead of the local player's.
static void Samplevisible_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	VisibleSampleInterval = std::max(0, step.Argument_Int());
	size_t const space = argument.find(' ');
	VisibleObserver = space == std::string::npos ? std::string() : argument.substr(space + 1);
}


/// <summary>
/// Logs each object of the sampled types with its cloak state (CloakType: 0 uncloaked, 1 cloaking, 2 cloaked, 3 uncloaking), its
/// cloak stage, whether the local player's sensors cover its cell, the visual character the player is shown (0 normal, 1 indistinct,
/// 2 darken, 3 shadowy, 4 ripple, 5 hidden), its target's object number, health, mission and position in leptons. The gamemd comparison
/// harness reads the same fields from Yuri's Revenge, so the fields and their units must stay as they are.
/// </summary>
static void Log_Visible(void)
{
	HouseClass const * observer = VisibleObserver.empty() ? NULL : Named_House(VisibleObserver);
	For_Technos(
		Is_Sampled,
		[&](TechnoClass * techno) {
			Coord const at = techno->Center_Coord();
			TechnoClass * target = techno->TarCom != NULL ? techno->TarCom->As_TechnoClass() : NULL;
			DebugString("AUTOTEST visible frame %d id %d type %s house %s cloak %d stage %d sensed %d character %d tid %d health %d mission %d x %d y %d\n",
				Frame, techno->ID, techno->TClass->Name(), techno->House->Class->Name(), (int)techno->Cloak, techno->CloakingDevice.Fetch_Stage(),
				(int)(observer != NULL ? techno->Is_Sensed_By_House(observer) : techno->Is_Sensed_By_Player()), (int)techno->Visual_Character(false), target != NULL ? target->ID : (techno->TarCom != NULL ? -1 : 0),
				(int)techno->Strength, (int)techno->Get_Mission(), at.X, at.Y);
		});
}


// spawntrack <TypeID|off>: adds the type to those Log_Spawn_Track follows, or stops following any.
static void Spawn_Track_Step(StepType const & step)
{
	if (stricmp(step.Argument.c_str(), "off") == 0) {
		SpawnTrackTypes.clear();
	} else {
		SpawnTrackTypes.push_back(step.Argument);
	}
}


// sampletarget <interval>: logs the targets of the sampled types on every frame that is a multiple of the interval; 0 stops.
static void Sampletarget_Step(StepType const & step)
{
	TargetSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs each house's cash, power and factory buildings, and each factory's production: its object number, the object
/// on the line, its step out of 54, the frames per step, the money still owed and whether the line is finished or
/// waiting. The gamemd
/// comparison harness reads the same fields from Yuri's Revenge, so the fields and their units must stay as they are.
/// </summary>
static void Log_Production(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		DebugString("AUTOTEST prodhouse frame %d house %s credits %d power %d drain %d barracks %d warfactories %d conyards %d nodes %d\n",
			Frame, house->Class->Name(), house->Credits, house->Power, house->Drain, house->Factory_Count(RTTI_INFANTRYTYPE),
			house->Factory_Count(RTTI_UNITTYPE), house->Factory_Count(RTTI_BUILDINGTYPE), house->Base.Nodes.Count());
		// The base plan is written whenever its length changes: a structure's name, or -1 for a defense and -3 for a wall.
		static std::map<int, int> logged;
		int const nodes = house->Base.Nodes.Count();
		if (nodes > 0 && logged[index] != nodes) {
			logged[index] = nodes;
			std::string plan;
			for (int n = 0; n < nodes; n++) {
				int const type = (int)house->Base.Nodes[n].Type;
				plan += (n > 0 ? "," : "") + (type >= 0 && type < BuildingTypes.Count() ? std::string(BuildingTypes[type]->Name()) : std::to_string(type));
			}
			DebugString("AUTOTEST basenodes frame %d house %s count %d plan %s\n", Frame, house->Class->Name(), nodes, plan.c_str());
		}
	}
	for (int index = 0; index < Factories.Count(); index++) {
		FactoryClass * factory = Factories[index];
		TechnoClass const * object = factory->Get_Object();
		DebugString("AUTOTEST prodfactory frame %d id %d house %s object %s stage %d rate %d balance %d suspended %d\n",
			Frame, factory->ID, factory->Get_House()->Class->Name(), object != NULL ? object->TClass->Name() : "none", factory->Completion(),
			factory->Production_Rate(), factory->Balance_Due(), (int)factory->Is_Suspended());
	}
}


// sampleprod <interval>: logs every house's money, power and factory counts and every factory's production on each
// frame that is a multiple of the interval; 0 stops.
static void Sampleprod_Step(StepType const & step)
{
	ProductionSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs the experience of each object of the sampled types: its veterancy value (below 1 a rookie, 1 and above a veteran,
/// 2 and above elite). The gamemd comparison harness reads the same value from Yuri's Revenge, so the fields and
/// their units must stay as they are.
/// </summary>
static void Log_Veterancy(void)
{
	For_Technos(
		[&](TechnoClass * techno) {
			return(!techno->IsInLimbo && std::any_of(SampleTypes.begin(), SampleTypes.end(),
				[&](std::string const & name) {return(Is_Techno_Named(techno, name));}));
		},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST vet frame %d id %d experience %.4f\n", Frame, techno->ID, techno->Veterancy.Experience);
		});
}


// samplevet <interval>: logs the veterancy of every sampled object (see the sample step) on each frame that is a
// multiple of the interval; 0 stops.
static void Samplevet_Step(StepType const & step)
{
	VeterancySampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs every present super weapon of every house: its type, whether it is ready or suspended, and the frames left on its
/// charge timer. The gamemd comparison harness reads the same fields from Yuri's Revenge, so the fields and their
/// units must stay as they are.
/// </summary>
static void Log_Supers(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		for (int s = 0; s < house->SuperWeapon.Count(); s++) {
			SuperClass const * super = house->SuperWeapon[s];
			if (super == NULL || !super->Is_Present()) continue;
			DebugString("AUTOTEST super frame %d house %s type %s ready %d suspended %d left %d\n", Frame, house->Class->Name(),
				super->Class->Name(), (int)super->Is_Charged(), (int)super->Is_Suspended(), super->Control.Value());
		}
	}
}


// samplesuper <interval>: logs every present super weapon (see Log_Supers) on each frame that is a multiple of the
// interval; 0 stops.
static void Samplesuper_Step(StepType const & step)
{
	SuperSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs each live projectile: its object number, type and position in leptons. The gamemd comparison harness reads the
/// same values from Yuri's Revenge's projectile list, so the fields and their units must stay as they are.
/// </summary>
static void Log_Bullets(void)
{
	for (int index = 0; index < Bullets.Count(); index++) {
		BulletClass const * bullet = Bullets[index];
		if (bullet->Class == NULL) continue;
		Coord const at = bullet->Center_Coord();
		DebugString("AUTOTEST bullet frame %d id %d type %s x %d y %d z %d\n", Frame, bullet->ID, bullet->Class->Name(), at.X, at.Y, at.Z);
	}
}


// samplebullets <interval>: logs every live projectile (see Log_Bullets) on each frame that is a multiple of the interval; 0 stops.
static void Samplebullets_Step(StepType const & step)
{
	BulletSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs the expert system timer of every computer house: the frames left until its next AI pass, which is when it fires a
/// charged super weapon. The gamemd comparison harness reads the same field from Yuri's Revenge, so the fields must stay as
/// they are.
/// </summary>
static void Log_Ai_Timers(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		if (!house->Is_Human_Player() && !house->Class->IsMultiplayPassive) {
			DebugString("AUTOTEST ai frame %d house %s left %d\n", Frame, house->Class->Name(), house->AITimer.Value());
		}
	}
}


// sampleai <interval>: logs the AI timer of every computer house (see Log_Ai_Timers) on each frame that is a multiple of the interval; 0 stops.
static void Sampleai_Step(StepType const & step)
{
	AiSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs every crate on the map: its slot, cell and the frames left on its timer. The gamemd comparison harness reads the
/// same fields from Yuri's Revenge, so the fields must stay as they are.
/// </summary>
static void Log_Crates(void)
{
	Map.Log_Crates();
}


// samplecrates <interval>: logs every crate on the map (see Log_Crates) on each frame that is a multiple of the interval; 0 stops.
static void Samplecrates_Step(StepType const & step)
{
	CrateSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs the slave manager of every object that has one (see SlaveManagerClass::Log_Sample). The gamemd comparison
/// harness reads the same fields from Yuri's Revenge, so the fields must stay as they are.
/// </summary>
static void Log_Slaves(void)
{
	For_Technos(
		[&](TechnoClass * techno) {return(techno->SlaveManager.has_value());},
		[&](TechnoClass * techno) {techno->SlaveManager->Log_Sample();});
}


// sampleslaves <interval>: logs every slave manager (see Log_Slaves) on each frame that is a multiple of the interval; 0 stops.
static void Sampleslaves_Step(StepType const & step)
{
	SlaveSampleInterval = std::max(0, step.Argument_Int());
}


/// <summary>
/// Logs each harvester's load (the bails it carries) and the tiberium in the sampled block of cells: how many cells
/// hold any, how many bails and what they are worth. The gamemd comparison harness reads the same values from
/// Yuri's Revenge, so the fields and their units must stay as they are.
/// </summary>
static void Log_Harvest(void)
{
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && techno->What_Am_I() == RTTI_UNIT && static_cast<UnitClass *>(techno)->Class->IsToHarvest);},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST harvload frame %d id %d type %s load %d\n", Frame, techno->ID, techno->TClass->Name(), techno->Storage.Get_Total_Amount());
		});
	int cells = 0, bails = 0, value = 0;
	std::string list;
	for (int y = HarvestSampleBlock.Y; y < HarvestSampleBlock.Y + HarvestSampleBlock.Height; y++) {
		for (int x = HarvestSampleBlock.X; x < HarvestSampleBlock.X + HarvestSampleBlock.Width; x++) {
			Cell const cell(x, y);
			if (!Map.Is_Valid(cell) || Map[cell].Tiberium_Value() <= 0) continue;
			cells++;
			bails += Map[cell].OverlayData + 1;
			value += Map[cell].Tiberium_Value();
			list += " " + std::to_string(x) + "," + std::to_string(y) + ":" + std::to_string(Map[cell].OverlayData + 1);
		}
	}
	// The first sample also lists the cells, so a field can be checked cell by cell.
	static int listed_frame = -1;
	if (listed_frame < 0) {
		listed_frame = Frame;
		DebugString("AUTOTEST harvcells frame %d%s\n", Frame, list.c_str());
	}
	DebugString("AUTOTEST harvore frame %d cells %d bails %d value %d\n", Frame, cells, bails, value);
}


int Number(std::vector<std::string> const & words, std::size_t index, int fallback);


// sampleharvest <interval> x y width height: logs every harvester's load and the tiberium in that block of cells on
// each frame that is a multiple of the interval; 0 stops.
static void Sampleharvest_Step(StepType const & step)
{
	HarvestSampleInterval = std::max(0, step.Argument_Int());
	HarvestSampleBlock = Rect(Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0), Number(step.Words, 6, 0));
}


/// <summary>
/// Writes, for each tiberium type, its cells with their total density and credit value, how many
/// of them can still grow or spread, and the lengths of its growth and spread queues, for watching
/// ore fields regrow and spread over a long game.
/// </summary>
void Log_Ore(void)
{
	DebugString("AUTOTEST   ore frame %d\n", Frame);
	for (int type = 0; type < Tiberiums.Count(); type++) {
		int cells = 0, density = 0, value = 0, growable = 0, spreadable = 0;
		Map.Reset_Iterator();
		for (CellClass * cellptr = Map.Iterate(); cellptr != NULL; cellptr = Map.Iterate()) {
			if (cellptr->Tiberium_Type_Here() == Tiberiums[type]->HeapID) {
				cells++;
				density += cellptr->OverlayData + 1;
				value += cellptr->Tiberium_Value();
				growable += cellptr->Can_Tiberium_Grow() ? 1 : 0;
				spreadable += cellptr->Can_Tiberium_Spread() ? 1 : 0;
			}
		}
		DebugString("AUTOTEST   ore %s cells %d density %d value %d growable %d spreadable %d queued growth %d spread %d\n",
			Tiberiums[type]->Name(), cells, density, value, growable, spreadable, Tiberiums[type]->GrowthQueue.Count(), Tiberiums[type]->SpreadQueue.Count());
	}
}


/// <summary>
/// Writes the tiberium cells nearest the player's first building, or nearest the given cell, nearest first.
/// </summary>
void Log_Ore_Cells(int limit, Cell const * from)
{
	if (limit > 32) limit = 32;
	Cell origin = from != NULL ? *from : Cell(-1, -1);
	for (int index = 0; from == NULL && index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo) {
			origin = building->Get_Cell();
			break;
		}
	}
	Cell found[32];
	int distances[32];
	int count = 0;
	Map.Reset_Iterator();
	for (CellClass * cellptr = Map.Iterate(); cellptr != NULL; cellptr = Map.Iterate()) {
		if (cellptr->Tiberium_Value() <= 0) continue;
		Cell const cell = cellptr->As_Coord().As_Cell();
		int const dx = cell.X - origin.X;
		int const dy = cell.Y - origin.Y;
		int const distance = dx * dx + dy * dy;
		if (count == limit && distance >= distances[count - 1]) continue;
		int slot = count < limit ? count++ : count - 1;
		while (slot > 0 && distances[slot - 1] > distance) {
			found[slot] = found[slot - 1];
			distances[slot] = distances[slot - 1];
			slot--;
		}
		found[slot] = cell;
		distances[slot] = distance;
	}
	DebugString("AUTOTEST   orecells from %d,%d: %d listed\n", origin.X, origin.Y, count);
	for (int index = 0; index < count; index++) {
		DebugString("AUTOTEST   orecell %d,%d distance %d\n", found[index].X, found[index].Y, distances[index]);
	}
}


// shield <TypeID>: for each building of that type, its Iron Curtain and Force Shield state, the shield tint flag, whether its body draws with the shield tint, and each animation's drawer.
static void Shield_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		ConvertClass * scheme = building->Remap_Converter();
		ConvertClass * tinted = building->Tinted_Converter(scheme);
		int red;
		int green;
		int blue;
		ConvertClass * palette_tinted = building->Effect_Tint(red, green, blue) ? building->Palette_Converter(red, green, blue) : NULL;
		DebugString("AUTOTEST   shield %s at %d,%d curtain %d forceshield %d tinted flag %d body tinted %d palette %d tinted palette %d stage %d timer %d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			(int)building->Is_Iron_Curtained(), (int)building->IsForceShielded, (int)building->IsShieldTinted, tinted != scheme, building->Palette_Converter() != NULL, palette_tinted != NULL && tinted == palette_tinted, building->IronTintStage, (int)building->IronTintTimer);
		for (int slot = 0; slot < BANIM_COUNT; slot++) {
			AnimClass const * anim = building->Anims[slot];
			if (anim == NULL) continue;
			char const * drawer = anim->AlternativeDrawer == NULL ? "none" : (anim->AlternativeDrawer == tinted && tinted != scheme ? "shield" : (anim->AlternativeDrawer == scheme ? "scheme" : "other"));
			ConvertClass const * drawn = anim->Draw_Converter();
			char const * drawn_by = drawn == AnimDrawer ? "anim" : (drawn == ColorSchemes[0]->Converter ? "alt" : (drawn == Custom_Palette_Drawer(anim->Class->CustomPalette) ? "custom" : (drawn == scheme ? "scheme" : "tinted")));
			DebugString("AUTOTEST     anim %s slot %d cell drawer %d drawer %s drawn %s brightness %d\n", anim->Class->Name(), slot, (int)anim->Class->Is_Cell_Drawer_Used(), drawer, drawn_by, (int)anim->AlternativeBrightness);
		}
	});
}


// treehit <Warhead> x y: hits the terrain object on that cell with 100 points of damage from the warhead, with no firer.
static void Treehit_Step(StepType const & step)
{
	WarheadTypeClass const * warhead = WarheadTypeClass::From_Name(step.Argument.c_str());
	TerrainClass * terrain = Map[Cell(step.X, step.Y)].Cell_Terrain();
	if (terrain == NULL || warhead == NULL) {
		DebugString("AUTOTEST treehit %s %d,%d: %s\n", step.Argument.c_str(), step.X, step.Y, terrain == NULL ? "no terrain object" : "no such warhead");
		return;
	}
	int const before = terrain->Strength;
	int damage = 100;
	ResultType const result = terrain->Take_Damage(damage, 0, warhead, NULL, false);
	DebugString("AUTOTEST treehit %s at %d,%d: strength %d -> %d damage %d result %d removed %d\n", terrain->Class->Name(), step.X, step.Y, before, (int)terrain->Strength, damage, (int)result, (int)(Map[Cell(step.X, step.Y)].Cell_Terrain() == NULL));
}


// terrainonore <TerrainType>: places that terrain object on the first ore cell inside the map, as the scenario reader would.
static void Terrainonore_Step(StepType const & step)
{
	TerrainType const type = TerrainTypeClass::From_Name(step.Argument.c_str());
	if (type == TERRAIN_NONE) {
		DebugString("AUTOTEST terrainonore %s: no such terrain type\n", step.Argument.c_str());
		return;
	}
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		if (cell->Tiberium_Value() > 0 && cell->Cell_Terrain() == NULL && Map.In_Radar(cell->CellID)) {
			int const before = cell->Overlay;
			// Placed as the scenario reader does, which skips the runtime placement tests.
			{
				ScenarioInitScope const scope;
				new TerrainClass(TerrainTypes[type], cell->CellID);
			}
			DebugString("AUTOTEST terrainonore %s at %d,%d: overlay %d -> %d, terrain %d\n", step.Argument.c_str(), cell->CellID.X, cell->CellID.Y, before, (int)cell->Overlay, cell->Cell_Terrain() != NULL ? 1 : 0);
			return;
		}
	}
	DebugString("AUTOTEST terrainonore %s: no ore cell\n", step.Argument.c_str());
}


// terrainat <TerrainType> x y: places that terrain object on the cell, as the scenario reader would.
static void Terrainat_Step(StepType const & step)
{
	TerrainType const type = TerrainTypeClass::From_Name(step.Argument.c_str());
	if (type != TERRAIN_NONE) {
		ScenarioInitScope const scope;
		new TerrainClass(TerrainTypes[type], Cell(step.X, step.Y));
	}
	DebugString("AUTOTEST terrainat %s %d,%d: placed %d\n", step.Argument.c_str(), step.X, step.Y, Map[Cell(step.X, step.Y)].Cell_Terrain() != NULL);
}


// terrainstate x y: writes the strength, drawn frame and crumbling state of the cell's terrain object and its radar colour.
static void Terrainstate_Step(StepType const & step)
{
	Cell const where = step.Argument_Cell();
	TerrainClass const * const terrain = Map[where].Cell_Terrain();
	if (terrain == NULL) {
		DebugString("AUTOTEST terrainstate %d,%d: none\n", where.X, where.Y);
		return;
	}
	RGBClass const color = Map[where].Cell_Color();
	DebugString("AUTOTEST terrainstate %s at %d,%d: strength %d frame %d crumbling %d occupied %d radar %d,%d,%d\n", terrain->Class->Name(), where.X, where.Y,
		(int)terrain->Strength, Terrain_Frame(*terrain), (int)terrain->IsCrumbling, (int)(Map[where].Flag.Composite & 0x3F), color.Get_Red(), color.Get_Green(), color.Get_Blue());
}


// oreslopes: writes whether each kind of ore has pictures for slopes, and counts, for level ground and each straight slope, the cells that take new ore and those that hold some.
static void Oreslopes_Step(StepType const &)
{
	for (int kind = 0; kind < Tiberiums.Count(); kind++) {
		TiberiumClass const & ore = *Tiberiums[kind];
		int const overlay = ore.Overlay != NULL ? ore.Overlay->HeapID + ore.Variety : OVERLAY_NONE;
		DebugString("AUTOTEST oreslopes %s: allowed %d pictures from %s\n", ore.Name(), (int)ore.PhobosKeys.IsOnRamps, overlay >= 0 && overlay < OverlayTypes.Count() && OverlayTypes[overlay]->IsTiberium ? OverlayTypes[overlay]->Name() : "none");
	}
	int takes[RAMP_SOUTH + 1] = {};
	int holds[RAMP_SOUTH + 1] = {};
	int cells[RAMP_SOUTH + 1] = {};
	int tiles[RAMP_SOUTH + 1] = {};
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		if (cell->Ramp <= RAMP_SOUTH) {
			cells[cell->Ramp]++;
			tiles[cell->Ramp] += cell->ITType < 0 || cell->ITType >= IsometricTileTypes.Count() || IsometricTileTypes[cell->ITType]->IsAllowTiberium ? 1 : 0;
			takes[cell->Ramp] += cell->Can_Tiberium_Germinate(NULL) ? 1 : 0;
			holds[cell->Ramp] += cell->Tiberium_Type_Here() != TIBERIUM_NONE ? 1 : 0;
		}
	}
	for (int ramp = RAMP_NONE; ramp <= RAMP_SOUTH; ramp++) {
		DebugString("AUTOTEST oreslopes ramp %d: cells %d tiles %d takes %d holds %d\n", ramp, cells[ramp], tiles[ramp], takes[ramp], holds[ramp]);
	}
}


// overlaypack <format> <TypeID> x y: puts the overlay on the cell, writes the overlay layer as a scenario with that NewINIFormat
// keeps it, empties the map's layer and reads it back, then logs how many cells had an overlay and how many came back different.
static void Overlaypack_Step(StepType const & step)
{
	if (step.Words.size() < 6) {
		return;
	}
	Cell const at(atoi(step.Words[4].c_str()), atoi(step.Words[5].c_str()));
	OverlayType const type = OverlayType(OverlayTypeClass::From_Name(step.Words[3].c_str()));
	if (type == OVERLAY_NONE || !Map.In_Radar(at)) {
		DebugString("AUTOTEST overlaypack: no such type or cell\n");
		return;
	}
	Map[at].Overlay = type;
	Map[at].OverlayData = 0;

	std::vector<std::pair<CellClass *, std::pair<OverlayType, int>>> before;
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		if (cell->Overlay != OVERLAY_NONE) {
			before.push_back({cell, {cell->Overlay, cell->OverlayData}});
		}
	}

	int const format = std::exchange(NewINIFormat, step.Argument_Int());
	CCINIClass ini;
	OverlayClass::Write_INI(ini);
	for (auto const & [cell, overlay] : before) {
		cell->Overlay = OVERLAY_NONE;
		cell->OverlayData = 0;
	}
	OverlayClass::Read_INI(ini);
	NewINIFormat = format;

	int different = 0;
	for (auto const & [cell, overlay] : before) {
		different += cell->Overlay != overlay.first || cell->OverlayData != overlay.second ? 1 : 0;
	}
	DebugString("AUTOTEST overlaypack %d: type %d of %d reads back as %d, overlays %d different %d\n", step.Argument_Int(), (int)type, OverlayTypes.Count(), (int)Map[at].Overlay, (int)before.size(), different);
}


// trees: writes every terrain object on the map with its cell, strength, armor, whether it is immune, and its cell's overlay.
static void Trees_Step(StepType const &)
{
	for (int index = 0; index < Terrains.Count(); index++) {
		TerrainClass * terrain = Terrains[index];
		DebugString("AUTOTEST tree %s at %d,%d strength %d armor %d immune %d overlay %d\n", terrain->Class->Name(), terrain->Get_Cell().X, terrain->Get_Cell().Y, terrain->Strength, (int)terrain->Class->Armor, (int)terrain->Class->IsImmune, (int)Map[terrain->Get_Cell()].Overlay);
	}
}


// Whether a construction yard fits on a numbered start: level ground that takes a building, holding no overlay, terrain
// object or building. The starting units do not count. Writes the first cell in the way.
static bool Report_Yard_Room(int number, Cell const & start)
{
	for (int y = -2; y <= 3; y++) {
		for (int x = -2; x <= 3; x++) {
			Cell const spot(start.X + x, start.Y + y);
			CellClass const & cell = Map[spot];
			TerrainClass const * terrain = cell.Cell_Terrain();
			BuildingClass const * building = cell.Cell_Building();
			bool const uneven = cell.Height != Map[start].Height || cell.Ramp != RAMP_NONE;
			if (!Map.In_Local_Radar(spot) || uneven || cell.Overlay != OVERLAY_NONE || terrain != NULL || building != NULL || !::Ground[cell.Land_Type()].Build) {
				DebugString("AUTOTEST   randommap start %d at %d,%d has no room: cell %d,%d uneven %d overlay %s object %s land %d\n", number, start.X, start.Y,
					spot.X, spot.Y, (int)uneven, cell.Overlay == OVERLAY_NONE ? "none" : OverlayTypes[cell.Overlay]->Name(),
					building != NULL ? building->Class->Name() : terrain != NULL ? terrain->Class->Name() : "none", (int)cell.Land_Type());
				return(false);
			}
		}
	}
	return(true);
}


// randommap: writes the scenario lighting, the number of trees and other terrain objects, the number of
// GALITE lamps, how many more trees the generator's woods could have planted, and the checksums of the RMGMD.INI
// settings and of the rules that cover them, for checking what the map generator made.
static void Randommap_Step(StepType const &)
{
	int trees = 0;
	for (int index = 0; index < Terrains.Count(); index++) {
		if (Starts_With_No_Case(Terrains[index]->Class->Name(), "TREE")) {
			trees++;
		}
	}
	int lamps = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		if (stricmp(Buildings[index]->Class->Name(), "GALITE") == 0) {
			lamps++;
		}
	}
	DebugString("AUTOTEST   randommap random %d ambient %d current %d tint %d,%d,%d ground %d level %d ion ambient %d\n", (int)Scen->IsRandom,
		Scen->AmbientLight, Scen->CurrentAmbientLight, Scen->RedTint, Scen->GreenTint, Scen->BlueTint, Scen->GroundLight, Scen->LevelLight, Scen->IonAmbientLight);
	DebugString("AUTOTEST   randommap trees %d other terrain %d lamps %d, %d more trees allowed\n", trees, Terrains.Count() - trees, lamps, RandomMapGen.TreesLeft);
	DebugString("AUTOTEST   randommap settings checksum %08X rules checksum %08X\n", (unsigned)RandomMapGen.Settings.Unique_ID(),
		(unsigned)RulesClass::Get_Rule_Unique_ID());

	// A fingerprint of the generated terrain, so two builds can be shown to make the same map from one seed.
	std::uint32_t hash = FNV_BASIS;
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		if (Map.In_Radar(cell->Fetch_CellID())) {
			hash = Fnv_Add_U32(hash, (std::uint32_t)cell->Fetch_CellID().As_Int());
			hash = Fnv_Add_U32(hash, (std::uint32_t)(cell->Height | (cell->Ramp << 8) | (cell->Overlay << 16)));
			hash = Fnv_Add_U32(hash, (std::uint32_t)(cell->ITType | (cell->SubTile << 16) | (cell->OverlayData << 24)));
		}
	}
	for (int index = 0; index < Terrains.Count(); index++) {
		hash = Fnv_Add_U32(hash, (std::uint32_t)Terrains[index]->Get_Cell().As_Int());
	}
	for (int number = 0; number < MAX_START_WAYPOINTS; number++) {
		hash = Fnv_Add_U32(hash, Scen->Is_Valid_Waypoint(number) ? (std::uint32_t)Scen->Get_Waypoint_Cell(number).As_Int() : 0xFFFFFFFFu);
	}

	// The numbered starts: ground for a yard (a cell holding ore counts as level), reach, nearest ore and spread.
	int starts = 0;
	int level = 0;
	int reach = 0;
	int ore_far = 0;
	int ore_sum = 0;
	int nearest_pair = 100000;
	int yards = 0;
	Cell first = CELL_NONE;
	for (int number = 0; number < MAX_START_WAYPOINTS && Scen->Is_Valid_Waypoint(number); number++) {
		Cell const start = Scen->Get_Waypoint_Cell(number);
		starts++;
		if (first == CELL_NONE) {
			first = start;
		}
		bool flat = true;
		for (int y = -2; y <= 3; y++) {
			for (int x = -2; x <= 3; x++) {
				CellClass const & beside = Map[Cell(start.X + x, start.Y + y)];
				flat = flat && Map.In_Radar(beside.Fetch_CellID()) && beside.Height == Map[start].Height && beside.Ramp == RAMP_NONE && (::Ground[beside.Land_Type()].Build || beside.Tiberium_Value() > 0);
			}
		}
		level += flat ? 1 : 0;
		yards += Report_Yard_Room(number, start) ? 1 : 0;
		reach += Map.Is_Same_Cell_Zone(first, start) ? 1 : 0;
		int ore = 99;
		for (int radius = 0; radius < 99 && ore == 99; radius++) {
			for (int y = -radius; y <= radius && ore == 99; y++) {
				for (int x = -radius; x <= radius; x++) {
					Cell const spot(start.X + x, start.Y + y);
					if (std::max(std::abs(x), std::abs(y)) == radius && Map.In_Radar(spot) && Map[spot].Tiberium_Value() > 0) {
						ore = radius;
						break;
					}
				}
			}
		}
		ore_far = std::max(ore_far, ore);
		ore_sum += ore;
		for (int other = 0; other < number; other++) {
			Cell const there = Scen->Get_Waypoint_Cell(other);
			nearest_pair = std::min(nearest_pair, std::max(std::abs(start.X - there.X), std::abs(start.Y - there.Y)));
		}
	}
	DebugString("AUTOTEST   randommap map %d,%d starts %d level %d reach %d ore max %d mean %d closest pair %d fingerprint %08X\n",
		Map.PlayRect.Width, Map.PlayRect.Height, starts, level, reach, ore_far, starts > 0 ? ore_sum / starts : 0, nearest_pair, (unsigned)hash);
	DebugString("AUTOTEST   randommap room for a construction yard at %d of %d starts\n", yards, starts);
}


/// <summary>
/// Finds the house a script names: "player", a spawn name, country name or IniName, or #n for the house at position n. A name with a real underscore such as RU_Forces matches first; otherwise an underscore stands for a space.
/// </summary>
/// <param name="name">The name as the script writes it.</param>
/// <returns>Returns the house, or NULL when no house has that name.</returns>
static HouseClass * Named_House(std::string name)
{
	if (stricmp(name.c_str(), "player") == 0) {
		return(PlayerPtr);
	}
	if (!name.empty() && name[0] == '#') {
		int const position = std::atoi(name.c_str() + 1);
		return(position >= 0 && position < Houses.Count() ? Houses[position] : NULL);
	}
	std::string spaced = name;
	std::replace(spaced.begin(), spaced.end(), '_', ' ');
	for (int pass = 0; pass < 2; pass++) {
		std::string const & wanted = pass == 0 ? name : spaced;
		if (pass == 1 && spaced == name) {
			break;
		}
		HouseClass * owner = House_From_Name(wanted.c_str());
		// A skirmish's computer players are found by their names in the lobby, such as "Medium AI".
		for (int index = 0; owner == NULL && index < Houses.Count(); index++) {
			if (stricmp(Houses[index]->IniName, wanted.c_str()) == 0) {
				owner = Houses[index];
			}
		}
		if (owner != NULL) {
			return(owner);
		}
	}
	return(NULL);
}


// The trigger and the first object a tagtype step attached its tag to, which trigaction hands to the action.
static TriggerClass * TaggedTrigger = NULL;
static TechnoClass * TaggedObject = NULL;
// The actions that the trigger of the next tagevent step gets, set by a tagactions step.
static std::string TagActions = "0";

// TaggedTrigger while the game still holds it; a trigger that does not repeat is deleted once it has sprung.
static TriggerClass * Live_Tagged_Trigger(void)
{
	return(Triggers.ID(TaggedTrigger) != -1 ? TaggedTrigger : NULL);
}

// TaggedObject while the game still holds it; an object that died or was deleted since the tagtype step gives NULL.
static TechnoClass * Live_Tagged_Object(void)
{
	return(TaggedObject != NULL && Technos.ID(TaggedObject) != -1 ? TaggedObject : NULL);
}

// tagtype <TypeID>: attaches one test tag, with one test trigger, to every object of the type whoever owns it, so that
// an action that works on the objects attached to its trigger has some. The trigger belongs to no map; trigaction
// passes it to the action along with the first object tagged.
static void Tag_Type_Step(StepType const & step)
{
	TagTypeClass * tagtype = TagTypeClass::Find_Or_Make("AUTOTAG");
	TriggerTypeClass * trigtype = TriggerTypeClass::Find_Or_Make("AUTOTRIG");
	if (tagtype == NULL || trigtype == NULL) {
		DebugString("AUTOTEST   tagtype %s: no tag type\n", step.Argument.c_str());
		return;
	}
	if (!tagtype->Is_Linked(trigtype)) {
		tagtype->Link(trigtype);
	}
	TagClass * tag = new TagClass(tagtype);
	TaggedTrigger = tag->Trigger;
	TaggedObject = NULL;
	int tagged = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (!techno->IsInLimbo && Is_Techno_Named(techno, step.Argument) && techno->Attach_Tag(tag)) {
			TaggedObject = TaggedObject != NULL ? TaggedObject : techno;
			tagged++;
		}
	}
	DebugString("AUTOTEST   tagtype %s: %d objects\n", step.Argument.c_str(), tagged);
}


// trigactionline <fields>: reads actions as a map writes them, "<count>,<action>,<fields from the second on>..." with no
// spaces, and carries them out as one trigger does for the player's house with the objects of the last tagtype step.
static void Trigger_Action_Line_Step(StepType const & step)
{
	std::vector<char> text(step.Argument.begin(), step.Argument.end());
	text.push_back('\0');
	char const * const number = std::strtok(text.data(), ",");
	int const count = number != NULL ? std::max(1, std::atoi(number)) : 1;
	std::vector<std::unique_ptr<TActionClass>> actions;
	for (int index = 0; index < count; index++) {
		actions.push_back(std::make_unique<TActionClass>());
		actions.back()->Read_INI();
		if (index > 0) {
			actions[index - 1]->Next = actions[index].get();
		}
	}
	for (std::unique_ptr<TActionClass> const & action : actions) {
		bool const done = (*action)(PlayerPtr, Live_Tagged_Object(), Live_Tagged_Trigger(), Cell(0, 0));
		DebugString("AUTOTEST   trigactionline %s: action %d, value %d, extra %d, %s\n", step.Argument.c_str(), (int)action->Action, action->Data.Value, action->Extra, done ? "done" : "failed");
		if (count > 1) {
			LightConvertClass const * const tile = TileDrawers.Count() > 0 ? TileDrawers[0] : NULL;
			DebugString("AUTOTEST   scenario tint %d,%d,%d, first tile tint %d,%d,%d\n", Scen->RedTint, Scen->GreenTint, Scen->BlueTint,
				tile != NULL ? tile->NormalRedTint : -1, tile != NULL ? tile->NormalGreenTint : -1, tile != NULL ? tile->NormalBlueTint : -1);
		}
	}
}


// trigaction <number> <value> <waypoint> [extra]: carries out that trigger action for the player's house, as a
// trigger would. The value fills the action's number, house or time field. The extra number fills the field some
// actions read where others put a waypoint, such as the amount of Auxiliary Power. After a tagtype step, the action
// has that step's trigger and first object.
static void Trigger_Action_Step(StepType const & step)
{
	TActionClass * action = new TActionClass;
	action->Action = (TActionType)step.Argument_Int();
	action->Data.Value = step.X;
	action->EffectLocation = step.Y;
	action->Extra = step.Words.size() > 5 ? std::atoi(step.Words[5].c_str()) : 0;

	// "<number>@<House>" runs the action for that house, with underscores for spaces, instead of the player's.
	HouseClass * house = PlayerPtr;
	std::size_t const at = step.Argument.find('@');
	if (at != std::string::npos) {
		house = Named_House(step.Argument.substr(at + 1));
	}
	bool const done = house != NULL && (*action)(house, Live_Tagged_Object(), Live_Tagged_Trigger(), Cell(0, 0));
	Point2D const view = TacticalMap->Get_Tactical_Position();
	DebugString("AUTOTEST   trigaction %d value %d waypoint %d: %s, view %d,%d, scenario tint %d,%d,%d, first tile tint %d,%d,%d, waypoint cell %d,%d, lightning storm active %d pending %d\n", (int)action->Action, step.X, step.Y, done ? "done" : "failed", view.X, view.Y,
		Scen->RedTint, Scen->GreenTint, Scen->BlueTint,
		TileDrawers.Count() > 0 ? TileDrawers[0]->NormalRedTint : -1, TileDrawers.Count() > 0 ? TileDrawers[0]->NormalGreenTint : -1, TileDrawers.Count() > 0 ? TileDrawers[0]->NormalBlueTint : -1,
		Scen->Is_Valid_Waypoint(step.Y) ? Scen->Get_Waypoint_Cell(step.Y).X : -1, Scen->Is_Valid_Waypoint(step.Y) ? Scen->Get_Waypoint_Cell(step.Y).Y : -1,
		(int)LightningStormClass::Is_Active(), (int)(LightningStormClass::Is_Active_Or_Pending() && !LightningStormClass::Is_Active()));
	delete action;
}


// tagevent <TypeID|general>[@<House>] <event fields> [<persistence> [x y]]: makes a trigger owned by the house (the
// player's when none is named) that waits on the one event, written as a map's [Events] line writes it after the
// count, such as 81,2,1,GAPOWR. The next trigaction runs with this trigger. Its tag rides on every object of the type, only the one on cell x,y when a cell is
// given, or with "general" joins the general tags that are polled every frame, or with "cell" rides on the cell x,y
// itself. The persistence is 0 (volatile, the default), 1 or 2, as a map's [Tags] gives it. The trigger has the actions of a tagactions step
// just before it, or none; the log gets an AUTOTEST sprung line each time it springs.
std::string Word(std::vector<std::string> const & words, std::size_t index);
void Run(StepType const & step);
static bool Step_From_Line(char const * line, StepType & step);
static bool Write_Sync_Recording(char const * path);

static void Tag_Event_Step(StepType const & step)
{
	static int made = 0;
	std::string target = Word(step.Words, 2);
	std::string const fields = Word(step.Words, 3);
	std::string const persistence = Word(step.Words, 4).empty() ? "0" : Word(step.Words, 4);
	bool const on_cell = !Word(step.Words, 6).empty();
	Cell const cell(std::atoi(Word(step.Words, 5).c_str()), std::atoi(Word(step.Words, 6).c_str()));

	HouseClass * house = PlayerPtr;
	std::size_t const at = target.find('@');
	if (at != std::string::npos) {
		house = Named_House(target.substr(at + 1));
		target = target.substr(0, at);
	}
	if (house == NULL || fields.empty()) {
		DebugString("AUTOTEST   tagevent %s: no such house or no event\n", step.Line.c_str());
		return;
	}

	made++;
	std::string const name = "ATEV" + std::to_string(made);
	CCINIClass ini;
	ini.Put_String("Triggers", name.c_str(), (std::string(house->Class->Name()) + ",<none>," + name + ",0,1,1,1,0").c_str());
	ini.Put_String("Events", name.c_str(), ("1," + fields).c_str());
	ini.Put_String("Actions", name.c_str(), std::exchange(TagActions, "0").c_str());
	ini.Put_String("Tags", name.c_str(), (persistence + "," + name + "," + name).c_str());

	TriggerTypeClass * trigtype = TriggerTypeClass::Find_Or_Make(name.c_str());
	TagTypeClass * tagtype = TagTypeClass::Find_Or_Make(name.c_str());
	if (trigtype == NULL || tagtype == NULL || !trigtype->Read_INI(ini) || !tagtype->Read_INI(ini)) {
		DebugString("AUTOTEST   tagevent %s: the trigger could not be made\n", step.Line.c_str());
		return;
	}

	int attached = 0;
	if (stricmp(target.c_str(), "general") == 0) {
		LogicTags.Add(Find_Or_Make(tagtype));
		attached = 1;
	} else if (stricmp(target.c_str(), "cell") == 0) {
		if (on_cell) {
			Map[cell].Attach_Tag(Find_Or_Make(tagtype));
			attached = 1;
		}
	} else {
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->IsActive && stricmp(techno->TClass->Name(), target.c_str()) == 0 && (!on_cell || Cell_Or_None(techno) == cell)) {
				techno->Attach_Tag(Find_Or_Make(tagtype));
				attached++;
			}
		}
	}
	TaggedTrigger = Find_Or_Make(trigtype);
	DebugString("AUTOTEST   tagevent %s event %s house %s on %s: %d attached\n", name.c_str(), fields.c_str(), house->Class->Name(), target.c_str(), attached);
}


// tagactions <fields>: gives the trigger of the next tagevent step these actions, written as a map's [Actions] line has them.
static void Tag_Actions_Step(StepType const & step)
{
	TagActions = step.Argument;
}


// How many times the trigger type has sprung this run, or 0 for NULL or a type that has not sprung.
int Trigger_Springs(TriggerTypeClass const * type)
{
	std::map<TriggerTypeClass const *, int>::const_iterator const found = TriggerSprings.find(type);
	return(found != TriggerSprings.end() ? found->second : 0);
}


// triggerlog <0|1>: writes a line each time a trigger springs. triggercoverage: writes each trigger
// type with how many times it has sprung this run, then the types that have not sprung at all.
static void Trigger_Coverage_Step(StepType const &)
{
	std::vector<std::string> never;
	for (int index = 0; index < TriggerTypes.Count(); index++) {
		TriggerTypeClass const * type = TriggerTypes[index];
		int const fired = Trigger_Springs(type);
		DebugString("AUTOTEST trigger coverage %s '%s' house %s fired %d\n", (char const *)type->IniName, (char const *)type->GivenName, type->House != NULL ? type->House->Class->Name() : "NOHOUSE", fired);
		if (fired == 0) {
			never.push_back(std::string((char const *)type->IniName) + " '" + (char const *)type->GivenName + "'");
		}
	}

	// A message holds 4096 bytes at most, so a long list goes out as several lines of about 3000 bytes.
	std::string chunk;
	bool first = true;
	auto flush = [&]() {
		if (first) {
			DebugString("AUTOTEST trigger never fired (%d of %d): %s\n", (int)never.size(), TriggerTypes.Count(), chunk.c_str());
		} else {
			DebugString("AUTOTEST trigger never fired (continued): %s\n", chunk.c_str());
		}
		first = false;
		chunk.clear();
	};
	for (std::string const & entry : never) {
		if (!chunk.empty() && chunk.size() + entry.size() + 2 > 3000) {
			flush();
		}
		if (!chunk.empty()) {
			chunk += ", ";
		}
		chunk += entry;
	}
	if (never.empty()) {
		chunk = "none";
	}
	flush();
}


// Wait steps: waitcell, waittrigger, waitowns, waitlocal, waitgone, waitlog, waitreplay and waitgame pause the script until their condition
// holds, or until their timeout passes. Their words are the line's frame and command, then the
// arguments: see the wait functions below for each one's word positions.

// The wait commands, each with the fewest words its line needs and the word that holds its timeout. waitcell and
// waitgone are: frame, command, TypeID, x, y, then radius and timeout. waittrigger is: frame, command, trigger, timeout.
// waitowns is: frame, command, house, TypeID, count, timeout. waitlocal is: frame, command, index, value, timeout.
// waitlog is: frame, command, timeout, text. waitreplay and waitgame are: frame, command, timeout.
struct WaitLayout
{
	char const * Command;
	std::size_t MinWords;
	std::size_t TimeoutWord;
};

static WaitLayout const Wait_Layouts[] = {
	{"waitcell", 5, 6},
	{"waitgone", 5, 6},
	{"waittrigger", 3, 3},
	{"waitowns", 5, 5},
	{"waitlocal", 4, 4},
	{"waitlog", 4, 2},
	{"waitreplay", 2, 2},
	{"waitgame", 2, 2},
};


// The layout of a wait command, or NULL for any other command.
static WaitLayout const * Find_Wait_Layout(std::string const & command)
{
	for (WaitLayout const & layout : Wait_Layouts) {
		if (command == layout.Command) {
			return(&layout);
		}
	}
	return(NULL);
}


bool Is_Wait_Command(std::string const & command)
{
	return(Find_Wait_Layout(command) != NULL);
}


// The whitespace-separated words of a script line: the frame, the command, then the arguments.
std::vector<std::string> Line_Words(std::string const & line)
{
	std::istringstream stream(line);
	std::vector<std::string> words;
	std::string word;
	while (stream >> word) {
		words.push_back(word);
	}
	return(words);
}


// Word <index> of a script line, or an empty string when the line has no such word.
std::string Word(std::vector<std::string> const & words, std::size_t index)
{
	return(index < words.size() ? words[index] : std::string());
}


// Word <index> as a number, or fallback when the line has no such word.
int Number(std::vector<std::string> const & words, std::size_t index, int fallback)
{
	return(index < words.size() ? std::atoi(words[index].c_str()) : fallback);
}


// Whether word <first> or word <second> of a script line is name.
bool Either_Word_Is(std::vector<std::string> const & words, std::size_t first, std::size_t second, char const * name)
{
	return(Word(words, first) == name || Word(words, second) == name);
}


// Splits the first count words of an argument at its spaces or tabs and returns them. rest gets the text after
// them, from its first non-blank character on, so inner spaces are kept. rest is empty when no such text follows,
// and then the list may hold fewer than count words.
std::vector<std::string> Split_Argument(std::string const & argument, std::size_t count, std::string & rest)
{
	std::vector<std::string> words;
	rest.clear();
	std::size_t start = 0;
	while (words.size() < count) {
		std::size_t const gap = argument.find_first_of(" \t", start);
		words.push_back(argument.substr(start, gap - start));
		if (gap == std::string::npos) {
			return(words);
		}
		start = argument.find_first_not_of(" \t", gap);
		if (start == std::string::npos) {
			return(words);
		}
	}
	rest = argument.substr(start);
	return(words);
}


// The fewest words a wait line needs. A command that is not in the wait table gets waitlocal's value.
std::size_t Wait_Min_Words(std::string const & command)
{
	WaitLayout const * layout = Find_Wait_Layout(command);
	return(layout != NULL ? layout->MinWords : 4);
}


// The word that holds a wait's timeout. A command that is not in the wait table gets waitlocal's value.
std::size_t Wait_Timeout_Word(std::string const & command)
{
	WaitLayout const * layout = Find_Wait_Layout(command);
	return(layout != NULL ? layout->TimeoutWord : 4);
}


// How many objects of the type the house has on the map, not counting those in limbo.
template<typename T>
int Placed_Count_In(DynamicVectorClass<T *> & list, HouseClass const * house, TechnoTypeClass const * type)
{
	int count = 0;
	for (int index = 0; index < list.Count(); index++) {
		T const * object = list[index];
		if (object != NULL && !object->IsInLimbo && object->House == house && object->TClass == type) {
			count++;
		}
	}
	return(count);
}


// How many of the type the house owns and has placed. A structure still in production is in the
// house's quantity but not on the map, so it is not counted. An upgrade counts on the structure it is on.
int Placed_Count(HouseClass const * house, TechnoTypeClass const * type)
{
	int upgrades = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == house && !building->IsInLimbo) {
			upgrades += static_cast<int>(std::count(std::begin(building->Upgrades), std::end(building->Upgrades), type));
		}
	}
	return(upgrades + Placed_Count_In(Buildings, house, type) + Placed_Count_In(Units, house, type)
		+ Placed_Count_In(Infantry, house, type) + Placed_Count_In(Aircraft, house, type));
}


// Why a wait line cannot run as written, or an empty string when it can.
std::string Wait_Problem(std::vector<std::string> const & words)
{
	std::string const command = Word(words, 1);
	if (words.size() < Wait_Min_Words(command)) {
		return("too few arguments");
	}
	if ((command == "waitcell" || command == "waitgone") && Find_Type(Word(words, 2)) == NULL) {
		return("no such type " + Word(words, 2));
	}
	if (command == "waittrigger" && TriggerTypeClass::From_Name(Word(words, 2).c_str()) == NULL) {
		return("no such trigger " + Word(words, 2));
	}
	if (command == "waitowns") {
		if (Named_House(Word(words, 2)) == NULL) {
			return("no such house " + Word(words, 2));
		}
		if (Find_Type(Word(words, 3)) == NULL) {
			return("no such type " + Word(words, 3));
		}
	}
	if (command == "waitlocal") {
		bool value = false;
		if (!Scen->Fetch_Local_Value(Number(words, 2, -1), value)) {
			return("no such local variable " + Word(words, 2));
		}
	}
	return("");
}


// Whether a wait's condition holds now. A line that has a problem never holds.
bool Wait_Met(std::vector<std::string> const & words)
{
	std::string const command = Word(words, 1);
	if (words.size() < Wait_Min_Words(command)) {
		return(false);
	}
	if (command == "waitcell") {
		Cell const cell(Number(words, 3, 0), Number(words, 4, 0));
		int const radius = Number(words, 5, 2);
		std::string const name = Word(words, 2);
		return(Player_Object_Within(Units, name, cell, radius) || Player_Object_Within(Infantry, name, cell, radius)
			|| Player_Object_Within(Buildings, name, cell, radius) || Player_Object_Within(Aircraft, name, cell, radius));
	}
	if (command == "waitgone") {
		return(Strike_Target(Word(words, 2), Number(words, 3, 0), Number(words, 4, 0), Number(words, 5, 3)) == NULL);
	}
	if (command == "waittrigger") {
		return(Trigger_Springs(TriggerTypeClass::From_Name(Word(words, 2).c_str())) > 0);
	}
	if (command == "waitowns") {
		HouseClass * house = Named_House(Word(words, 2));
		TechnoTypeClass const * type = Find_Type(Word(words, 3));
		if (house == NULL || type == NULL) {
			return(false);
		}
		int const count = Placed_Count(house, type);
		int const wanted = Number(words, 4, 0);
		return(wanted > 0 ? count >= wanted : count == 0);
	}
	if (command == "waitlocal") {
		bool value = false;
		bool const legal = Scen->Fetch_Local_Value(Number(words, 2, -1), value);
		return(legal && value == (Number(words, 3, 0) != 0));
	}
	if (command == "waitlog") {
		return(IsWaitTextSeen);
	}
	if (command == "waitreplay") {
		return(Replay_Is_Playing());
	}
	if (command == "waitgame") {
		return(Frame < WaitBegan);
	}
	return(false);
}


// Is the step at the front a waitgame that has begun? The frames of the new game are lower than its own.
bool Is_Next_Game_Awaited(void)
{
	return(Next < Steps.size() && WaitChecked == Next && Steps[Next].Command == "waitgame");
}


// Ends the wait at the front of the script once its condition holds or its timeout passes. The
// steps after it move by the frames the wait took, so they keep their spacing from the wait line.
// Returns false while the wait goes on.
bool Wait_Over(StepType const & step)
{
	int const timeout = Number(step.Words, Wait_Timeout_Word(step.Command), Wait_Default_Timeout);
	int const start = std::max(step.Frame + WaitShift, WaitBegan);
	bool const met = Wait_Met(step.Words);
	if (!met && Frame < start + timeout) {
		return(false);
	}
	int const end = met ? Frame : start + timeout;
	// The lines after a waitgame count from the start of the new game.
	bool const is_new_game = met && step.Command == "waitgame";
	WaitShift = is_new_game ? 0 : end - step.Frame;
	if (met) {
		DebugString("AUTOTEST wait done at frame %d: %s\n", end, step.Line.c_str());
	} else {
		DebugString("AUTOTEST wait timed out: %s\n", step.Line.c_str());
	}
	return(true);
}


static ScriptPlaceType Script_Place(void)
{
	ScriptPlaceType place{Next, WaitShift, WaitChecked, WaitBegan, Map.ActiveTab, {}};
	for (auto const & [type, springs] : TriggerSprings) {
		place.Springs[type->Name()] = springs;
	}
	return(place);
}


static void Set_Script_Place(ScriptPlaceType const & place)
{
	Next = place.Next;
	WaitShift = place.WaitShift;
	WaitChecked = place.WaitChecked;
	WaitBegan = place.WaitBegan;
	TriggerSprings.clear();
	for (TriggerTypeClass const * type : TriggerTypes) {
		auto const found = place.Springs.find(type->Name());
		if (found != place.Springs.end()) {
			TriggerSprings[type] = found->second;
		}
	}
}


static std::string Save_Trip_File(SaveTripType const & trip, char const * ending)
{
	return(Saved_Game_Name((trip.Name + ending).c_str()));
}


// Writes what a later process needs to play on from the trip's save: the frames, the script's place and the hash of each frame.
static void Write_Save_Trip(SaveTripType const & trip)
{
	std::ofstream file(Save_Trip_File(trip, ".trip"));
	ScriptPlaceType const & place = trip.Place;
	file << trip.Frame << ' ' << trip.Span << ' ' << place.Next << ' ' << place.WaitShift << ' ' << place.WaitChecked << ' ' << place.WaitBegan << ' ' << place.Tab << '\n';
	file << place.Springs.size() << '\n';
	for (auto const & [name, springs] : place.Springs) {
		file << name << ' ' << springs << '\n';
	}
	file << trip.Hashes.size() << '\n';
	for (SimStateHash const & hash : trip.Hashes) {
		file << hash.State << ' ' << hash.Targets << '\n';
	}
}


static bool Read_Save_Trip(SaveTripType & trip)
{
	std::ifstream file(Save_Trip_File(trip, ".trip"));
	ScriptPlaceType & place = trip.Place;
	std::size_t count = 0;
	file >> trip.Frame >> trip.Span >> place.Next >> place.WaitShift >> place.WaitChecked >> place.WaitBegan >> place.Tab >> count;
	for (std::size_t index = 0; file && index < count; index++) {
		std::string name;
		int springs = 0;
		file >> name >> springs;
		place.Springs[name] = springs;
	}
	file >> count;
	for (std::size_t index = 0; file && index < count; index++) {
		SimStateHash hash;
		file >> hash.State >> hash.Targets;
		trip.Hashes.push_back(hash);
	}
	return(!file.fail() && !trip.Hashes.empty());
}


static void Load_Save_Trip(SaveTripType & trip)
{
	CopyFileA(Save_Trip_File(trip, ".SAV").c_str(), Saved_Game_Name(SaveManager.Quick_Save_File().c_str()).c_str(), FALSE);
	SpecialDialog = SDLG_QUICKLOAD;
	trip.Phase = SaveTripType::PhaseType::LOADING;
}


// Writes the recent random draws, targets and missions beside a dump, when the syncrec step has switched the recorder on.
static void Record_Save_Trip(std::string const & dump)
{
	if (SyncRecorder.Is_Recording()) {
		Write_Sync_Recording((dump + ".rec").c_str());
	}
}


// Keeps or compares the state of this frame for the savetrip at the front. Runs before the frame's steps.
static void Save_Trip_Before_Steps(void)
{
	using PhaseType = SaveTripType::PhaseType;
	if (SaveTrips.empty()) {
		return;
	}
	SaveTripType & trip = SaveTrips.front();
	int const place = Frame - trip.Frame - 1;
	bool const is_first_pass = trip.Phase == PhaseType::PLAYED;
	if ((!is_first_pass && trip.Phase != PhaseType::AGAIN) || place < 0) {
		return;
	}

	SimStateHash const hash = Compute_Sim_State_Hash();
	if (is_first_pass) {
		if (trip.Hashes.empty()) {
			CopyFileA(Saved_Game_Name(SaveManager.Quick_Save_File().c_str()).c_str(), Save_Trip_File(trip, ".SAV").c_str(), FALSE);
		}
		trip.Hashes.push_back(hash);
	} else if (place < (int)trip.Hashes.size() && (hash.State != trip.Hashes[place].State || hash.Targets != trip.Hashes[place].Targets)) {
		if (trip.Differing++ == 0) {
			trip.FirstDiffering = Frame;
			trip.IsTargetsOnly = true;
		}
		trip.IsTargetsOnly = trip.IsTargetsOnly && hash.State == trip.Hashes[place].State;
	}

	if (!is_first_pass && place == 0 && Map.ActiveTab != trip.Place.Tab) {
		Map.Set_Tab(trip.Place.Tab);
	}

	bool const is_last = place + 1 >= trip.Span;
	if (place == 0 || is_last || Frame == trip.ExtraDump) {
		std::string const point = place == 0 ? "first.dmp" : is_last ? "last.dmp" : "extra.dmp";
		std::string const played = Save_Trip_File(trip, ("-played-" + point).c_str());
		if (is_first_pass) {
			Dump_Game_State(played.c_str(), false);
			Record_Save_Trip(played);
		} else {
			std::string const own = Save_Trip_File(trip, ((trip.IsResumed ? "-fresh-" : "-loaded-") + point).c_str());
			Record_Save_Trip(own);
			if (!Compare_Game_State(played.c_str(), (own + ".txt").c_str())) {
				DebugString("AUTOTEST savetrip %s: the state on frame %d differs, see %s.txt\n", trip.Name.c_str(), Frame, own.c_str());
				Dump_Game_State(own.c_str(), false);
			}
		}
	}
	if (!is_last) {
		return;
	}
	if (is_first_pass) {
		Write_Save_Trip(trip);
		Load_Save_Trip(trip);
		return;
	}
	if (trip.Differing == 0) {
		DebugString("AUTOTEST savetrip %s: %d frames after the save on frame %d are the same%s\n", trip.Name.c_str(), trip.Span, trip.Frame,
			trip.IsResumed ? " in a new process" : "");
	} else {
		DebugString("AUTOTEST savetrip %s: DIFFERS from frame %d, in %d of the %d frames after the save on frame %d%s%s\n", trip.Name.c_str(),
			trip.FirstDiffering, trip.Differing, trip.Span, trip.Frame, trip.IsTargetsOnly ? ", in targets alone" : "", trip.IsResumed ? " in a new process" : "");
	}
	SaveTrips.pop_front();
	if (SaveTrips.empty() && QuitAfterSaveTrips) {
		DebugString("AUTOTEST quit\n");
		std::exit(0);
	}
}


// Asks for the save of the savetrip at the front once its frame has come and a player could save. Runs after the frame's steps.
static void Save_Trip_After_Steps(void)
{
	if (SaveTrips.empty()) {
		return;
	}
	SaveTripType & trip = SaveTrips.front();
	if (trip.Phase == SaveTripType::PhaseType::WAITING && Frame >= trip.Frame && SaveManagerClass::Quick_Save_Allowed()) {
		trip.Frame = Frame;
		trip.Place = Script_Place();
		trip.Phase = SaveTripType::PhaseType::PLAYED;
		SaveManager.Request_Quick_Save();
	}
}


// Adds each word of the text that holds a letter, in upper case, as a file name the check may read.
static void Add_Stock_Names(std::set<std::string> & names, char const * text)
{
	std::string word;
	bool letter = false;
	for (char const * at = text; ; at++) {
		unsigned char const c = static_cast<unsigned char>(*at);
		if (std::isalnum(c) || c == '_') {
			word += static_cast<char>(std::toupper(c));
			letter = letter || std::isalpha(c);
		} else {
			if (letter && word.size() <= 16) {
				names.insert(word);
			}
			word.clear();
			letter = false;
		}
		if (c == '\0') {
			break;
		}
	}
}


// The counts the stockcheck step writes to its summary line.
struct StockCheckCounts {
	int found_voxels = 0;
	int found_anims = 0;
	int found_shapes = 0;
	int found_pictures = 0;
	int pairs = 0;
	int refused_voxels = 0;
	int refused_anims = 0;
	int refused_shapes = 0;
	int refused_pictures = 0;
	int frames = 0;
	int empty_shapes = 0;
	int mixes = 0;
	int entries = 0;
};


// Adds the words of the INI files and of the engine's own code to the names, and counts the INI files and sections read.
static void Stock_Check_Names(std::set<std::string> & names, int & sections, int & sources_read)
{
	static char const * const sources[] = {
		"ART.INI", "ARTMD.INI", "RULES.INI", "RULESMD.INI", "UI.INI", "UIMD.INI", "MISSION.INI", "MISSIONMD.INI",
		"THEME.INI", "THEMEMD.INI", "BATTLE.INI", "BATTLEMD.INI", "AI.INI", "AIMD.INI", "SOUND.INI", "SOUNDMD.INI",
		"MULTI.INI", "MULTIMD.INI", "EVA.INI", "EVAMD.INI", "SCORE.INI", "SCOREMD.INI", "CAMEO.INI", "CAMEOMD.INI"};

	// Picture names the engine's own code opens by name, such as the loading screens and the side pictures.
	static char const * const coded[] = {"ARBI", "DJBI", "FRAI", "GBRI", "GERI", "JAPI", "LATI", "OBSI", "RUSI", "USAI", "YRII",
		"LOADING", "TITLE", "LOAD400A", "LOAD400B", "LOAD400C", "LOAD400D", "LOAD480A", "LOAD480B", "LOAD480C", "LOAD480D",
		"LOAD600A", "LOAD600B", "LOAD600C", "LOAD600D", "SBACK", "SBACKH", "02D", "NODI", "GDII"};
	for (char const * text : coded) {
		Add_Stock_Names(names, text);
	}
	for (char const * source : sources) {
		CCFileClass file(source);
		CCINIClass ini;
		if (!file.Is_Available() || !ini.Load(file, false)) {
			continue;
		}
		sources_read++;

		for (int index = 0; index < ini.Section_Count(); index++) {
			char const * section = ini.Section_Name(index);
			if (section == NULL) {
				continue;
			}
			sections++;
			Add_Stock_Names(names, section);

			for (int entry = 0; entry < ini.Entry_Count(section); entry++) {
				char value[512] = "";
				ini.Get_String(section, ini.Get_Entry(section, entry), "", value, sizeof(value));
				Add_Stock_Names(names, value);
			}
		}
	}
}


// Loads the name's VXL and HVA files, when they exist, and counts each one that loads and each pair.
static void Stock_Check_Voxel_And_Anim(std::string const & name, StockCheckCounts & counts)
{
	std::string const vxl = name + ".VXL";
	std::string const hva = name + ".HVA";
	bool const has_vxl = CCFileClass(vxl.c_str()).Is_Available();
	bool const has_hva = CCFileClass(hva.c_str()).Is_Available();
	if (has_vxl) {
		CCFileClass file(vxl.c_str());
		VoxelLibrary library;
		counts.found_voxels++;
		if (!library.Read_File(file, false)) {
			counts.refused_voxels++;
			DebugString("AUTOTEST   stockcheck refused %s\n", vxl.c_str());
		}
	}
	if (has_hva) {
		CCFileClass file(hva.c_str());
		MotionLibrary motion;
		counts.found_anims++;
		if (!motion.Read_File(file)) {
			counts.refused_anims++;
			DebugString("AUTOTEST   stockcheck refused %s\n", hva.c_str());
		} else if (motion.Get_Frame_Count() > 1) {
			DebugString("AUTOTEST   stockcheck multiframe %s frames %d\n", hva.c_str(), motion.Get_Frame_Count());
		}
	}
	if (has_vxl && has_hva) {
		counts.pairs++;
	}
}


// Reads the SHP file, decodes each frame, and logs the header fields of a frame that does not decode.
static void Stock_Check_Shape(std::string const & shp, StockCheckCounts & counts)
{
	std::vector<std::uint8_t> bytes;
	CCFileClass file(shp.c_str());
	Read_File_Bytes(file, bytes);

	counts.found_shapes++;
	int const count = bytes.size() >= 8 ? (bytes[6] | (bytes[7] << 8)) : 0;
	bool loaded = bytes.size() >= 8;
	if (loaded && count == 0) {
		counts.empty_shapes++;
	}
	int failed = -1;
	for (int frame = 0; loaded && frame < count; frame++) {
		UIImageIndexed image;
		loaded = UI_Decode_SHP(std::span<std::uint8_t const>(bytes.data(), bytes.size()), frame, image);
		counts.frames += loaded ? 1 : 0;
		if (!loaded) {
			failed = frame;
		}
	}
	if (!loaded) {
		counts.refused_shapes++;
		if (bytes.size() >= 8 && failed >= 0) {
			std::size_t const at = 8 + 24 * static_cast<std::size_t>(failed);
			if (at + 24 <= bytes.size()) {
				auto const word = [&bytes](std::size_t where) {return(bytes[where] | (bytes[where + 1] << 8));};
				DebugString("AUTOTEST   stockcheck refused %s: frame %d of %d, canvas %dx%d, frame box %d,%d %dx%d, kind %d\n",
					shp.c_str(), failed, count, word(2), word(4), word(at), word(at + 2), word(at + 4), word(at + 6), bytes[at + 8]);
			} else {
				DebugString("AUTOTEST   stockcheck refused %s: %d bytes, too short for its %d frames\n", shp.c_str(), (int)bytes.size(), count);
			}
		} else {
			DebugString("AUTOTEST   stockcheck refused %s: %d bytes, too short for a header\n", shp.c_str(), (int)bytes.size());
		}
	}
}


// Reads the PCX file and counts it, and logs it when no picture comes out of it.
static void Stock_Check_Picture(std::string const & pcx, StockCheckCounts & counts)
{
	CCFileClass file(pcx.c_str());
	std::unique_ptr<Surface> picture(Read_PCX_File(file));
	counts.found_pictures++;
	if (picture == NULL) {
		counts.refused_pictures++;
		DebugString("AUTOTEST   stockcheck refused %s\n", pcx.c_str());
	}
}


// Logs each attached MIX file and the WDT.MIX that the world domination setup mounts, and totals their entries.
static void Stock_Check_Mixes(StockCheckCounts & counts)
{
	for (MixFileClass * mix = MixFileClass::First_Attached(); mix != NULL; mix = mix->Next_Attached()) {
		counts.mixes++;
		counts.entries += mix->Member_Count();
		DebugString("AUTOTEST   stockcheck mix %s: %d entries\n", mix->Filename, mix->Member_Count());
	}

	// WDT.MIX is mounted only by the world domination setup, when it is on hand. The check mounts it the same way.
	if (CCFileClass("WDT.MIX").Is_Available()) {
		MixFileClass * wdt = new MixFileClass("WDT.MIX", &FastKey);
		counts.mixes++;
		counts.entries += wdt->Member_Count();
		DebugString("AUTOTEST   stockcheck mix WDT.MIX (mounted by the world domination setup): %d entries\n", wdt->Member_Count());
		delete wdt;
	}
}


// stockcheck: reads every voxel, animation, shape and picture that the INI files name, through the loaders
// the game uses, and logs each one a loader refuses with the loader's reason. A MIX keeps only the CRC of
// each name, so the names are the words of the INI files' sections and values, which is how the art and
// rules name their images. The summary counts the files those names reach and the ones refused, and lists
// the MIX archives the game attached with their entry counts.
static void Stock_Check_Step(StepType const &)
{
	std::set<std::string> names;
	int sections = 0;
	int sources_read = 0;
	Stock_Check_Names(names, sections, sources_read);

	StockCheckCounts counts;
	for (std::string const & name : names) {
		Stock_Check_Voxel_And_Anim(name, counts);

		std::string const shp = name + ".SHP";
		if (CCFileClass(shp.c_str()).Is_Available()) {
			Stock_Check_Shape(shp, counts);
		}

		std::string const pcx = name + ".PCX";
		if (CCFileClass(pcx.c_str()).Is_Available()) {
			Stock_Check_Picture(pcx, counts);
		}
	}
	Stock_Check_Mixes(counts);

	DebugString("AUTOTEST stockcheck: %d INI files, %d sections, %d names; found VXL %d, HVA %d, SHP %d, PCX %d; %d VXL and HVA pairs; refused VXL %d, HVA %d, SHP %d, PCX %d; %d SHP frames decoded, %d SHP empty; %d mixes attached with %d entries\n",
		sources_read, sections, (int)names.size(), counts.found_voxels, counts.found_anims, counts.found_shapes, counts.found_pictures, counts.pairs, counts.refused_voxels, counts.refused_anims, counts.refused_shapes, counts.refused_pictures, counts.frames, counts.empty_shapes, counts.mixes, counts.entries);
}


// previewtime: loads the multiplayer list the game builds from its packet files, then reads the preview of
// each map on it that is on hand, three times, and logs how long each step took.
static void Preview_Time_Step(StepType const &)
{
	std::chrono::steady_clock::time_point const listed = std::chrono::steady_clock::now();
	Session.Read_Scenario_Descriptions();
	std::chrono::duration<double, std::milli> const list_time = std::chrono::steady_clock::now() - listed;
	DebugString("AUTOTEST   previewtime list: %d scenarios in %.1f ms\n", Session.Scenarios.Count(), list_time.count());

	for (int pass = 1; pass <= 3; pass++) {
		std::chrono::steady_clock::time_point const start = std::chrono::steady_clock::now();
		int on_hand = 0;
		int previews = 0;
		for (int index = 0; index < Session.Scenarios.Count(); index++) {
			char const * filename = Session.Scenarios[index]->Get_Filename();
			if (!CCFileClass(filename).Is_Available()) {
				continue;
			}
			on_hand++;
			MapPreviewClass preview;
			if (preview.Read_INI_Preview(filename)) {
				previews++;
			}
		}
		std::chrono::duration<double, std::milli> const elapsed = std::chrono::steady_clock::now() - start;
		DebugString("AUTOTEST   previewtime pass %d: %d maps on hand, %d with a preview, %.1f ms\n", pass, on_hand, previews, elapsed.count());
	}
}


// findscenario <file>: looks the listed map up the way a LAN guest does, with the file name, size and digest the
// host registered for it, and logs whether the guest's Find_Local_Scenario recognises it.
static void Find_Scenario_Step(StepType const & step)
{
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		MultiMission const * const mission = Session.Scenarios[index];
		if (stricmp(mission->Get_Filename(), step.Argument.c_str()) != 0) {
			continue;
		}
		char name[64];
		char digest[64];
		strncpy(name, mission->Get_Filename(), sizeof(name) - 1);
		name[sizeof(name) - 1] = '\0';
		strncpy(digest, mission->Get_Digest(), sizeof(digest) - 1);
		digest[sizeof(digest) - 1] = '\0';
		bool const found = Find_Local_Scenario(name, (unsigned)CCFileClass(mission->Get_Filename()).Size(), digest, mission->Get_Official());
		DebugString("AUTOTEST   findscenario %s: digest [%s] %s\n", step.Argument.c_str(), digest, found ? "recognised" : "not recognised");
		return;
	}
	DebugString("AUTOTEST   findscenario %s: not listed\n", step.Argument.c_str());
}


// hostmap <file>: judges copies of a listed map as a LAN guest judges the one the host sends: the map itself, one that is a byte
// longer, and one of the same length whose digest, or whose first letter without one, is another.
static void Host_Map_Step(StepType const & step)
{
	int const index = Find_Available_Scenario(step.Argument.c_str());
	std::vector<std::uint8_t> bytes;
	CCFileClass file(step.Argument.c_str());
	if (index < 0 || !Read_File_Bytes(file, bytes)) {
		DebugString("AUTOTEST   hostmap %s: not listed\n", step.Argument.c_str());
		return;
	}
	char const * const digest = Session.Scenarios[index]->Get_Digest();
	NetGlobal::ExpectedFile const expected = NetGlobal::Expected_Map(step.Argument.c_str(), static_cast<std::uint32_t>(bytes.size()), digest);
	auto const taken = [&expected](std::vector<std::uint8_t> const & copy) {
		return(Is_Expected_File(expected, copy.data(), static_cast<unsigned int>(copy.size())) ? 1 : 0);
	};

	std::vector<std::uint8_t> longer = bytes;
	longer.push_back('\n');
	std::vector<std::uint8_t> changed = bytes;
	auto const place = std::search(changed.begin(), changed.end(), digest, digest + std::strlen(digest));
	std::uint8_t & letter = place != changed.end() ? *place : changed.front();
	letter = letter == 'A' ? 'B' : 'A';
	DebugString("AUTOTEST   hostmap %s: digest [%s], same map taken %d, longer map taken %d, changed map taken %d\n", step.Argument.c_str(), digest,
		taken(bytes), taken(longer), taken(changed));
}


// receivemap <file> [own]: stores a small file under that map's name as a completed download from a LAN host does, then writes the size
// of the file the name finds, the size before, whether the player's own folder still holds what it held, whether a guest finds the
// received map again, and the size once a match has another map. With "own" the player's folder gets a file of that name first,
// which goes again at the end.
static void Receive_Map_Step(StepType const & step)
{
	static char const TEXT[] = "; a map of the same name from a host\n";
	unsigned int const length = sizeof(TEXT) - 1;
	std::string const own = CDFileClass::Write_Path_For(step.Argument.c_str());
	auto const size = [&step]() {return(CCFileClass(step.Argument.c_str()).Size());};
	auto const own_size = [&own]() {std::error_code none; auto const bytes = std::filesystem::file_size(own, none); return(none ? -1 : (int)bytes);};

	bool const make_own = step.Words.size() > 3 && step.Words[3] == "own";
	if (make_own) {
		std::ofstream(own) << "; the player's own map\n";
	}
	int const before = size();
	int const own_before = own_size();
	bool const stored = Store_Received_File(step.Argument.c_str(), TEXT, length);
	int const during = size();
	char name[64];
	std::snprintf(name, sizeof(name), "%s", step.Argument.c_str());
	bool const found = Find_Local_Scenario(name, length, NULL, false) && size() == (int)length;
	std::snprintf(name, sizeof(name), "%s", "NONE.MAP");
	Find_Local_Scenario(name, 1, NULL, false);
	DebugString("AUTOTEST   receivemap %s: stored %d, name finds the host's %d, own file kept %d, found again %d, own map back %d\n", step.Argument.c_str(),
		stored ? 1 : 0, during == (int)length ? 1 : 0, own_size() == own_before ? 1 : 0, found ? 1 : 0, size() == before ? 1 : 0);
	if (make_own) {
		DeleteFileA(own.c_str());
	}
}


// modsig [text]: the mods in force as a join request carries them. With text, which is another machine's
// signature, also says whether a host with these mods would take that machine in.
static void Mod_Signature_Step(StepType const & step)
{
	ModSync::Signature const mine = ModSync::Describe_Active();
	DebugString("AUTOTEST   modsig [%s] names %s\n", ModSync::Encode(mine).c_str(), ModSync::List_Names(mine).c_str());
	if (!step.Argument.empty()) {
		ModSync::Signature theirs;
		bool const valid = ModSync::Decode(step.Argument, theirs);
		ModSync::Difference const difference = ModSync::Compare(mine, theirs);
		DebugString("AUTOTEST   modsig join %s valid %d: %s\n", difference.Same() ? "accepted" : "refused", (int)valid,
			difference.Same() ? "same mods" : ModSync::Describe_Difference(difference, mine, theirs, "The joiner").c_str());
	}
}


// The virtual-key code of a key step's first word: a single character gives its upper-case code, and a longer word is read as a decimal number.
static int Key_Code(std::string const & name)
{
	std::string rest;
	std::string const word = Split_Argument(name, 1, rest).front();
	if (word.size() == 1) {
		return(std::toupper((unsigned char)word[0]));
	}
	return(std::atoi(word.c_str()));
}


// The modifier words after the key of a key step, such as "ctrl" in "49 ctrl", as the window's modifier bits.
static int Key_Modifiers(std::string const & argument)
{
	int modifiers = 0;
	std::string rest;
	Split_Argument(argument, 1, rest);
	if (rest.find("ctrl") != std::string::npos) modifiers |= WINDOW_MOD_CTRL;
	if (rest.find("shift") != std::string::npos) modifiers |= WINDOW_MOD_SHIFT;
	if (rest.find("alt") != std::string::npos) modifiers |= WINDOW_MOD_ALT;
	return(modifiers);
}


// The trigger word after the key of a binding step, such as "Double"; Press when none is given.
static HotkeyTrigger Binding_Trigger(std::string const & argument)
{
	HotkeyTrigger trigger = HOTKEY_PRESS;
	std::string rest;
	Split_Argument(argument, 1, rest);
	char const * const names[] = { "Double", "Hold", "Held" };
	HotkeyTrigger const found[] = { HOTKEY_DOUBLE, HOTKEY_HOLD, HOTKEY_HELD };
	for (int index = 0; index < 3; index++) {
		if (rest.find(names[index]) != std::string::npos) {
			trigger = found[index];
		}
	}
	return(trigger);
}


// tab: writes the sidebar tab shown, the items each tab lists, the completed buildings the structure and defense
// tabs hold, and the object waiting to be placed.
static void Tab_Step(StepType const &)
{
	BuildingClass * structure = Map.Completed_Building(0);
	BuildingClass * defense = Map.Completed_Building(1);
	DebugString("AUTOTEST tab shown %d items %d %d %d %d completed %s %s pending %s\n", Map.ActiveTab,
		Map.Column[0].BuildableCount, Map.Column[1].BuildableCount, Map.Column[2].BuildableCount, Map.Column[3].BuildableCount,
		structure != NULL ? structure->Class->Name() : "none", defense != NULL ? defense->Class->Name() : "none",
		Map.PendingObject != NULL ? Map.PendingObject->Name() : "none");
}


// Writes the type when its Prerequisite list names the structure with heap ID id, for the prereqs step.
static void Note_If_Gated(TechnoTypeClass const * other, int id, char const * target)
{
	for (int pre = 0; pre < other->Prerequisite.Count(); pre++) {
		if (other->Prerequisite[pre] == id) {
			DebugString("AUTOTEST   gated %s by %s\n", other->Name(), target);
		}
	}
}


template<class T>
static void Note_Gated_Types(DynamicVectorClass<T *> const & types, int id, char const * target)
{
	for (int index = 0; index < types.Count(); index++) {
		Note_If_Gated(types[index], id, target);
	}
}


// sidebarbuttons: writes, for the sidebar's repair, sell, power, beacon and options buttons, whether each is on the
// screen's button list and where it is.
static void Sidebar_Buttons_Step(StepType const &)
{
	struct { char const * Name; GadgetClass const * Button; } const buttons[] = {
		{"repair", &SidebarClass::Repair}, {"sell", &SidebarClass::Upgrade}, {"power", &SidebarClass::Power},
		{"beacon", &SidebarClass::BeaconButton}, {"options", &SidebarClass::OptionsButton},
	};
	for (auto const & entry : buttons) {
		bool listed = false;
		for (GadgetClass const * gadget = GScreenClass::Buttons; gadget != NULL; gadget = (GadgetClass const *)gadget->Get_Next()) {
			listed = listed || gadget == entry.Button;
		}
		DebugString("AUTOTEST   sidebarbutton %s listed %d at %d,%d\n", entry.Name, (int)listed, entry.Button->X, entry.Button->Y);
	}
}


// Writes which special cursor mode the player is in, so a script can check that one mode ended when another began.
static void Modes_Step(StepType const &)
{
	DebugString("AUTOTEST modes repair %d sell %d power %d waypoint %d beacon %d targeting %d pending %s\n",
		(int)Map.IsRepairMode, (int)Map.IsSellMode, (int)Map.IsPowerMode, (int)Map.IsWaypointMode,
		(int)Map.IsPlaceBeaconMode, Map.IsTargettingMode != SUPER_NONE ? 1 : 0,
		Map.PendingObject != NULL ? Map.PendingObject->Name() : "none");
}


// Writes the cell the placement cursor sits on, how many cells of its footprint are marked, and where the pointer is.
static void Placement_Step(StepType const &)
{
	Point2D const mouse = MouseCursor->Get_Mouse_Point();
	int marked = 0;
	if (Map.CursorSize != NULL && Map.ZoneCell != CELL_NONE) {
		for (Cell const * ptr = Map.CursorSize; *ptr != REFRESH_EOL; ptr++) {
			Cell const cell = Cell(Map.ZoneCell + Map.ZoneOffset + *ptr);
			if (Map.In_Radar(cell) && Map[cell].IsCursorHere) {
				marked++;
			}
		}
	}
	DebugString("AUTOTEST placement pending %s zone %d,%d marked %d mouse %d,%d in_tactical %d over_map %d\n",
		Map.PendingObject != NULL ? Map.PendingObject->Name() : "none", Map.ZoneCell.X, Map.ZoneCell.Y, marked,
		mouse.X, mouse.Y, (int)TacticalRect.Is_Point_Within(mouse), (int)Point_Over_Map(mouse));
}


// Writes the height level each marked cell of the placement footprint is drawn at, beside the cell's own height and slope.
static void Placement_Marks_Step(StepType const &)
{
	if (Map.CursorSize == NULL || Map.ZoneCell == CELL_NONE) {
		DebugString("AUTOTEST placementmarks none\n");
		return;
	}
	int const flat_level = TacticalMap->Placement_Flat_Level();
	DebugString("AUTOTEST placementmarks flat %d level %d\n", (int)(flat_level >= 0), flat_level);
	for (Cell const * ptr = Map.CursorSize; *ptr != REFRESH_EOL; ptr++) {
		Cell const cell = Cell(Map.ZoneCell + Map.ZoneOffset + *ptr);
		if (Map.In_Radar(cell) && Map[cell].IsCursorHere) {
			DebugString("AUTOTEST placementmarks cell %d,%d height %d ramp %d drawn at %d\n", cell.X, cell.Y,
				(int)Map[cell].Height, (int)Map[cell].Ramp, TacticalMap->Placement_Mark_Level(cell));
		}
	}
}


// The techno on a cell for the probes: the ground occupier if there is one, else a flying object over the cell.
static TechnoClass * Techno_Over_Cell(Cell const & cell)
{
	TechnoClass * target = Map[cell].Cell_Techno();
	for (int index = 0; target == NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->IsDown && !techno->IsInLimbo && techno->Get_Cell().X == cell.X && techno->Get_Cell().Y == cell.Y) {
			target = techno;
		}
	}
	return(target);
}

// spawns <TypeID>: each object of the type with its cell, body and desired facing in 256 steps, whether its body is rotating and its
// locomotor moving, its locomotor destination and its TarCom, then its spawn cycle's current and queued targets, status and next spawn
// frame, and the status of each spawn.
static void Spawn_Probe_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) != 0) continue;
		Cell const cell = techno->Get_Cell();
		bool const foot = techno->Is_Foot();
		FootClass const * vehicle = foot ? static_cast<FootClass const *>(techno) : NULL;
		Coord const dest = vehicle != NULL ? vehicle->Locomotion->Destination() : Coord(-1, -1, -1);
		Cell const tar = Cell_Or_None(techno->TarCom);
		DebugString("AUTOTEST   spawns %s of %s frame %d cell %d,%d body %d desired %d rotating %d moving %d moving_now %d dest %d,%d tarcom %d,%d mission %s\n",
			techno->TClass->Name(), techno->House->Class->Name(), Frame, cell.X, cell.Y, (int)techno->PrimaryFacing.Current().As_Dir256(), (int)techno->PrimaryFacing.Desired().As_Dir256(),
			(int)techno->PrimaryFacing.Is_Rotating(), vehicle != NULL ? (int)vehicle->Locomotion->Is_Moving() : -1, vehicle != NULL ? (int)vehicle->Locomotion->Is_Moving_Now() : -1,
			dest.X, dest.Y, tar.X, tar.Y, MissionClass::Mission_Name(techno->Get_Mission()));
		if (!techno->SpawnManager) continue;
		SpawnManagerClass const & spawns = *techno->SpawnManager;
		AbstractClass const * target = spawns.Current_Target();
		AbstractClass const * queued = spawns.Queued_Target();
		Cell const aim = Cell_Or_None(target);
		Cell const next = Cell_Or_None(queued);
		DebugString("AUTOTEST   spawncycle %s frame %d target %d,%d queued %d,%d status %d next_spawn %d nodes", techno->TClass->Name(), Frame, aim.X, aim.Y, next.X, next.Y, spawns.Cycle_Status(), spawns.Next_Spawn_Frame());
		for (int node = 0; node < spawns.Node_Count(); node++) DebugString(" %d", spawns.Node_Status(node));
		DebugStringNoPrefix("\n");
	}
}


// typedump [Name]: the main fields of every weapon, projectile and warhead type, or only those with that name, one line each.
static void Type_Dump_Step(StepType const & step)
{
	auto wanted = [&](char const * name) { return step.Argument.empty() || stricmp(name, step.Argument.c_str()) == 0; };
	for (int index = 0; index < Weapons.Count(); index++) {
		WeaponTypeClass const * weapon = Weapons[index];
		if (!wanted(weapon->Name())) continue;
		DebugString("AUTOTEST   typedump weapon %s damage %d rof %d range %d speed %d burst %d projectile %s warhead %s\n", weapon->Name(), (int)weapon->Attack, (int)weapon->ROF,
			(int)weapon->Range, (int)weapon->MaxSpeed, weapon->Burst, weapon->Bullet != NULL ? weapon->Bullet->Name() : "(none)", weapon->WarheadPtr != NULL ? weapon->WarheadPtr->Name() : "(none)");
	}
	for (int index = 0; index < BulletTypes.Count(); index++) {
		BulletTypeClass const * bullet = BulletTypes[index];
		if (!wanted(bullet->Name())) continue;
		DebugString("AUTOTEST   typedump projectile %s rot %d high %d inaccurate %d floater %d aa %d ag %d\n", bullet->Name(), (int)bullet->ROT, (int)bullet->IsHigh,
			(int)bullet->IsInaccurate, (int)bullet->IsFloater, (int)bullet->IsAntiAircraft, (int)bullet->IsAntiGround);
	}
	for (int index = 0; index < ::Warheads.Count(); index++) {
		WarheadTypeClass const * warhead = ::Warheads[index];
		if (!wanted(warhead->Name())) continue;
		DebugString("AUTOTEST   typedump warhead %s spread %.3f spreadfactor %d walls %d rad %d verses", warhead->Name(), (double)warhead->CellSpread, (int)warhead->SpreadFactor,
			(int)warhead->IsWallDestroyer, (int)warhead->IsRadiation);
		for (int armor = 0; armor < (int)ARMOR_COUNT; armor++) DebugStringNoPrefix(" %.3f", warhead->Versus((ArmorType)armor));
		DebugStringNoPrefix("\n");
	}
}


// weaponkeys <Name>: whether the weapon read DistributedWeaponFire, for each weapon with that name (every weapon without one).
static void Weapon_Keys_Step(StepType const & step)
{
	for (int index = 0; index < Weapons.Count(); index++) {
		WeaponTypeClass const * weapon = Weapons[index];
		if (!step.Argument.empty() && stricmp(weapon->Name(), step.Argument.c_str()) != 0) continue;
		DebugString("AUTOTEST   weaponkeys %s distributed %d\n", weapon->Name(), (int)weapon->IsDistributedFire);
	}
}


// weapons <TypeID>: each weapon slot of the type with its bullet's AA and AG flags and its range in leptons.
static void Weapons_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	for (int slot = 0; type != NULL && slot < TechnoTypeClass::WEAPON_SLOT_COUNT; slot++) {
		WeaponTypeClass const * weapon = type->Weapons[slot].Weapon;
		if (weapon != NULL) {
			DebugString("AUTOTEST   weapon %s slot %d %s AA %d AG %d range %d\n", type->Name(), slot, weapon->Name(), (int)weapon->Bullet->IsAntiAircraft, (int)weapon->Bullet->IsAntiGround, (int)weapon->Range);
		}
	}
}


// weaponrange <type>: asks the type for the weapons of slots inside and outside its list, normal and elite. An index outside
// the list must serve an empty slot; one inside serves the slot of that number.
static void Weapon_Range_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type == NULL) {
		DebugString("AUTOTEST weaponrange %s: no such type\n", step.Argument.c_str());
		return;
	}
	int const indexes[] = {-1000000, -1, 0, TechnoTypeClass::WEAPON_SLOT_COUNT - 1, TechnoTypeClass::WEAPON_SLOT_COUNT, 1000000};
	for (int const index : indexes) {
		for (int elite = 0; elite < 2; elite++) {
			WeaponDataStruct const * data = elite ? type->Get_Elite_Weapon(index) : type->Get_Weapon(index);
			WeaponDataStruct const * list = elite ? type->EliteWeapons : type->Weapons;
			bool const inside = data >= list && data < list + TechnoTypeClass::WEAPON_SLOT_COUNT;
			DebugString("AUTOTEST   weaponrange %s %s index %d: slot %s, weapon %s\n", type->Name(), elite ? "elite" : "normal", index,
				inside ? std::to_string((int)(data - list)).c_str() : "outside the list", data->Weapon != NULL ? data->Weapon->Name() : "none");
		}
	}
}


static void Weapon_Info_Line(char const * owner, char const * slot, WeaponTypeClass const * weapon, std::vector<ArmorType> const & armors)
{
	if (weapon == NULL) {
		DebugString("AUTOTEST   weaponinfo %s %s none\n", owner, slot);
		return;
	}
	BulletTypeClass const * bullet = weapon->Bullet;
	WarheadTypeClass const * warhead = weapon->WarheadPtr;
	std::string verses;
	for (int index = 0; warhead != NULL && index < (int)armors.size(); index++) {
		char buf[64];
		snprintf(buf, sizeof(buf), "%s%s=%.3f", verses.empty() ? "" : ",", Armor_Type_Name(armors[index]), warhead->Versus(armors[index]));
		verses += buf;
	}
	DebugString("AUTOTEST   weaponinfo %s %s %s damage %d rof %d range %d minrange %d burst %d speed %d laser %d radbeam %d"
		" bullet %s rot %d accel %d inviso %d warhead %s spread %.3f atmax %.3f conventional %d verses %s\n",
		owner, slot, weapon->Name(), weapon->Attack, weapon->ROF, (int)weapon->Range, (int)weapon->MinimumRange, weapon->Burst,
		(int)weapon->MaxSpeed, (int)weapon->IsLaser, (int)weapon->IsRadBeam,
		bullet != NULL ? bullet->Name() : "none", bullet != NULL ? bullet->ROT : 0, bullet != NULL ? bullet->Acceleration : 0,
		bullet != NULL ? (int)bullet->IsInvisible : 0, warhead != NULL ? warhead->Name() : "none",
		warhead != NULL ? warhead->CellSpread : 0.0f, warhead != NULL ? warhead->PercentAtMax : 0.0f,
		warhead != NULL ? (int)warhead->IsConventional : 0, verses.c_str());
}


// weaponinfo <TypeID|Weapon> [armor ...]: the effective values of a type's four weapon slots, or of one weapon, with its
// projectile and warhead, after every rules file and the map have been read; verses lists the warhead against each armor named.
static void Weapon_Info_Step(StepType const & step)
{
	std::string const name = step.Argument;
	std::vector<ArmorType> armors;
	for (size_t word = 3; word < step.Words.size(); word++) {
		ArmorType type;
		if (Find_Armor_Type(step.Words[word].c_str(), type)) armors.push_back(type);
	}

	TechnoTypeClass const * type = Find_Type(name);
	if (type != NULL) {
		DebugString("AUTOTEST   weaponinfo %s strength %d armor %s speed %d ammo %d reload %d\n", type->Name(), type->MaxStrength,
			Armor_Type_Name(type->Armor), (int)type->MaxSpeed, type->MaxAmmo, type->ReloadDelay);
		Weapon_Info_Line(type->Name(), "primary", type->Weapons[0].Weapon, armors);
		Weapon_Info_Line(type->Name(), "secondary", type->Weapons[1].Weapon, armors);
		Weapon_Info_Line(type->Name(), "eliteprimary", type->EliteWeapons[0].Weapon, armors);
		Weapon_Info_Line(type->Name(), "elitesecondary", type->EliteWeapons[1].Weapon, armors);
		return;
	}
	WeaponTypeClass const * weapon = WeaponTypeClass::Find_Declared(name.c_str());
	if (weapon == NULL) {
		DebugString("AUTOTEST   weaponinfo %s unknown\n", name.c_str());
		return;
	}
	Weapon_Info_Line("-", "weapon", weapon, armors);
}


// airborne <TypeID>: each object of the type with its height above ground, whether it is in the air, its render layer,
// and whether the ground or bridge occupier chain of its cell holds it.
static void Airborne_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) != 0) continue;
		Cell const cell = techno->Get_Cell();
		bool ground_chain = false;
		for (ObjectClass const * link = Map[cell].Cell_Occupier(false); link != NULL && !ground_chain; link = link->Next) ground_chain = link == techno;
		bool bridge_chain = false;
		for (ObjectClass const * link = Map[cell].Cell_Occupier(true); link != NULL && !bridge_chain; link = link->Next) bridge_chain = link == techno;
		// phase is the flight phase of a rocket locomotor (0 none, 1 pause, 2 tilt, 3 climb, 4 cruise, 5 dive, 6 rise), or -1 for another locomotor.
		FootClass const * foot = techno->Is_Foot() ? static_cast<FootClass const *>(techno) : NULL;
		RocketLocomotionClass const * rocket = foot != NULL ? dynamic_cast<RocketLocomotionClass const *>(foot->Locomotion.get()) : NULL;
		int const phase = rocket != NULL ? rocket->Flight_Phase() : -1;
		DebugString("AUTOTEST   airborne %s of %s cell %d,%d agl %d in_air %d layer %d obj_layer %d on_bridge %d down %d ground_chain %d bridge_chain %d phase %d\n",
			techno->TClass->Name(), techno->House->Class->Name(), cell.X, cell.Y, (int)techno->HeightAGL, (int)techno->In_Air(), (int)techno->In_Which_Layer(), (int)techno->Layer,
			(int)techno->IsOnBridge, (int)techno->IsDown, (int)ground_chain, (int)bridge_chain, phase);
	}
}


// rocket <TypeID>: each foot object of the type with its coordinate in leptons, its height above ground, its flat and
// vertical distance to the destination its locomotor flies to, and whether that locomotor is moving.
static void Rocket_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) != 0 || !techno->Is_Foot()) continue;
		FootClass const * foot = static_cast<FootClass const *>(techno);
		Coord const at = foot->Get_Coord();
		Coord const to = foot->Locomotion->Destination();
		DebugString("AUTOTEST   rocket %s of %s id %p frame %d at %d,%d,%d agl %d to %d,%d,%d flat %d above %d moving %d\n",
			foot->TClass->Name(), foot->House->Class->Name(), (void const *)foot, Frame, at.X, at.Y, at.Z, (int)foot->HeightAGL, to.X, to.Y, to.Z,
			(int)std::hypot(double(to.X - at.X), double(to.Y - at.Y)), (int)(at.Z - to.Z), (int)foot->Locomotion->Is_Moving());
	}
}

// cursor <TypeID> x y: writes the action and the mouse shape (its MouseCursorType number) that hovering
// over the object on that cell shows for the player's first object of that type. With "hover" the cell is taken as the
// pointer finds it: its ground when nothing stands there, and hidden when it lies under shroud.
static void Cursor_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	bool const hover = Word(step.Words, 5) == "hover";
	bool const shadow = hover && Map.Is_Shrouded(Map[cell].Center_Coord());
	ObjectClass * target = shadow ? NULL : Map[cell].Cell_Occupier();
	for (int index = 0; (hover || target != NULL) && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			// The probed object is the only selection, so the action is the one its cursor shows.
			Unselect_All();
			techno->Select();
			ActionType const action = target != NULL ? techno->What_Action(target, false) : techno->What_Action(cell, true, false);
			Map.Mouse_Left_Up(cell, shadow, target, action, false);
			char const * const name = target != NULL ? target->Class_Of()->Name() : (shadow ? "shroud" : "ground");
			DebugString("AUTOTEST   cursor %s on %s: action %s mouse %d\n", techno->TClass->Name(), name, ActionName[action], (int)Map.Get_Mouse_Shape());
			Unselect_All();
			return;
		}
	}
}


// swaim <SuperSection> x y: aims that super weapon as its cameo click does, then writes the action the cell and the
// object under it give, and the mouse shape that action shows (Mouse_Left_Up). A cell under shroud is probed as shroud.
static void Swaim_Step(StepType const & step)
{
	std::string const & section = step.Argument;
	int const x = step.X;
	int const y = step.Y;
	SuperWeaponType const id = SuperWeaponTypeClass::From_Name(section.c_str());
	if (id == SUPER_NONE) {
		DebugString("AUTOTEST   swaim %s: no such super weapon\n", section.c_str());
		return;
	}

	Cell const cell(x, y);
	ObjectClass * target = Map[cell].Cell_Occupier();
	bool const shadow = Map.Is_Shrouded(Map[cell].Center_Coord());
	Unselect_All();
	Map.IsTargettingMode = id;
	ActionType const action = SuperWeaponTypes[id]->What_Action(cell, target);
	Map.Mouse_Left_Up(cell, shadow, target, action, false);
	DebugString("AUTOTEST   swaim %s cell %d,%d shroud %d object %s action %s mouse %d range %d line %d designators %d inhibitors %d min %.1f max %.1f\n", section.c_str(), x, y, (int)shadow, target != NULL ? target->Class_Of()->Name() : "none", ActionName[action], (int)Map.Get_Mouse_Shape(), (int)SuperWeaponTypes[id]->Range, SuperWeaponTypes[id]->LineMultiplier, SuperWeaponTypes[id]->Keys.Designators.Count(), SuperWeaponTypes[id]->Keys.Inhibitors.Count(), SuperWeaponTypes[id]->Keys.RangeMinimum, SuperWeaponTypes[id]->Keys.RangeMaximum);
}


// canbuild <TypeID>: writes each house's own and acted country, the type's RequiredHouses and ForbiddenHouses,
// whether the country lists pass with the own country (gate own) and with the acted one (gate acted), and what
// Can_Build says for that house now.
static void Can_Build_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type == NULL) {
		return;
	}
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		int const required = type->RequiredHouses;
		int const forbidden = type->ForbiddenHouses;
		int const own = house->Own_Mask();
		int const acted = house->Acted_Mask();
		bool const own_gate = type->Allows_Country_Mask(own);
		bool const acted_gate = type->Allows_Country_Mask(acted);
		DebugString("AUTOTEST   canbuild %s house %s own %s acted %s required %08X forbidden %08X gate own %d acted %d level %d tech %d can %d\n",
			type->Name(), house->Class->Name(),
			house->OwnCountry != HOUSE_NONE ? HouseTypes[house->OwnCountry]->Name() : "<none>",
			house->ActLike != HOUSE_NONE ? HouseTypes[house->ActLike]->Name() : "<none>",
			required, forbidden, (int)own_gate, (int)acted_gate, type->Level, house->Control.TechLevel, house->Can_Build(type, false, false));
	}
}


/// <summary>
/// Logs the bridge state of one cell, for a test that checks whether a span came down.
/// </summary>
/// <param name="step">A step whose argument is the cell's X and whose X field is its Y.</param>
static void Bridge_Cell_Step(StepType const & step)
{
	CellClass const & c = Map[step.Argument_Cell()];
	DebugString("AUTOTEST   bridge %d,%d tile %d sub %d height %d overlay %d od %d deck %d under %d was %d ew %d rail %d road %d zone %d zonebridge %d land %d\n",
		(int)c.CellID.X, (int)c.CellID.Y, (int)c.ITType, (int)c.SubTile, (int)c.Height, (int)c.Overlay, (int)c.OverlayData,
		(int)c.IsBridgeDeck, (int)c.IsUnderBridge, (int)c.WasUnderBridge, (int)c.IsBridgeEastWest, (int)c.Is_Tile_Train_Bridge(), (int)c.Is_Tile_Bridge(),
		Map.Get_Cell_Zone(c.CellID, MZONE_NORMAL, false), Map.Get_Cell_Zone(c.CellID, MZONE_NORMAL, true), (int)c.Land_Type());
}


/// <summary>
/// Logs each bridge deck overlay and each bridge terrain tile on the map with its bridge flags, then the counts.
/// </summary>
/// <param name="step">The step, which takes no argument.</param>
static void Bridge_Census_Step(StepType const & step)
{
	(void)step;
	int high = 0;
	int high_flagged = 0;
	int railway = 0;
	int railway_flagged = 0;
	int lowbridge = 0;
	int concrete = 0;

	Map.Reset_Iterator();
	for (CellClass * cptr = Map.Iterate(); cptr != NULL; cptr = Map.Iterate()) {
		if (cptr->Overlay >= OVERLAY_LOWBRIDGE_FIRST && cptr->Overlay <= OVERLAY_LOWBRIDGE_LAST) {
			lowbridge++;
		}
		if (cptr->Overlay >= OVERLAY_CONCRETE_BRIDGE_FIRST && cptr->Overlay <= OVERLAY_CONCRETE_BRIDGE_LAST) {
			concrete++;
			DebugString("AUTOTEST   bridgeconcrete %d,%d overlay %d\n", (int)cptr->CellID.X, (int)cptr->CellID.Y, (int)cptr->Overlay);
		}
		if (cptr->Is_Tile_Bridge() || cptr->Is_Tile_Train_Bridge()) {
			DebugString("AUTOTEST   bridgetile %d,%d tile %d sub %d height %d overlay %d deck %d under %d was %d ew %d train %d high %d\n",
				(int)cptr->CellID.X, (int)cptr->CellID.Y, (int)cptr->ITType, (int)cptr->SubTile, (int)cptr->Height, (int)cptr->Overlay,
				(int)cptr->IsBridgeDeck, (int)cptr->IsUnderBridge, (int)cptr->WasUnderBridge, (int)cptr->IsBridgeEastWest,
				(int)cptr->Is_Tile_Train_Bridge(), (int)cptr->Is_Tile_Bridge());
		}
		bool const is_high = cptr->Is_Overlay_Bridge();
		bool const is_railway = cptr->Overlay == OVERLAY_RAILWAY_BRIDGE1 || cptr->Overlay == OVERLAY_RAILWAY_BRIDGE2;
		if (!is_high && !is_railway) {
			continue;
		}
		bool const flagged = cptr->IsBridgeDeck && cptr->IsUnderBridge;
		if (is_high) {
			high++;
			high_flagged += flagged ? 1 : 0;
		} else {
			railway++;
			railway_flagged += flagged ? 1 : 0;
		}
		DebugString("AUTOTEST   bridgedeck %d,%d overlay %d od %d deck %d under %d was %d\n",
			(int)cptr->CellID.X, (int)cptr->CellID.Y, (int)cptr->Overlay, (int)cptr->OverlayData,
			(int)cptr->IsBridgeDeck, (int)cptr->IsUnderBridge, (int)cptr->WasUnderBridge);
	}
	DebugString("AUTOTEST bridgecensus high %d flagged %d railway %d flagged %d lowbridge %d concrete %d\n", high, high_flagged, railway, railway_flagged, lowbridge, concrete);
}


/// <summary>
/// Logs each overlay type the rules mark as a wall, with the wall overlays the scenario's OverlayPack names
/// and the ones the loaded map holds, the first cell of each, and whether the type has an image or a cell animation.
/// </summary>
/// <param name="step">The step, which takes no argument.</param>
static void Wall_Census_Step(StepType const & step)
{
	(void)step;
	int const types = OverlayTypes.Count();
	std::vector<int> raw(types, 0);
	std::vector<int> raw_outside(types, 0);
	std::vector<int> raw_first_x(types, -1);
	std::vector<int> raw_first_y(types, -1);
	std::vector<int> loaded(types, 0);
	std::vector<int> first_x(types, -1);
	std::vector<int> first_y(types, -1);
	int rejected = 0;

	CCINIClass ini;
	CCFileClass file(Scen->ScenarioName);
	if (file.Is_Available()) {
		ini.Load(file, false);
	}
	std::vector<unsigned char> pack(640 * 400 * 2);
	int const len = ini.Get_UUBlock("OverlayPack", pack.data(), (int)pack.size());
	if (len > 0) {
		BufferStraw bpipe(pack.data(), len);
		LCWStraw uncomp(LCWStraw::DECOMPRESS);
		uncomp.Get_From(&bpipe);
		for (int y = 0; y < MAP_CELL_H; y++) {
			for (int x = 0; x < MAP_CELL_W; x++) {
				unsigned char value = 0xFF;
				uncomp.Get(&value, sizeof(value));
				if (value == 0xFF) {
					continue;
				}
				if (value >= types) {
					rejected++;
					continue;
				}
				if (!OverlayTypes[value]->IsWall) {
					continue;
				}
				if (raw[value] == 0) {
					raw_first_x[value] = x;
					raw_first_y[value] = y;
				}
				raw[value]++;
				if (!Map.In_Radar(Cell(x, y))) {
					raw_outside[value]++;
				}
			}
		}
	}

	Map.Reset_Iterator();
	for (CellClass * cptr = Map.Iterate(); cptr != NULL; cptr = Map.Iterate()) {
		if (cptr->Overlay != OVERLAY_NONE && OverlayTypes[cptr->Overlay]->IsWall) {
			if (loaded[cptr->Overlay] == 0) {
				first_x[cptr->Overlay] = cptr->CellID.X;
				first_y[cptr->Overlay] = cptr->CellID.Y;
			}
			loaded[cptr->Overlay]++;
		}
	}

	int total_raw = 0;
	int total_loaded = 0;
	for (int index = 0; index < types; index++) {
		if (!OverlayTypes[index]->IsWall) {
			continue;
		}
		total_raw += raw[index];
		total_loaded += loaded[index];
		if (raw[index] == 0 && loaded[index] == 0) {
			continue;
		}
		DebugString("AUTOTEST   wallcensus %s index %d raw %d outside %d loaded %d raw_first %d,%d loaded_first %d,%d image %d cellanim %d\n",
			OverlayTypes[index]->Name(), index, raw[index], raw_outside[index], loaded[index],
			raw_first_x[index], raw_first_y[index], first_x[index], first_y[index],
			OverlayTypes[index]->Get_Image_Data() != NULL ? 1 : 0, OverlayTypes[index]->CellAnim != NULL ? 1 : 0);
	}
	DebugString("AUTOTEST wallcensus %s raw %d loaded %d rejected %d\n", Scen->ScenarioName, total_raw, total_loaded, rejected);
}


/// <summary>
/// Logs, for each foot the player owns of the type, whether it is standing on a bridge and the bridge state of its cell.
/// </summary>
/// <param name="step">A step whose argument is the type name.</param>
static void Bridge_Unit_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			Cell const cell = foot->Get_Cell();
			DebugString("AUTOTEST   bridgeunit %s cell %d,%d onbridge %d under %d deck %d height %d\n", foot->TClass->Name(), cell.X, cell.Y,
				(int)foot->IsOnBridge, (int)Map[cell].IsUnderBridge, (int)Map[cell].IsBridgeDeck, Map.Get_Height_GL(foot->Center_Coord()));
		});
}


/// <summary>
/// Logs each live object of the type, whoever owns it, with its cell, whether it is on a bridge, its height above sea
/// level and above the ground, its layer, whether it is falling, its strength, its mission and its destination.
/// </summary>
/// <param name="step">A step whose argument is the type name.</param>
static void Bridge_Object_Step(StepType const & step)
{
	int count = 0;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			Cell const cell = techno->Get_Cell();
			FootClass const * foot = techno->Is_Foot() ? static_cast<FootClass const *>(techno) : NULL;
			Cell const nav = foot != NULL && foot->NavCom != NULL ? foot->NavCom->Center_Coord().As_Cell() : Cell(-1, -1);
			DebugString("AUTOTEST   bridgeobj %s of %s cell %d,%d onbridge %d z %d agl %d layer %d falling %d strength %d mission %s nav %d,%d\n",
				techno->TClass->Name(), techno->House->Class->Name(), cell.X, cell.Y, (int)techno->IsOnBridge, techno->Center_Coord().Z,
				(int)techno->HeightAGL, (int)techno->In_Which_Layer(), (int)techno->IsFalling, (int)techno->Strength,
				MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y);
			count++;
		});
	DebugString("AUTOTEST   bridgeobj %s count %d\n", step.Argument.c_str(), count);
}


/// <summary>
/// Logs the bridge tile, overlay and flags of every on-map cell within four cells of a cell.
/// </summary>
/// <param name="step">A step whose argument is the centre's X and whose X field is its Y.</param>
static void Bridge_Area_Step(StepType const & step)
{
	int const centre_x = step.Argument_Int();
	for (int y = step.X - 4; y <= step.X + 4; y++) {
		for (int x = centre_x - 4; x <= centre_x + 4; x++) {
			if (!Map.Is_Valid(Cell(x, y))) {
				continue;
			}
			CellClass const & c = Map[Cell(x, y)];
			DebugString("AUTOTEST   bridgearea %d,%d tile %d overlay %d sub %d height %d deck %d under %d was %d ew %d rail %d road %d\n",
				x, y, (int)c.ITType, (int)c.Overlay, (int)c.SubTile, (int)c.Height,
				(int)c.IsBridgeDeck, (int)c.IsUnderBridge, (int)c.WasUnderBridge, (int)c.IsBridgeEastWest, (int)c.Is_Tile_Train_Bridge(), (int)c.Is_Tile_Bridge());
		}
	}
}


/// <summary>
/// Logs what MapClass::Can_Repair_Bridge reports for a cell.
/// </summary>
/// <param name="step">A step whose argument is the cell's X and whose X field is its Y.</param>
static void Repair_Bridge_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	DebugString("AUTOTEST   repairbridge %d,%d %d\n", x, step.X, (int)Map.Can_Repair_Bridge(step.Argument_Cell()));
}


/// <summary>
/// Hits the bridge on a cell through MapClass::Damage_Bridge, the call a weapon impact makes, and logs whether a span came down.
/// </summary>
/// <param name="step">The x in the argument and the y in X.</param>
static void Bridge_Hit_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	bool const destroyed = Map.Damage_Bridge(step.Argument_Cell());
	DebugString("AUTOTEST   bridgehit %d,%d %d\n", x, step.X, (int)destroyed);
}


/// <summary>
/// Brings down the bridge near a cell as the C4 on a bridge repair hut does, through MapClass::Destroy_Bridge_At.
/// </summary>
/// <param name="step">The x in the argument and the y in X.</param>
static void Bridge_Hut_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	Map.Destroy_Bridge_At(step.Argument_Cell());
	DebugString("AUTOTEST   bridgehut %d,%d\n", x, step.X);
}


/// <summary>
/// Logs how many high bridge deck overlays stand on one row between two columns.
/// </summary>
/// <param name="step">The first column in the argument, the last in X, and the row in Y.</param>
static void Bridge_Decks_Step(StepType const & step)
{
	int const first = step.Argument_Int();
	int left = 0;
	for (int x = first; x <= step.X; x++) {
		CellClass const & c = Map[Cell(x, step.Y)];
		if (c.Is_Overlay_Bridge() && c.IsBridgeDeck) {
			left++;
		}
	}
	DebugString("AUTOTEST   bridgedecks %d..%d,%d left %d\n", first, step.X, step.Y, left);
}


/// <summary>
/// Hits the concrete low bridge on a cell through MapClass::Damage_Concrete_Bridge, the call a weapon impact
/// makes on a concrete piece, and logs whether a span came down.
/// </summary>
/// <param name="step">The x in the argument and the y in X.</param>
static void Concrete_Hit_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	bool const destroyed = Map.Damage_Concrete_Bridge(step.Argument_Cell());
	DebugString("AUTOTEST   concretehit %d,%d %d\n", x, step.X, (int)destroyed);
}


/// <summary>
/// Repairs the bridge near a cell as an engineer at a repair hut does (MapClass::Repair_Concrete_Bridge, which falls
/// back to Repair_Bridge for a wood or high bridge).
/// </summary>
/// <param name="step">The x in the argument and the y in X.</param>
static void Bridge_Fix_Step(StepType const & step)
{
	Map.Repair_Concrete_Bridge(step.Argument_Cell());
	DebugString("AUTOTEST   bridgefix %d,%d\n", step.Argument_Int(), step.X);
}


/// <summary>
/// Logs whether a foot unit and a tracked unit can move onto a cell, and the overlay on it.
/// </summary>
/// <param name="step">The x in the argument and the y in X.</param>
static void Passable_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	CellClass const & c = Map[step.Argument_Cell()];
	DebugString("AUTOTEST   passable %d,%d foot %d track %d overlay %d\n", x, step.X,
		(int)c.Is_Clear_To_Move(SPEED_FOOT, true, true), (int)c.Is_Clear_To_Move(SPEED_TRACK, true, true), (int)c.Overlay);
}


/// <summary>
/// Logs the action the first player's object of one type gets over the first live object of another type that the player's house does not
/// allow to be an ally, with the target's height, whether it is in the air, and whether the attacker's chosen weapon can fire at it now.
/// </summary>
/// <param name="step">The attacker's and target's types, the words after the command in the line.</param>
static void Target_Action_Step(StepType const & step)
{
	std::vector<std::string> const & words = step.Words;
	if (words.size() < 4) {
		DebugString("AUTOTEST   targetaction needs an attacker type and a target type\n");
		return;
	}
	TechnoClass * attacker = NULL;
	TechnoClass * target = NULL;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (attacker == NULL && techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), words[2].c_str()) == 0) {
			attacker = techno;
		}
		if (target == NULL && !techno->IsInLimbo && techno->House != PlayerPtr && stricmp(techno->TClass->Name(), words[3].c_str()) == 0) {
			target = techno;
		}
	}
	if (attacker == NULL || target == NULL) {
		DebugString("AUTOTEST   targetaction %s %s: no attacker or no target\n", words[2].c_str(), words[3].c_str());
		return;
	}
	int const which = attacker->What_Weapon_Should_I_Use(target);
	DebugString("AUTOTEST   targetaction %s on %s: action %s in_air %d agl %d fire %d weapon %d range %d\n", attacker->TClass->Name(), target->TClass->Name(),
		ActionName[attacker->What_Action((ObjectClass const *)target)], (int)target->In_Air(), (int)target->HeightAGL, (int)attacker->Can_Fire(target, which), which, (int)attacker->In_Range(target, which));
}


/// <summary>
/// Orders the first computer-owned object of a type to attack what stands on a cell, as a computer house's unit does with a target.
/// </summary>
/// <param name="step">The type in the argument, and the cell in X and Y.</param>
static void Enemy_Strike_Step(StepType const & step)
{
	TechnoClass * target = Map[Cell(step.X, step.Y)].Cell_Techno();
	DebugString("AUTOTEST enemystrike %s -> %s\n", step.Argument.c_str(), target != NULL ? target->TClass->Name() : "(none)");
	if (target == NULL) {
		return;
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House != PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Assign_Target(target);
			techno->Assign_Mission(MISSION_ATTACK);
			return;
		}
	}
}


// enemymove <TypeID> x y: orders the first foot object of that type that the player does not own to move to that cell.
static void Enemy_Move_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House != PlayerPtr && techno->Is_Foot() && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Assign_Target(NULL);
			static_cast<FootClass *>(techno)->Assign_Destination(&Map[Cell(step.X, step.Y)]);
			techno->Assign_Mission(MISSION_MOVE);
			return;
		}
	}
}


/// <summary>
/// Logs the action the player's object of a type gets over the building on a cell, under the label. With click, the object then clicks
/// that building with the action, through the object path a real click takes.
/// </summary>
/// <param name="step">The type in the argument, and the building's cell in X and Y.</param>
/// <param name="label">The step name written at the start of each log line.</param>
/// <param name="click">Whether the object clicks the building after the log line.</param>
static void Hut_Probe(StepType const & step, char const * label, bool click)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL) {
		DebugString("AUTOTEST   %s %d,%d no building\n", label, step.X, step.Y);
		return;
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			ActionType const action = techno->What_Action(building, false);
			DebugString("AUTOTEST   %s %s on %s %d,%d: %s\n", label, techno->TClass->Name(), building->Class->Name(), step.X, step.Y, ActionName[action]);
			if (click) {
				PlanningRecordScope const recording(Map.IsPlanningMode);
				techno->Active_Click_With(action, building, false);
			}
			return;
		}
	}
	DebugString("AUTOTEST   %s %s no object\n", label, step.Argument.c_str());
}


/// <summary>
/// Logs the action the player's object of a type gets over a building, through the object path a real mouse-over takes.
/// </summary>
/// <param name="step">The type in the argument, and the building's cell in X and Y.</param>
static void Hut_Action_Step(StepType const & step)
{
	Hut_Probe(step, "hutaction", false);
}


/// <summary>
/// Gives every object of a type a target and no other order: InfantryClass::Assign_Target on the object that stands on a cell.
/// </summary>
/// <param name="step">The type in the argument, and the target's cell in X and Y. A word after those, "computer", picks the objects of
/// that type that neither the player nor an ally owns; otherwise the player's objects are picked. A word "attack" also gives each object
/// the attack mission.</param>
static void Set_Target_Step(StepType const & step)
{
	bool const computer = Either_Word_Is(step.Words, 5, 6, "computer");
	bool const attack = Either_Word_Is(step.Words, 5, 6, "attack");
	bool const hunt = Either_Word_Is(step.Words, 5, 6, "hunt");
	// capturedest sets the structure as the destination of the Capture mission with no target, as a team's garrison mission does.
	bool const capturedest = Either_Word_Is(step.Words, 5, 6, "capturedest");
	// terrain gives the terrain object on the cell, such as a tree, as the target in place of a techno.
	bool const terrain = Either_Word_Is(step.Words, 5, 6, "terrain") || Word(step.Words, 7) == "terrain";
	ObjectClass * target = terrain ? (ObjectClass *)Map[Cell(step.X, step.Y)].Cell_Terrain() : (ObjectClass *)Techno_Over_Cell(Cell(step.X, step.Y));
	DebugString("AUTOTEST settarget %s -> %s\n", step.Argument.c_str(), target != NULL ? target->Class_Of()->Name() : "(none)");
	for (int index = 0; target != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		bool const owned = computer ? (techno->House != PlayerPtr && !techno->House->Is_Ally(PlayerPtr)) : techno->House == PlayerPtr;
		if (owned && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			if (capturedest) {
				techno->Assign_Destination(target);
				techno->Assign_Mission(MISSION_CAPTURE);
				continue;
			}
			techno->Assign_Target(target);
			if (attack) {
				techno->Assign_Mission(MISSION_ATTACK);
			} else if (hunt) {
				techno->Assign_Mission(MISSION_HUNT);
			}
		}
	}
}


/// <summary>
/// Writes the target that each object of a type would pick for itself: the map-wide scan of Greatest_Threat with no limits, the one a hunting
/// or an idle soldier makes.
/// </summary>
/// <param name="step">The type in the argument. A fourth word, "computer", picks the objects of that type that neither the player nor an
/// ally owns; otherwise the player's objects are picked.</param>
static void Threat_Probe_Step(StepType const & step)
{
	bool const computer = Word(step.Words, 3) == "computer";
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		bool const owned = computer ? (techno->House != PlayerPtr && !techno->House->Is_Ally(PlayerPtr)) : techno->House == PlayerPtr;
		if (owned && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			AbstractClass * target = techno->Greatest_Threat(THREAT_NORMAL, techno->Center_Coord(), false);
			ObjectClass * object = target != NULL ? target->As_ObjectClass() : NULL;
			if (object != NULL && object->Is_Techno()) {
				TechnoClass * hit = static_cast<TechnoClass *>(object);
				DebugString("AUTOTEST   threat %s at %d,%d -> %s at %d,%d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, hit->TClass->Name(), hit->Get_Cell().X, hit->Get_Cell().Y);
			} else {
				DebugString("AUTOTEST   threat %s at %d,%d -> %s\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, target != NULL ? "(not a techno)" : "(none)");
			}
		}
	}
}


/// <summary>
/// Clicks the building on a cell with the player's object of a type, through the object path a real click takes.
/// </summary>
/// <param name="step">The type in the argument, and the building's cell in X and Y.</param>
static void Hut_Click_Step(StepType const & step)
{
	Hut_Probe(step, "hutclick", true);
}


/// <summary>
/// Logs the C4 state of the building on a cell: whether a charge is on it, the countdown, and its strength.
/// </summary>
/// <param name="step">The building's cell in X and Y.</param>
static void Hut_C4_Step(StepType const & step)
{
	BuildingClass const * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL) {
		DebugString("AUTOTEST   hutc4 %d,%d no building\n", step.X, step.Y);
		return;
	}
	DebugString("AUTOTEST   hutc4 %s %d,%d c4 %d going_to_blow %d countdown %d strength %d active %d\n", building->Class->Name(), step.X, step.Y, (int)building->IsC4Applied, (int)building->IsGoingToBlow, building->CountDown.Value(), (int)building->Strength, (int)building->IsActive);
}


// The building a c4watch step follows, the frame the watch ends at, and the charge state the log has seen.
static BuildingClass * C4WatchBuilding = NULL;
static int C4WatchEnd = 0;
static bool C4WatchPlaced = false;
static int C4WatchPlacedFrame = 0;
static int C4WatchCountdown = -1;
static int C4WatchStrength = -1;
static TechnoClass * C4WatchSaboteur = NULL;
static double C4WatchExperience = 0.0;
static int C4WatchMoney = 0;
static int C4WatchPoints = 0;


// The list is searched rather than the pointer read, since a destroyed building may already be freed.
static bool C4_Watch_Still_Built(BuildingClass const * building)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index] == building) {
			return(true);
		}
	}
	return(false);
}


static bool C4_Watch_Still_Live(TechnoClass const * techno)
{
	for (int index = 0; index < Technos.Count(); index++) {
		if (Technos[index] == techno) {
			return(true);
		}
	}
	return(false);
}


// Returns -1 once the saboteur is no longer on the techno list, so its fields are not read.
static double C4_Watch_Experience(void)
{
	return(C4_Watch_Still_Live(C4WatchSaboteur) ? C4WatchSaboteur->Veterancy.Experience : -1.0);
}


/// <summary>
/// Starts following the building on a cell for a number of frames. The log writes a line when the charge is
/// placed, when the countdown or strength changes, and when the building is destroyed. The placement line gives
/// the saboteur's experience and the player's money; the destruction line gives both again with the player's points.
/// </summary>
/// <param name="step">The frame count in the argument, and the building's cell in X and Y.</param>
static void C4_Watch_Start(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL) {
		DebugString("AUTOTEST   c4watch %d,%d no building\n", step.X, step.Y);
		return;
	}
	C4WatchBuilding = building;
	C4WatchEnd = Frame + step.Argument_Int();
	C4WatchPlaced = false;
	C4WatchPlacedFrame = 0;
	C4WatchCountdown = -1;
	C4WatchStrength = -1;
	C4WatchSaboteur = NULL;
	DebugString("AUTOTEST   c4watch %s %d,%d from frame %d to %d\n", building->Class->Name(), step.X, step.Y, Frame, C4WatchEnd);
}


// Advances the c4watch log by one frame; the building is read only while it is on the building list.
static void C4_Watch_Frame(void)
{
	if (C4WatchBuilding == NULL) {
		return;
	}
	if (!C4_Watch_Still_Built(C4WatchBuilding)) {
		double const after = C4_Watch_Experience();
		DebugString("AUTOTEST   c4 destroyed frame %d: %d frames after placement at %d; money %d -> %d; points %d -> %d; saboteur experience %.2f -> %.2f\n",
			Frame, C4WatchPlaced ? Frame - C4WatchPlacedFrame : -1, C4WatchPlacedFrame, C4WatchMoney, PlayerPtr->Available_Money(), C4WatchPoints, PlayerPtr->PointTotal, C4WatchExperience, after);
		C4WatchBuilding = NULL;
		return;
	}

	BuildingClass const * building = C4WatchBuilding;
	if (!C4WatchPlaced && building->IsC4Applied) {
		C4WatchPlaced = true;
		C4WatchPlacedFrame = Frame;
		C4WatchSaboteur = static_cast<TechnoClass *>(building->WhomToRepay);
		C4WatchExperience = C4_Watch_Experience();
		C4WatchMoney = PlayerPtr->Available_Money();
		C4WatchPoints = PlayerPtr->PointTotal;
		DebugString("AUTOTEST   c4 placed frame %d: %s countdown %d going_to_blow %d strength %d saboteur %s experience %.2f money %d points %d\n",
			Frame, building->Class->Name(), building->CountDown.Value(), (int)building->IsGoingToBlow, (int)building->Strength,
			C4WatchSaboteur != NULL && C4_Watch_Still_Live(C4WatchSaboteur) ? C4WatchSaboteur->TClass->Name() : "(none)", C4WatchExperience, C4WatchMoney, C4WatchPoints);
	}
	if (C4WatchPlaced && building->CountDown.Value() != C4WatchCountdown) {
		C4WatchCountdown = building->CountDown.Value();
		DebugString("AUTOTEST   c4 countdown frame %d: %d\n", Frame, C4WatchCountdown);
	}
	if ((int)building->Strength != C4WatchStrength) {
		C4WatchStrength = (int)building->Strength;
		DebugString("AUTOTEST   c4 strength frame %d: %d\n", Frame, C4WatchStrength);
	}
	if (Frame >= C4WatchEnd) {
		DebugString("AUTOTEST   c4watch ended frame %d; the building still stands\n", Frame);
		C4WatchBuilding = NULL;
	}
}


// waypoint <any> x y: places a waypoint on the cell on the selected path, as a click in waypoint mode does.
static void Waypoint_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	Coord coord = cell.As_Coord();
	coord.Z = (Map[cell].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0) + Map.Get_Height_GL(coord);
	PlayerPtr->Place_Waypoint(coord);
	DebugString("AUTOTEST   waypoint %d,%d selected path %d waypoints on it %d\n", step.X, step.Y, (int)PlayerPtr->SelectedPath, PlayerPtr->SelectedPath == PATH_NONE ? 0 : PlayerPtr->Paths[PlayerPtr->SelectedPath]->Waypoint_Count());
}


// wpcell <n>: the cell of the map's waypoint n, the structure on it and the object a team line that targets what stands on a waypoint finds there, or that it is not set.
static void Wpcell_Step(StepType const & step)
{
	int const number = step.Argument_Int();
	if (Scen->Is_Valid_Waypoint(number)) {
		Cell const cell = Scen->Get_Waypoint_Cell(number);
		BuildingClass * building = Map[cell].Cell_Building();
		ObjectClass * object = Map[cell].Cell_Object(Point2D(0, 0), Map[cell].IsUnderBridge);
		DebugString("AUTOTEST   wpcell %d at %d,%d building %s object %s\n", number, cell.X, cell.Y, building != NULL ? building->Class->Name() : "-", object != NULL ? object->Class_Of()->Name() : "-");
	} else {
		DebugString("AUTOTEST   wpcell %d not set\n", number);
	}
}


// wpset <n> x y: places the map's waypoint n on that cell, as a map's [Waypoints] entry does; x -1 removes it.
static void Wpset_Step(StepType const & step)
{
	int const number = step.Argument_Int();
	Scen->Set_Waypoint(number, step.X < 0 ? CELL_NONE : Cell(step.X, step.Y));
	DebugString("AUTOTEST   wpset %d (%s) to %d,%d\n", number, Waypoint_To_Name(number), step.X, step.Y);
}


// wpsend <move|attack> x y: a click on the waypoint at that cell by the selected objects. A move click is the
// move a click on the ground makes; an attack click is an attack on the object standing on the cell. Either
// goes through DisplayClass::Active_Click, which hands each object the path that holds the waypoint.
static void Wpsend_Step(StepType const & step)
{
	bool const attack = step.Argument == "attack";
	TechnoClass * over = attack ? Techno_Over_Cell(Cell(step.X, step.Y)) : NULL;
	Map.Active_Click(over, Cell(step.X, step.Y), attack ? ACTION_ATTACK : ACTION_MOVE);
	DebugString("AUTOTEST   wpsend %s %d,%d over %s\n", attack ? "attack" : "move", step.X, step.Y, over != NULL ? over->TClass->Name() : "ground");
}


// padstate <TypeID>: each building of the type, whoever owns it, with the objects in each of its radio slots.
static void Padstate_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (stricmp(building->Class->Name(), step.Argument.c_str()) != 0) continue;
		std::string slots;
		for (int slot = 0; slot < building->Link_Count(); slot++) {
			TechnoClass const * linked = building->Link(slot);
			slots += (slot > 0 ? "," : "") + std::string(linked != NULL ? linked->TClass->Name() : "-");
		}
		DebugString("AUTOTEST   padstate %s of %s cell %d,%d links %d slots %s\n", building->Class->Name(), building->House->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y, building->Link_Count(), slots.c_str());
	}
}


// wpstate <TypeID>: each aircraft of the type, whoever owns it, with its cell, height above ground, mission and status, ammo,
// the waypoint path it follows and the next waypoint, and its radio contact.
static void Wpstate_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->RTTI != RTTI_AIRCRAFT || stricmp(techno->TClass->Name(), step.Argument.c_str()) != 0) continue;
		AircraftClass const * plane = static_cast<AircraftClass const *>(techno);
		FootClass const * foot = static_cast<FootClass const *>(techno);
		TechnoClass const * contact = plane->In_Radio_Contact() ? plane->Contact_With_Whom() : NULL;
		DebugString("AUTOTEST   wpstate #%04X %s of %s cell %d,%d agl %d in_air %d mission %s status %d ammo %d path %d next %d moving %d limbo %d contact %s\n",
			index & 0xFFFF, techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->HeightAGL, (int)techno->In_Air(),
			MissionClass::Mission_Name(techno->Get_Mission()), (int)techno->Status, (int)techno->Ammo, (int)foot->CurrentPath, (int)foot->NextWaypoint,
			(int)plane->Locomotion->Is_Moving(), (int)techno->IsInLimbo, contact != NULL ? contact->TClass->Name() : "-");
	}
}

// cloudcheck <SoldierTypeID>: whether the type is NotHuman, how many InfantryVirus animations the map holds and how many particles of the InfantryVirus
// animation's particle type are live, so a virus death can be told from an animation to a bare particle.
static void Cloud_Check_Step(StepType const & step)
{
	InfantryTypeClass const * type = NULL;
	for (int index = 0; index < InfantryTypes.Count(); index++) {
		if (stricmp(InfantryTypes[index]->Name(), step.Argument.c_str()) == 0) type = InfantryTypes[index];
	}
	AnimTypeClass const * virus = Rule->InfantryVirus;
	int anims = 0;
	for (int index = 0; virus != NULL && index < Anims.Count(); index++) {
		anims += Anims[index]->Class == virus;
	}
	int particles = 0;
	for (int index = 0; virus != NULL && virus->SpawnsParticle != PARTICLE_NONE && index < Particles.Count(); index++) {
		particles += Particles[index]->Class == ParticleTypes[virus->SpawnsParticle];
	}
	DebugString("AUTOTEST   cloudcheck %s nothuman %d virusanims %d virusparticles %d\n", step.Argument.c_str(), type != NULL ? (int)type->IsNotHuman : -1, anims, particles);
}


// crushcheck <CrusherTypeID> <SoldierTypeID>: for each vehicle of the first type and each soldier of the second, whether the vehicle may crush the soldier
// (UnitClass::Can_Crush), with the soldier's sequence and its dug-in crush protection.
static void Crush_Check_Step(StepType const & step)
{
	std::string const & crusher = step.Argument;
	std::string const victim = step.Line.substr(step.Line.rfind(' ') + 1);
	for (int unit_index = 0; unit_index < Units.Count(); unit_index++) {
		UnitClass const * unit = Units[unit_index];
		if (unit->IsInLimbo || stricmp(unit->Class->Name(), crusher.c_str()) != 0) continue;
		for (int index = 0; index < Infantry.Count(); index++) {
			InfantryClass const * soldier = Infantry[index];
			if (soldier->IsInLimbo || stricmp(soldier->Class->Name(), victim.c_str()) != 0) continue;
			DebugString("AUTOTEST   crushcheck %s %s doing %d protected %d cancrush %d\n", unit->Class->Name(), soldier->Class->Name(), (int)soldier->Doing, (int)soldier->IsDugInSafe, (int)unit->Can_Crush(soldier));
		}
	}
}


// <name> <0|1>: switches one drawing check on (1) or off (0).
//   presentdigest logs a PRESENT_DIGEST line at each present that reaches the presenter.
//   gpureplay records each object pass of the map view and logs how far a replay of the record is from it.
//   gpucheck draws each object pass of the map view on the GPU too and logs how far it is from the map view.
//   gpurefuse keeps translucent blits out of the record of a pass the GPU draws, so the pass is handed to the software.
//   drawkeycheck compares each object's draw in a recorded pass with its draw in the pass before; switching it off logs the counts.
//   renderitemcheck draws each object of a converted kind from the object and from its render item with nothing drawn, and compares the two; switching it off logs how many differed.
//   drawprobe counts the call stacks that lock the map view in its foreground pass; switching it off logs them.
static void Draw_Check_Step(StepType const & step, void (*setter)(bool))
{
	bool const on = step.Argument_Int() != 0;
	setter(on);
	DebugString("AUTOTEST %s %d\n", step.Command.c_str(), (int)on);
}


// drawpurecheck <interval>: checks that every draw of the map view (every second one with 2, and so on) leaves the
// game state as it found it, logging a DRAW_PURE line for each saved value a draw changed; 0 stops the check and logs
// how many checked draws changed the state.
static void Drawpurecheck_Step(StepType const & step)
{
	DebugString("AUTOTEST %s %d\n", step.Command.c_str(), step.Argument_Int());
	DrawPure_Set_Check(step.Argument_Int());
}


// exactvoxels: whether a body picture is kept for a type with DisableVoxelCache=yes, whether a draw has used one, and how
// many exactvoxelcheck comparisons failed.
static void Exactvoxels_Step(StepType const &)
{
	ExactVoxelStats const stats = Exact_Voxel_Stats();
	DebugString("AUTOTEST   exactvoxels kept %s used %s differences %d\n", stats.Kept > 0 ? "yes" : "no", stats.Hits > 0 ? "yes" : "no", stats.Differences);
}


// heldmessages: whether the message list has been left in place, and how many heldmessagescheck comparisons failed.
static void Heldmessages_Step(StepType const &)
{
	HeldMessagesStats const stats = Held_Messages_Stats();
	DebugString("AUTOTEST   heldmessages used %s differences %d\n", stats.Uses > 0 ? "yes" : "no", stats.Differences);
}


// keptground: whether the tile layer has taken the ground under a building from a copy, and how many keptgroundcheck
// comparisons failed.
static void Keptground_Step(StepType const &)
{
	KeptGroundStats const stats = Kept_Ground_Stats();
	DebugString("AUTOTEST   keptground used %s differences %d\n", stats.Uses > 0 ? "yes" : "no", stats.Differences);
}


// drawdigest <0|1|2>: 1 logs a DRAW_DIGEST line for each draw of the map view, 2 only for a draw whose game frame or
// hash differs from the line before, and 0 stops the lines.
static void Drawdigest_Step(StepType const & step)
{
	int const mode = std::clamp(step.Argument_Int(), 0, 2);
	Video_Set_Draw_Digest((VideoDrawDigest)mode);
	DebugString("AUTOTEST %s %d\n", step.Command.c_str(), mode);
}


// shape: writes the mouse shape the map shows now, as the last hover set it (MouseType numbers, MOUSE_CAN_ATTACK is 21),
// with the first frame of its cursor entry and the frames the loaded cursor sheet holds; the sheet has no art at a frame past its count.
// shown is the shape on screen, which an override such as the panel's normal pointer can differ from.
static void Shape_Step(StepType const & step)
{
	MouseType const shape = Map.Get_Mouse_Shape();
	DebugString("AUTOTEST   shape %d frame %d sheet frames %d shown %d\n", (int)shape, Map.Get_Mouse_Start_Frame(shape), MouseClass::MouseShapes != NULL ? MouseClass::MouseShapes->Get_Count() : -1, (int)Map.Get_Displayed_Mouse_Shape());
	if (step.Argument == "rate") {
		DebugString("AUTOTEST   shape %d rate %d\n", (int)shape, MouseClass::Frame_Rate(shape));
	}
}


// shapechanges: logs how many times the pointer's shape changed since the last shapechanges step. A pointer that rests in
// one place keeps one shape, so a count above 1 over many frames means two pieces of code are swapping it.
static void Shapechanges_Step(StepType const &)
{
	static unsigned last = 0;
	unsigned const now = Mouse_Shape_Changes();
	DebugString("AUTOTEST   shapechanges %u\n", now - last);
	last = now;
}


// tilecells: logs how many cells the tile layer has drawn since the game started, and how many since the last tilecells step.
static void Tilecells_Step(StepType const & step)
{
	static int logged = 0;
	int const drawn = Tactical::TileCellsDrawn;
	DebugString("AUTOTEST %s %d cells drawn, %d since the last\n", step.Command.c_str(), drawn, drawn - logged);
	logged = drawn;
}


// seat <House>: the steps from here on act as the person of that house, for a match whose launch file seats several people at this
// machine (PeopleHere). "seat player" goes back to the first one.
static void Seat_Step(StepType const & step)
{
	SeatHouse = stricmp(step.Argument.c_str(), "player") == 0 ? -1 : Houses.ID(Named_House(step.Argument));
	DebugString("AUTOTEST   seat %s: house %d\n", step.Argument.c_str(), SeatHouse);
}


// A step an "every" line repeats, and the frame of its first run.
struct RepeatedStepType {
	int Interval = 0;
	int Start = 0;
	StepType Step;
};

static std::vector<RepeatedStepType> RepeatedSteps;


// every <interval> <step>: runs the step now and again after every interval frames, also while the script waits. "every off" ends them all.
static void Every_Step(StepType const & step)
{
	std::string text;
	Split_Argument(step.Line, 3, text);
	RepeatedStepType repeated{step.Argument_Int(), Frame, {}};
	if (step.Argument == "off") {
		RepeatedSteps.clear();
	} else if (repeated.Interval <= 0 || !Step_From_Line((std::to_string(Frame) + " " + text).c_str(), repeated.Step) || Is_Wait_Command(repeated.Step.Command) || repeated.Step.Command == "every") {
		DebugString("AUTOTEST every: no interval, or a step that cannot be repeated: %s\n", step.Line.c_str());
	} else {
		RepeatedSteps.push_back(repeated);
	}
}


static void Run_Repeated_Steps(void)
{
	for (RepeatedStepType const & repeated : RepeatedSteps) {
		if ((Frame - repeated.Start) % repeated.Interval == 0) {
			Run(repeated.Step);
		}
	}
}


// strikeobj <TypeID> x y [radius]: see Strike_Object.
static void Strikeobj_Step(StepType const & step)
{
	std::vector<std::string> const & words = step.Words;
	Strike_Object(step.Argument, step.X, step.Y, Number(words, 5, 3), Word(words, 6), Word(words, 7));
}


// Is this one of the player's soldiers, vehicles or aircraft of the type (* for any type) on the map within radius cells of the cell?
// With control, an object of a house that the map marks PlayerControl=yes is one too.
static bool Is_In_Group(TechnoClass const * techno, std::string const & name, Cell const & center, int radius, bool control = false)
{
	if (!techno->Is_Foot() || techno->IsInLimbo || !techno->IsActive) return(false);
	if (!(control ? Is_Player_Or_Control_Object(techno) : Is_Player_Object(techno))) return(false);
	if (name != "*" && stricmp(techno->TClass->Name(), name.c_str()) != 0) return(false);
	Cell const cell = techno->Get_Cell();
	int const dx = cell.X - center.X;
	int const dy = cell.Y - center.Y;
	return(dx * dx + dy * dy <= radius * radius);
}


// groupmove <TypeID|*> x y radius tx ty [control]: the player's objects of the type within radius cells of x,y get a move to tx,ty, as a
// click on the ground with only them selected gives. With control, those of a house marked PlayerControl=yes get it too.
static void Groupmove_Step(StepType const & step)
{
	Cell const goal(Number(step.Words, 6, 0), Number(step.Words, 7, 0));
	bool const control = Word(step.Words, 8) == "control";
	int orders = 0;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_In_Group(techno, step.Argument, Cell(step.X, step.Y), Number(step.Words, 5, 3), control));},
		[&](TechnoClass * techno) {
			techno->Player_Assign_Mission(MISSION_MOVE, NULL, &Map[goal]);
			orders++;
		});
	DebugString("AUTOTEST   groupmove %s near %d,%d to %d,%d: %d orders\n", step.Argument.c_str(), step.X, step.Y, goal.X, goal.Y, orders);
}


// groupstrike <TypeID|*> x y radius <TargetTypeID|*> [target radius]: the player's armed objects of the type within radius cells of x,y
// each attack the object of the target type that is nearest to them, within the target radius (12) of themselves. Two of them share a
// target only when there are more of them than targets. With * for the target, each attacks the nearest object it has a weapon for,
// and one that others attack already counts as four cells farther away for each of them. One that controls an object of the target type
// is left alone, since a new target would set its captive free, and so is one that still has a live target of that type.
static void Groupstrike_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 6);
	int const reach = Number(step.Words, 7, 12);
	int const share = name == "*" ? 4 : 1000;
	std::vector<TechnoClass *> attackers;
	std::vector<TechnoClass *> taken;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_In_Group(techno, step.Argument, Cell(step.X, step.Y), Number(step.Words, 5, 3)) && techno->Is_Weapon_Equipped());},
		[&](TechnoClass * techno) {
			for (int index = 0; techno->CaptureManager && index < techno->CaptureManager->Controlled_Count(); index++) {
				if (name != "*" && Is_Strike_Type(techno->CaptureManager->Controlled(index), name)) return;
			}
			TechnoClass * const target = techno->TarCom != NULL ? techno->TarCom->As_TechnoClass() : NULL;
			if (target != NULL && !PlayerPtr->Is_Ally(target) && Is_Strike_Type(target, name)) {
				taken.push_back(target);
			} else {
				attackers.push_back(techno);
			}
		});
	int orders = 0;
	for (TechnoClass * attacker : attackers) {
		TechnoClass * best = NULL;
		int best_rank = 0;
		For_Technos(
			[&](TechnoClass * techno) {
				return(!techno->IsInLimbo && techno->IsActive && !PlayerPtr->Is_Ally(techno) && Is_Strike_Type(techno, name));
			},
			[&](TechnoClass * techno) {
				int const distance = attacker->Distance(techno) / CELL_LEPTON_W;
				if (distance > reach) return;
				int const rank = distance + share * (int)std::count(taken.begin(), taken.end(), techno);
				if (best == NULL || rank < best_rank) {
					FireErrorType const error = name == "*" ? attacker->Can_Fire(techno, attacker->What_Weapon_Should_I_Use(techno)) : FIRE_OK;
					if (error == FIRE_ILLEGAL || error == FIRE_CANT) return;
					best = techno;
					best_rank = rank;
				}
			});
		if (best == NULL) continue;
		Give_Attack_Order(attacker, best, Network_Game());
		taken.push_back(best);
		orders++;
	}
	DebugString("AUTOTEST   groupstrike %s near %d,%d on %s: %d orders\n", step.Argument.c_str(), step.X, step.Y, name.c_str(), orders);
}


// scatter <TypeID> x y [forced] [nokidding]: see Scatter_Objects.
static void Scatter_Step(StepType const & step)
{
	std::vector<std::string> const & words = step.Words;
	Scatter_Objects(step.Argument, step.X, step.Y, Number(words, 5, 0) != 0, Number(words, 6, 0) != 0);
}


// chrono <frames>: starts the chronoshift screen effect, as the Chrono Screen Effect trigger action does.
static void Chrono_Step(StepType const & step)
{
	Start_Chrono_Screen_Effect(step.Argument_Int());
}


// skiprender <0|1>: 1 runs the game frames without drawing them.
static bool SkipRenderWanted = false;

static void Skiprender_Step(StepType const & step)
{
	SkipRenderWanted = step.Argument_Int() != 0;
}


// hotkey <key>: the command the key is bound to, given as a virtual-key code or a letter.
static void Hotkey_Step(StepType const & step)
{
	int const key = Key_Code(step.Argument);
	CommandClass const * command = HotkeyCommands[key];
	DebugString("AUTOTEST   hotkey %d %s\n", key, command != NULL ? command->Get_Unique_Name() : "none");
}


// The object a window event is given to: the keyboard, the game window or the map view.
enum class ScriptReceiver
{
	KEYBOARD,
	GAME_WINDOW,
	MAP
};


static void Send_Window_Event(WindowEvent const & event, ScriptReceiver to)
{
	if (to == ScriptReceiver::KEYBOARD) {
		Keyboard->Handle_Window_Event(event);
	} else if (to == ScriptReceiver::GAME_WINDOW) {
		Game_Window_Handle_Event(event);
	} else {
		Map.Handle_Window_Event(event);
	}
}


// A mouse press and then a release of the event's button, sent to the receiver. The caller sets the button, position and clicks.
static void Send_Click(WindowEvent & event, ScriptReceiver to)
{
	event.Type = WINDOW_EVENT_MOUSE_DOWN;
	Send_Window_Event(event, to);
	event.Type = WINDOW_EVENT_MOUSE_UP;
	Send_Window_Event(event, to);
}


// key <VK> sends the key's press and release to the keyboard directly. winkey <VK> sends them to the game window, so the
// interface sees the key first as it does a player's key.
static void Send_Key(StepType const & step, ScriptReceiver to)
{
	WindowEvent event;
	event.VirtualKey = Key_Code(step.Argument);
	event.Modifiers = Key_Modifiers(step.Argument);
	event.Type = WINDOW_EVENT_KEY_DOWN;
	Send_Window_Event(event, to);
	event.Type = WINDOW_EVENT_KEY_UP;
	Send_Window_Event(event, to);
}


// hold <Key> / release <Key>: the press or the release alone, so the key stays down between steps as a held key does.
static void Hold_Key(StepType const & step, bool down)
{
	WindowEvent event;
	event.VirtualKey = Key_Code(step.Argument);
	event.Modifiers = Key_Modifiers(step.Argument);
	event.Type = down ? WINDOW_EVENT_KEY_DOWN : WINDOW_EVENT_KEY_UP;
	Send_Window_Event(event, ScriptReceiver::KEYBOARD);
	if (event.VirtualKey > 0 && event.VirtualKey < 256) {
		ScriptHeldKeys[event.VirtualKey] = down;
	}
}


// binding <key> [Press|Double|Hold|Held]: the command the key's binding of that trigger runs, with the key's modifier words.
static void Binding_Step(StepType const & step)
{
	int const mods = Key_Modifiers(step.Argument);
	int const key = Key_Code(step.Argument) | Key_Bits_From_Window(mods);
	HotkeyTrigger const trigger = Binding_Trigger(step.Argument);
	CommandClass const * command = (trigger == HOTKEY_PRESS) ? HotkeyCommands[key] : HotkeyTriggered[Hotkey_Trigger_Index(key, trigger)];
	DebugString("AUTOTEST   binding %d %s %s\n", key, Hotkey_Trigger_Name(trigger), command != NULL ? command->Get_Unique_Name() : "none");
}


// scheme <Classic|Modern>: replaces the bindings with that scheme's defaults, as the keyboard screen does when it changes the scheme.
static void Scheme_Step(StepType const & step)
{
	KeyboardScheme scheme = KEYBOARD_SCHEME_CLASSIC;
	std::string rest;
	Keyboard_Scheme_From_Name(Split_Argument(step.Argument, 1, rest).front(), scheme);
	HotkeyScheme = scheme;
	HotkeyBindings = Scheme_Hotkeys(scheme);
	Apply_Hotkeys();
	DebugString("AUTOTEST   scheme %s bindings %d\n", Keyboard_Scheme_Name(scheme), (int)HotkeyBindings.size());
}


// textcolor: writes the color the player's text is printed in, then the color his scheme draws objects in under the map's light.
static void Text_Color_Step(StepType const &)
{
	ColorScheme & scheme = *ColorSchemes[House_Display_Scheme(PlayerPtr)];
	RGBClass const text = Scheme_Text_RGB(scheme);
	RGBClass const lit = Scheme_Entry_RGB(scheme, scheme.Color);
	RGBClass const credits = Scheme_Text_RGB(*CreditClass::Text_Color_Scheme());
	DebugString("AUTOTEST   textcolor %s text %d,%d,%d objects %d,%d,%d credits %d,%d,%d\n", scheme.Name, text.Get_Red(), text.Get_Green(), text.Get_Blue(),
		lit.Get_Red(), lit.Get_Green(), lit.Get_Blue(), credits.Get_Red(), credits.Get_Green(), credits.Get_Blue());
}


// bind <Command> <vk> [trigger]: gives the command the virtual-key code vk (decimal) with the trigger, a HotkeyTrigger
// number (0 Press, 1 Double, 2 Hold, 3 Held), displacing a conflicting binding as the keyboard screen does.
static void Bind_Step(StepType const & step)
{
	HotkeyTrigger const trigger = (step.Y >= 0 && step.Y <= 3) ? (HotkeyTrigger)step.Y : HOTKEY_PRESS;
	bool const secondary = Word(step.Words, 5) == "secondary";
	Hotkey_Assign(HotkeyBindings, step.Argument, secondary ? 1 : 0, step.X, trigger, true);
	Apply_Hotkeys();
	DebugString("AUTOTEST   bind %s key %d %s%s\n", step.Argument.c_str(), step.X, Hotkey_Trigger_Name(trigger), secondary ? " secondary" : "");
}


// camera: writes the tactical position the view is centred on, in leptons.
static void Camera_Step(StepType const &)
{
	Point2D const position = TacticalMap->Get_Tactical_Position();
	DebugString("AUTOTEST   camera %d,%d\n", position.X, position.Y);
}


// cameradir: which way the view moved since the last cameradir step, as -1, 0 or 1 for each axis, for scrolling whose distance
// depends on the clock. The first step after the game starts compares with the position the view then had.
static void Cameradir_Step(StepType const &)
{
	static Point2D previous(0, 0);
	Point2D const position = TacticalMap->Get_Tactical_Position();
	DebugString("AUTOTEST   cameradir %d %d\n", std::clamp(position.X - previous.X, -1, 1), std::clamp(position.Y - previous.Y, -1, 1));
	previous = position;
}


// wintype <text>: each character as a key press, the text event that carries the typed
// character, and the release, all sent to the game window in the order a keyboard sends them.
static void Wintype_Step(StepType const & step)
{
	for (char const character : step.Argument) {
		WindowEvent event;
		event.VirtualKey = std::toupper((unsigned char)character);
		event.Type = WINDOW_EVENT_KEY_DOWN;
		Game_Window_Handle_Event(event);
		event.Type = WINDOW_EVENT_TEXT;
		event.Text = (unsigned char)character;
		Game_Window_Handle_Event(event);
		event.Type = WINDOW_EVENT_KEY_UP;
		Game_Window_Handle_Event(event);
	}
}


// alliance <house>: queues the ALLY event the alliance toggle queues, so every copy of a match
// makes the alliance on the same frame. A house that is already an ally is made an enemy.
static void Alliance_Step(StepType const & step)
{
	int const index = step.Argument_Int();
	if (index < 0 || index >= Houses.Count() || Houses[index] == NULL || Houses[index] == PlayerPtr) {
		DebugString("AUTOTEST alliance %s: no such house other than the player\n", step.Argument.c_str());
		return;
	}
	HouseClass const * const house = Houses[index];
	char const * note = "";
	if (!PlayerPtr->Is_Ally(house) && !PlayerPtr->Is_Allowed_To_Ally(house)) {
		note = house->IsObserver ? ", refused for an observer" : PlayerPtr->IsDefeated ? ", refused for a defeated player" : ", refused as no enemy would be left";
	} else if (house->Class->IsMultiplayPassive) {
		note = ", no message for a house that does not play";
	} else if (Session.Type == GAME_NORMAL) {
		note = ", no message in a campaign";
	}
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::ALLY, index));
	DebugString("AUTOTEST alliance %s %s queued%s\n", step.Argument.c_str(), house->Class->Name(), note);
}


// liveanims [TypeID]: writes each live animation, or only those of the named type, with its cell, loops left, delay, rate, stage, and whether it is attached to a cell or an object.
static void Liveanims_Step(StepType const & step)
{
	int shown = 0;
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass const * anim = Anims[index];
		if (anim == NULL || anim->Class == NULL) continue;
		if (!step.Argument.empty() && stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		Cell const cell = anim->Center_Coord().As_Cell();
		DebugString("AUTOTEST   liveanim %s at %d,%d loops %d delay %d rate %d stage %d cellattached %d objectattached %d\n", anim->Class->Name(), cell.X, cell.Y, (int)anim->Loops, (int)anim->Delay, (int)anim->Fetch_Rate(), (int)anim->Fetch_Stage(), (int)anim->IsAttachedToCell, anim->xObject != NULL ? 1 : 0);
		shown++;
	}
	DebugString("AUTOTEST   liveanims: %d of %d\n", shown, Anims.Count());
}


// animcolors [TypeID]: writes the color scheme, palette file and light each live animation is drawn with in place of its own.
static void Animcolors_Step(StepType const & step)
{
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass const * anim = Anims[index];
		if (!step.Argument.empty() && stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		std::string palette;
		int const scheme = Scheme_Drawer_Source(anim->AlternativeDrawer, palette);
		std::string const remap = anim->Class->IsAltPalette ? " remap " + std::to_string(anim->Remap_Scheme()) : std::string();
		DebugString("AUTOTEST   animcolors %s scheme %d palette %s light %u frame %d%s\n", anim->Class->Name(), scheme, palette.empty() ? "-" : palette.c_str(), anim->AlternativeBrightness, Frame, remap.c_str());
	}
}


// typeart: notes the picture of every object type that has one, and lists the types whose picture is another one than at the last typeart.
static void Typeart_Step(StepType const &)
{
	static std::map<std::string, std::string> known;
	std::map<std::string, std::string> now;
	auto note = [&](char const * kind, char const * name, void const * data) {
		if (data != NULL) {
			ShapeSet const * shape = (ShapeSet const *)data;
			now[std::string(kind) + " " + name] = std::to_string(shape->Get_Width()) + "x" + std::to_string(shape->Get_Height()) + " frames " + std::to_string(shape->Get_Count());
		}
	};
	auto note_all = [&](char const * kind, auto const & types) {
		for (int index = 0; index < types.Count(); index++) {
			// A picture loaded on demand comes and goes with the drawing.
			bool on_demand = false;
			if constexpr (requires {types[index]->IsDemandLoad;}) {
				on_demand = types[index]->IsDemandLoad;
			} else if constexpr (requires {types[index]->DemandLoad;}) {
				on_demand = types[index]->DemandLoad;
			}
			if (!types[index]->IsVoxel && !on_demand) {
				note(kind, types[index]->Name(), types[index]->ImageData);
			}
		}
	};
	note_all("animation", AnimTypes);
	note_all("building", BuildingTypes);
	note_all("overlay", OverlayTypes);
	note_all("terrain", TerrainTypes);
	note_all("smudge", SmudgeTypes);
	note_all("projectile", BulletTypes);
	note_all("particle", ParticleTypes);
	note_all("soldier", InfantryTypes);
	note_all("vehicle", UnitTypes);
	for (int index = 0; index < TechnoTypes.Count(); index++) {
		note("cameo", TechnoTypes[index]->Name(), TechnoTypes[index]->CameoData);
	}
	for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
		note("cameo", SuperWeaponTypes[index]->Name(), SuperWeaponTypes[index]->CameoData);
	}

	int lost = 0;
	int changed = 0;
	for (auto const & [name, picture] : known) {
		auto const found = now.find(name);
		if (found == now.end()) {
			lost++;
			DebugString("AUTOTEST   typeart lost %s, was %s\n", name.c_str(), picture.c_str());
		} else if (found->second != picture) {
			changed++;
			DebugString("AUTOTEST   typeart changed %s, was %s, is %s\n", name.c_str(), picture.c_str(), found->second.c_str());
		}
	}
	DebugString("AUTOTEST   typeart lost %d changed %d frame %d\n", lost, changed, Frame);
	known = now;
}


// killanims <TypeID>: deletes every live animation of the type, as one that ends or is removed by another system would be.
static void Killanims_Step(StepType const & step)
{
	std::vector<AnimClass *> doomed;
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass * anim = Anims[index];
		if (anim != NULL && anim->Class != NULL && stricmp(anim->Class->Name(), step.Argument.c_str()) == 0) {
			doomed.push_back(anim);
		}
	}
	for (AnimClass * anim : doomed) {
		anim->Delete_Me();
	}
	DebugString("AUTOTEST   killanims %s: %d\n", step.Argument.c_str(), (int)doomed.size());
}


// psoffset <TypeID>: writes the DamageSmokeOffset and DamSmkOffScrnRel of the type, and the offset its damage smoke and spark systems are placed at.
static void Psoffset_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		Coord const offset = type->Particle_System_Offset();
		DebugString("AUTOTEST   psoffset %s smoke %d,%d,%d screen %d particle %d,%d,%d\n", type->Name(),
			type->DamageSmokeOffset.X, type->DamageSmokeOffset.Y, type->DamageSmokeOffset.Z, (int)type->DamSmkOffScrnRel, offset.X, offset.Y, offset.Z);
	}
}


// landed <TypeID>: the live objects of the type that are on the map and not in limbo, how many of them lie outside the usable area, and the cell of each of those.
static void Landed_Step(StepType const & step)
{
	int landed = 0;
	int outside = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->IsInLimbo || techno->Strength <= 0 || stricmp(techno->TClass->Name(), step.Argument.c_str()) != 0) continue;
		landed++;
		if (!Map.In_Local_Radar(techno->Get_Cell())) {
			outside++;
			DebugString("AUTOTEST   landed outside %s cell %d,%d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y);
		}
	}
	DebugString("AUTOTEST   landed %s frame %d count %d outside %d\n", step.Argument.c_str(), (int)Frame, landed, outside);
}


// vanims [TypeID]: writes each live voxel animation, or only those of the named type, with its position and cell, and says when its type has no model to draw.
static void Vanims_Step(StepType const & step)
{
	int shown = 0;
	for (int index = 0; index < VoxelAnims.Count(); index++) {
		VoxelAnimClass const * anim = VoxelAnims[index];
		if (anim == NULL || anim->Class == NULL) continue;
		if (!step.Argument.empty() && stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		Coord const where = anim->Get_Coord();
		DebugString("AUTOTEST   vanim frame %d %s at %d,%d,%d cell %d,%d%s\n", Frame, anim->Class->Name(), where.X, where.Y, where.Z,
			where.As_Cell().X, where.As_Cell().Y, anim->Class->Model() == NULL ? " without a model" : "");
		shown++;
	}
	DebugString("AUTOTEST   vanims: %d of %d\n", shown, VoxelAnims.Count());
}


// movesounds [TypeID]: writes each foot object, or only those of the named type, with its cell, whether its move sound is playing, the frames left before it ends, and the sound, then how many are playing.
static void Movesounds_Step(StepType const & step)
{
	int shown = 0;
	int playing = 0;
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass const * foot = Feet[index];
		if (foot == NULL || foot->TClass == NULL) continue;
		if (!step.Argument.empty() && stricmp(foot->TClass->Name(), step.Argument.c_str()) != 0) continue;
		Cell const cell = foot->Get_Cell();
		DebugString("AUTOTEST   movesound frame %d %s at %d,%d playing %d delay %d sound %s\n", Frame, foot->TClass->Name(), cell.X, cell.Y,
			foot->IsMoveSoundPlaying ? 1 : 0, foot->MoveSoundDelay, foot->IsMoveSoundPlaying ? Voc_Name(foot->MoveSoundVoc) : "none");
		shown++;
		if (foot->IsMoveSoundPlaying) playing++;
	}
	DebugString("AUTOTEST   movesounds: %d playing of %d\n", playing, shown);
}


// particles [TypeID]: writes each live particle, or only those of the named type, with its animation state, speed, translucency, drift and position.
static void Particles_Step(StepType const & step)
{
	int shown = 0;
	for (int index = 0; index < Particles.Count(); index++) {
		ParticleClass const * particle = Particles[index];
		if (particle == NULL || particle->Class == NULL) continue;
		if (!step.Argument.empty() && stricmp(particle->Class->Name(), step.Argument.c_str()) != 0) continue;
		Coord const where = particle->Get_Coord();
		DebugString("AUTOTEST   particle frame %d %s state %d advance %d translucency %d speed %.3f drift %d,%d,%d at %d,%d,%d from %d,%d,%d to %d,%d,%d\n", Frame, particle->Class->Name(), (int)particle->StateAI, (int)particle->StateAIAdvance,
			(int)particle->Translucency, (double)particle->Speed, particle->GasDrift.X, particle->GasDrift.Y, particle->GasDrift.Z, where.X, where.Y, where.Z,
			particle->FireOrigin.X, particle->FireOrigin.Y, particle->FireOrigin.Z, particle->FireTarget.X, particle->FireTarget.Y, particle->FireTarget.Z);
		shown++;
	}
	DebugString("AUTOTEST   particles: %d of %d\n", shown, Particles.Count());
}


// particlepalette <TypeID>: writes the palette file the particle type's picture is drawn with, and whether that file was found; none draws with the animation palette.
static void Particle_Palette_Step(StepType const & step)
{
	ParticleType const type = ParticleTypeClass::From_Name(step.Argument.c_str());
	if (type == PARTICLE_NONE) {
		DebugString("AUTOTEST   particlepalette %s: no such type\n", step.Argument.c_str());
		return;
	}
	ParticleTypeClass const * particle = ParticleTypes[type];
	DebugString("AUTOTEST   particlepalette %s palette [%s] found %d\n", particle->Name(), particle->PaletteName.c_str(),
		Custom_Palette_Drawer(particle->PaletteName) != NULL ? 1 : 0);
}


// veinholes: writes each veinhole monster with its cell, state, drawn frame, growth timer and the veins it has grown.
static void Veinholes_Step(StepType const &)
{
	for (int index = 0; index < VeinholeMonsterClass::VeinholeMonsters.Count(); index++) {
		VeinholeMonsterClass const * monster = VeinholeMonsterClass::VeinholeMonsters[index];
		DebugString("AUTOTEST   veinhole at %d,%d state %d desired %d frame %d dead %d growth timer %d veins %d queued %d\n", monster->CellID.X, monster->CellID.Y, monster->CurrentState, monster->DesiredState, monster->ShapeFrame, (int)monster->IsDead, (int)monster->GrowthTimer, monster->VeinCount, monster->GrowthCount);
	}
	DebugString("AUTOTEST   veinholes: %d\n", VeinholeMonsterClass::VeinholeMonsters.Count());
}


// Writes the bytes to a new binary file at the path. Nothing is written when the file cannot be created.
static void Write_Binary_File(std::string const & path, void const * data, std::size_t size)
{
	Write_Disk_File(path, std::string(static_cast<char const *>(data), size));
}


// dumpfile <name>: copies a file the game can read, from a MIX or the game folder, to "dump-<name>" in the working directory.
static void Dumpfile_Step(StepType const & step)
{
	CCFileClass file(step.Argument.c_str());
	std::string const path = "dump-" + step.Argument;
	if (file.Is_Available() && file.Open(FileClass::READ)) {
		int const size = file.Size();
		std::vector<char> data(size);
		file.Read(data.data(), size);
		file.Close();
		Write_Binary_File(path, data.data(), static_cast<std::size_t>(size));
		DebugString("AUTOTEST   dumpfile %s: %d bytes to %s\n", step.Argument.c_str(), size, path.c_str());
	} else {
		DebugString("AUTOTEST   dumpfile %s: not found\n", step.Argument.c_str());
	}
}


// mixof <name>: writes each attached archive that holds the name, in lookup order (the first one is the copy Retrieve returns), with its size.
static void Mixof_Step(StepType const & step)
{
	int order = 0;
	bool found = false;
	for (MixFileClass * mix = MixFileClass::First_Attached(); mix != NULL; mix = mix->Next_Attached(), order++) {
		int size = 0;
		if (mix->Member_Size(step.Argument.c_str(), &size)) {
			DebugString("AUTOTEST   mixof %s: archive %d %s size %d\n", step.Argument.c_str(), order, mix->Filename, size);
			found = true;
		}
	}
	if (!found) {
		DebugString("AUTOTEST   mixof %s: not in an archive\n", step.Argument.c_str());
	}
}


// spyon <House> x y: the named house's spy has infiltrated the structure on that cell, which is the call a spy's entry
// makes (BuildingClass::Spied_By). The spy's walk in is not part of this step.
static void Spyon_Step(StepType const & step)
{
	HouseClass * spy = Named_House(step.Argument);
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (spy == NULL) {
		DebugString("AUTOTEST spyon %s: no such house\n", step.Argument.c_str());
	} else if (building == NULL) {
		DebugString("AUTOTEST spyon %s at %d,%d: no structure\n", step.Argument.c_str(), step.X, step.Y);
	} else {
		building->Spied_By(spy);
		DebugString("AUTOTEST spyon %s %s at %d,%d: spied by %s\n", spy->Class->Name(), building->Class->Name(), step.X, step.Y, spy->Class->Name());
	}
}


// infiltrate barracks|warfactory: marks the player's house as having spied on that building, as a spy's infiltration does.
static void Infiltrate_Step(StepType const & step)
{
	if (step.Argument == "barracks") {
		PlayerPtr->IsBarracksInfiltrated = true;
	} else if (step.Argument == "warfactory") {
		PlayerPtr->IsWarFactoryInfiltrated = true;
	}
	DebugString("AUTOTEST   infiltrate %s\n", step.Argument.c_str());
}


// The powerup a crate step names, as the crate list spells it, or -1 when there is none such.
static int Crate_Powerup_From_Name(std::string const & name)
{
	static struct {
		char const * Name;
		CrateType Powerup;
	} const powerups[] = {
		{"money", CRATE_MONEY}, {"unit", CRATE_UNIT}, {"heal", CRATE_HEAL_BASE}, {"cloak", CRATE_CLOAK},
		{"explosion", CRATE_EXPLOSION}, {"napalm", CRATE_NAPALM}, {"squad", CRATE_SQUAD}, {"darkness", CRATE_DARKNESS},
		{"reveal", CRATE_REVEAL}, {"armor", CRATE_ARMOR}, {"speed", CRATE_SPEED}, {"firepower", CRATE_FIREPOWER},
		{"icbm", CRATE_ICBM}, {"invuln", CRATE_INVULN}, {"veteran", CRATE_VETERAN}, {"ion", CRATE_ION_STORM},
		{"gas", CRATE_GAS}, {"tiberium", CRATE_TIBERIUM}, {"pod", CRATE_POD},
	};
	int powerup = -1;
	for (auto const & entry : powerups) {
		if (stricmp(entry.Name, name.c_str()) == 0) {
			powerup = entry.Powerup;
		}
	}
	return(powerup);
}


// crate <Powerup> x y: puts a crate that holds that powerup on the nearest free cell to the cell.
static void Crate_Step(StepType const & step)
{
	int const powerup = Crate_Powerup_From_Name(step.Argument);
	if (powerup >= 0) {
		bool const placed = Map.Place_Crate(Cell(step.X, step.Y), powerup);
		DebugString("AUTOTEST crate %s near %d,%d: %s\n", step.Argument.c_str(), step.X, step.Y, placed ? "placed" : "failed");
	} else {
		DebugString("AUTOTEST crate %s: no such powerup\n", step.Argument.c_str());
	}
}


// crateat <Powerup> x y: sets the cell's overlay to the wood crate holding that powerup, whatever the cell is, as a map's overlay would.
static void Crateat_Step(StepType const & step)
{
	int const powerup = Crate_Powerup_From_Name(step.Argument);
	if (powerup >= 0 && Rule->WoodCrateImg != NULL) {
		CellClass & cell = Map[Cell(step.X, step.Y)];
		cell.Overlay = Rule->WoodCrateImg->HeapID;
		cell.OverlayData = (unsigned char)powerup;
		DebugString("AUTOTEST crateat %s at %d,%d: land %d\n", step.Argument.c_str(), step.X, step.Y, (int)cell.Land_Type());
	} else {
		DebugString("AUTOTEST crateat %s: no such powerup\n", step.Argument.c_str());
	}
}


// cratecensus <count>: places that many random crates, as the crate timers and the map start do, then writes each crate on the map
// with its cell, the land type of the cell and its overlay.
static void Cratecensus_Step(StepType const & step)
{
	int placed = 0;
	for (int index = 0; index < step.Argument_Int(); index++) {
		placed += Map.Place_Random_Crate() ? 1 : 0;
	}
	int found = 0;
	Map.Reset_Iterator();
	for (CellClass * cptr = Map.Iterate(); cptr != NULL; cptr = Map.Iterate()) {
		if (cptr->Overlay != OVERLAY_NONE && OverlayTypes[cptr->Overlay]->IsCrate) {
			DebugString("AUTOTEST   crate at %d,%d land %d overlay %s\n", (int)cptr->CellID.X, (int)cptr->CellID.Y, (int)cptr->Land_Type(), OverlayTypes[cptr->Overlay]->Name());
			found++;
		}
	}
	DebugString("AUTOTEST cratecensus: placed %d, found %d, wood %s, silver %s, water %s (crate %d)\n", placed, found,
		Rule->WoodCrateImg != NULL ? Rule->WoodCrateImg->Name() : "none", Rule->CrateImg != NULL ? Rule->CrateImg->Name() : "none",
		Rule->WaterCrateImg != NULL ? Rule->WaterCrateImg->Name() : "none", Rule->WaterCrateImg != NULL ? (int)Rule->WaterCrateImg->IsCrate : -1);
}


// occupy <TypeID> x y: puts the first object of that type (an infantry unit) inside the structure on that cell, without walking there.
static void Occupy_Step(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	InfantryClass * soldier = NULL;
	for (int index = 0; soldier == NULL && index < Infantry.Count(); index++) {
		if (Infantry[index]->House == PlayerPtr && !Infantry[index]->IsInLimbo && stricmp(Infantry[index]->TClass->Name(), step.Argument.c_str()) == 0) {
			soldier = Infantry[index];
		}
	}
	bool const occupied = building != NULL && soldier != NULL && building->Class->IsCanBeOccupied;
	if (occupied) {
		building->Occupy(soldier);
	}
	DebugString("AUTOTEST   occupy %s at %d,%d: %s\n", step.Argument.c_str(), step.X, step.Y, occupied ? "occupied" : "not occupied");
}


// rank <TypeID> <0|1|2>: makes every object of that type, whoever owns it, rookie, veteran or elite.
static void Rank_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			if (step.X >= 2) {
				techno->Veterancy.Set_Elite(true);
			} else if (step.X == 1) {
				techno->Veterancy.Set_Veteran(true);
			} else {
				techno->Veterancy.Set_Rookie(true);
			}
		}
	}
	DebugString("AUTOTEST   rank %s %d\n", step.Argument.c_str(), step.X);
}


// veterancy <TypeID>: writes the experience, rank and cost of every object of that type, whoever owns it, with the rules that scale them and the player's score.
static void Veterancy_Step(StepType const & step)
{
	DebugString("AUTOTEST   veterancy rules ratio %.3f cap %.3f points %d\n", Rule->VeteranRatio, Rule->VeteranCap, PlayerPtr != NULL ? PlayerPtr->PointTotal : 0);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			int const rank = Rank_Of(techno->Veterancy);
			DebugString("AUTOTEST   veterancy %s house %s at %d,%d rank %d experience %.6f cost %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, rank, techno->Veterancy.Experience, techno->TClass->Cost_Of(techno->House));
		}
	}
}


// sell <x> <y>: starts selling the player's structure on that cell, as the sell cursor's click does, with a queued SELL event.
static void Sell_Step(StepType const & step)
{
	BuildingClass * building = Map[step.Argument_Cell()].Cell_Building();
	DebugString("AUTOTEST sell %s at %d,%d\n", building != NULL ? building->Class->Name() : "(none)", step.Argument_Int(), step.X);
	if (building != NULL && building->House == PlayerPtr) {
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SELL, TargetClass(building)));
	}
}


// repairon <TypeID>: turns repair on for the player's structures of that type. Unlike the repair cursor, which toggles repair,
// a structure that is already repairing keeps repairing, so the REPAIR event is queued only for one that is not. The queued
// event has not run yet, so two repairon steps on one type in the same frame queue two events and the second turns repair off.
static void Repairon_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			bool const was_repairing = building->IsRepairing;
			if (!was_repairing) {
				OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::REPAIR, TargetClass(building)));
			}
			DebugString("AUTOTEST repairon %s was repairing %d queued %d\n", building->Class->Name(), (int)was_repairing, (int)!was_repairing);
		}
	}
}


// uimd <path>: reads that file's keys as UIMD.INI does, over the values now in force.
static void Uimd_Step(StepType const & step)
{
	CCINIClass ini;
	if (Load_Input_Ini("uimd", step.Argument, ini)) {
		UIControls.Read_INI(ini);
	}
}


// superbar: whether the superweapon sidebar is on and shown, and the weapons it lists in order.
static void Superbar_Step(StepType const &)
{
	std::string names;
	for (int place = 0; place < Super_Bar_Count(); place++) {
		int const spc = Super_Bar_Weapon_At(place);
		Point2D center(0, 0);
		Super_Bar_Center(place, center);
		names += std::string(" ") + SuperWeaponTypes[spc]->Name() + "@" + std::to_string(center.X) + "," + std::to_string(center.Y);
	}
	DebugString("AUTOTEST   superbar enabled %d shown %d count %d%s\n", (int)Super_Bar_Enabled(), (int)Super_Bar_Shown(), Super_Bar_Count(), names.c_str());
}


// superbarclick <place> [1]: clicks the middle of the cameo at the place (-1 is the toggle button) through the game window; a 1 after the place makes it a right click.
static void Superbarclick_Step(StepType const & step)
{
	Point2D center(0, 0);
	if (!Super_Bar_Center(step.Argument_Int(), center)) {
		DebugString("AUTOTEST   superbarclick %d: nothing drawn there\n", step.Argument_Int());
		return;
	}
	WindowEvent event = Move_Pointer(center.X, center.Y);
	event.Button = step.X == 1 ? WINDOW_BUTTON_RIGHT : WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	Send_Click(event, ScriptReceiver::GAME_WINDOW);
}


// sidecounters: the text and colour each sidebar counter shows, as the last count left them.
static void Sidecounters_Step(StepType const &)
{
	Sidebar_Counters_Update();
	static char const * const NAMES[] = {"power", "harvesters", "weeds"};
	for (int which = 0; which < 3; which++) {
		std::string text;
		std::string colour;
		if (Sidebar_Counter_Text(which, text, colour)) {
			DebugString("AUTOTEST   sidecounter %s %s %s\n", NAMES[which], text.c_str(), colour.c_str());
		}
	}
	std::array<int, 4> const & bars = Producing_Progress_Frames();
	if (bars != std::array<int, 4>{-1, -1, -1, -1}) {
		DebugString("AUTOTEST   sidecounter progress %d %d %d %d\n", bars[0], bars[1], bars[2], bars[3]);
	}
}


// superbarfire <place>: fires the weapon at the place as its hotkey does.
static void Superbarfire_Step(StepType const & step)
{
	Super_Bar_Fire(step.Argument_Int());
}


// credits <amount>: sets the player's credits to that amount, taking stored ore out of the count.
static void Credits_Step(StepType const & step)
{
	PlayerPtr->Credits = std::max(0, step.Argument_Int() - PlayerPtr->Tiberium.Get_Total_Value());
	DebugString("AUTOTEST credits %d available %d\n", PlayerPtr->Credits, PlayerPtr->Available_Money());
}


// levellight <TypeID>: the light of each object of that type: its cell's, and the one that its height gives it when it flies.
static void Levellight_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument) && !techno->IsInLimbo);},
		[&](TechnoClass const * techno) {
			int light = Map[techno->Get_Cell()].Brightness;
			int const cell = light;
			FootClass const * const foot = techno->Is_Foot() ? static_cast<FootClass const *>(techno) : NULL;
			bool const is_jumpjet = foot != NULL && foot->Jumpjet_Brightness(light);
			if (!is_jumpjet && techno->RTTI == RTTI_AIRCRAFT && Rule->PhobosGeneral.AircraftLevelLight) {
				light = techno->Level_Brightness(*Rule->PhobosGeneral.AircraftLevelLight, false);
			}
			DebugString("AUTOTEST   levellight %s cell %d height %d light %d\n", techno->TClass->Name(), cell, techno->HeightAGL, light);
		});
}


// weeds <amount>: gives the player that many weeds, as a weed eater that unloads does, and writes how many are stored then.
static void Weeds_Step(StepType const & step)
{
	PlayerPtr->Harvested_Weed(step.Argument_Int(), 0);
	DebugString("AUTOTEST weeds stored %d\n", PlayerPtr->Weed.Get_Total_Amount());
}


// poweroff <TypeID>: turns off the player's structures of that type, as a click with the power cursor does.
static void Poweroff_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::POWEROFF, TargetClass(building)));
			DebugString("AUTOTEST poweroff %s queued\n", building->Class->Name());
		}
	}
}


// rally <TypeID> x y: sets the rally point of the player's structures of that type to the cell with a queued ARCHIVE event, skipping the nearby-cell search an Alt-click makes.
static void Rally_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::ARCHIVE, TargetClass(building), TargetClass(&Map[Cell(step.X, step.Y)])));
			DebugString("AUTOTEST rally %s to %d,%d\n", building->Class->Name(), step.X, step.Y);
		}
	}
}


// rallyclick <TypeID> x y: gives the player's structures of that type the rally click an Alt-click on the ground makes, with the nearby-cell search.
static void Rallyclick_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			building->Active_Click_With(ACTION_RALLY_TO_POINT, Cell(step.X, step.Y), false);
			DebugString("AUTOTEST rallyclick %s at %d,%d\n", building->Class->Name(), step.X, step.Y);
		}
	}
}


// ally <TypeID> x y: puts an object of the type, owned by the first house that is an ally of the player, on that cell.
static void Ally_Step(StepType const & step)
{
	HouseClass * owner = NULL;
	for (int index = 0; owner == NULL && index < Houses.Count(); index++) {
		if (Houses[index] != PlayerPtr && PlayerPtr->Is_Ally(Houses[index])) {
			owner = Houses[index];
		}
	}
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL && owner != NULL) {
		bool const placed = Place_New(type, owner, Cell(step.X, step.Y)) != NULL;
		DebugString("AUTOTEST %s %s at %d,%d owner %s: %s\n", step.Command.c_str(), type->Name(), step.X, step.Y, owner->Class->Name(), placed ? "placed" : "failed");
	} else {
		DebugString("AUTOTEST %s %s: %s\n", step.Command.c_str(), step.Argument.c_str(), type == NULL ? "no such type" : "no house allied with the player");
	}
}


// transfer <TypeID>: gives the first live object of that type that a computer house owns to the
// player through TechnoClass::Set_Owning_House, the path a mind control capture takes.
static void Transfer_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House != PlayerPtr && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			HouseClass * from = techno->House;
			bool const given = techno->Set_Owning_House(PlayerPtr, true);
			DebugString("AUTOTEST transfer %s at %d,%d from %s: %s\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, from->Class->Name(), given ? "given" : "refused");
			break;
		}
	}
}


// planning <0|1>: turns planning mode on or off without the Z key. No hold key is set, so the mode stays on until planning 0.
static void Planning_Step(StepType const & step)
{
	Map.Planning_Mode_Control(step.Argument_Int() != 0 ? 1 : 0, -1);
}


// beacon <place|select|delete|list> [x y]: the beacon steps. place queues the placement event.
static void Beacon_Step(StepType const & step)
{
	if (step.Argument == "place") {
		Coord coord = Cell(step.X, step.Y).As_Coord();
		xCoord where;
		where = coord;
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::BEACON_PLACE, where));
		DebugString("AUTOTEST   beacon place %d,%d queued\n", step.X, step.Y);
	} else if (step.Argument == "select") {
		BeaconClass * beacon = Beacons.Find_Near(Cell(step.X, step.Y));
		Unselect_All();
		if (beacon != NULL) {
			Beacons.Select(beacon);
			DebugString("AUTOTEST   beacon select house %d slot %d\n", beacon->House, beacon->Slot);
		} else {
			DebugString("AUTOTEST   beacon select %d,%d: no beacon\n", step.X, step.Y);
		}
	} else if (step.Argument == "delete") {
		Beacon_Delete_Selected();
		DebugString("AUTOTEST   beacon delete queued\n");
	} else if (step.Argument == "list") {
		for (int house = 0; house < MAX_MATCH_HOUSES; house++) {
			for (int slot = 0; slot < BEACONS_PER_HOUSE; slot++) {
				BeaconClass const * beacon = Beacons.Get(house, slot);
				if (beacon != NULL) {
					DebugString("AUTOTEST   beacon house %d slot %d at %d,%d visible %d selected %d text %s\n", beacon->House, beacon->Slot,
						beacon->Where.As_Cell().X, beacon->Where.As_Cell().Y, Beacons.Visible_To_Player(beacon) ? 1 : 0, beacon->IsSelected ? 1 : 0, beacon->Text);
				}
			}
		}
	}
}


// beacontext <text>: sets the text of the player's selected beacon through the beacon event.
static void Beacontext_Step(StepType const & step)
{
	Beacon_Text_Send(step.Argument.c_str());
	DebugString("AUTOTEST   beacontext queued: %s\n", step.Argument.c_str());
}


// planstate <TypeName>: for each of the player's units of that type, its cell, queued planned orders and whether its plan runs.
// A plan that is a closed loop adds "loop" and the number of orders still to run before the loop starts.
static void Planstate_Step(StepType const & step)
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass const * foot = Feet[index];
		if (foot->House == PlayerPtr && stricmp(foot->TClass->Name(), step.Argument.c_str()) == 0) {
			std::string const loop = foot->PlannedLoopLead >= 0 ? " loop " + std::to_string(foot->PlannedLoopLead) : std::string();
			DebugString("AUTOTEST   planstate %s at %d,%d orders %d running %d mission %d leg %d target %d%s\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y,
				foot->PlannedOrders.Count(), foot->IsPlanRunning ? 1 : 0, (int)foot->CurrentMission, foot->HasPlannedRunningOrder ? (int)foot->PlannedRunningOrder.Mission : -1, (int)foot->PlannedRunningOrder.Target.Is_Valid(), loop.c_str());
		}
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == PlayerPtr && stricmp(building->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   planstate %s orders %d running %d target %s\n", building->TClass->Name(), building->Plan.Orders.Count(), (int)building->Plan.IsRunning,
				building->TarCom != NULL && building->TarCom->Is_Techno() ? static_cast<TechnoClass const *>(building->TarCom)->TClass->Name() : "none");
		}
	}
}


// planplaces <TypeName>: for each of the player's units of that type, the cell of every planned order in order, then how many different cells the first orders name.
static void Planplaces_Step(StepType const & step)
{
	std::set<int> first_cells;
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass const * foot = Feet[index];
		if (foot->House != PlayerPtr || stricmp(foot->TClass->Name(), step.Argument.c_str()) != 0) {
			continue;
		}
		std::string places;
		for (int order = 0; order < foot->PlannedOrders.Count(); order++) {
			Coord coord;
			if (Planned_Place_Coord(foot->PlannedOrders[order].Place(), coord)) {
				Cell const cell = coord.As_Cell();
				places += " " + std::to_string(cell.X) + "," + std::to_string(cell.Y);
				if (order == 0) {
					first_cells.insert(cell.X * 1000 + cell.Y);
				}
			}
		}
		DebugString("AUTOTEST   planplaces %s at %d,%d:%s\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, places.c_str());
	}
	DebugString("AUTOTEST   planplaces %s: %d different first places\n", step.Argument.c_str(), (int)first_cells.size());
}


// savefields <TypeName>: lists what a save has to carry that the rules and types set: the rule flags, the emissive and Ivan
// image keys, the turret bob and palette of unit types, the player's low power announcement, and for the player's units of that type
// the mirage look frame and the turret and barrel recoil. A save and a load in between must leave every line as it was.
static void Savefields_Step(StepType const & step)
{
	DebugString("AUTOTEST   savefields rules mutate %d ironcurtain %d forceshield %d berserk %d camera %d keepverses %d/%d empulse %d/%d movewide %d/%d bodyidle %d waypointreload %d waypointfirst %d\n",
		(int)Rule->MutateFriendly, Rule->IronCurtainColor, Rule->ForceShieldColor, Rule->BerserkColor, Rule->ScriptedCameraHeight, (int)Rule->IsKeepWarheadVerses, (int)Rule->IsKeepWarheadVersesSet,
		(int)Rule->IsEMEffectPulse, (int)Rule->IsEMEffectPulseSet, (int)Rule->IsMoveToCellWide, (int)Rule->IsMoveToCellWideSet, (int)Rule->IsBodyFrameFromIdle, (int)Rule->AircraftWaypointReload, (int)Rule->WaypointAttackFromFirst);

	std::string anims;
	for (int index = 0; index < AnimTypes.Count(); index++) {
		AnimTypeClass const * type = AnimTypes[index];
		if (type->IsEmissiveKeyed || type->EmissiveStrength != 0) {
			anims += std::string(" ") + type->Name() + ":" + std::to_string((int)type->EmissiveStrength) + "/" + std::to_string((int)type->IsEmissiveKeyed);
		}
	}
	DebugString("AUTOTEST   savefields anims%s\n", anims.c_str());

	std::string weapons;
	for (int index = 0; index < Weapons.Count(); index++) {
		WeaponTypeClass const * weapon = Weapons[index];
		if (weapon->EmissiveStrength != 0 || !weapon->IvanImage.empty()) {
			weapons += std::string(" ") + weapon->Name() + ":" + std::to_string((int)weapon->EmissiveStrength) + "/" + weapon->IvanImage;
		}
	}
	DebugString("AUTOTEST   savefields weapons%s\n", weapons.c_str());

	std::string units;
	for (int index = 0; index < UnitTypes.Count(); index++) {
		UnitTypeClass const * type = UnitTypes[index];
		if (type->IsTurretBob || !type->PaletteFile.empty()) {
			units += std::string(" ") + type->Name() + ":" + std::to_string((int)type->IsTurretBob) + "/" + type->PaletteFile;
		}
	}
	DebugString("AUTOTEST   savefields units%s\n", units.c_str());
	DebugString("AUTOTEST   savefields player lowpower %d\n", (int)PlayerPtr->IsLowPowerAnnounced);

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House == PlayerPtr && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			int const mirage = techno->RTTI == RTTI_UNIT ? static_cast<UnitClass const *>(techno)->MirageCreationFrame : -1;
			DebugString("AUTOTEST   savefields object %s mirage %d recoil turret %d/%d/%.2f barrel %d/%d/%.2f\n", techno->TClass->Name(), mirage,
				(int)techno->TurretRecoil.CurrentPhase, techno->TurretRecoil.FramesLeft, techno->TurretRecoil.TravelSoFar,
				(int)techno->BarrelRecoil.CurrentPhase, techno->BarrelRecoil.FramesLeft, techno->BarrelRecoil.TravelSoFar);
		}
	}
}


// primary <TypeID>: queues the sidebar's primary command for the player's first building of that type.
static void Primary_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == PlayerPtr && !building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PRIMARY, TargetClass(building)));
			DebugString("AUTOTEST primary %s at %d,%d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y);
			break;
		}
	}
}


// factories: each structure that builds something, whoever owns it, with what it builds, whether it is naval,
// whether it is its house's primary factory and whether it is in limbo.
static void Factories_Step(StepType const &)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Class->ToBuild == RTTI_NONE) continue;
		RTTIType const builds = building->Class->ToBuild;
		DebugString("AUTOTEST   factory %s of %s cell %d,%d builds %s naval %d primary %d limbo %d\n", building->Class->Name(), building->House->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			builds == RTTI_UNITTYPE ? "vehicle" : builds == RTTI_INFANTRYTYPE ? "infantry" : builds == RTTI_AIRCRAFTTYPE ? "aircraft" : builds == RTTI_BUILDINGTYPE ? "structure" : "other",
			(int)building->Class->IsNaval, (int)building->IsLeader, (int)building->IsInLimbo);
	}
	// Each live production, with the object on its line and how many copies of that type the factory holds.
	for (int index = 0; index < Factories.Count(); index++) {
		FactoryClass * factory = Factories[index];
		TechnoClass const * object = factory->Get_Object();
		DebugString("AUTOTEST   production of %s object %s held %d\n", factory->Get_House()->Class->Name(),
			object != NULL ? object->TClass->Name() : "none", object != NULL ? factory->Total(object->TClass) : 0);
	}
}


// command <name>: runs the keyboard command with that unique name, whatever key it is bound to; an unknown name does nothing.
// The words of the step from that one on, with a space between two.
static std::string Words_From(StepType const & step, size_t first);


// command <name>: runs a command as its key would. A name may have spaces.
static void Command_Step(StepType const & step)
{
	Execute_Command(Words_From(step, 2).c_str());
}


static void Select_Step(StepType const & step)
{
	Select_Type(step.Argument);
}


// selectadd <TypeID>: adds the player's objects of that type to the selection, as a shift-click would.
static void Selectadd_Step(StepType const & step)
{
	Select_Add_Type(step.Argument);
}


// psychic <TypeID>: for each foot object of that type, whoever owns it, writes whether the player's psychic detectors cover what it
// is ordered to attack or go to, so its order line is drawn (Tactical::Is_Psychic_Seen).
static void Psychic_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0);},
		[&](TechnoClass * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			DebugString("AUTOTEST   psychic %s of %s at %d,%d: seen %d target %d destination %d queued %d\n", techno->TClass->Name(), techno->House->Class->Name(),
				techno->Get_Cell().X, techno->Get_Cell().Y, (int)Tactical::Is_Psychic_Seen(*foot), (int)(foot->TarCom != NULL), (int)(foot->NavCom != NULL), foot->NavQueue.Count());
		});
}


// psychiclines: writes how many order lines the last draw showed through the player's psychic detectors.
static void Psychiclines_Step(StepType const &)
{
	DebugString("AUTOTEST   psychiclines %d\n", Tactical::Psychic_Lines_Drawn());
}


// selectany <TypeID> [x y]: adds every object of that type to the selection whoever owns it, or only the one on the cell, as a
// click on a visible enemy does, and writes whether each one took the selection.
static void Selectany_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0 && (step.X == 0 || techno->Get_Cell() == Cell(step.X, step.Y)));},
		[&](TechnoClass * techno) {
			bool const selected = techno->Select();
			DebugString("AUTOTEST   selectany %s of %s at %d,%d: selected %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)selected);
		});
}


// selectowners [x y radius]: for every living vehicle and infantryman on the map, counts how the local player's selection treats it,
// grouped by owner seat (the house's index and spawn waypoint), whether the owner is human or player controlled, whether the
// object has entered the playfield, and whether Select() took it. Given a cell and a radius, only the objects within that many cells
// of it are counted. The selection is cleared afterwards.
static void Selectowners_Step(StepType const & step)
{
	DebugString("AUTOTEST   selectowners frame %d inputlocked %d ignoreinput %d\n", Frame, Scen != NULL ? (int)Scen->IsInputLocked : -1, (int)IgnoreInput);
	std::map<std::string, int> counts;
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && techno->Strength > 0 && (techno->RTTI == RTTI_UNIT || techno->RTTI == RTTI_INFANTRY) && (step.Argument.empty() || (abs(techno->Get_Cell().X - step.Argument_Int()) <= step.Y && abs(techno->Get_Cell().Y - step.X) <= step.Y)));},
		[&](TechnoClass * techno) {
			bool const selected = techno->Select();
			if (selected) {
				techno->Unselect();
			}
			char line[160];
			std::snprintf(line, sizeof(line), "owner %d start %d human %d control %d local %d locked %d discovered %d selected %d", (int)techno->House->HeapID, techno->House->SpawnWaypoint,
				(int)techno->House->IsHuman, (int)techno->House->Is_Player_Control(), (int)(techno->House == PlayerPtr), (int)techno->IsLocked, (int)techno->DiscoveredBy[PlayerPtr], (int)selected);
			counts[line]++;
		});
	for (auto const & entry : counts) {
		DebugString("AUTOTEST   selectowners %s count %d\n", entry.first.c_str(), entry.second);
	}
}


static void Produce_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {

		// A cameo is offered only for a type the house may build, and so is a produce step.
		if (PlayerPtr->Can_Build(type, false, true) == 0) {
			DebugString("AUTOTEST   produce %s: no cameo, the house may not build it\n", type->Name());
		} else {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PRODUCE, type->Fetch_RTTI(), type->Fetch_Heap_ID()));
		}
	}
}


// produceai <TypeID> x y: starts building that type in the structure on that cell, the way BuildingClass::Factory_AI
// starts a computer house's production, so the structure's own factory holds the object. A structure that is
// already producing is left alone. The queue runs only the player's events, so this changes this copy only.
static void Produceai_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (type != NULL && building != NULL && building->House != NULL && building->Factory == NULL) {
		if (building->Start_Production_Of(*type)) {
			DebugString("AUTOTEST produceai %s for %s at %d,%d started\n", type->Name(), building->House->Class->Name(), step.X, step.Y);
		} else {
			DebugString("AUTOTEST produceai %s for %s at %d,%d refused\n", type->Name(), building->House->Class->Name(), step.X, step.Y);
		}
	} else {
		DebugString("AUTOTEST produceai %s at %d,%d: no structure, type or free factory\n", step.Argument.c_str(), step.X, step.Y);
	}
}


// strike <TypeID> x y: the player's objects of that type attack what stands on that cell.
static void Strike_Step(StepType const & step)
{
	TechnoClass * target = Map[Cell(step.X, step.Y)].Cell_Techno();
	DebugString("AUTOTEST strike %s -> %s\n", step.Argument.c_str(), target != NULL ? target->TClass->Name() : "(none)");
	PlanningRecordScope const recording(Map.IsPlanningMode);
	for (int index = 0; target != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (Is_Player_Or_Control_Object(techno) && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			Give_Attack_Order(techno, target, Network_Game());
		}
	}
}


// Gives the player's soldiers and vehicles of the step's type the order, logging it under the step's name. While planning
// is on, the order is recorded as a planned leg.
static void Plan_Order_Step(StepType const & step, char const * label, MissionType mission, AbstractClass * target, AbstractClass * destination)
{
	PlanningRecordScope const recording(Map.IsPlanningMode);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument) && techno->Is_Foot());},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST   %s %s from %d,%d to %d,%d\n", label, techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, step.X, step.Y);
			techno->Player_Assign_Mission(mission, target, destination);
		});
}


// attackmoveobject <TypeID> x y: the player's soldiers and vehicles of that type attack-move onto the object that stands on that
// cell, so the order keeps the object itself as its destination (a click on the ground gives a cell).
static void Attackmoveobject_Step(StepType const & step)
{
	TechnoClass * destination = Map[Cell(step.X, step.Y)].Cell_Techno();
	if (destination == NULL) {
		DebugString("AUTOTEST attackmoveobject %s: nothing on %d,%d\n", step.Argument.c_str(), step.X, step.Y);
		return;
	}
	Plan_Order_Step(step, "attackmoveobject", MISSION_ATTACK_MOVE, NULL, destination);
}


// attackmovecell <TypeID> x y: the player's soldiers and vehicles of that type attack-move to the cell, as a click on the ground
// with the attack-move command armed gives them.
static void Attackmovecell_Step(StepType const & step)
{
	Plan_Order_Step(step, "attackmovecell", MISSION_ATTACK_MOVE, NULL, &Map[Cell(step.X, step.Y)]);
}


// planmove <TypeID> x y: the player's objects of that type are given a move to the cell, as a click on the ground
// gives them. While planning is on, the move is recorded as a planned leg, so the next leg of the plan follows it.
static void Planmove_Step(StepType const & step)
{
	Plan_Order_Step(step, "planmove", MISSION_MOVE, NULL, &Map[Cell(step.X, step.Y)]);
}


// Fixes an Ivan bomb, planted by the first soldier of the player or of another house, to each object of the type that passes the owner test.
// The argument is a type ID, optionally followed by a colon and the weapon whose bomb keys apply.
static void Plant_Bomb_On_Named(StepType const & step, bool any_owner, bool is_planted_by_player = true)
{
	std::size_t const colon = step.Argument.find(':');
	std::string const type_name = step.Argument.substr(0, colon);
	WeaponTypeClass const * weapon = colon != std::string::npos ? WeaponTypeClass::Find_Or_Make(step.Argument.substr(colon + 1).c_str()) : NULL;
	TechnoClass * planter = NULL;
	for (int index = 0; planter == NULL && index < Infantry.Count(); index++) {
		if ((Infantry[index]->House == PlayerPtr) == is_planted_by_player && !Infantry[index]->IsInLimbo) {
			planter = Infantry[index];
		}
	}
	if (planter == NULL) return;
	For_Technos(
		[&](TechnoClass * techno) {return(any_owner ? Is_Techno_On_Map_Named(techno, type_name) : Is_Player_Techno_Named(techno, type_name));},
		[&](TechnoClass * techno) {
			techno->Plant_Bomb(planter, weapon);
			DebugString("AUTOTEST   plantbomb %s at %d,%d detonates at frame %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, techno->BombDetonateFrame);
		});
}


// plantbomb <TypeID>[:<Weapon>]: fixes an Ivan bomb to each of the player's objects of that type, planted by the player's first soldier.
static void Plantbomb_Step(StepType const & step)
{
	Plant_Bomb_On_Named(step, false);
}


// plantbombany <TypeID>: the same, for the objects of that type on the map whoever owns them.
static void Plantbombany_Step(StepType const & step)
{
	Plant_Bomb_On_Named(step, true);
}


// enemybomb <TypeID>[:<Weapon>]: the same, planted by the first soldier that is not the player's.
static void Enemybomb_Step(StepType const & step)
{
	Plant_Bomb_On_Named(step, true, false);
}


// bombseen <TypeID>: for each object of that type with an Ivan bomb, whether the player sees the bomb.
static void Bombseen_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument) && techno->BombDetonateFrame != -1);},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST   bomb on %s seen %d\n", techno->TClass->Name(), (int)techno->Is_Bomb_Visible());
		});
}


// planguard <TypeID> x y: the player's objects of that type are given a guard area order on the cell, as the guard area
// action gives them. While planning is on, the order is recorded as a planned leg.
static void Planguard_Step(StepType const & step)
{
	Plan_Order_Step(step, "planguard", MISSION_GUARD_AREA, &Map[Cell(step.X, step.Y)], NULL);
}


// forceattack <TypeID> x y: the player's objects of that type force-attack the object on that cell, or the ground
// there when no object stands on it. Autotests report Ctrl as not held, so the order is given as the Ctrl+click
// outcome: FootClass::Active_Click_With(ACTION_ATTACK) with the object or cell as the target.
static void Forceattack_Step(StepType const & step)
{
	bool control = false;
	int radius = -1;
	for (size_t word = 5; word < step.Words.size(); word++) {
		if (stricmp(step.Words[word].c_str(), "control") == 0) {
			control = true;
		} else {
			radius = std::atoi(step.Words[word].c_str());
		}
	}
	Cell const cell(step.X, step.Y);
	TechnoClass * over = Techno_Over_Cell(cell);
	AbstractClass * target = over != NULL ? static_cast<AbstractClass *>(over) : static_cast<AbstractClass *>(&Map[cell]);
	PlanningRecordScope const recording(Map.IsPlanningMode);
	For_Technos(
		[&](TechnoClass * techno) {
			bool const named = control ? Is_Player_Or_Control_Foot_Named(techno, step.Argument) : Is_Player_Techno_Named(techno, step.Argument);
			return(named && (radius < 0 || ::Distance(techno->Center_Coord(), target->Center_Coord()) <= radius * CELL_LEPTON_W));
		},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST   forceattack %s at %d,%d on %s (fire %d)\n", techno->TClass->Name(), step.X, step.Y, over != NULL ? over->TClass->Name() : "ground", (int)techno->Can_Player_Fire());
			if (techno->Can_Player_Fire()) {
				techno->Player_Assign_Mission(MISSION_ATTACK, target);
			}
		});
}


// embark <TransportTypeID> <PassengerTypeID> [here]: puts a new passenger of that type, owned by the transport's house, straight into
// each of the player's transports of the first type, whatever the passenger's size or terrain.
static void Embark_Step(StepType const & step)
{
	TechnoTypeClass const * passenger_type = TechnoTypeClass::From_Name(Word(step.Words, 3).c_str());
	if (passenger_type == NULL) {
		DebugString("AUTOTEST embark: no such type %s\n", Word(step.Words, 3).c_str());
		return;
	}
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			FootClass * passenger = NULL;
			if (Word(step.Words, 4) == "here") {
				for (int index = 0; index < Technos.Count() && passenger == NULL; index++) {
					if (Technos[index] != techno && Technos[index]->Is_Foot() && Is_Player_Techno_Named(Technos[index], passenger_type->Name())) {
						passenger = static_cast<FootClass *>(Technos[index]);
					}
				}
				if (passenger != NULL) {
					passenger->Limbo();
				}
			} else {
				passenger = (FootClass *)passenger_type->Create_One_Of(techno->House);
			}
			if (passenger != NULL) {
				techno->Cargo.Attach(passenger);
				passenger->Hidden();
				DebugString("AUTOTEST embark %s in %s (%d aboard)\n", passenger_type->Name(), techno->TClass->Name(), techno->Cargo.How_Many());
			}
		});
}


// lineoffire <TypeID> x y: for each object of that type, whether its weapon for the target on that cell, or the cell
// itself, is in range and has a clear line of fire.
static void Lineoffire_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	TechnoClass * over = Techno_Over_Cell(cell);
	AbstractClass * target = over != NULL ? static_cast<AbstractClass *>(over) : static_cast<AbstractClass *>(&Map[cell]);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			int const which = techno->What_Weapon_Should_I_Use(target);
			DebugString("AUTOTEST   lineoffire %s at %d,%d weapon %d inrange %d clear %d\n", techno->TClass->Name(), step.X, step.Y, which, (int)techno->In_Range(target, which), (int)techno->Is_Close_Enough(target, which));
		});
}


// missiontimer: writes whether the mission timer runs, the frames it has left and its label key (empty for the default label).
static void Mission_Timer_Step(StepType const &)
{
	DebugString("AUTOTEST   missiontimer %s left %d label '%s'\n", Scen->MissionTimer.Is_Active() ? "running" : "stopped", Scen->MissionTimer.Value(), Scen->MissionTimerText);
}


// counts <House>: the owned counts, then the active unit and soldier counts the Destroyed all events read
// (an underscore stands for a space in the name).
static void Counts_Step(StepType const & step)
{
	HouseClass * owner = Named_House(step.Argument);
	if (owner != NULL) {
		DebugString("AUTOTEST   counts %s units %d buildings %d infantry %d aircraft %d active units %d infantry %d\n", step.Argument.c_str(), owner->CurUnits, owner->CurBuildings, owner->CurInfantry, owner->CurAircraft, owner->AUQuantity.Total(), owner->AIQuantity.Total());
	} else {
		DebugString("AUTOTEST   counts %s: no such house\n", step.Argument.c_str());
	}
}


// kills <House>: writes what the house has destroyed of others and lost of its own.
static void Kills_Step(StepType const & step)
{
	HouseClass const * owner = Named_House(step.Argument);
	if (owner == NULL) {
		DebugString("AUTOTEST   kills %s: no such house\n", step.Argument.c_str());
		return;
	}
	int units = 0;
	int buildings = 0;
	for (int victim = 0; victim < ARRAY_SIZE(owner->UnitsKilled); victim++) {
		units += owner->UnitsKilled[victim];
		buildings += owner->BuildingsKilled[victim];
	}
	DebugString("AUTOTEST   kills %s units %d buildings %d, lost units %d buildings %d\n", step.Argument.c_str(), units, buildings, owner->UnitsLost, owner->BuildingsLost);
}


// allies <House>: writes each house the named house counts as an ally (Is_Ally), one line per house.
static void Allies_Step(StepType const & step)
{
	HouseClass * owner = Named_House(step.Argument);
	if (owner == NULL) {
		DebugString("AUTOTEST   allies %s: no such house\n", step.Argument.c_str());
		return;
	}
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != owner && owner->Is_Ally(Houses[index])) {
			DebugString("AUTOTEST   allies %s: %s\n", owner->Class->Name(), Houses[index]->Class->Name());
		}
	}
}


// allhunt <House>: runs the house's all to hunt order, as the All to Hunt trigger action does (underscore stands for a space in the name).
static void Allhunt_Step(StepType const & step)
{
	HouseClass * house = Named_House(step.Argument);
	DebugString("AUTOTEST allhunt %s\n", house != NULL ? house->Class->Name() : "(no such house)");
	if (house != NULL) {
		house->All_To_Hunt();
	}
}


// soldierwatch <TypeID|-> : from now on every game frame writes one SOLDIER line for each infantry object of that type, whoever
// owns it: its object number, house, whether it is inside a structure, cell and coordinate, mission, whether it has a
// destination and is moving, and strength. `-` stops it.
static void Soldierwatch_Step(StepType const & step)
{
	SoldierWatchType = step.Argument == "-" ? std::string() : step.Argument;
	DebugString("AUTOTEST soldierwatch %s\n", SoldierWatchType.empty() ? "off" : SoldierWatchType.c_str());
}


static void Log_Soldiers(void)
{
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * soldier = Infantry[index];
		if (!soldier->IsActive || stricmp(soldier->Class->Name(), SoldierWatchType.c_str()) != 0) {
			continue;
		}
		Coord const where = soldier->Get_Coord();
		DebugString("AUTOTEST SOLDIER frame %d obj %d %s house %s limbo %d cell %d,%d coord %d,%d,%d mission %s queue %s nav %d moving %d strength %d\n", Frame, index,
			soldier->Class->Name(), soldier->House->Class->Name(), (int)soldier->IsInLimbo, (int)soldier->Get_Cell().X, (int)soldier->Get_Cell().Y, where.X, where.Y, where.Z,
			MissionClass::Mission_Name(soldier->Get_Mission()), MissionClass::Mission_Name(soldier->MissionQueue), (int)(soldier->NavCom != NULL), (int)soldier->Locomotion->Is_Moving(), soldier->Strength);
	}
}


// loadwatch <last frame> <TransportTypeID>: until that frame, each game frame writes one LOADWATCH line for each transport of that type (its mission, whether it is in
// radio contact, passengers aboard and destination), one for every soldier on an Enter mission, and a line whenever a scenario local variable changes. It shows
// when each boarding starts and ends, to compare with gamemd's own timeline (scratch-agent/queue-1216/a107/sample_sthor.py).
static int LoadWatchLast = -1;
static std::string LoadWatchType;


static void Loadwatch_Step(StepType const & step)
{
	LoadWatchLast = step.Argument_Int();
	LoadWatchType = Word(step.Words, 3);
	DebugString("AUTOTEST loadwatch until frame %d for %s\n", LoadWatchLast, LoadWatchType.c_str());
}


static void Log_Load_Watch(void)
{
	static int locals[SCEN_LOCAL_COUNT];
	for (int index = 0; index < SCEN_LOCAL_COUNT; index++) {
		if (Scen->LocalFlags[index].Value != locals[index]) {
			locals[index] = Scen->LocalFlags[index].Value;
			DebugString("AUTOTEST LOADWATCH frame %d local %d now %d\n", Frame, index, locals[index]);
		}
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * transport = Units[index];
		if (!transport->IsActive || stricmp(transport->Class->Name(), LoadWatchType.c_str()) != 0) {
			continue;
		}
		DebugString("AUTOTEST LOADWATCH frame %d transport %d cell %d,%d mission %s contact %d cargo %d nav %d house %s moving %d rotating %d tethered %d height %d\n", Frame, index, transport->Get_Cell().X, transport->Get_Cell().Y,
			MissionClass::Mission_Name(transport->Get_Mission()), (int)transport->In_Radio_Contact(), transport->Cargo.How_Many(), (int)(transport->NavCom != NULL),
			transport->House->Class->Name(), (int)transport->Locomotion->Is_Moving(), (int)transport->IsRotating, (int)transport->IsTethered, (int)transport->Get_Height());
		if (transport->Team != NULL && ((Frame % 10) == 0 || (Frame >= 110 && Frame <= 180))) {
			std::string members;
			for (FootClass const * member = transport->Team->Member; member != NULL; member = member->Member) {
				char text[64];
				std::snprintf(text, sizeof(text), " %s/%d/init%d/%s", member->TClass->Name(), (int)member->Get_Cell().X, (int)member->IsInitiated, MissionClass::Mission_Name(member->Get_Mission()));
				members += text;
			}
			DebugString("AUTOTEST LOADWATCH frame %d team of transport %d:%s\n", Frame, index, members.c_str());
		}
	}
	static int hidden_soldiers = -1, hidden_vehicles = -1;
	int soldiers = 0, vehicles = 0;
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * soldier = Infantry[index];
		if (!soldier->IsActive) {
			continue;
		}
		soldiers += soldier->IsInLimbo;
		if (soldier->Get_Mission() != MISSION_ENTER || soldier->IsInLimbo) {
			continue;
		}
		DebugString("AUTOTEST LOADWATCH frame %d soldier %d %s house %s cell %d,%d nav %d moving %d contact %d\n", Frame, index, soldier->Class->Name(), soldier->House->Class->Name(),
			soldier->Get_Cell().X, soldier->Get_Cell().Y, (int)(soldier->NavCom != NULL), (int)soldier->Locomotion->Is_Moving(), (int)soldier->In_Radio_Contact());
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * vehicle = Units[index];
		if (!vehicle->IsActive || stricmp(vehicle->Class->Name(), LoadWatchType.c_str()) == 0) {
			continue;
		}
		vehicles += vehicle->IsInLimbo;
	}
	if (soldiers != hidden_soldiers || vehicles != hidden_vehicles) {
		hidden_soldiers = soldiers;
		hidden_vehicles = vehicles;
		DebugString("AUTOTEST LOADWATCH frame %d hidden soldiers %d vehicles %d\n", Frame, soldiers, vehicles);
	}
}


// listhouse <House>: writes every object the house has in the object list, limbo'd or not, with what holds it,
// then the land, naval and infantry counts the land-units event reads and the ones the objects add up to.
static void Listhouse_Step(StepType const & step)
{
	HouseClass * owner = Named_House(step.Argument);
	if (owner == NULL) {
		DebugString("AUTOTEST   listhouse %s: no such house\n", step.Argument.c_str());
	} else {
		int land = 0, naval = 0, infantry = 0, live = 0, limbo = 0;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->House != owner) continue;
			if (techno->IsInLimbo) limbo++; else live++;
			if (techno->What_Am_I() == RTTI_UNIT && techno->IsActive) {
				UnitClass const * unit = static_cast<UnitClass const *>(techno);
				if (unit->Class->IsNaval && unit->Class->MaxPassengers == 0) naval++; else land++;
			}
			if (techno->What_Am_I() == RTTI_INFANTRY && techno->IsActive) infantry++;
			FootClass * foot = dynamic_cast<FootClass *>(techno);
			BuildingClass * building = dynamic_cast<BuildingClass *>(techno);
			char cell[32] = "-";
			if (!techno->IsInLimbo) {
				Cell where = techno->Get_Cell();
				std::snprintf(cell, sizeof(cell), "%d,%d", (int)where.X, (int)where.Y);
			}
			int const visible = (!techno->IsInLimbo && Map[techno->Get_Cell()].IsVisible[PlayerPtr]) ? 1 : 0;
			DebugString("AUTOTEST   listhouse %s obj %d %s rtti %d limbo %d active %d strength %d cell %s insignificant %d dontscore %d counted %d transporter %s intransport %d cargo %d team %s occupants %d visible %d\n",
				owner->Class->Name(), index, techno->TClass->Name(), (int)techno->What_Am_I(), (int)techno->IsInLimbo, (int)techno->IsActive, techno->Strength, cell,
				(int)techno->TClass->IsInsignificant, (int)techno->TClass->IsDontScore, (int)techno->CountedAsOwnedInfantry,
				techno->Transporter != NULL ? techno->Transporter->TClass->Name() : "-", (int)techno->IsInTransport, techno->Cargo.How_Many(),
				(foot != NULL && foot->Team != NULL) ? foot->Team->Class->Name() : "-", building != NULL ? building->Occupants.Count() : 0, visible);
			if (techno->DisguiseType != NULL) {
				DebugString("AUTOTEST   listhouse %s obj %d disguised as %s\n", owner->Class->Name(), index, techno->DisguiseType->Name());
			}
		}
		for (int index = 0; index < Teams.Count(); index++) {
			TeamClass * team = Teams[index];
			if (team->House == owner && !team->Is_Empty()) {
				DebugString("AUTOTEST   listhouse %s team %s with members\n", owner->Class->Name(), team->Class->Name());
			}
		}
		DebugString("AUTOTEST   listhouse %s summary: active land units %d naval units %d infantry %d; objects live %d limbo %d; owned counts units %d infantry %d\n",
			owner->Class->Name(), land, naval, infantry, live, limbo, owner->CurUnits, owner->CurInfantry);
	}
}


// mapobjects: writes every object on the map in short form, several to a line, each as its type, rtti, cell and strength, with an
// i after an insignificant one. A line names the house of its objects, and a last line says how many there were.
static void Mapobjects_Step(StepType const &)
{
	constexpr std::size_t line_length = 700;
	std::map<HouseClass const *, std::string> lines;
	int count = 0;
	auto const write = [](HouseClass const * house, std::string & line) {
		DebugString("AUTOTEST   mapobjects %s:%s\n", house->Class->Name(), line.c_str());
		line.clear();
	};
	For_Technos(
		[](TechnoClass * techno) {return(!techno->IsInLimbo && techno->Strength > 0);},
		[&](TechnoClass * techno) {
			std::string & line = lines[techno->House];
			line += std::string(" ") + techno->TClass->Name() + "/" + std::to_string((int)techno->What_Am_I()) + "/" + std::to_string((int)techno->Get_Cell().X) + ","
				+ std::to_string((int)techno->Get_Cell().Y) + "/" + std::to_string(techno->Strength) + (techno->TClass->IsInsignificant ? "i" : "");
			count++;
			if (line.size() >= line_length) {
				write(techno->House, line);
			}
		});
	for (auto & [house, line] : lines) {
		if (!line.empty()) {
			write(house, line);
		}
	}
	DebugString("AUTOTEST   mapobjects done: %d objects\n", count);
}


// threatscan <TypeID> <ThreatType flags>: the target the first object of the type owned by a house that is no ally of the player picks anywhere on the map for those flags.
static void Threatscan_Step(StepType const & step)
{
	unsigned const flags = (unsigned)step.X;
	std::string const type_name = step.Argument;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (!techno->House->Is_Ally(PlayerPtr) && !techno->IsInLimbo && stricmp(techno->TClass->Name(), type_name.c_str()) == 0) {
			AbstractClass * target = techno->Greatest_Threat(ThreatType(flags), techno->Center_Coord(), false);
			ObjectClass const * object = dynamic_cast<ObjectClass const *>(target);
			DebugString("AUTOTEST   threatscan %s of %s picks %s at %d,%d\n", type_name.c_str(), techno->House->Class->Name(), object != NULL ? object->Class_Of()->Name() : "-",
				object != NULL ? object->Get_Cell().X : -1, object != NULL ? object->Get_Cell().Y : -1);
			break;
		}
	}
}


// bunkers: each Bunker=yes structure and the vehicle inside it.
static void Bunkers_Step(StepType const &)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * bunker = Buildings[index];
		if (bunker->Class->IsBunker && !bunker->IsInLimbo) {
			TechnoClass const * inside = bunker->BunkerLinkedItem;
			DebugString("AUTOTEST   bunker %s cell %d,%d holds %s\n", bunker->Class->Name(), bunker->Get_Cell().X, bunker->Get_Cell().Y, inside != NULL ? inside->TClass->Name() : "nothing");
			if (inside != NULL) {
				DebugString("AUTOTEST   bunker %s sort %d, %s sort %d zadjust %d\n", bunker->Class->Name(), bunker->Sort_Y(), inside->TClass->Name(), inside->Sort_Y(), inside->Get_Z_Adjust());
			}
			for (int anim = BANIM_SPECIAL_ONE; anim <= BANIM_SPECIAL_TWO; anim++) {
				AnimClass const * wall = bunker->Anims[anim];
				if (wall != NULL) {
					DebugString("AUTOTEST   bunker %s wall anim %d %s sort %d zadjust %d ysort %d\n", bunker->Class->Name(), anim, wall->Class->Name(), wall->Sort_Y(), wall->ZAdjust, wall->YSortAdjust);
				}
			}
		}
	}
}


static void Owners_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   %s Ownable %08X RequiredHouses %08X ForbiddenHouses %08X AIBasePlanningSide %d\n", type->Name(), type->Ownable, type->RequiredHouses, type->ForbiddenHouses, type->AIBasePlanningSide);
	}
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		DebugString("AUTOTEST   house %s ActLike %d mask %08X own %d ownmask %08X conyards %d\n", house->Class->Name(), (int)house->ActLike, house->Acted_Mask(), (int)house->OwnCountry, house->Own_Mask(), house->ConYards.Count());
	}
}


static void View_Step(StepType const & step)
{
	FollowType.clear();
	// A trigger scroll still under way, such as a mission's opening camera pan, would carry the view back next frame.
	TacticalMap->MoveFrom = Point2D(0, 0);
	TacticalMap->MoveTo = Point2D(0, 0);
	TacticalMap->MoveSpeed = 0;
	TacticalMap->MoveFactor = 0;
	Coord coord = Map[step.Argument_Cell()].Center_Coord();
	TacticalMap->Set_Tactical_Position(coord);
	Point2D wanted = TacticalMap->Coord_To_Pixel_Absolute(coord);
	Point2D actual = TacticalMap->Get_Tactical_Position();
	DebugString("AUTOTEST   view wanted %d,%d actual %d,%d local %d,%d %dx%d play %dx%d\n", wanted.X, wanted.Y, actual.X, actual.Y,
		Map.LocalRect.X, Map.LocalRect.Y, Map.LocalRect.Width, Map.LocalRect.Height, Map.PlayRect.Width, Map.PlayRect.Height);
}


// panview <dx> <dy>: moves the view by that many map pixels, as scrolling does.
static void Panview_Step(StepType const & step)
{
	FollowType.clear();
	Point2D const from = TacticalMap->Get_Tactical_Position();
	TacticalMap->Set_Tactical_Position(from + Point2D(step.Argument_Int(), step.X));
	Point2D const actual = TacticalMap->Get_Tactical_Position();
	DebugString("AUTOTEST   panview from %d,%d to %d,%d\n", from.X, from.Y, actual.X, actual.Y);
}


static void Click_Step(StepType const & step)
{
	int x = step.Argument_Int();
	WindowEvent event;
	event.X = x;
	event.Y = step.X;
	Send_Click(event, ScriptReceiver::KEYBOARD);
}


// windowmove x y: moves the pointer to that window pixel, for the hover and placement code that reads it.
static void Windowmove_Step(StepType const & step)
{
	Move_Pointer(step.Argument_Int(), step.X);
}


// windowresize w h: gives the game window a client area of that size, as dragging its frame does.
static void Windowresize_Step(StepType const & step)
{
	Main_Window_Resize(step.Argument_Int(), step.X);
}


// windowwheel x y notches: moves the pointer to that window pixel and turns the wheel there, up for a positive count, as
// the mouse gives it.
static void Windowwheel_Step(StepType const & step)
{
	WindowEvent event = Move_Pointer(step.Argument_Int(), step.X);
	event.Type = WINDOW_EVENT_MOUSE_WHEEL;
	event.Wheel = step.Y < 0 ? -1.0f : 1.0f;
	for (int notch = 0; notch < std::abs(step.Y); notch++) {
		Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
	}
}


// windowclick x y: a left click at that window pixel, taken from the window the way the mouse gives it,
// so it is converted to the frame as a player's click is. windowdouble x y is the same click as the second
// of a quick pair, whose press SDL reports with Clicks 2.
static void Window_Click(StepType const & step, int clicks, WindowMouseButton button = WINDOW_BUTTON_LEFT)
{
	WindowEvent event = Move_Pointer(step.Argument_Int(), step.X);
	event.Button = button;
	event.Clicks = clicks;
	Send_Click(event, ScriptReceiver::GAME_WINDOW);
}


// beams: logs the strength of the emissive mask of each live electric bolt and laser beam, or nothing while there are none.
static void Beams_Step(StepType const &)
{
	for (int index = 0; index < EBoltClass::Bolts.Count(); index++) {
		DebugString("AUTOTEST   beam bolt emissive %d\n", (int)EBoltClass::Bolts[index]->Emissive_Strength());
	}
	for (int index = 0; index < LaserDrawClass::LaserDraws.Count(); index++) {
		DebugString("AUTOTEST   beam laser emissive %d\n", (int)LaserDrawClass::LaserDraws[index]->EmissiveStrength);
	}
}


// lasers: logs how each live laser beam is drawn: house colored or not, its line count, support and inner color.
static void Lasers_Step(StepType const &)
{
	for (int index = 0; index < LaserDrawClass::LaserDraws.Count(); index++) {
		LaserDrawClass const * laser = LaserDrawClass::LaserDraws[index];
		DebugString("AUTOTEST   laser housecolor %d thickness %d supported %d inner %d,%d,%d\n", (int)laser->IsHouseColor, laser->Thickness,
			(int)laser->IsSupported, laser->InnerColor.Get_Red(), laser->InnerColor.Get_Green(), laser->InnerColor.Get_Blue());
	}
}


// animemissive <TypeID>: logs the emissive mask strength of each live animation of that type, whether an AttachEffect shows it, and whether its type has an Emissive= key.
static void Animemissive_Step(StepType const & step)
{
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass const * anim = Anims[index];
		if (anim == NULL || anim->Class == NULL || stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		DebugString("AUTOTEST   animemissive %s status %d keyed %d strength %d\n", anim->Class->Name(), (int)anim->IsStatusEffect, (int)anim->Class->IsEmissiveKeyed, (int)anim->Emissive_Strength());
	}
}


// animkeys <TypeID>: logs what the Phobos keys of that animation type come to for each live animation of it.
static void Animkeys_Step(StepType const & step)
{
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass const * anim = Anims[index];
		if (anim == NULL || anim->Class == NULL || stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		Cell const at = anim->Center_Coord().As_Cell();
		std::string palette;
		DebugString("AUTOTEST   animkeys %s at %d,%d stage %d shown %d translucency %d invoker %s layer %d offset %d,%d height %d hidden %d scheme %d\n", anim->Class->Name(), at.X, at.Y, (int)anim->Fetch_Stage(), (int)anim->Is_Shown_To_View(),
			AnimClass::Translucency_Percent(*anim->Class, anim->Fetch_Stage(), anim->Is_On_Cloaked()), anim->Invoker != NULL ? anim->Invoker->TClass->Name() : "-",
			(int)anim->In_Which_Layer(), anim->Offset_By_Keys().X, anim->Offset_By_Keys().Y, anim->Center_Coord().Z - Map.Get_Height_GL(anim->Center_Coord()), (int)anim->Is_Hidden_By_Type(), Scheme_Drawer_Source(anim->Draw_Converter(), palette));
	}
}


// animon <AnimTypeID> x y|<TypeID>: puts an animation on the object on that cell, or on the first object of that type.
static void Animon_Step(StepType const & step)
{
	AnimTypeClass const * const type = AnimTypeClass::Find_Or_Make(step.Argument.c_str());
	TechnoClass * techno = NULL;
	if (step.Words.size() > 3 && std::isalpha((unsigned char)step.Words[3][0])) {
		for (int index = 0; techno == NULL && index < Technos.Count(); index++) {
			if (stricmp(Technos[index]->TClass->Name(), step.Words[3].c_str()) == 0) {
				techno = Technos[index];
			}
		}
	} else {
		techno = Map[Cell(step.X, step.Y)].Cell_Techno();
	}
	if (type == NULL || techno == NULL) {
		DebugString("AUTOTEST   animon %s %d,%d: nothing there\n", step.Argument.c_str(), step.X, step.Y);
		return;
	}
	AnimClass * const anim = new AnimClass(type, techno->Center_Coord());
	anim->OwnerHouse = (HousesType)techno->House->HeapID;
	anim->Set_Invoker(techno);
	anim->Attach_To(techno);
}


// animpalette <TypeID>: logs each live animation of that type with its CustomPalette key, whether the palette file was found (loose or in an archive), whether an AttachEffect or a cell holds it and whether it draws through the palette's converter.
static void Animpalette_Step(StepType const & step)
{
	for (int index = 0; index < Anims.Count(); index++) {
		AnimClass * anim = Anims[index];
		if (anim == NULL || anim->Class == NULL || stricmp(anim->Class->Name(), step.Argument.c_str()) != 0) continue;
		ConvertClass const * custom = Custom_Palette_Drawer(anim->Class->CustomPalette);
		DebugString("AUTOTEST   animpalette %s palette [%s] found %d status %d cell %d object %d custom %d\n", anim->Class->Name(), anim->Class->CustomPalette.c_str(), custom != NULL ? 1 : 0, (int)anim->IsStatusEffect, (int)anim->IsAttachedToCell, anim->xObject != NULL ? 1 : 0, custom != NULL && anim->Draw_Converter() == custom ? 1 : 0);
	}
}


// buildingpalette <TypeID> x y: logs the building of that type on that cell with its art Palette key, the palette file that key names in this theater,
// and whether the building draws through that palette's converter, through the terrain palette, or through its house colour scheme.
static void Buildingpalette_Step(StepType const & step)
{
	BuildingClass const * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL || stricmp(building->Class->Name(), step.Argument.c_str()) != 0) {
		DebugString("AUTOTEST   buildingpalette %s %d,%d no building\n", step.Argument.c_str(), step.X, step.Y);
		return;
	}
	BuildingTypeClass const * type = building->Class;
	ConvertClass const * custom = building->Palette_Converter();
	DebugString("AUTOTEST   buildingpalette %s %d,%d palette [%s] file [%s] draws %s\n", type->Name(), step.X, step.Y, type->PaletteName.c_str(),
		type->PaletteName.empty() ? "" : Palette_File_Name(type->PaletteName).c_str(),
		type->IsTerrainPalette ? "terrain" : (custom != NULL ? "palette" : "house"));
}


// objectpalette <TypeID>: logs each infantryman, vehicle and aircraft of that type with its art Palette key, whether it draws through that palette
// in its own house's colour, the light levels of that colour's scheme, and whether another colour gets a drawer of its own.
static void Objectpalette_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		TechnoTypeClass const * type = techno->Techno_Type_Class();
		if (techno->RTTI == RTTI_BUILDING || type == NULL || stricmp(type->Name(), step.Argument.c_str()) != 0) continue;
		ColorScheme & scheme = *ColorSchemes[House_Display_Scheme(techno->House)];
		ConvertClass const * own = Palette_Scheme_Drawer(type->PaletteName, scheme);
		HSVClass const colour = scheme.HSV;
		scheme.HSV = HSVClass((unsigned char)(colour.Get_Hue() + 85), 255, 255);
		ConvertClass const * other = Palette_Scheme_Drawer(type->PaletteName, scheme);
		scheme.HSV = colour;
		DebugString("AUTOTEST   objectpalette %s house %s palette [%s] draws %s light levels %d another colour %s\n", type->Name(), techno->House->Class->Name(), type->PaletteName.c_str(),
			own != NULL && techno->Shape_Drawer() == own ? "palette" : "other", scheme.IntensityLevels, own != other ? "apart" : "shared");
	}
}


// voxelfile <NAME.VXL>: loads the voxel file the way a unit type does and logs, for each of its layers, its size and its number of voxels.
static void Voxelfile_Step(StepType const & step)
{
	CCFileClass file(step.Argument.c_str());
	VoxelLibrary library;
	if (!file.Is_Available() || !library.Read_File(file, false)) {
		DebugString("AUTOTEST   voxelfile %s not loaded\n", step.Argument.c_str());
		return;
	}
	for (unsigned int info = 0; info < library.Get_Layer_Info_Count(); info++) {
		VoxelLibrary::LayerInfoStruct const & layer = library.Get_Layer_Info(0, (int)info);
		DebugString("AUTOTEST   voxelfile %s layer %u size %dx%dx%d voxels %u\n", step.Argument.c_str(), info, layer.XSize, layer.YSize, layer.ZSize, library.Voxel_Count((int)info));
	}
}


// commandbutton <Name>: a left click at the centre of the command bar's button with that ButtonList name,
// or a line saying the bar does not show it.
static void Commandbutton_Step(StepType const & step)
{
	Point2D center;
	if (!TabClass::Command_Button_Center(step.Argument.c_str(), center)) {
		DebugString("AUTOTEST   commandbutton %s: not shown\n", step.Argument.c_str());
		return;
	}
	DebugString("AUTOTEST   commandbutton %s at %d,%d\n", step.Argument.c_str(), center.X, center.Y);
	WindowEvent event = Move_Pointer(center.X, center.Y);
	event.Button = WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	Send_Click(event, ScriptReceiver::GAME_WINDOW);
}


// One part of the modern build panel that a click can land on: a button, a tab, a scroll button of the shown strip, a
// cameo slot or the radar, with its box where the screen shows it, in frame pixels.
struct PanelPart
{
	std::string Name;
	Rect Box;
	bool Disabled = false;
};


static std::vector<PanelPart> Panel_Parts(void)
{
	auto part = [](std::string const & name, GadgetClass const & gadget) {
		return(PanelPart{name, Hud_Panel_Shown_Rect(Rect(gadget.X, gadget.Y, gadget.Width, gadget.Height)), gadget.Is_Disabled()});
	};
	std::vector<PanelPart> parts = {
		part("beacon", SidebarClass::BeaconButton), part("sell", SidebarClass::Upgrade), part("power", SidebarClass::Power),
		part("repair", SidebarClass::Repair), part("options", SidebarClass::OptionsButton),
		part("up", SidebarClass::StripClass::UpButton[Map.ActiveTab]), part("down", SidebarClass::StripClass::DownButton[Map.ActiveTab]),
		PanelPart{"radar", Hud_Panel_Shown_Rect(Map.Radar_Button_Rect())},
	};
	std::vector<ShapeButtonClass *> const modes = SidebarClass::Panel_Mode_Buttons();
	if (!Modern_Interface() || std::find(modes.begin(), modes.end(), &SidebarClass::DiplomacyButton) != modes.end()) {
		parts.push_back(part("players", SidebarClass::DiplomacyButton));
	}
	for (int index = 0; index < SidebarClass::COLUMNS; index++) {
		parts.push_back(part("tab" + std::to_string(index), SidebarClass::TabButton[index]));
	}
	for (int index = 0; index < Map.Max_Visible(); index++) {
		parts.push_back(part("cameo" + std::to_string(index), SidebarClass::StripClass::SelectButton[Map.ActiveTab][index]));
	}
	return(parts);
}


// The parts a pointer step can name: the build panel's parts, then the command bar's buttons as "command-<Name>", such as
// command-Guard.
static std::vector<PanelPart> Pointer_Parts(void)
{
	std::vector<PanelPart> parts = Panel_Parts();
	for (TabClass::CommandBarButton const & button : TabClass::Command_Bar_Buttons()) {
		parts.push_back(PanelPart{std::string("command-") + button.Name, button.Box, button.Disabled});
	}
	for (UIHudPart const & part : UIHud.Debug_Console_Parts()) {
		parts.push_back(PanelPart{"debug-" + part.Name, part.Box, false});
	}
	for (WatchSkipButton const & button : Watch_Skip_Buttons()) {
		parts.push_back(PanelPart{button.Name, button.Box, false});
	}
	if (Rect const track = Watch_Timeline_Track(); track.Is_Valid()) {
		parts.push_back(PanelPart{"timeline", track, false});
	}
	return(parts);
}


// panelparts: writes each part of the modern build panel with its box where the screen shows it, in frame pixels, and
// whether its gadget is disabled.
static void Panelparts_Step(StepType const &)
{
	for (PanelPart const & part : Panel_Parts()) {
		Rect const & box = part.Box;
		DebugString("AUTOTEST   panelpart %s %d,%d %dx%d%s\n", part.Name.c_str(), box.X, box.Y, box.Width, box.Height, part.Disabled ? " disabled" : "");
	}
}


// panelframes: writes each frame the modern build panel is drawn with, in drawing order: the part it frames on its own, or
// "panel" for a frame round parts left in the panel, its box in frame pixels, and "hidden" when it is not shown.
static void Panelframes_Step(StepType const &)
{
	HudLayoutClass layout(Hud_Current_Input(true));
	for (HudPanelFrame const & frame : layout.Panel_Frames(layout.Moved_Parts())) {
		Rect const & box = frame.Box;
		DebugString("AUTOTEST   panelframe %s %d,%d %dx%d%s\n", frame.Part == HUD_BUILD_PANEL ? "panel" : Hud_Element(frame.Part).Name,
			box.X, box.Y, box.Width, box.Height, frame.Visible ? "" : " hidden");
	}
}


// The frame pixel of a part of the build panel or command bar for a hudclick or hudmove step: the part's centre, or the given
// percentages of its box across and down, which follow the words from index at. False when no part has that name.
static bool Part_Point(StepType const & step, std::string const & name, std::size_t at, Point2D & point)
{
	int const across = Word(step.Words, at).empty() ? 50 : std::atoi(Word(step.Words, at).c_str());
	int const down = Word(step.Words, at + 1).empty() ? 50 : std::atoi(Word(step.Words, at + 1).c_str());
	for (PanelPart const & part : Pointer_Parts()) {
		if (part.Name == name) {
			point = Point2D(part.Box.X + part.Box.Width * across / 100, part.Box.Y + part.Box.Height * down / 100);
			return(true);
		}
	}
	return(false);
}


// hudclick <part> [right] [x% y%]: moves the pointer to a part of the modern build panel that panelparts names and clicks
// there through the game window, as a player's click arrives, so a document or a gadget takes it. The point is the
// part's centre, or the given percentages of its box across and down.
static void Hudclick_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	bool const right = Word(step.Words, 3) == "right";
	Point2D point;
	if (!Part_Point(step, name, right ? 4 : 3, point)) {
		DebugString("AUTOTEST   hudclick %s: no such part\n", name.c_str());
		return;
	}
	DebugString("AUTOTEST   hudclick %s %s at %d,%d\n", name.c_str(), right ? "right" : "left", point.X, point.Y);
	Game_Point_To_Window(point);
	WindowEvent event = Move_Pointer(point.X, point.Y);
	event.Button = right ? WINDOW_BUTTON_RIGHT : WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	Send_Click(event, ScriptReceiver::GAME_WINDOW);
}


// huddrag <part> <x%> <y%> <to x%> <to y%> [hold]: presses the left button on the part, as hudclick does, moves the pointer to the
// second point and lets go there, or keeps the button down with "hold" until the next hudclick or huddrag.
static void Huddrag_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	Point2D from;
	Point2D to;
	if (!Part_Point(step, name, 3, from) || !Part_Point(step, name, 5, to)) {
		DebugString("AUTOTEST   huddrag %s: no such part\n", name.c_str());
		return;
	}
	DebugString("AUTOTEST   huddrag %s from %d,%d to %d,%d\n", name.c_str(), from.X, from.Y, to.X, to.Y);
	Game_Point_To_Window(from);
	Game_Point_To_Window(to);
	WindowEvent event = Move_Pointer(from.X, from.Y);
	event.Button = WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	event.Type = WINDOW_EVENT_MOUSE_DOWN;
	Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
	Move_Pointer(to.X, to.Y);
	if (Word(step.Words, 7) != "hold") {
		event.X = to.X;
		event.Y = to.Y;
		event.Type = WINDOW_EVENT_MOUSE_UP;
		Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
	}
}


// hudmove <part> [x% y%]: moves the pointer to a part of the build panel or command bar as hudclick does, without a click,
// for a hover over the panel.
static void Hudmove_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	Point2D point;
	if (!Part_Point(step, name, 3, point)) {
		DebugString("AUTOTEST   hudmove %s: no such part\n", name.c_str());
		return;
	}
	DebugString("AUTOTEST   hudmove %s at %d,%d\n", name.c_str(), point.X, point.Y);
	Game_Point_To_Window(point);
	Move_Pointer(point.X, point.Y);
}


// debugconsole <open|close|toggle|tab N|move X Y|status>: works the debug console window as its key and its buttons do, and
// writes whether it is open, its tab, its place in frame pixels and the box it covers. The window opens only in a game with
// Debug mode on.
static void Debugconsole_Step(StepType const & step)
{
	std::string const verb = Word(step.Words, 2);
	if (verb == "open" && !Debug_Console_Open()) {
		Debug_Console_Toggle();
	} else if (verb == "close") {
		Debug_Console_Close();
	} else if (verb == "toggle") {
		Debug_Console_Toggle();
	} else if (verb == "tab") {
		Debug_Console_Set_Tab((DebugTab)std::atoi(Word(step.Words, 3).c_str()));
	} else if (verb == "move") {
		Debug_Console_Move(std::atoi(Word(step.Words, 3).c_str()), std::atoi(Word(step.Words, 4).c_str()));
	}
	int x;
	int y;
	Debug_Console_Place(x, y);
	DebugString("AUTOTEST   debugconsole %s open %d tab %d at %d,%d mode %d\n", verb.c_str(), Debug_Console_Open() ? 1 : 0, (int)Debug_Console_Tab(), x, y, Debug_Mode_Active() ? 1 : 0);
}


// debugview: writes what the debug console shows on its tab: each row as "<group> / <id> <kind> <state>", the footer and the
// question of a confirmation.
static void Debugview_Step(StepType const &)
{
	DebugView const view = Debug_Console_View();
	for (DebugViewGroup const & group : view.Groups) {
		for (DebugViewItem const & item : group.Items) {
			DebugString("AUTOTEST   debugview %s / %s %s %s value %d\n", group.Title.c_str(), item.Id.c_str(), item.Kind.c_str(), item.State.empty() ? "-" : item.State.c_str(), item.Value);
		}
	}
	if (view.List.Searchable) {
		DebugString("AUTOTEST   debugview search '%s' typing %d\n", view.List.Search.c_str(), (int)view.List.Typing);
	}
	for (DebugViewRow const & row : view.List.Rows) {
		DebugString("AUTOTEST   debugview list %s slot %d id %d %s / %s\n", view.List.PageText.c_str(), row.Slot, row.Id, row.Label.c_str(), row.Detail.c_str());
	}
	DebugString("AUTOTEST   debugview footer '%s' question '%s' multiplier %d\n", view.Active.c_str(), view.Question.c_str(), Debug_Damage_Multiplier());
}


// debugparts: writes each element of the debug console's document that has an id, with its box in frame pixels, as the names
// hudclick and hudmove take after "debug-".
static void Debugparts_Step(StepType const &)
{
	for (UIHudPart const & part : UIHud.Debug_Console_Parts()) {
		DebugString("AUTOTEST   debugpart %s %d,%d %dx%d\n", part.Name.c_str(), part.Box.X, part.Box.Y, part.Box.Width, part.Box.Height);
	}
}


// commandbuttons: writes each button the command bar shows, left to right, with its box in frame pixels and whether it is
// disabled, as a gadget or the bar's document holds it.
static void Commandbuttons_Step(StepType const &)
{
	std::vector<TabClass::CommandBarButton> const buttons = TabClass::Command_Bar_Buttons();
	for (TabClass::CommandBarButton const & button : buttons) {
		DebugString("AUTOTEST   commandbuttons %s %d,%d %dx%d %s\n", button.Name, button.Box.X, button.Box.Y, button.Box.Width, button.Box.Height, button.Disabled ? "disabled" : "enabled");
	}
	DebugString("AUTOTEST   commandbuttons %d\n", (int)buttons.size());
}


// commanddisable <Name> <0|1>: disables or enables the command bar's button with that ButtonList name.
static void Commanddisable_Step(StepType const & step)
{
	bool const found = TabClass::Disable_Command_Button(step.Argument.c_str(), step.X != 0);
	DebugString("AUTOTEST   commanddisable %s %d %s\n", step.Argument.c_str(), step.X, found ? "set" : "unknown");
}


// windowpress x y and windowrelease x y: move the pointer to that window pixel and press or release the left
// button there, so a drag can start on the map and end over the command bar or the panel.
static void Window_Press(StepType const & step, bool press)
{
	WindowEvent event = Move_Pointer(step.Argument_Int(), step.X);
	event.Type = press ? WINDOW_EVENT_MOUSE_DOWN : WINDOW_EVENT_MOUSE_UP;
	event.Button = WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
}


// The window pixel of the centre of a cell under the current view.
static Point2D Cell_Window_Pixel(Cell const & cell)
{
	Coord const centre = Map[cell].Center_Coord();
	Point2D const absolute = TacticalMap->Coord_To_Pixel_Absolute(centre);
	return(View_To_Screen_Point(absolute - Point2D(TacticalMap->TacPixelX, TacticalMap->TacPixelY)));
}


// windowcell <click|press|move|release> x y [dx dy]: windowclick, windowpress, windowmove or windowrelease at the window
// pixel of the centre of that cell under the current view, moved by dx dy window pixels. In a window larger than the frame
// the window pixel is the one the frame pixel covers. The pixel is read when the step runs,
// so a script follows the cell through any zoom or scroll.
static void Windowcell_Step(StepType const & step)
{
	std::vector<std::string> const & words = step.Words;
	if (words.size() < 5) {
		DebugString("AUTOTEST   windowcell needs an action and x y\n");
		return;
	}
	auto const number = [&](std::size_t index) {return(index < words.size() ? std::atoi(words[index].c_str()) : 0);};
	Point2D pixel = Cell_Window_Pixel(Cell(number(3), number(4)));
	Game_Point_To_Window(pixel);
	pixel += Point2D(number(5), number(6));
	StepType at = step;
	at.Argument = std::to_string(pixel.X);
	at.X = pixel.Y;
	DebugString("AUTOTEST   windowcell %s %d,%d at window %d,%d\n", words[2].c_str(), number(3), number(4), pixel.X, pixel.Y);
	if (words[2] == "click") {
		Window_Click(at, 1);
	} else if (words[2] == "press" || words[2] == "release") {
		Window_Press(at, words[2] == "press");
	} else {
		Windowmove_Step(at);
	}
}


// xbutton <1|2>: a press and release of a side button at the pointer, given to the window the way the mouse gives it.
static void Xbutton_Step(StepType const & step)
{
	WindowEvent event;
	event.Button = (step.Argument.find('2') != std::string::npos) ? WINDOW_BUTTON_X2 : WINDOW_BUTTON_X1;
	event.Clicks = 1;
	event.X = Pointer_X;
	event.Y = Pointer_Y;
	Send_Click(event, ScriptReceiver::GAME_WINDOW);
}


// mapclick x y: a left click at that screen point, given straight to the map the way the window gives it.
static void Mapclick_Step(StepType const & step)
{
	WindowEvent event;
	event.Button = WINDOW_BUTTON_LEFT;
	event.Clicks = 1;
	event.X = step.Argument_Int();
	event.Y = step.X;
	Send_Click(event, ScriptReceiver::MAP);
}


static void Cell_Step(StepType const & step)
{
	CellClass const & cell = Map[step.Argument_Cell()];
	DebugString("AUTOTEST   cell building %s occupier %s\n", cell.Cell_Building() != NULL ? cell.Cell_Building()->Class->Name() : "-", cell.Cell_Occupier() != NULL ? cell.Cell_Occupier()->Class_Of()->Name() : "-");
	ObjectClass const * occupier = cell.Cell_Occupier();
	TechnoClass const * techno = dynamic_cast<TechnoClass const *>(occupier);
	DebugString("AUTOTEST   cell %d,%d mapped %d visible %d fogmapped %d tile %d height %d level %d overlay %d occupier %s rad %d ambient %d brightness %d lights %d gap %d land %d sensed %d cloak %d\n",
		step.Argument_Int(), step.X, (int)cell.IsMapped[PlayerPtr], (int)cell.IsVisible[PlayerPtr], (int)cell.IsFogMapped[PlayerPtr],
		(int)cell.ITType, (int)cell.Height, (int)cell.Elevation, (int)cell.Overlay, occupier != NULL ? occupier->Class_Of()->Name() : "-", (int)cell.RadLevel, (int)cell.Ambient, (int)cell.Brightness, LightSources.Count(), (int)cell.GapShrouded[PlayerPtr], (int)cell.Land_Type(),
		(int)cell.Is_Sensed(PlayerPtr), techno != NULL ? (int)techno->Cloak : -1);
}


// radarscan <red> <green> <blue>: lists the cells whose radar colour is that colour (the first 40 and the count), each with
// its tile number, sub-tile, overlay and overlay data, so a stray colour on the minimap can be traced to its source.
static void Radarscan_Step(StepType const & step)
{
	auto const word = [&](std::size_t index) {return(step.Words.size() > index ? std::atoi(step.Words[index].c_str()) : 0);};
	int const red = word(2);
	int const green = word(3);
	int const blue = word(4);
	int count = 0;
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			Cell const cell(x, y);
			if (!Map.In_Radar(cell)) {
				continue;
			}
			CellClass const & cellptr = Map[cell];
			RGBClass const color = cellptr.Cell_Color();
			if (color.Get_Red() != red || color.Get_Green() != green || color.Get_Blue() != blue) {
				continue;
			}
			if (count < 40) {
				DebugString("AUTOTEST   radarscan cell %d,%d tile %d subtile %d overlay %d data %d terrain %d bridge %d\n", x, y, (int)cellptr.ITType, (int)cellptr.SubTile,
					(int)cellptr.Overlay, (int)cellptr.OverlayData, cellptr.Cell_Terrain() != NULL ? 1 : 0, (int)cellptr.IsUnderBridge);
			}
			count++;
		}
	}
	DebugString("AUTOTEST   radarscan %d,%d,%d cells %d\n", red, green, blue, count);
}


// shroudhash [cells]: logs, for each house a player sees through, how many cells it has mapped and fog-mapped and a
// checksum of its shroud and fog over the whole map. Every copy of a network game must log the same lines. With
// cells, it also logs each cell the house has any shroud or fog bit of, with the mapped, visible, fog-mapped and
// fog-visible bits.
static void Shroudhash_Step(StepType const & step)
{
	bool const cells = (step.Argument == "cells");
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		if (!house->Is_Player_View()) continue;
		CRCEngine crc;
		int mapped = 0;
		int fogmapped = 0;
		for (int y = 0; y < MAP_CELL_H; y++) {
			for (int x = 0; x < MAP_CELL_W; x++) {
				Cell const cell(x, y);
				if (!Map.In_Radar(cell) || !Map.Is_Valid(cell)) continue;
				CellClass const & cellptr = Map[cell];
				mapped += cellptr.IsMapped[house] ? 1 : 0;
				fogmapped += cellptr.IsFogMapped[house] ? 1 : 0;
				crc(cellptr.IsMapped[house]);
				crc(cellptr.IsVisible[house]);
				crc(cellptr.IsFogMapped[house]);
				crc(cellptr.IsFogVisible[house]);
				if (cells && (cellptr.IsMapped[house] || cellptr.IsVisible[house] || cellptr.IsFogMapped[house] || cellptr.IsFogVisible[house])) {
					DebugString("AUTOTEST shroudcell frame %d house %d cell %d,%d bits %d%d%d%d\n", Frame, index, x, y, (int)cellptr.IsMapped[house], (int)cellptr.IsVisible[house], (int)cellptr.IsFogMapped[house], (int)cellptr.IsFogVisible[house]);
				}
			}
		}
		DebugString("AUTOTEST shroudhash frame %d house %d %s mapped %d fogmapped %d visionary %d crc %08X\n", Frame, index, house->Class->Name(), mapped, fogmapped, (int)house->IsVisionary, (unsigned int)crc());
	}
}


// gapcells x y radius: counts the cells within that many cells on each axis that are open and covered for the player, the ones
// under a gap that shrouds the player, and the ones the radar dims for a gap of the player's side.
static void Gapcells_Step(StepType const & step)
{
	int const radius = step.Y;
	int open = 0;
	int covered = 0;
	int gap = 0;
	int dimmed = 0;
	for (int y = step.X - radius; y <= step.X + radius; y++) {
		for (int x = step.Argument_Int() - radius; x <= step.Argument_Int() + radius; x++) {
			Cell const cell(x, y);
			if (!Map.In_Radar(cell)) continue;
			CellClass const & cellptr = Map[cell];
			(cellptr.IsMapped[PlayerPtr] ? open : covered)++;
			gap += cellptr.GapShrouded[PlayerPtr] ? 1 : 0;
			dimmed += Is_Under_Friendly_Gap(cellptr.Cell_Coord()) ? 1 : 0;
		}
	}
	DebugString("AUTOTEST gapcells frame %d at %d,%d radius %d open %d covered %d gap %d dimmed %d\n", Frame, step.Argument_Int(), step.X, radius, open, covered, gap, dimmed);
}


// offmapcell [contents]: logs the location game logic has left the shared off-map cell at, which a destination or target on it points to,
// or the smudge, overlay and bridge mark that cell holds.
static void Offmapcell_Step(StepType const & step)
{
	if (step.Argument == "contents") {
		DebugString("AUTOTEST offmapcell frame %d smudge %d overlay %d bridge %d\n", Frame, (int)BlubCell.Smudge, (int)BlubCell.Overlay, (int)BlubCell.IsUnderBridge);
		return;
	}
	Cell const location = Off_Map_Cell_Logic_Location();
	DebugString("AUTOTEST offmapcell frame %d location %d,%d\n", Frame, (int)location.X, (int)location.Y);
}


// water x y: logs the open water cell nearest to that cell.
static void Water_Step(StepType const & step)
{
	Cell const from(step.Argument_Int(), step.X);
	Cell best = CELL_NONE;
	int bestdist = INT_MAX;
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			Cell const where(x, y);
			if (Map.In_Radar(where) && Map[where].Land_Type() == LAND_WATER && !Map[where].IsUnderBridge) {
				int const dist = (x - from.X) * (x - from.X) + (y - from.Y) * (y - from.Y);
				if (dist < bestdist) {
					bestdist = dist;
					best = where;
				}
			}
		}
	}
	DebugString("AUTOTEST   water nearest %d,%d: %d,%d\n", from.X, from.Y, best.X, best.Y);
}


// terrain x y: logs the land type (LandType, 2 is water, 6 is beach), whether the cell is a shore piece and whether it holds any water.
static void Terrain_Step(StepType const & step)
{
	CellClass const & cell = Map[step.Argument_Cell()];
	DebugString("AUTOTEST   terrain %d,%d land %d shore %d water %d\n", step.Argument_Int(), step.X, (int)cell.Land_Type(), (int)cell.Is_Tile_Shore(), (int)cell.Is_Tile_With_Water());
}


// raise x y width height level [ramp]: sets the ground height of that block of cells to the level, so a test can put a
// cliff under a building. A ramp (1 to 20) also slopes each cell, as a slope tile does. Cells off the map are skipped,
// and the rest are not redrawn or re-zoned.
static void Raise_Step(StepType const & step)
{
	int const left = step.Argument_Int();
	int const top = step.X;
	int const width = Number(step.Words, 4, 0);
	int const height = Number(step.Words, 5, 0);
	int const level = Number(step.Words, 6, 0);
	int const ramp = Number(step.Words, 7, -1);
	for (int y = top; y < top + height; y++) {
		for (int x = left; x < left + width; x++) {
			Cell const cell(x, y);
			if (Map.Is_Valid(cell)) {
				Map[cell].Height = (char)level;
				RenderScene_Terrain_Changed();
				if (ramp >= 0) {
					Map[cell].Ramp = ramp;
				}
			}
		}
	}
	DebugString("AUTOTEST   raise %d,%d %dx%d to level %d\n", left, top, width, height, level);
	if (ramp >= 0) {
		DebugString("AUTOTEST   raise slope %d\n", ramp);
	}
}


static void Follow_Step(StepType const & step)
{
	FollowType = step.Argument;
}


// enter <TypeID> x y [enemy|ally]: the player's objects of that type enter the structure, or else the vehicle, on that cell.
// With enemy, the objects of the type that the player does not own and is not allied with enter it instead.
static void Enter_Step(StepType const & step)
{
	bool const enemy_enters = Word(step.Words, 5) == "enemy";
	bool const ally_enters = Word(step.Words, 5) == "ally";
	int const within = Word(step.Words, 5) == "within" ? std::atoi(Word(step.Words, 6).c_str()) : -1;
	TechnoClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL) {
		building = Map[Cell(step.X, step.Y)].Cell_Unit();
	}
	DebugString("AUTOTEST enter %s -> %s\n", step.Argument.c_str(), building != NULL ? building->TClass->Name() : "(none)");
	for (int index = 0; building != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		bool const owned = enemy_enters ? (techno->House != PlayerPtr && !techno->House->Is_Ally(PlayerPtr)) :
			ally_enters ? (techno->House != PlayerPtr && techno->House->Is_Ally(PlayerPtr)) : techno->House == PlayerPtr;
		bool const near_enough = within < 0 || Gamemd_Distance(techno->Center_Coord(), building->Center_Coord()) <= within * CELL_LEPTON;
		if (techno->Is_Foot() && owned && near_enough && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			// The order a click on the structure gives (FootClass::Active_Click_With ACTION_ENTER), which starts the radio contact a transport needs.
			techno->Player_Assign_Mission(MISSION_ENTER, NULL, building);
		}
	}
}


// grinder <TypeID>: the player's objects of that type go into the player's nearest grinder as a script step or a mind
// control release does (FootClass::Enter_Grinder, on the eaten mission). The log lists each that found one.
static void Grinder_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Or_Control_Foot_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			bool const found = static_cast<FootClass *>(techno)->Enter_Grinder();
			DebugString("AUTOTEST grinder %s: %d queued %s\n", step.Argument.c_str(), (int)found, MissionClass::Mission_Name(techno->MissionQueue));
		});
}


// spy <TypeID> x y: the player's objects of that type get the capture order a click on an enemy structure gives
// (FootClass::Active_Click_With ACTION_CAPTURE, which sets the structure as the destination). Infiltration happens on arrival.
static void Spy_Step(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	DebugString("AUTOTEST spy %s -> %s\n", step.Argument.c_str(), building != NULL ? building->TClass->Name() : "(none)");
	if (building == NULL) return;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Or_Control_Foot_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {techno->Player_Assign_Mission(MISSION_CAPTURE, NULL, building);});
}


// teamspy <TypeID> x y: the player's objects of that type get the capture mission and target a team's spy mission gives
// (TeamClass, team.cpp), with no destination set. The spy's own target assignment must then set one.
static void Teamspy_Step(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	DebugString("AUTOTEST teamspy %s -> %s\n", step.Argument.c_str(), building != NULL ? building->TClass->Name() : "(none)");
	if (building == NULL) return;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Or_Control_Foot_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			techno->Assign_Mission(MISSION_CAPTURE);
			techno->Assign_Target(building);
		});
}


// unload <x> <y>: the structure on that cell unloads; otherwise the vehicle on it unloads its passengers.
static void Unload_Step(StepType const & step)
{
	Cell const cell(step.Argument_Int(), step.X);
	BuildingClass * building = Map[cell].Cell_Building();
	if (building != NULL) {
		building->Assign_Mission(MISSION_UNLOAD);
	} else {
		TechnoClass * techno = Map[cell].Cell_Techno();
		if (techno != NULL && techno->RTTI == RTTI_UNIT) {
			DebugString("AUTOTEST unload %s at %d,%d\n", techno->TClass->Name(), cell.X, cell.Y);
			techno->Assign_Mission(MISSION_UNLOAD);
		}
	}
}


static void Garrisons_Step(StepType const &)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Class->IsCanBeOccupied && (building->Occupants.Count() > 0 || building->Class->MaxNumberOccupants > 0)) {
			DebugString("AUTOTEST   garrison %s cell %d,%d house %s occupants %d/%d strength %d fire %d tar %d arm %d mission %d queue %d ready %d firing %d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
				building->House->Class->Name(), building->Occupants.Count(), building->Class->MaxNumberOccupants, building->Strength, (int)building->Can_Occupy_Fire(), (int)(building->TarCom != NULL), (int)building->Arm, (int)building->Mission, (int)building->MissionQueue, (int)building->IsReadyToCommence, building->FiringOccupantIndex);
		}
	}
}


// radar <TypeID>: each player object of that type, with whether it is in limbo, tracked on the radar and discovered,
// and whether Is_Radar_Visible plots it.
static void Radar_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			DetectedType detected = DETECTED_NONE;
			bool const visible = techno->Is_Radar_Visible(detected);
			DebugString("AUTOTEST   radar %s at %d,%d limbo %d tracked %d discovered %d pos %d,%d visible %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				techno->IsInLimbo ? 1 : 0, techno->IsRadarTracked ? 1 : 0, techno->DiscoveredBy[PlayerPtr] ? 1 : 0, techno->RadarPos.X, techno->RadarPos.Y, visible ? 1 : 0);
		});
}


// minimap: where the radar draws (screen at screen resolution, sidebar on the sidebar surface), the size of the surface it
// draws on for the screen, the radar picture's rectangle on that surface, its cells per pixel across and its outline width.
static void Minimap_Step(StepType const &)
{
	Rect const picture = Map.Radar_Picture_Rect();
	Rect const well = Map.Radar_Well_Rect();
	DebugString("AUTOTEST   minimap %s %dx%d picture %d,%d %dx%d zoom %.3f line %d\n", Map.Is_Screen_Radar() ? "screen" : "sidebar", well.Width, well.Height,
		picture.X, picture.Y, picture.Width, picture.Height, Map.Radar_Zoom(), Map.Radar_Line_Width());
}


// radarbox: the radar box on the sidebar surface, where the housing art (the emblem and its shutter) was last drawn, and
// whether the art lies inside the box.
static void Radarbox_Step(StepType const &)
{
	Rect const button = Map.Radar_Button_Rect();
	Rect const box(button.X - SidebarRect.X, button.Y - Sidebar_Screen_Y(), button.Width, button.Height);
	Rect const art = Map.Housing_Art_Rect();
	bool const inside = art.X >= box.X && art.Y >= box.Y && art.X + art.Width <= box.X + box.Width && art.Y + art.Height <= box.Y + box.Height;
	DebugString("AUTOTEST   radarbox box %d,%d %dx%d art %d,%d %dx%d inside %d\n", box.X, box.Y, box.Width, box.Height,
		art.X, art.Y, art.Width, art.Height, inside ? 1 : 0);
}


// radarwell: what the radar well shows (map, none, opening, closing or other), whether the radar draws at screen resolution,
// how far the map has wiped in (0 to 16) and the label the panel shows under the well's mark.
static void Radarwell_Step(StepType const &)
{
	char const * label = Map.Screen_Well_Label();
	DebugString("AUTOTEST   radarwell %s screen %d wipe %d label \"%s\"\n", Radar_Well_Name(Map.Radar_Well()), (int)Map.Is_Screen_Radar(),
		Map.Radar_Wipe_Step(), label != NULL ? label : "");
}


// radaranim <frame> <ticks>: puts the radar's opening or closing animation at that frame, held for that many system ticks
// (60 a second); 0 ticks lets it run on.
static void Radaranim_Step(StepType const & step)
{
	Map.Hold_Animation(step.Argument_Int(), step.X);
	DebugString("AUTOTEST radaranim %d %d\n", step.Argument_Int(), step.X);
}


// hudframework <0|1>: turns the document-drawn HUD off or on, as the Interface page's switch does.
static void Hudframework_Step(StepType const & step)
{
	Hud_Framework_Set(step.Argument_Int() != 0);
	DebugString("AUTOTEST   hudframework %d\n", step.Argument_Int() != 0 ? 1 : 0);
}


// radarping <x> <y>: raises a combat radar event at that cell, as a fight there does.
static void Radarping_Step(StepType const & step)
{
	Cell const cell = step.Argument_Cell();
	bool const raised = Submit_Radar_Event(RADAREVENT_COMBAT, cell);
	DebugString("AUTOTEST   radarping %d,%d %s\n", cell.X, cell.Y, raised ? "raised" : "suppressed");
}


// radarall <TypeID>: each object of that type whoever owns it, with its owner, its cell and whether Is_Radar_Visible plots it.
static void Radarall_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DetectedType detected = DETECTED_NONE;
			bool const visible = techno->Is_Radar_Visible(detected);
			DebugString("AUTOTEST   radarall %s house %s at %d,%d limbo %d discovered %d visible %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				techno->IsInLimbo ? 1 : 0, techno->DiscoveredBy[PlayerPtr] ? 1 : 0, visible ? 1 : 0);
		}
	}
}


// radarblip <TypeID>: each object of that type whoever owns it, with whether Is_Radar_Visible tracks it, whether its radar
// pixel lies under the player's shroud, and the object the radar draws on that pixel ("blip 1" when it is this object).
static void Radarblip_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DetectedType detected = DETECTED_NONE;
			bool const visible = techno->Is_Radar_Visible(detected);
			TechnoClass const * drawn = Map.Radar_Blip_At(techno->RadarPos);
			DebugString("AUTOTEST   radarblip %s house %s at %d,%d visible %d tracked %d shrouded %d drawn %s blip %d\n", techno->TClass->Name(), techno->House->Class->Name(),
				techno->Get_Cell().X, techno->Get_Cell().Y, (int)visible, (int)techno->IsRadarTracked, (int)Map.Is_Radar_Pixel_Shrouded(techno->RadarPos),
				drawn != NULL ? drawn->TClass->Name() : "-", (int)(drawn == techno));
		}
	}
}


// stripfill <column> <count>: offers the sidebar strip of that column the building types 0 to count-1, as the sidebar
// does for each type that comes to it, and writes how many were taken and how many the strip holds.
static void Stripfill_Step(StepType const & step)
{
	int const column = step.Argument_Int();
	bool const valid = column >= 0 && column < SidebarClass::COLUMNS;
	int const before = valid ? Map.Column[column].BuildableCount : -1;
	int taken = 0;
	int refused = 0;
	if (valid) {
		for (int id = 0; id < step.X && id < BuildingTypes.Count(); id++) {
			if (Map.Column[column].Add(RTTI_BUILDINGTYPE, id)) {
				taken++;
			} else {
				refused++;
			}
		}
	}
	DebugString("AUTOTEST   stripfill column %d before %d taken %d refused %d count %d\n", column, before, taken, refused, valid ? Map.Column[column].BuildableCount : -1);
}


// The first house other than the player's that has a construction yard, or NULL. With exclude_allies, an ally of the
// player is skipped too.
static HouseClass * First_Computer_House(bool exclude_allies)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (house != PlayerPtr && house->ConYards.Count() > 0 && !(exclude_allies && PlayerPtr->Is_Ally(house))) {
			return(house);
		}
	}
	return(NULL);
}


// spawn <TypeID> x y: puts an object of the type, owned by the first computer house, on that cell.
// grantunit <TypeID> x y: the same, owned by the player.
static void Spawn_Object(StepType const & step, bool player_owned)
{
	HouseClass * enemy = player_owned ? PlayerPtr : First_Computer_House(false);
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (enemy != NULL && type != NULL) {
		CreateOutcome const outcome = Create_Step_Object(step.Command.c_str(), type, enemy, Cell(step.X, step.Y), true);
		if (outcome != CREATE_REFUSED) {
			DebugString("AUTOTEST %s %s at %d,%d: %s\n", step.Command.c_str(), type->Name(), step.X, step.Y, outcome == CREATE_PLACED ? "placed" : "failed");
		}
	} else {
		DebugString("AUTOTEST %s %s: %s\n", step.Command.c_str(), step.Argument.c_str(), type == NULL ? "no such type" : "no computer house with a construction yard");
	}
}


// houseunit <TypeID>@<House> x y: puts an object of the type, owned by the named house, on that cell, on Guard, as spawn does.
// An underscore in the house name stands for a space.
static void Houseunit_Step(StepType const & step)
{
	std::string type_name = step.Argument;
	std::string house_name;
	std::size_t const at = type_name.find('@');
	if (at != std::string::npos) {
		house_name = type_name.substr(at + 1);
		type_name.erase(at);
	}
	HouseClass * owner = Named_House(house_name);
	TechnoTypeClass const * type = Find_Type(type_name);
	if (owner != NULL && type != NULL) {
		CreateOutcome const outcome = Create_Step_Object(step.Command.c_str(), type, owner, Cell(step.X, step.Y), true);
		if (outcome != CREATE_REFUSED) {
			DebugString("AUTOTEST houseunit %s %s at %d,%d: %s\n", type->Name(), owner->Class->Name(), step.X, step.Y, outcome == CREATE_PLACED ? "placed" : "failed");
		}
	} else {
		DebugString("AUTOTEST houseunit %s: %s\n", step.Argument.c_str(), type == NULL ? "no such type" : "no such house");
	}
}


// airraid <TypeID>@<House> <count>: that many objects of the type, which should fly, appear over the start of that house and hunt.
static void Airraid_Step(StepType const & step)
{
	std::size_t const at = step.Argument.find('@');
	TechnoTypeClass const * type = Find_Type(step.Argument.substr(0, at));
	HouseClass * owner = at != std::string::npos ? Named_House(step.Argument.substr(at + 1)) : NULL;
	int const count = step.Words.size() > 3 ? std::atoi(step.Words[3].c_str()) : 1;
	int placed = 0;
	Cell const home = owner != NULL ? Scen->Get_Waypoint_Cell((WAYPOINT)owner->SpawnWaypoint) : CELL_NONE;
	for (int index = 0; type != NULL && Map.In_Radar(home) && index < count; index++) {
		TechnoClass * raider = Place_New(type, owner, Cell(home.X + index % 5 - 2, home.Y + index / 5 % 5 - 2));
		if (raider != NULL) {
			raider->Assign_Mission(MISSION_HUNT);
			placed++;
		}
	}
	DebugString("AUTOTEST airraid %s %d of %d frame %d\n", step.Argument.c_str(), placed, count, Frame);
}


// own <TypeID> x y: puts an object of the type, owned by the player, on that cell. neutral does the
// same for the house of the Civilian side. enemy does it for the first computer house with a
// construction yard that the player is not allied with.
static void Own_Step(StepType const & step, HouseClass * owner, char const * no_house_reason)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL && owner != NULL) {
		CreateOutcome const outcome = Create_Step_Object(step.Command.c_str(), type, owner, Cell(step.X, step.Y), false);
		if (outcome != CREATE_REFUSED) {
			DebugString("AUTOTEST %s %s at %d,%d: %s\n", step.Command.c_str(), type->Name(), step.X, step.Y, outcome == CREATE_PLACED ? "placed" : "failed");
		}
	} else {
		DebugString("AUTOTEST %s %s: %s\n", step.Command.c_str(), step.Argument.c_str(), type == NULL ? "no such type" : no_house_reason);
	}
}


// neutralstrike <TypeID> x y: the civilian house's objects of that type attack what stands on that cell.
static void Neutralstrike_Step(StepType const & step)
{
	TechnoClass * target = Map[Cell(step.X, step.Y)].Cell_Techno();
	HouseClass * civilian = Civilian_House();
	DebugString("AUTOTEST neutralstrike %s -> %s\n", step.Argument.c_str(), target != NULL ? target->TClass->Name() : "(none)");
	for (int index = 0; target != NULL && civilian != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == civilian && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Assign_Target(target);
			techno->Assign_Mission(MISSION_ATTACK);
		}
	}
}


// face <dir256> x y: turns the body and turret of the player's objects on that cell to that facing.
static void Face_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	Dir256 const facing = static_cast<Dir256>(step.Argument_Int() & 255);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_At(techno, cell));},
		[&](TechnoClass * techno) {
			techno->PrimaryFacing.Set(DirType(facing));
			techno->SecondaryFacing.Set(DirType(facing));
			DebugString("AUTOTEST   face %s at %d,%d to %d\n", techno->TClass->Name(), cell.X, cell.Y, (int)facing);
		});
}


// turretface <dir256> x y: turns only the turret of the player's objects on that cell to the 256-step facing.
static void Turretface_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	Dir256 const facing = static_cast<Dir256>(step.Argument_Int() & 255);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_At(techno, cell));},
		[&](TechnoClass * techno) {
			techno->SecondaryFacing.Set(DirType(facing));
			DebugString("AUTOTEST   turretface %s at %d,%d to %d\n", techno->TClass->Name(), cell.X, cell.Y, (int)facing);
		});
}


// pitch <dir256> x y: sets the barrel pitch of the player's objects on that cell, 64 level and 0 straight up.
static void Pitch_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	int const value = step.Argument_Int() & 255;
	DirType const pitch = DirType(value);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_At(techno, cell));},
		[&](TechnoClass * techno) {
			techno->BarrelPitch.Set(pitch);
			DebugString("AUTOTEST   pitch %s at %d,%d to %d\n", techno->TClass->Name(), cell.X, cell.Y, value);
		});
}


// barrelpitch <dir256> x y: sets the barrel pitch of the player's objects on that cell, 64 level and 0 straight up.
static void Barrelpitch_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	Dir256 const value = static_cast<Dir256>(step.Argument_Int() & 255);
	DirType const pitch = DirType(value);
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_At(techno, cell));},
		[&](TechnoClass * techno) {
			techno->BarrelPitch.Set(pitch);
			DebugString("AUTOTEST   barrelpitch %s at %d,%d to %d\n", techno->TClass->Name(), cell.X, cell.Y, (int)value);
		});
}


// voxelshade <type>: shade index of each normal in that table under VoxelLightSource, for the diffuse term alone and for the highlight at the rules' strength seen straight on.
static void Voxelshade_Step(StepType const & step)
{
	int const normal_type = step.Argument_Int();
	if (normal_type < 1 || normal_type > 4) {
		DebugString("AUTOTEST voxelshade: type %d is not a normal table\n", normal_type);
	} else {
		int const count = VoxelNormalTableEntryCount[normal_type];
		std::vector<int> diffuse(count);
		std::vector<int> specular(count);
		float const scale = (float)Rule->VoxelShadeScale;
		Precalculate_Normal_Lookup(VoxelLightSource, normal_type, scale);
		for (int index = 0; index < count; index++) {
			diffuse[index] = VoxelNormalTranslateTable[index];
		}
		Precalculate_Normal_Lookup(VoxelLightSource, Rule->PhobosGeneral.IsVoxelLightFixed ? Vector3(0, 0, 0) : Vector3(0, 0, 1),
			(float)Rule->VoxelSpecularStrength, normal_type, scale);
		for (int index = 0; index < count; index++) {
			specular[index] = VoxelNormalTranslateTable[index];
		}
		DebugString("AUTOTEST voxelshade type %d normals %d light %.4f %.4f %.4f\n", normal_type, count, VoxelLightSource.X, VoxelLightSource.Y, VoxelLightSource.Z);
		for (int index = 0; index < count; index++) {
			DebugString("AUTOTEST   normal %d diffuse %d specular %d\n", index, diffuse[index], specular[index]);
		}
		int diffuse_hist[256] = { 0 };
		int specular_hist[256] = { 0 };
		for (int index = 0; index < count; index++) {
			diffuse_hist[diffuse[index] & 255]++;
			specular_hist[specular[index] & 255]++;
		}
		for (int shade = 0; shade < 256; shade++) {
			if (diffuse_hist[shade] != 0 || specular_hist[shade] != 0) {
				DebugString("AUTOTEST   shade %d diffuse %d specular %d\n", shade, diffuse_hist[shade], specular_hist[shade]);
			}
		}
	}
}


// hurtany <TypeID> <percent> [player|ally|enemy|<HouseID>]: like hurt, for the objects of that type on the map whoever owns them. A test
// that escorts an object of a computer or PlayerControl house uses it to keep that object alive without a healer. The optional
// word limits it to the player's own objects, to the player's and its allies', to everyone else's, or to the house with that ID.
static void Hurt_Any_Step(StepType const & step)
{
	int percent = step.X;
	std::string const owner = step.Words.size() > 4 ? step.Words[4] : "";
	auto owned = [&owner](TechnoClass const * techno) {
		if (owner.empty()) return(true);
		if (stricmp(owner.c_str(), "player") == 0) return(techno->House == PlayerPtr);
		if (stricmp(owner.c_str(), "ally") == 0) return(techno->House == PlayerPtr || techno->House->Is_Ally(PlayerPtr));
		if (stricmp(owner.c_str(), "enemy") == 0) return(techno->House != PlayerPtr && !techno->House->Is_Ally(PlayerPtr));
		return(stricmp(techno->House->Class->Name(), owner.c_str()) == 0);
	};
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument) && techno->Strength > 0 && owned(techno));},
		[&](TechnoClass * techno) {techno->Strength = std::max(1, techno->TClass->MaxStrength * percent / 100);});
}


// hurt <TypeID> <percent>: sets the strength of the player's objects of that type to that share.
static void Hurt_Step(StepType const & step)
{
	int percent = step.X;
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument) && techno->Strength > 0);},
		[&](TechnoClass * techno) {techno->Strength = std::max(1, techno->TClass->MaxStrength * percent / 100);});
}


// hurtat x y <percent>: sets the strength of every object on that cell, whoever owns it, to that share, with no attacker.
static void Hurt_At_Step(StepType const & step)
{
	for (ObjectClass * object = Map[step.Argument_Cell()].Cell_Occupier(); object != NULL; object = object->Next) {
		if (object->Is_Techno() && object->Strength > 0) {
			TechnoClass * techno = static_cast<TechnoClass *>(object);
			techno->Strength = std::max(1, techno->TClass->MaxStrength * step.Y / 100);
			DebugString("AUTOTEST   hurtat %s of %s at %d,%d strength %d\n", techno->TClass->Name(), techno->House->Class->Name(), step.Argument_Cell().X, step.Argument_Cell().Y, (int)techno->Strength);
		}
	}
}


// warpout <TypeID> <0|1>: sets or clears the warping-out flag on the player's objects of that type, without a warp effect.
static void Warpout_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			techno->IsBeingWarpedOut = step.X != 0;
			DebugString("AUTOTEST   warpout %s at %d,%d: %d strength %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->IsBeingWarpedOut, (int)techno->Strength);
		});
}


// cover x y: how many buildings screen the cell, and whether an object there counts as hidden.
static void Cover_Step(StepType const & step)
{
	Cell cell(step.Argument_Int(), step.X);
	CellClass const & cellptr = Map[cell];
	DebugString("AUTOTEST   cover %d,%d count %d covered %d\n", cell.X, cell.Y, cellptr.OccupyHeightsCoveringMe, (int)cellptr.Is_Covered());
	for (ObjectClass const * object = cellptr.Cell_Occupier(); object != NULL; object = object->Next) {
		if (object->Is_Techno()) {
			TechnoClass const * techno = static_cast<TechnoClass const *>(object);
			DebugString("AUTOTEST   cover   %s hidden %d\n", techno->TClass->Name(), (int)techno->Is_Hidden_Behind_Building());
		}
	}
}


// hiddenmarker <mode>: 0 hides the Behind marker, 1 shows it, 2 drops the Behind animation so brackets are drawn.
static void Hiddenmarker_Step(StepType const & step)
{
	int mode = step.Argument_Int();
	Options.ShowHidden = (mode != 0);
	if (mode == 2) {
		Rule->Behind = NULL;
	}
}


// reveal [House]: uncovers the whole map, shroud and fog, for the player or the named house.
static void Reveal_Step(StepType const & step)
{
	HouseClass * house = step.Argument.empty() ? PlayerPtr : Named_House(step.Argument);
	if (house != NULL) {
		Map.Reveal_The_Map(house, true);
	}
}


// ini <section>: every entry of that section of the rules file, as the game read it.
// Logs each entry of a section as "<label> [section] entry=value", in the file's order.
static void Log_Ini_Section(char const * label, CCINIClass const & ini, char const * section)
{
	int count = ini.Entry_Count(section);
	for (int index = 0; index < count; index++) {
		char const * entry = ini.Get_Entry(section, index);
		char value[256] = "";
		ini.Get_String(section, entry, "", value, sizeof(value));
		DebugString("AUTOTEST   %s [%s] %s=%s\n", label, section, entry, value);
	}
}


static void Ini_Step(StepType const & step)
{
	Log_Ini_Section("ini", *RuleINI, step.Argument.c_str());
}


// speak <EVA name>: queues that announcer line.
static void Speak_Step(StepType const & step)
{
	Speak_Eva(step.Argument.c_str());
}


// speakas <standard|queue|interrupt|queued_interrupt> <EVA name>: asks for that announcer line with that Type in place
// of its own, as some of gamemd's callers do.
static void Speakas_Step(StepType const & step)
{
	// In VoxControlType order.
	static char const * const TYPES[] = {"standard", "queue", "interrupt", "queued_interrupt"};
	std::string const type = step.Words.size() > 2 ? step.Words[2] : "";
	std::string const name = step.Words.size() > 3 ? step.Words[3] : "";
	for (int index = 0; index < (int)std::size(TYPES); index++) {
		if (_stricmp(type.c_str(), TYPES[index]) == 0) {
			Speak_Eva_Index_As(Eva_Line(name.c_str()), index, -1);
			return;
		}
	}
	DebugString("AUTOTEST   speakas: no type %s\n", type.c_str());
}


// evafile <EVA name>: opens that announcer line's sample for the player's side at no volume.
static void Evafile_Step(StepType const & step)
{
	std::string const file = Eva_Sample_File(step.Argument.c_str());
	AudioHandle handle = file.empty() ? AudioHandle() : AudioEngine.Open_Stream(file.c_str(), AUDIO_GROUP_SPEECH, 0.0f, false);
	DebugString("AUTOTEST   evafile %s: %s %s\n", step.Argument.c_str(), file.empty() ? "-" : file.c_str(), handle.Is_Valid() ? "opened" : "failed");
	if (handle.Is_Valid()) {
		AudioEngine.Stop_Stream(handle);
	}
}


// musicstage: writes sample files into the Music folder unless they are there: two WAV tracks, an empty MP3, a text file posing as an OGG and a text file.
static void Musicstage_Step(StepType const &)
{
	std::string const folder = Music_Folder();
	for (int stereo = 0; stereo < 2; stereo++) {
		std::string const path = folder + (stereo ? "Stage Stereo.wav" : "Stage Mono.wav");
		std::ifstream exists(path, std::ios::binary);
		if (exists) {
			continue;
		}
		unsigned const rate = 22050, channels = stereo ? 2 : 1, frames = rate;
		std::vector<int16_t> pcm;
		for (unsigned frame = 0; frame < frames; frame++) {
			int16_t const sample = ((frame / 25) & 1) ? 6000 : -6000;
			pcm.insert(pcm.end(), channels, sample);
		}
		Audio_Write_Wav(path, pcm.data(), frames, rate, channels);
	}
	Write_Disk_File(folder + "Stage Empty.mp3", "");
	Write_Disk_File(folder + "Stage Broken.ogg", "This is not an Ogg file.");
	Write_Disk_File(folder + "Stage Notes.txt", "Not music.");
	DebugString("AUTOTEST   musicstage %s\n", folder.c_str());
}


// musicscan: reads the Music folder again, as the game does at start-up.
static void Musicscan_Step(StepType const &)
{
	Theme.Scan();
}


// musicmode <Both|Stock|Custom>: sets the custom music option and logs how many tracks the playlist then offers.
static void Musicmode_Step(StepType const & step)
{
	CustomMusicModeType mode = CUSTOM_MUSIC_BOTH;
	if (!Custom_Music_Mode_From_Name(step.Argument.c_str(), mode)) {
		DebugString("AUTOTEST   musicmode %s: unknown\n", step.Argument.c_str());
	} else {
		Options.Set_Custom_Music(mode);
		int allowed = 0, custom = 0;
		for (ThemeType theme = THEME_FIRST; theme < Theme.Max_Themes(); theme = ThemeType(theme + 1)) {
			if (Theme.Is_Allowed(theme)) {
				allowed++;
				custom += Theme.Is_Custom(theme) ? 1 : 0;
			}
		}
		DebugString("AUTOTEST   musicmode %s: %d allowed, %d custom\n", Custom_Music_Mode_Name(mode), allowed, custom);
	}
}


// musiclist: every custom track the theme player holds, with its title, whether the playlist allows it and how long it plays.
static void Musiclist_Step(StepType const &)
{
	DebugString("AUTOTEST   musiclist %d tracks\n", Theme.Custom_Count());
	for (ThemeType theme = THEME_FIRST; theme < Theme.Max_Themes(); theme = ThemeType(theme + 1)) {
		if (Theme.Is_Custom(theme)) {
			DebugString("AUTOTEST   music %d \"%s\" allowed %d length %d\n", (int)theme, Theme.Full_Name(theme), (int)Theme.Is_Allowed(theme), Theme.Track_Length(theme));
		}
	}
}


// musicopen <n>: opens the stream of the n-th custom track, counting from 0, with no volume and closes it again.
static void Musicopen_Step(StepType const & step)
{
	int wanted = step.Argument_Int();
	int seen = 0;
	bool found = false;
	for (ThemeType theme = THEME_FIRST; theme < Theme.Max_Themes() && !found; theme = ThemeType(theme + 1)) {
		if (Theme.Is_Custom(theme) && seen++ == wanted) {
			found = true;
			AudioHandle handle = AudioEngine.Open_Stream(Theme.File_Name(theme), AUDIO_GROUP_MUSIC, 0.0f, false);
			DebugString("AUTOTEST   musicopen %d \"%s\": %s\n", wanted, Theme.Full_Name(theme), handle.Is_Valid() ? "opened" : "failed");
			if (handle.Is_Valid()) {
				AudioEngine.Stop_Stream(handle);
			}
		}
	}
	if (!found) {
		DebugString("AUTOTEST   musicopen %d: not on the list\n", wanted);
	}
}


// maps: every XMP<nn><letter><digit>.MAP multiplayer map the file system finds.
static void Maps_Step(StepType const &)
{
	for (int number = 0; number < 100; number++) {
		for (char letter = 'A'; letter <= 'Z'; letter++) {
			for (char digit = '0'; digit <= '9'; digit++) {
				char name[32];
				std::snprintf(name, sizeof(name), "XMP%02d%c%c.MAP", number, letter, digit);
				if (CCFileClass(name).Is_Available()) {
					DebugString("AUTOTEST   map %s\n", name);
				}
			}
		}
	}
}


// inifile <FILE.INI>: every section and entry of that file, as the game's file system finds it.
static void Inifile_Step(StepType const & step)
{
	CCINIClass ini;
	CCFileClass file(step.Argument.c_str());
	if (!file.Is_Available() || !ini.Load(file, false)) {
		DebugString("AUTOTEST   inifile %s: not found\n", step.Argument.c_str());
	}
	for (int section = 0; section < ini.Section_Count(); section++) {
		Log_Ini_Section("inifile", ini, ini.Section_Name(section));
	}
}


// The house's super weapon with the type name, or NULL when the name is unknown or the house has no such weapon.
static SuperClass * Super_Of(HouseClass * house, std::string const & name)
{
	SuperWeaponType const id = SuperWeaponTypeClass::From_Name(name.c_str());
	return(id != SUPER_NONE && id < house->SuperWeapon.Count() ? house->SuperWeapon[id] : NULL);
}


// grant <SuperWeaponTypeID>: gives the player that super weapon, fully charged.
static void Grant_Step(StepType const & step)
{
	SuperClass * super = Super_Of(PlayerPtr, step.Argument);
	if (super != NULL) {
		// Quiet when the house is short of power, as Enable_Available_Super_Weapons grants it.
		super->Enable(false, true, PlayerPtr->Power_Fraction() < 1.0);
		super->Forced_Charge(true);
		DebugString("AUTOTEST   grant %s type %d ready %d\n", step.Argument.c_str(), (int)super->Class->Type, (int)super->Is_Ready());
	} else {
		DebugString("AUTOTEST   grant %s: no such super weapon\n", step.Argument.c_str());
	}
}


// supercameo <SuperWeaponTypeID>: grants the player that super weapon, fully charged, and gives it a sidebar cameo, as a trigger action does.
static void Supercameo_Step(StepType const & step)
{
	SuperClass * super = Super_Of(PlayerPtr, step.Argument);
	if (super != NULL) {
		super->Enable(false, true, false);
		super->Forced_Charge(true);
		PlayerPtr->Add_Super_Cameo(super->Class->HeapID);
	}
	DebugString("AUTOTEST   supercameo %s %s\n", step.Argument.c_str(), super != NULL ? "added" : "no such super weapon");
}


// enable <SuperWeaponTypeID>: gives the player that super weapon the way a structure does, to charge from empty.
static void Enable_Step(StepType const & step)
{
	SuperClass * super = Super_Of(PlayerPtr, step.Argument);
	if (super != NULL) {
		super->Enable(false, true, false);
		DebugString("AUTOTEST   enable %s ready %d\n", step.Argument.c_str(), (int)super->Is_Ready());
	}
}


// grantai <SuperWeaponTypeID>: gives the first computer house with a construction yard that super weapon, fully charged.
static void Grantai_Step(StepType const & step)
{
	HouseClass * house = First_Computer_House(false);
	SuperClass * super = house != NULL ? Super_Of(house, step.Argument) : NULL;
	if (super != NULL) {
		// Quiet when the house is short of power, as Enable_Available_Super_Weapons grants it.
		super->Enable(false, false, house->Power_Fraction() < 1.0);
		super->Forced_Charge(true);
		DebugString("AUTOTEST   grantai %s to %s ready %d\n", step.Argument.c_str(), house->Class->Name(), (int)super->Is_Ready());
	}
}


// chargeai <SuperWeaponTypeID> <percent>: sets how charged the first computer house with a construction yard's super weapon is, as a SetSuperCharge trigger action does (SuperClass::Set_Charge).
static void Chargeai_Step(StepType const & step)
{
	HouseClass * house = First_Computer_House(false);
	SuperClass * super = house != NULL ? Super_Of(house, step.Argument) : NULL;
	if (super != NULL) {
		super->Set_Charge(step.X);
		DebugString("AUTOTEST   chargeai %s to %s percent %d ready %d suspended %d\n", step.Argument.c_str(), house->Class->Name(), step.X, (int)super->Is_Ready(), (int)super->Is_Suspended());
	}
}


// timers: writes each present ShowTimer super weapon of every house and whether the player sees its countdown.
static void Timers_Step(StepType const &)
{
	for (int h = 0; h < Houses.Count(); h++) {
		HouseClass * house = Houses[h];
		for (int s = 0; s < house->SuperWeapon.Count(); s++) {
			SuperClass const * super = house->SuperWeapon[s];
			if (super == NULL || !super->Is_Present() || !super->Class->IsShowTimer) continue;
			DebugString("AUTOTEST   timer %s of %s player %d ally %d seen %d\n", super->Class->Name(), house->Class->Name(), (int)(house == PlayerPtr), (int)house->Is_Ally(PlayerPtr), (int)super->Is_Timer_Visible_To(PlayerPtr));
		}
	}
}


// timerlines: writes the lines the timer list holds, from the lowest, and the scheme each prints in.
static void Timerlines_Step(StepType const &)
{
	std::vector<Tactical::SuperTimerLine> const lines = TacticalMap->Super_Timer_Lines();
	for (size_t index = 0; index < lines.size(); index++) {
		DebugString("AUTOTEST   timerline %d \"%s\" scheme %s\n", (int)index, lines[index].Text.c_str(), lines[index].Scheme->Name);
	}
	DebugString("AUTOTEST   timerlines %d\n", (int)lines.size());
}


// hudlayout: writes each in-game interface element with its kind and its rectangle in frame pixels, as the HUD layout
// places it with the player's settings, or how it is placed when the layout has no rectangle for it.
static void Hudlayout_Step(StepType const &)
{
	Hud_Log_Layout();
}


// hudart: logs the side's classic panel art for the modern build panel and command bar: the setting, each piece with the file,
// frame and part it resolved to, the pieces that stay code-drawn, and what the panel and bar pictures cover.
static void Hudart_Step(StepType const &)
{
	HudArtSet const set = Hud_Art_Load();
	DebugString("AUTOTEST hudart side %d archive SIDEC%02d setting %s shown %d\n", (int)PlayerPtr->Class->Side, set.Archive, Hud_Classic_Panel_Art() ? "Classic" : "Modern", (int)Hud_Art_Shown());
	Hud_Art_Log(set);
	HudArtPanel const panel = Hud_Art_Panel(set, Hud_Layout());
	DebugString("AUTOTEST hudart panel %dx%d frame %d wells %d\n", panel.Image.Width, panel.Image.Height, (int)panel.Frame, (int)panel.Wells);
	HudArtImage const bar = Hud_Art_Command_Bar(set, 198, 38);
	DebugString("AUTOTEST hudart bar %dx%d\n", bar.Width, bar.Height);
}


// hudpreview <setting> <value>: previews a HUD element setting, named as its section and key such as HudTimers.OffsetX,
// as a settings screen does.
static void Hudpreview_Step(StepType const & step)
{
	UI_Setting_Preview_Show(step.Argument, step.X);
	DebugString("AUTOTEST hudpreview %s %d\n", step.Argument.c_str(), step.X);
}


// hudrevert: reverts every setting previewed, as Cancel on a settings screen does.
static void Hudrevert_Step(StepType const &)
{
	UI_Setting_Preview_Revert();
	DebugString("AUTOTEST hudrevert\n");
}


// The words of a step from word <first> on, joined with single spaces.
static std::string Words_From(StepType const & step, size_t first)
{
	std::string text;
	for (size_t word = first; word < step.Words.size(); word++) {
		text += (text.empty() ? "" : " ") + step.Words[word];
	}
	return(text);
}


// message <ticks> <text>: adds a message to the list at the top left of the map in the player's color, which stays that many
// game ticks (the frames of the script's own clock count the same), as an EVA or trigger text does.
// messageboard [trigger <text> | toggle | wheel <lines>]: gives the board a text as a mission trigger does, opens or closes its list
// or scrolls it, and writes the lines on screen to the log.
static void Messageboard_Step(StepType const & step)
{
	std::string const text = Words_From(step, 2);
	if (text.starts_with("trigger ")) {
		Show_Trigger_Text(text.c_str() + 8);
	} else if (text == "toggle") {
		Message_Board_Toggle();
	} else if (text.starts_with("wheel ") && MouseCursor != NULL) {
		DebugString("AUTOTEST messageboard wheel taken %d\n", (int)Message_Board_Wheel(MouseCursor->Get_Mouse_Point(), atoi(text.c_str() + 6)));
	}
	Message_Board_Log();
}


static void Message_Step(StepType const & step)
{
	Session.Messages.Add_Message(NULL, 0, Words_From(step, 3).c_str(), House_Display_Scheme(PlayerPtr),
		TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), step.Argument_Int());
}


// messageedit [caret] <prefix>: opens the chat line with that prefix, as a chat key does (a chat line has no caret
// character; "caret" gives it one). messageclose closes it.
static void Messageedit_Step(StepType const & step)
{
	bool const caret = step.Words.size() > 2 && step.Words[2] == "caret";
	std::string const prefix = Words_From(step, caret ? 3 : 2);
	std::vector<char> text(prefix.begin(), prefix.end());
	text.push_back('\0');
	Session.Messages.Add_Edit(House_Display_Scheme(PlayerPtr), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), text.data(), caret ? '_' : 0, -1);
}


static void Messageclose_Step(StepType const &)
{
	Session.Messages.Remove_Edit();
}


// messagelines: writes the lines of the message list from the top, each with its scheme and whether it is the line being typed.
static void Messagelines_Step(StepType const &)
{
	std::vector<MessageLineType> const lines = Session.Messages.Display_Lines();
	for (size_t index = 0; index < lines.size(); index++) {
		DebugString("AUTOTEST   messageline %d \"%s\" scheme %s edit %d\n", (int)index, lines[index].Text.c_str(), ColorSchemes[lines[index].Color]->Name, (int)lines[index].Edit);
	}
	DebugString("AUTOTEST   messagelines %d\n", (int)lines.size());
}


// hudtexts: writes the texts of the HUD documents on show with their boxes and colors, as the ui step of the same name does.
static void Hudtexts_Step(StepType const &)
{
	UIScript_Log_Hud_Texts();
}


// hudclasses <id> [id ...]: writes the classes of the HUD document elements with those ids.
static void Hudclasses_Step(StepType const & step)
{
	std::string ids;
	for (size_t index = 2; index < step.Words.size(); index++) {
		ids += step.Words[index] + " ";
	}
	UIScript_Log_Hud_Classes(ids);
}


// hudfont <id> [id ...]: writes the font of the text of the HUD document elements with those ids.
static void Hudfont_Step(StepType const & step)
{
	std::string ids;
	for (size_t index = 2; index < step.Words.size(); index++) {
		ids += step.Words[index] + " ";
	}
	UIScript_Log_Hud_Fonts(ids);
}


// aimcell <offensive|defensive|clear> x y: sets the first computer house's offensive or defensive super weapon cell, as trigger
// actions 135 and 140 do, or clears both.
static void Aimcell_Step(StepType const & step)
{
	HouseClass * house = First_Computer_House(false);
	if (house == NULL) return;
	Cell const cell(step.X, step.Y);
	if (stricmp(step.Argument.c_str(), "offensive") == 0) {
		house->PreferredTargetCell = cell;
	} else if (stricmp(step.Argument.c_str(), "defensive") == 0) {
		house->PreferredDefensiveCell = cell;
		house->PreferredDefensiveCellStartTime = Frame;
	} else {
		house->PreferredTargetCell = CELL_NONE;
		house->PreferredDefensiveCell = CELL_NONE;
	}
	DebugString("AUTOTEST   aimcell %s of %s offensive %d,%d defensive %d,%d\n", step.Argument.c_str(), house->Class->Name(), (int)house->PreferredTargetCell.X, (int)house->PreferredTargetCell.Y, (int)house->PreferredDefensiveCell.X, (int)house->PreferredDefensiveCell.Y);
}


// aimpick <SuperWeaponTypeID>: writes whether the first computer house would fire that super weapon by its SW.AITargeting rules now, and at which cell.
static void Aimpick_Step(StepType const & step)
{
	HouseClass * house = First_Computer_House(false);
	SuperClass * super = house != NULL ? Super_Of(house, step.Argument) : NULL;
	if (super == NULL) return;
	Cell cell = CELL_NONE;
	bool const fire = house->Pick_Super_Target(super, cell);
	DebugString("AUTOTEST   aimpick %s of %s fire %d cell %d,%d\n", step.Argument.c_str(), house->Class->Name(), (int)fire, (int)cell.X, (int)cell.Y);
}


// aimattacked: marks the first computer house as attacked at this frame, as a hit on one of its buildings does (LATime).
static void Aimattacked_Step(StepType const &)
{
	HouseClass * house = First_Computer_House(false);
	if (house == NULL) return;
	house->LATime = Frame;
	DebugString("AUTOTEST   aimattacked %s at frame %d\n", house->Class->Name(), Frame);
}


// nukeflash: writes whether the map-wide nuclear flash is fading in or fading out.
static void Nukeflash_Step(StepType const &)
{
	DebugString("AUTOTEST   nukeflash frame %d in %d out %d\n", Frame, (int)NukeFlashClass::Is_Fading_In(), (int)NukeFlashClass::Is_Fading_Out());
}


// fire <SuperWeaponTypeID> x y: the player fires that super weapon at the cell.
static void Fire_Step(StepType const & step)
{
	SuperWeaponType id = SuperWeaponTypeClass::From_Name(step.Argument.c_str());
	if (id != SUPER_NONE) {
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SPECIAL_PLACE, id, Cell(step.X, step.Y)));
	}
}


// rules <path>: reads that INI file over the rules, as a map's rule overrides are read.
// Loads the INI file a script names, from the path the script's files resolve to. When the file is not on hand or does not
// load, logs "<label> <path>: not found" and returns false.
static bool Load_Input_Ini(char const * label, std::string const & argument, CCINIClass & ini)
{
	std::string const resolved = AutoTest_Input_Path(argument);
	RawFileClass file(resolved.c_str());
	if (file.Is_Available() && ini.Load(file, false)) {
		return(true);
	}
	DebugString("AUTOTEST   %s %s: not found\n", label, resolved.c_str());
	return(false);
}


static void Rules_Step(StepType const & step)
{
	CCINIClass ini;
	if (Load_Input_Ini("rules", step.Argument, ini)) {
		Rule->Addition(ini);
	}
}


// mpainodes <yes|no>: sets the scenario's UseMPAIBaseNodes flag, as a map's [Basic] section would.
static void Mpainodes_Step(StepType const & step)
{
	Scen->IsMPAIBaseNodes = (step.Argument == "yes");
	DebugString("AUTOTEST   mpainodes %d\n", (int)Scen->IsMPAIBaseNodes);
}


// reload: reads the rules, art and map overrides again, as the Reload rules command does.
static void Reload_Step(StepType const &)
{
	DebugString("AUTOTEST   reload %d\n", (int)Reload_Rules());
}


// art <path>: loads that INI file into the art INI and adds its entries to the rules.
static void Art_Step(StepType const & step)
{
	CCINIClass ini;
	std::string const resolved = AutoTest_Input_Path(step.Argument);
	RawFileClass file(resolved.c_str());
	RawFileClass artfile(resolved.c_str());
	if (file.Is_Available() && ini.Load(file, false) && ArtINI.Load(artfile, false)) {
		Rule->Addition(ini);
	} else {
		DebugString("AUTOTEST   art %s: not found\n", resolved.c_str());
	}
}


// pcxcameo <path>: the size of that PCX cameo and two of its pixels, as the sidebar gets them.
static void Pcxcameo_Step(StepType const & step)
{
	Surface const * picture = PCX_Cameo(step.Argument);
	if (picture != NULL) {
		SurfaceLock const lock(*picture);
		unsigned short const * pixels = lock.As<unsigned short const>();
		DebugString("AUTOTEST   pcxcameo %dx%d bpp %d corner %04X far %04X\n", picture->Get_Width(), picture->Get_Height(), picture->Bytes_Per_Pixel(),
			pixels != NULL ? pixels[0] : 0, pixels != NULL ? pixels[picture->Get_Width() * picture->Get_Height() - 1] : 0);
	}
}


// truecolour <NAME.SHP>: whether a PNG replaces that shape, its sheet size, frames and one pixel.
static void Truecolour_Step(StepType const & step)
{
	TrueColour_Report(step.Argument.c_str());
}


// truecolourdir <path>: adds a directory the game searches for files, PNG sprites included.
static void Truecolourdir_Step(StepType const & step)
{
	std::string const resolved = AutoTest_Input_Path(step.Argument);
	TrueColour_Add_Directory(resolved.c_str());
}


// extract <FILE> <out path>: copies a game file, wherever the game finds it, to the path given.
static void Extract_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	std::string out_path;
	std::string const in_name = Split_Argument(argument, 1, out_path).front();
	CCFileClass in(in_name.c_str());
	if (out_path.empty() || !in.Is_Available()) {
		DebugString("AUTOTEST   extract %s: not found\n", argument.c_str());
	} else {
		std::vector<unsigned char> bytes((std::size_t)in.Size());
		in.Read(bytes.data(), (int)bytes.size());
		Write_Binary_File(out_path, bytes.data(), bytes.size());
		DebugString("AUTOTEST   extract %s: %d bytes\n", in_name.c_str(), (int)bytes.size());
	}
}


// exportshape <NAME.SHP> <out.png>: writes the shape's frames as a PNG sheet, plus a house-colour mask.
static void Exportshape_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	std::string out_path;
	std::string const shape_name = Split_Argument(argument, 1, out_path).front();
	if (!out_path.empty()) {
		TrueColour_Export(shape_name.c_str(), out_path.c_str());
	} else {
		DebugString("AUTOTEST   exportshape %s: needs a shape name and an output path\n", argument.c_str());
	}
}


// exportpal <NAME.SHP> <theater|unit|anim|house|house:N> <out.png>: writes the shape's frames as a PNG sheet, shown with that palette.
// "house" is the player's own colour scheme, as the scheme a building animation draws with.
static void Exportpal_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	std::string out_path;
	std::vector<std::string> const words = Split_Argument(argument, 2, out_path);
	if (!out_path.empty()) {
		std::string palette = words[1];
		if (palette == "house") {
			palette = "house:" + std::to_string(PlayerPtr->Scheme);
		}
		TrueColour_Export_Palette(words[0].c_str(), palette.c_str(), out_path.c_str());
	} else {
		DebugString("AUTOTEST   exportpal %s: needs a shape name, a palette and an output path\n", argument.c_str());
	}
}


// versus <WarheadID>:<TypeID>: the warhead's multiplier and targeting switches against that type's armor.
static void Versus_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	size_t const colon = argument.find(':');
	WarheadTypeClass const * warhead = colon != std::string::npos ? WarheadTypeClass::Find_Or_Make(argument.substr(0, colon).c_str()) : NULL;
	TechnoTypeClass const * type = colon != std::string::npos ? Find_Type(argument.substr(colon + 1)) : NULL;
	if (warhead != NULL && type != NULL) {
		DebugString("AUTOTEST   versus %s armor %s %.4f forcefire %d retaliate %d passive %d\n", argument.c_str(), Armor_Type_Name(type->Armor),
			warhead->Versus(type->Armor), (int)warhead->Can_Force_Fire(type->Armor), (int)warhead->Can_Retaliate(type->Armor), (int)warhead->Can_Passive_Acquire(type->Armor));
	}
}


// Hits the object for that much unforced damage and writes what it left.
static void Damage_Techno(TechnoClass * techno, int damage)
{
	techno->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false);
	DebugString("AUTOTEST   damage %s at %d,%d took %d strength %d curtain %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, damage, (int)techno->Strength, (int)techno->IronCurtainTimer);
}


// damage <TypeID> <amount>: hits every player object of the type for that much unforced damage.
static void Damage_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Techno_Named(techno, step.Argument) && techno->Strength > 0);},
		[&](TechnoClass * techno) {Damage_Techno(techno, step.X);});
}


// damageany <TypeID> <amount>: like damage, for the objects of that type on the map whoever owns them, so a trigger's
// damage events (entering yellow or red) spring as a weapon's hit would, which hurtany does not.
static void Damage_Any_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument) && techno->Strength > 0);},
		[&](TechnoClass * techno) {Damage_Techno(techno, step.X);});
}


// hollow <TypeID>: sets the strength of the player's factory-held object of that type to zero, the state
// of an internal dummy unit, so that the unit leaves with no radio contact.
static void Hollow_Step(StepType const & step)
{
	for (int index = 0; index < Factories.Count(); index++) {
		FactoryClass * factory = Factories[index];
		TechnoClass * object = factory->Get_Object();
		if (factory->Get_House() == PlayerPtr && object != NULL && stricmp(object->TClass->Name(), step.Argument.c_str()) == 0) {
			object->Strength = 0;
			DebugString("AUTOTEST   hollow %s: strength set to 0 while in production\n", object->TClass->Name());
		}
	}
}


static void Rule_Step(StepType const & step)
{
	if (stricmp(step.Argument.c_str(), "CanDetonateTimeBomb") == 0) {
		Rule->IsCanDetonateTimeBomb = step.X != 0;
	} else if (stricmp(step.Argument.c_str(), "CanDetonateDeathBomb") == 0) {
		Rule->IsCanDetonateDeathBomb = step.X != 0;
	} else if (stricmp(step.Argument.c_str(), "BallisticScatter") == 0) {
		Rule->BallisticScatter = step.X;
	} else if (stricmp(step.Argument.c_str(), "AircraftWaypointReload") == 0) {
		Rule->AircraftWaypointReload = step.X != 0;
	} else if (stricmp(step.Argument.c_str(), "PathUnrestrictedFallback") == 0) {
		Rule->PathUnrestrictedFallback = step.X != 0;
	} else {
		DebugString("AUTOTEST   rule %s: unknown\n", step.Argument.c_str());
		return;
	}
	DebugString("AUTOTEST   rule %s=%d\n", step.Argument.c_str(), step.X);
}


// iniwait: waits until the INI checks that run in the background ([IniCheck] BackgroundInTests=yes) have ended.
static void Iniwait_Step(StepType const &)
{
	HangWatchLoadScope const no_hang_report;
	Wait_For_Checks();
	DebugString("AUTOTEST   iniwait: the checks have ended\n");
}


// rulevalue <key>: logs that value of the rules in force.
static void Rulevalue_Step(StepType const & step)
{
	if (stricmp(step.Argument.c_str(), "TiberiumSpreadFix") == 0) {
		DebugString("AUTOTEST   rulevalue %s=%d\n", step.Argument.c_str(), (int)Rule->IsTiberiumSpreadFix);
	} else if (stricmp(step.Argument.c_str(), "EffectsOverBuildings") == 0) {
		DebugString("AUTOTEST   rulevalue %s=%d\n", step.Argument.c_str(), Rule->EffectsOverBuildingsForce);
	} else if (stricmp(step.Argument.c_str(), "KeepMoviesPlaying") == 0) {
		DebugString("AUTOTEST   rulevalue %s=%d\n", step.Argument.c_str(), Rule->KeepMoviesPlayingForce);
	} else {
		DebugString("AUTOTEST   rulevalue %s: unknown\n", step.Argument.c_str());
	}
}


// disguise <TypeID>: every computer-owned soldier of that type disguises as the player's AlliedDisguise soldier.
static void Disguise_Step(StepType const & step)
{
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * soldier = Infantry[index];
		if (soldier->House != PlayerPtr && stricmp(soldier->Class->Name(), step.Argument.c_str()) == 0) {
			soldier->DisguiseType = Rule->AlliedDisguise;
			soldier->DisguiseHouse = PlayerPtr;
			soldier->TechnoState->DisguiseFrame = Frame;
			DebugString("AUTOTEST   disguise %s at %d,%d as %s fools player %d cursor rule %d\n", soldier->Class->Name(), soldier->Get_Cell().X, soldier->Get_Cell().Y, Rule->AlliedDisguise != NULL ? Rule->AlliedDisguise->Name() : "-", (int)soldier->Is_Disguised_As(PlayerPtr), (int)Rule->IsAttackCursorOnDisguise);
		}
	}
}


// disguiseas <TypeID> <house>: every computer-owned soldier of that type disguises as the player's AlliedDisguise soldier,
// copying the given house, and the log gets whether the player's house is fooled by each of the two disguise tests.
static void Disguiseas_Step(StepType const & step)
{
	int const copied = step.X;
	if (copied < 0 || copied >= Houses.Count() || Houses[copied] == NULL) {
		DebugString("AUTOTEST disguiseas %s: no house %d\n", step.Argument.c_str(), copied);
		return;
	}
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * soldier = Infantry[index];
		if (soldier->House != PlayerPtr && stricmp(soldier->Class->Name(), step.Argument.c_str()) == 0) {
			soldier->DisguiseType = Rule->AlliedDisguise;
			soldier->DisguiseHouse = Houses[copied];
			DebugString("AUTOTEST   disguiseas %s of %s copies %s: player allied to copied %d, owner allied to copied %d, fools player cursor test %d, fools player friendly test %d\n",
				soldier->Class->Name(), soldier->House->Class->Name(), Houses[copied]->Class->Name(), (int)PlayerPtr->Is_Ally(Houses[copied]),
				(int)soldier->House->Is_Ally(Houses[copied]), (int)soldier->Is_Disguised_As(PlayerPtr), (int)soldier->Looks_Friendly_To(PlayerPtr));
		}
	}
}


// With a fifth word the target is the object of that type nearest to the cell, so a target that has moved is still found.
static void Action_Probe(StepType const & step, bool click)
{
	Cell const cell(step.X, step.Y);
	ObjectClass * target = step.Words.size() > 5 ? Strike_Target(step.Words[5], cell.X, cell.Y, 1000, true) : Techno_Over_Cell(cell);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (Is_Player_Or_Control_Object(techno) && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			ActionType const action = target != NULL ? techno->What_Action(target, false) : ACTION_NONE;
			TechnoClass const * victim = dynamic_cast<TechnoClass const *>(target);
			DebugString("AUTOTEST   action %s on %s: %s (bomb planted at %d)\n", techno->TClass->Name(), target != NULL ? target->Class_Of()->Name() : "-", ActionName[action],
				victim != NULL && victim->BombDetonateFrame != -1 ? victim->BombPlantFrame : -1);
			if (click && target != NULL) {
				// Test hook: a click in planning mode is recorded as a planned order, as the real click path does.
				PlanningRecordScope const recording(Map.IsPlanningMode);
				techno->Active_Click_With(action, target, false);
			}
			break;
		}
	}
}


// hit <TypeID>:<Warhead>[@<FirerTypeID>] <amount>: the firer is the player's first object of the named type, else of another type; a named type the player lacks may belong to any house.
static void Hit_Step(StepType const & step)
{
	std::string const argument = step.Argument;
	std::size_t const at = argument.find('@');
	std::string const head = argument.substr(0, at);
	std::string const firer_name = at != std::string::npos ? argument.substr(at + 1) : std::string();
	std::size_t const colon = head.find(':');
	std::string const typename_ = head.substr(0, colon);
	WarheadTypeClass const * warhead = colon != std::string::npos ? WarheadTypeClass::From_Name(head.substr(colon + 1).c_str()) : NULL;
	TechnoClass * firer = NULL;
	for (int index = 0; index < Technos.Count() && firer == NULL; index++) {
		TechnoClass * candidate = Technos[index];
		bool const match = firer_name.empty() ? stricmp(candidate->TClass->Name(), typename_.c_str()) != 0 : stricmp(candidate->TClass->Name(), firer_name.c_str()) == 0;
		if (candidate->House == PlayerPtr && !candidate->IsInLimbo && match) {
			firer = candidate;
		}
	}
	for (int index = 0; !firer_name.empty() && firer == NULL && index < Technos.Count(); index++) {
		TechnoClass * candidate = Technos[index];
		if (!candidate->IsInLimbo && stricmp(candidate->TClass->Name(), firer_name.c_str()) == 0) {
			firer = candidate;
		}
	}
	for (int index = Technos.Count() - 1; warhead != NULL && index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		if (!techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), typename_.c_str()) == 0) {
			int damage = step.X;
			techno->Take_Damage(damage, 0, warhead, firer, false);
			DebugString("AUTOTEST   hit %s of %s took %d strength %d berzerk %d for %d firer %s stun %d curtain %d disabled %d\n", techno->TClass->Name(), techno->House->Class->Name(), damage, (int)techno->Strength, (int)techno->IsBerzerk, techno->BerzerkDuration, firer != NULL ? firer->TClass->Name() : "none", (int)techno->StunDuration, (int)techno->IronCurtainTimer, techno->WeaponsDisabledFrames);
		}
	}
}


// reaction <TypeID>: writes each object of the type, whoever owns it, with its mission, its target, and whether that target was
// chosen by an on-the-move scan (gamemd's ShouldLoseTargetNow). Put it after a hit step to see whether the object turned on its attacker.
static void Reaction_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(!techno->IsInLimbo && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			ObjectClass const * target = dynamic_cast<ObjectClass const *>(techno->TarCom);
			DebugString("AUTOTEST   reaction %s of %s mission %s tarcom %s opportunity %d\n", techno->TClass->Name(), techno->House->Class->Name(),
				MissionClass::Mission_Name(techno->Get_Mission()), target != NULL ? target->Class_Of()->Name() : "-", (int)techno->IsOpportunityTarget);
		});
}


// tickedoff <TypeID>: writes each object of the type, whoever owns it, with whether a hit from an enemy has ticked it off.
// Put it after a hit step to see whether a refused hit still counted as an attack.
static void Tickedoff_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(!techno->IsInLimbo && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			DebugString("AUTOTEST   tickedoff %s of %s %d\n", techno->TClass->Name(), techno->House->Class->Name(), (int)techno->IsTickedOff);
		});
}


// radarevents: writes each radar event now in play with its kind and cell, then how many there are.
static void Radarevents_Step(StepType const &)
{
	for (int index = 0; index < RadarEventClass::RadarEvents.Count(); index++) {
		RadarEventClass const * event = RadarEventClass::RadarEvents[index];
		DebugString("AUTOTEST   radarevent kind %d at %d,%d\n", (int)event->Type, (int)event->Location.X, (int)event->Location.Y);
	}
	DebugString("AUTOTEST   radarevents %d\n", RadarEventClass::RadarEvents.Count());
}


static void Clickcell_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			ActionType const action = techno->What_Action(cell, false, false);
			DebugString("AUTOTEST   clickcell %s at %d,%d: %s\n", techno->TClass->Name(), step.X, step.Y, ActionName[action]);
			// Test hook: a click in planning mode is recorded as a planned order, as the real click path does.
			// The real click path refuses the whole order when a selected object cannot take a plan (DisplayClass::Active_Click).
			if (Map.IsPlanningMode && Planning_Selection_Label() != NULL) {
				Planning_Refusal(Planning_Selection_Label());
				break;
			}
			PlanningRecordScope const recording(Map.IsPlanningMode);
			techno->Active_Click_With(action, cell, false);
			break;
		}
	}
}


static void Typesounds_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   typesounds %s create %d enter %d leave %d primaryattack %d secondaryattack %d\n", type->Name(), (int)type->CreateSound, (int)type->EnterTransportSound, (int)type->LeaveTransportSound, (int)type->VoicePrimaryWeaponAttack, (int)type->VoiceSecondaryWeaponAttack);
	}
}


static void Cratesounds_Step(StepType const &)
{
	DebugString("AUTOTEST   cratesounds money %d reveal %d fire %d armour %d speed %d unit %d promote %d\n", (int)Rule->CrateMoneySound, (int)Rule->CrateRevealSound, (int)Rule->CrateFireSound, (int)Rule->CrateArmourSound, (int)Rule->CrateSpeedSound, (int)Rule->CrateUnitSound, (int)Rule->CratePromoteSound);
}


static void Elite_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {techno->Veterancy.Set_Elite(true);});
}


// Puts the capacity divided by divisor, of one Tiberium kind, into each player's object of the named type, and logs the held total under label.
static void Fill_Storage(StepType const & step, char const * label, int divisor, int kind)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			techno->Storage.Increase_Amount(techno->TClass->Capacity / divisor, kind);
			DebugString("AUTOTEST   %s %s: %d held\n", label, techno->TClass->Name(), techno->Storage.Get_Total_Amount());
		});
}


// Lists the saves the way the load dialog does, and logs each file name it holds.
class SaveListProbe : public LoadOptionsClass
{
	public:
		void List(void)
		{
			Gather_Files();
			DebugString("AUTOTEST   longsave: %d saves listed\n", Files.Count());
			for (int index = 0; index < Files.Count(); index++) {
				DebugString("AUTOTEST   longsave: entry %s\n", Files[index]->Filename);
			}
			Clear_List();
		}
};


// longsave <length>: copies the quick save the game wrote to a file whose name is length characters, lists the saves as the load dialog
// does and checks the main menu's save check, then deletes the copy. A name of 32 or more characters must be left
// out or shown by its short name; it must not overflow the list.
static void Longsave_Step(StepType const & step)
{
	int const length = std::max(1, step.Argument_Int());
	std::string const source = Saved_Game_Name(SaveManager.Quick_Save_File().c_str());
	std::string const copy = Saved_Game_Name((std::string(length, 'L') + ".SAV").c_str());
	if (!CopyFileA(source.c_str(), copy.c_str(), FALSE)) {
		DebugString("AUTOTEST   longsave: no quick save to copy\n");
		return;
	}
	SaveListProbe().List();
	DebugString("AUTOTEST   longsave: saves present %d\n", LoadOptionsClass().Files_Present() ? 1 : 0);
	DeleteFileA(copy.c_str());
}


// True when both paths name the same existing folder.
static bool Same_Directory(std::string const & first, std::string const & second)
{
	std::error_code error;
	return(!first.empty() && !second.empty() && std::filesystem::equivalent(first, second, error));
}


// usersettings <directory>: sets that directory as the player's own, changes the scroll rate and saves the settings as
// the options menu does, then logs whether the file landed there, reads back as written, and left the working
// folder's copy alone. The directory, the scroll rate and the working folder's file are put back afterwards.
static void Usersettings_Step(StepType const & step)
{
	std::string const directory = Word(step.Words, 2);
	std::string const previous = User_Directory();
	// The step deletes the settings file it finds in the directory, so it never targets a folder holding the player's own.
	if (directory.empty() || Same_Directory(directory, ".") || Same_Directory(directory, previous)) {
		DebugString("AUTOTEST   usersettings: FAILED '%s' is the working folder or the player's own directory\n", directory.c_str());
		return;
	}
	int const rate = Options.ScrollRate;
	int const wanted = rate + 1;
	char const * const name = DeploymentConfig.SettingsFile.c_str();

	WIN32_FILE_ATTRIBUTE_DATA before = {};
	bool const had_working_copy = GetFileAttributesExA(name, GetFileExInfoStandard, &before) != FALSE;

	CreateDirectoryA(directory.c_str(), NULL);
	Set_User_Directory(directory.c_str());
	std::string const target = User_Directory() + name;
	DeleteFileA(target.c_str());

	Options.ScrollRate = wanted;
	Options.Save_Settings();

	CCINIClass readback;
	{
		RawFileClass file(target.c_str());
		if (file.Is_Available()) {
			readback.Load(file, false);
		}
	}
	bool const landed = GetFileAttributesA(target.c_str()) != INVALID_FILE_ATTRIBUTES;
	bool const leftover = GetFileAttributesA((target + ".tmp").c_str()) != INVALID_FILE_ATTRIBUTES;
	WIN32_FILE_ATTRIBUTE_DATA after = {};
	bool const has_working_copy = GetFileAttributesExA(name, GetFileExInfoStandard, &after) != FALSE;
	bool const working_untouched = had_working_copy == has_working_copy
		&& (!has_working_copy || CompareFileTime(&before.ftLastWriteTime, &after.ftLastWriteTime) == 0);
	DebugString("AUTOTEST   usersettings: in user directory %d, reads back %d, temporary left %d, working copy untouched %d\n",
		landed ? 1 : 0, readback.Get_Int("Options", "ScrollRate", -1) == wanted ? 1 : 0, leftover ? 1 : 0, working_untouched ? 1 : 0);
	DebugString("AUTOTEST   usersettings: game speed %d saved, %d played\n", readback.Get_Int("Options", "GameSpeed", -1), Options.GameSpeed);

	DeleteFileA(target.c_str());
	RemoveDirectoryA(directory.c_str());
	Set_User_Directory(previous.c_str());
	Options.ScrollRate = rate;
}


static void Load_Step(StepType const & step)
{
	Fill_Storage(step, "load", 1, 0);
}


// loadgems <TypeID>: puts a quarter of its capacity in gems, the second kind of Tiberium, into each of the player's objects of that type.
static void Loadgems_Step(StepType const & step)
{
	Fill_Storage(step, "loadgems", 4, 1);
}


static void Canrepair_Step(StepType const & step)
{
	BuildingClass const * building = Map[step.Argument_Cell()].Cell_Building();
	if (building != NULL) {
		DebugString("AUTOTEST   canrepair %s %d\n", building->Class->Name(), (int)building->Can_Repair());
	}
}


// candemolish <TypeID>: whether each of the player's objects of that type can be sold now, as the sell cursor asks.
static void Candemolish_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {DebugString("AUTOTEST   candemolish %s at %d,%d %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->Can_Demolish());});
}


static void Overpower_Step(StepType const & step)
{
	BuildingClass const * building = Map[step.Argument_Cell()].Cell_Building();
	if (building != NULL) {
		DebugString("AUTOTEST   overpower %s chargers %d overpowered %d powered %d\n", building->Class->Name(), building->Overpower_Level(), (int)building->IsOverpowered, (int)building->Is_Powered_On());
	}
}


static void Ruleanims_Step(StepType const &)
{
	auto name = [](AnimTypeClass const * type) { return type != NULL ? type->Name() : "-"; };
	DebugString("AUTOTEST   ruleanims MoveFlash %s InfantryExplode %s InfantryNuked %s FlamingInfantry %s IonBlast %s DropZoneAnim %s BarrelExplode %s money %d\n",
		name(Rule->MoveFlash), name(Rule->InfantryExplode), name(Rule->InfantryNuked), name(Rule->FlamingInfantry), name(Rule->IonBlast), name(Rule->FlareAnim), name(Rule->BarrelExplode), Rule->MPMoney);
}


// cloakcell <x> <y>: whether the cell carries the player's cloak generator mark.
static void Cloakcell_Step(StepType const & step)
{
	Cell const cell = step.Argument_Cell();
	DebugString("AUTOTEST   cloakcell %d,%d cloaked %d\n", cell.X, cell.Y, (int)Map[cell].Is_Cloaked(PlayerPtr));
}


static void Canfire_Step(StepType const & step)
{
	TechnoClass * target = Techno_Over_Cell(Cell(step.X, step.Y));
	for (int index = 0; target != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		// An open-topped passenger is limboed as it boards (gamemd limboes it before EnteredOpenTopped), so it still counts.
		if (techno->House == PlayerPtr && (!techno->IsInLimbo || techno->IsInOpenToppedTransport) && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			int const which = techno->What_Weapon_Should_I_Use(target);
			DebugString("AUTOTEST   canfire %s at %s: %d facing %d weapon %d fire %d visual %d sensed %d\n", techno->TClass->Name(), target->TClass->Name(), (int)techno->Can_Fire(target, 0), (int)techno->PrimaryFacing.Current().As_Facing(), which, (int)techno->Can_Fire(target, which), (int)target->Visual_Character(true, techno->House), (int)Map[target->Center_Coord()].Is_Sensed(techno->House));
			break;
		}
	}
}


// blast <Warhead|ion> x y: explodes that warhead (ion is the ion cannon warhead) on the centre of the cell, as a weapon impact does (Explosion_Damage,
// the call a wood low bridge takes its hit in). Strength is high enough that the bridge roll always passes.
static void Blast_Step(StepType const & step)
{
	// A ":amount" after the warhead name sets the damage at ground zero, 1000 otherwise.
	size_t const colon = step.Argument.find(':');
	std::string const warhead_name = step.Argument.substr(0, colon);
	int const blast_damage = colon == std::string::npos ? 1000 : std::atoi(step.Argument.c_str() + colon + 1);
	WarheadTypeClass const * warhead = stricmp(warhead_name.c_str(), "ion") == 0 ? Rule->IonCannonWarhead : WarheadTypeClass::From_Name(warhead_name.c_str());
	if (warhead != NULL) {
		// "deck" as a last word explodes it at deck height instead of floor height on a bridge cell.
		Coord coord = Map[Cell(step.X, step.Y)].Center_Coord();
		if (Word(step.Words, 5) == "deck" && Map[Cell(step.X, step.Y)].IsUnderBridge) {
			coord.Z += BRIDGE_LEPTON_HEIGHT;
		}
		if (Word(step.Words, 5) == "deck") {
			DebugString("AUTOTEST   blast %s at %d,%d z %d\n", warhead->Name(), step.X, step.Y, coord.Z);
		} else if (colon != std::string::npos) {
			DebugString("AUTOTEST   blast %s at %d,%d damage %d\n", warhead->Name(), step.X, step.Y, blast_damage);
		} else {
			DebugString("AUTOTEST   blast %s at %d,%d\n", warhead->Name(), step.X, step.Y);
		}
		Explosion_Damage(coord, blast_damage, NULL, warhead, false, NULL);
	} else {
		DebugString("AUTOTEST   blast %s: no such warhead\n", step.Argument.c_str());
	}
}


// detonate <Warhead>[:damage][@<FirerTypeID>] x y [area]: sets the warhead off on the cell at the object there, as the burst of a projectile
// of the first object of the firer's type on the map, or of no firer. area deals its area damage only.
static void Detonate_Step(StepType const & step)
{
	size_t const at = step.Argument.find('@');
	std::string const head = step.Argument.substr(0, at);
	size_t const colon = head.find(':');
	WarheadTypeClass const * const warhead = WarheadTypeClass::From_Name(head.substr(0, colon).c_str());
	int const damage = colon == std::string::npos ? 100 : std::atoi(head.c_str() + colon + 1);
	TechnoClass * firer = NULL;
	for (int index = 0; at != std::string::npos && index < Technos.Count() && firer == NULL; index++) {
		if (Is_Techno_On_Map_Named(Technos[index], step.Argument.substr(at + 1))) {
			firer = Technos[index];
		}
	}
	CellClass & cell = Map[Cell(step.X, step.Y)];
	AbstractClass * target = &cell;
	Coord where = cell.Center_Coord();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * const techno = Technos[index];
		if (techno->IsActive && !techno->IsInLimbo && techno->Strength > 0 && techno->Center_Coord().As_Cell() == Cell(step.X, step.Y)) {
			target = techno;
			where = techno->Center_Coord();
			break;
		}
	}
	if (warhead == NULL) {
		DebugString("AUTOTEST   detonate %s: no such warhead\n", step.Argument.c_str());
		return;
	}
	std::string const last = Word(step.Words, 5);
	where.Z += std::atoi(last.c_str());
	DebugString("AUTOTEST   detonate %s at %d,%d damage %d by %s on %s\n", warhead->Name(), step.X, step.Y, damage, firer != NULL ? firer->TClass->Name() : "-",
		target->As_TechnoClass() != NULL ? target->As_TechnoClass()->TClass->Name() : "the ground");
	Detonate_Warhead_At(where, target, warhead, damage, firer, firer != NULL ? firer->House : NULL, last != "area", warhead->IsBright);
}


static void Shake_Step(StepType const & step)
{
	WarheadTypeClass const * warhead = WarheadTypeClass::From_Name(step.Argument.c_str());
	if (warhead != NULL) {
		Map.ScreenX = warhead->ShakeXhi;
		Map.ScreenY = warhead->ShakeYhi;
	}
}


static void Screen_Step(StepType const &)
{
	DebugString("AUTOTEST   screen shake %d,%d frame %d\n", Map.ScreenX, Map.ScreenY, Frame);
}


// The first object the player owns that is on the map, not in limbo and not destroyed, or NULL. A kill step credits its kills to it.
static TechnoClass * First_Player_Object_Alive(void)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && techno->Strength > 0) {
			return(techno);
		}
	}
	return(NULL);
}


// Destroys the object with the C4 warhead, for the full strength it has, credited to the attacker (NULL for none).
static void Destroy_Techno(TechnoClass * techno, TechnoClass * attacker)
{
	int damage = techno->Strength;
	techno->Take_Damage(damage, 0, Rule->C4Warhead, attacker, true);
}


// kill <TypeID> [1]: destroys the computer's objects of the type with no attacker, or the player's with a 1.
static void Kill_Step(StepType const & step)
{
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		bool const player = techno->House == PlayerPtr;
		if (player == (step.X == 1) && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   kill %s at %d,%d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y);
			Destroy_Techno(techno, NULL);
		}
	}
}


// deleteinside <TypeID>: deletes every soldier, vehicle or aircraft of the type that is in limbo (a passenger, a tunnel occupant), whoever
// owns it, as a script or an effect that removes an object does, without killing it first.
static void Deleteinside_Step(StepType const & step)
{
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Foot() && techno->IsInLimbo && Is_Techno_Named(techno, step.Argument)) {
			DebugString("AUTOTEST   deleteinside %s of %s\n", techno->TClass->Name(), techno->House->Class->Name());
			techno->Delete_Me();
		}
	}
}


// sinkrow <TypeID>: logs whether each object of the type is sinking, the waterline row it keeps for drawing, and its sync check value.
static void Sinkrow_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (!techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			CRCEngine crc;
			techno->Compute_CRC(crc);
			DebugString("AUTOTEST   sinkrow %s sinking %d row %d crc %08X\n", techno->TClass->Name(), (int)techno->IsSinking, (int)techno->SinkingYOffset, (unsigned)crc());
		}
	}
}


// ironcurtain <TypeID> <frames>: puts each object of the type, whoever owns it, under an Iron Curtain for that many frames.
static void Ironcurtain_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (!techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   ironcurtain %s at %d,%d frames %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, step.X);
			techno->Iron_Curtain(step.X, techno->House, false);
		}
	}
}


// setlocal <index> <value>, setglobal <index> <value>: gives that scenario variable the number, as a trigger action would.
static void Set_Scenario_Variable(StepType const & step, bool global)
{
	int const index = step.Argument_Int();
	Scen->Set_Variable(global, index, step.X);
	DebugString("AUTOTEST   %s %d: %d\n", step.Command.c_str(), index, step.X);
}


// anger: logs each house's enemy, the frames between two of its teams and its anger at every other house.
static void Anger_Step(StepType const &)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & house = *Houses[index];
		std::string line;
		for (int other = 0; other < house.AngerNodes.Count(); other++) {
			line += " " + std::to_string(house.AngerNodes[other].House->HeapID) + "=" + std::to_string(house.AngerNodes[other].Level);
		}
		DebugString("AUTOTEST   anger of %d: enemy %d, team every %d,%s\n", index, (int)house.Enemy, house.Frames_Between_Teams(), line.c_str());
	}
}


// variables: logs every scenario variable that is not zero.
static void Variables_Step(StepType const &)
{
	std::string line;
	for (bool const is_global : {false, true}) {
		for (int index = 0; index < 0x10000; index++) {
			int value = 0;
			if (Scen->Fetch_Variable(is_global, index, value) && value != 0) {
				line += std::string(is_global ? " global " : " local ") + std::to_string(index) + "=" + std::to_string(value);
			}
		}
	}
	DebugString("AUTOTEST   variables:%s\n", line.empty() ? " none" : line.c_str());
}


// killhouse <House> [1|2|3] [TypeID...]: (an underscore stands for a space in the name) destroys the buildings (1), the units, infantry and aircraft (2) or everything (0, the default) that house owns, as a player's attack would. Kind 3 leaves out the objects on cells the player cannot see. The types named after the kind are spared.
static void Killhouse_Step(StepType const & step)
{
	HouseClass * victim = Named_House(step.Argument);
	int const kinds = step.X;
	TechnoClass * attacker = First_Player_Object_Alive();
	int killed = 0;
	for (int index = Technos.Count() - 1; victim != NULL && index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		bool const building = techno->What_Am_I() == RTTI_BUILDING;
		if (techno->House != victim || techno->IsInLimbo || techno->Strength <= 0) continue;
		if (kinds == 1 && !building) continue;
		if (kinds == 2 && building) continue;
		// A soldier killed by force while a temporal weapon holds him stays frozen at no strength and counts for his house, so he is left to that weapon.
		if (techno->What_Am_I() == RTTI_INFANTRY && techno->IsBeingWarpedOut) continue;
		// Kind 3 is a player's sweep: the units, infantry and aircraft on cells the player can see now.
		if (kinds == 3 && (building || !Map[techno->Get_Cell()].IsVisible[PlayerPtr])) continue;
		if (step.Words.size() > 4 && std::find(step.Words.begin() + 4, step.Words.end(), techno->TClass->Name()) != step.Words.end()) continue;
		Destroy_Techno(techno, attacker);
		killed++;
	}
	DebugString("AUTOTEST   killhouse %s %d: %d objects\n", step.Argument.c_str(), kinds, killed);
}


// killtag <Tag>: destroys every object that carries a tag of that type, with a player's object as the attacker.
static void Killtag_Step(StepType const & step)
{
	TechnoClass * attacker = First_Player_Object_Alive();
	int killed = 0;
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		if (techno->Tag == NULL || techno->Tag->Class == NULL || techno->IsInLimbo || techno->Strength <= 0) continue;
		if (stricmp(techno->Tag->Class->IniName, step.Argument.c_str()) != 0 && stricmp(techno->Tag->Class->GivenName, step.Argument.c_str()) != 0) continue;
		Destroy_Techno(techno, attacker);
		killed++;
	}
	DebugString("AUTOTEST   killtag %s: %d objects\n", step.Argument.c_str(), killed);
}


// price <TypeID>: what the player pays for one object of the type.
static void Price_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   price %s %d (listed %d)\n", type->Name(), type->Cost_Of(PlayerPtr), type->Raw_Cost());
	}
}


// buildtime <TypeID>: the build time, in game frames, of the player's first object of that type.
static void Buildtime_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House == PlayerPtr && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   buildtime %s %d\n", techno->TClass->Name(), techno->Time_To_Build());
			break;
		}
	}
}


// highcell: the highest cell on the map.
static void Highcell_Step(StepType const &)
{
	CellClass const * highest = NULL;
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			if (!Map.In_Radar(Cell(x, y))) continue;
			CellClass const * cell = &Map[Cell(x, y)];
			if (highest == NULL || cell->Height > highest->Height) highest = cell;
		}
	}
	if (highest != NULL) DebugString("AUTOTEST   highcell %d,%d height %d\n", highest->Fetch_CellID().X, highest->Fetch_CellID().Y, highest->Height);
}


// teamini <path>: reads the task forces, scripts, team types and AI triggers in that INI file, as a map's are read. An AI trigger stays
// off unless the file's [AITriggerTypesEnable] names it.
static void Teamini_Step(StepType const & step)
{
	CCINIClass ini;
	if (Load_Input_Ini("teamini", step.Argument, ini)) {
		TaskForceClass::Read_All(ini, SCOPE_LOCAL);
		ScriptTypeClass::Read_All(ini, SCOPE_LOCAL);
		TeamTypeClass::Read_All(ini, SCOPE_LOCAL);
		AITriggerTypeClass::Read_All(ini, SCOPE_LOCAL);
	}
}


// reinforce <TeamType> [<x> <y> [chrono]]: brings that team type on as a reinforcement for the player, as the trigger action does.
// With a cell it makes waypoint 90 that cell and brings the team there, by chronoshift when the word chrono follows (action 107).
static void Reinforce_Step(StepType const & step)
{
	TeamTypeClass * type = TeamTypeClass::From_Name(step.Argument.c_str());
	if (type != NULL) {
		type->House = PlayerPtr;
	}
	WAYPOINT waypoint = -1;
	if (step.Words.size() > 4) {
		waypoint = 90;
		Scen->Set_Waypoint(waypoint, Cell(step.X, step.Y));
	}
	bool const chrono = Word(step.Words, 5) == "chrono";
	bool const done = type != NULL && (chrono ? Do_Chrono_Reinforcements(type, waypoint) : Do_Reinforcements(type, waypoint));
	DebugString("AUTOTEST   reinforce %s%s: %d\n", step.Argument.c_str(), chrono ? " by chrono" : "", type != NULL ? (int)done : -1);
}


// runtrigger <TriggerType>: carries out the actions of that trigger type for its house, as if its events had all happened.
static void Runtrigger_Step(StepType const & step)
{
	TriggerTypeClass * type = TriggerTypeClass::From_Name(step.Argument.c_str());
	int ran = -1;
	if (type != NULL) {
		ran = 0;

		// The trigger the map made from the type, if any, is what actions that look at the objects it is attached to see.
		TriggerClass * trigger = NULL;
		for (int index = 0; index < Triggers.Count() && trigger == NULL; index++) {
			if (Triggers[index]->Class == type) trigger = Triggers[index];
		}
		for (TActionClass * action = type->FirstAction; action != NULL; action = action->Next) {
			(*action)(type->House, NULL, trigger, CELL_NONE);
			ran++;
		}
	}
	DebugString("AUTOTEST   runtrigger %s: %d actions\n", step.Argument.c_str(), ran);
}


// restart: asks for the Restart mission command, as the options menu does in a campaign.
static void Restart_Step(StepType const &)
{
	PlayerRestarts = true;
}


// detachlists on: turns on the detach check with the referrer list check, from this frame on.
// detachlists: logs the totals of the referrer list check so far.
static void Detachlists_Step(StepType const & step)
{
	if (step.Argument == "on") {
		Detach_Lists_Enable();
	} else {
		Detach_Lists_Report("AUTOTEST   ");
	}
}


// trackers: the counts of trigger types, tag types, events and actions, and whether the removal trackers list exactly them.
static void Trackers_Step(StepType const &)
{
	int listed = 0;
	for (int index = 0; index < EventActionPtrTracker.Count(); index++) {
		RTTIType const rtti = (RTTIType)EventActionPtrTracker[index]->RTTI;
		listed += (rtti == RTTI_TRIGGERTYPE || rtti == RTTI_EVENT || rtti == RTTI_ACTION);
	}
	int in_types = 0;
	for (int index = 0; index < AbstractTypePtrTracker.Count(); index++) {
		RTTIType const rtti = (RTTIType)AbstractTypePtrTracker[index]->RTTI;
		in_types += (rtti == RTTI_EVENT || rtti == RTTI_ACTION);
	}
	bool const exact = listed == EventActionPtrTracker.Count() && listed == TriggerTypes.Count() + Events.Count() + Actions.Count() && in_types == 0
		&& TriggerTypePtrTracker.Count() == TriggerTypes.Count() && TagTypePtrTracker.Count() == TagTypes.Count();
	DebugString("AUTOTEST   trackers trigger types %d tag types %d events %d actions %d, event and action tracker %d, events and actions in the type tracker %d: %s\n", TriggerTypes.Count(), TagTypes.Count(), Events.Count(), Actions.Count(), EventActionPtrTracker.Count(), in_types, exact ? "exact" : "WRONG");
}


// The name of the type at heap ID id, or none when the ID is outside the list.
template<class T>
static char const * Type_Name_At(DynamicVectorClass<T *> const & types, int id, char const * none)
{
	return(id >= 0 && id < types.Count() ? types[id]->Name() : none);
}


// triggers [all]: what the map's trigger system holds right now.
static void Triggers_Step(StepType const & step)
{
	bool const everything = step.Argument == "all";
	for (int index = 0; index < TriggerTypes.Count(); index++) {
		TriggerTypeClass const * type = TriggerTypes[index];
		int live = 0;
		int enabled = 0;
		for (int t = 0; t < Triggers.Count(); t++) {
			if (Triggers[t]->Class == type) {
				live++;
				if (Triggers[t]->Is_Enabled()) enabled++;
			}
		}
		if (!everything && enabled == 0) continue;
		int event_count = 0;
		for (TEventClass const * event = type->FirstEvent; event != NULL; event = event->Next) event_count++;
		int action_count = 0;
		for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) action_count++;
		std::string events;
		for (TEventClass const * event = type->FirstEvent; event != NULL; event = event->Next) {
			char text[160];
			std::snprintf(text, sizeof(text), " %d(%d", (int)event->Event, event->Data.Value);
			events += text;
			if (Event_Needs(event->Event) == NEED_HOUSE) {
				HouseClass const * owner = House_From_HousesType(event->Data.House);
				events += std::string("=") + (owner != NULL ? owner->Class->Name() : "NOHOUSE");
			}
			if (event->TechnoName[0] != '\0') events += std::string(" ") + event->TechnoName;
			NeedType const need = Event_Needs(event->Event);
			if (need == NEED_STRUCTURE) events += std::string(" ") + Type_Name_At(BuildingTypes, event->Data.Value, "NOSTRUCT");
			if (need == NEED_UNIT) events += std::string(" ") + Type_Name_At(UnitTypes, event->Data.Value, "NOUNIT");
			if (need == NEED_INFANTRY) events += std::string(" ") + Type_Name_At(InfantryTypes, event->Data.Value, "NOINFANTRY");
			if (need == NEED_AIRCRAFT) events += std::string(" ") + Type_Name_At(AircraftTypes, event->Data.Value, "NOAIRCRAFT");
			events += ")";
		}
		DebugString("AUTOTEST   trigger %s '%s' owner %s live %d enabled %d event count %d action count %d events:%s\n", (char const *)type->IniName, (char const *)type->GivenName, type->House != NULL ? type->House->Class->Name() : "NOHOUSE", live, enabled, event_count, action_count, events.c_str());
	}
	for (int index = 0; index < Tags.Count(); index++) {
		TagClass const * tag = Tags[index];
		std::string chain;
		for (TriggerClass const * trigger = tag->Trigger; trigger != NULL; trigger = trigger->LinkedTo) {
			chain += std::string(" ") + (trigger->Class != NULL ? (char const *)trigger->Class->GivenName : "?") + (trigger->Is_Enabled() ? "+" : "-");
		}
		DebugString("AUTOTEST   tag %s '%s' attached %d cell %d,%d chain:%s\n", tag->Class != NULL ? (char const *)tag->Class->IniName : "?", tag->Class != NULL ? (char const *)tag->Class->GivenName : "?", tag->AttachCount, tag->CellID.X, tag->CellID.Y, chain.c_str());
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->Tag != NULL) {
			DebugString("AUTOTEST   tagged %s of %s at %d,%d tag %s\n", techno->TClass->Name(), techno->House != NULL ? techno->House->Class->Name() : "?", techno->Get_Cell().X, techno->Get_Cell().Y, techno->Tag->Class != NULL ? (char const *)techno->Tag->Class->IniName : "?");
		}
	}
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			if (!Map.In_Radar(Cell(x, y))) continue;
			TagClass const * tag = Map[Cell(x, y)].Tag;
			if (tag != NULL) DebugString("AUTOTEST   tagged cell %d,%d tag %s\n", x, y, tag->Class != NULL ? (char const *)tag->Class->IniName : "none");
		}
	}
	for (int index = 0; index < SCEN_LOCAL_COUNT; index++) {
		if (Scen->LocalFlags[index].VariableName[0] != '\0' && Scen->LocalFlags[index].Value) DebugString("AUTOTEST   local %d %s is set\n", index, Scen->LocalFlags[index].VariableName);
	}
	for (int index = 0; index < SCEN_GLOBAL_COUNT; index++) {
		if (Scen->GlobalFlags[index].VariableName[0] != '\0' && Scen->GlobalFlags[index].Value) DebugString("AUTOTEST   global %d %s is set\n", index, Scen->GlobalFlags[index].VariableName);
	}
}


// planes: each aircraft on the map, its cell, mission and passenger count.
static void Planes_Step(StepType const &)
{
	for (int index = 0; index < Aircraft.Count(); index++) {
		AircraftClass const * plane = Aircraft[index];
		DebugString("AUTOTEST   plane %s cell %d,%d mission %s passengers %d\n", plane->Class->Name(), plane->Get_Cell().X, plane->Get_Cell().Y, MissionClass::Mission_Name(plane->Get_Mission()), plane->Cargo.How_Many());
	}
}


// inrange <TypeID>: whether each of the player's objects of that type has each other player object in primary weapon range.
static void Inrange_Step(StepType const & step)
{
	For_Techno_Pairs(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[](TechnoClass *, TechnoClass * target) {return(Is_Player_Object(target));},
		[](TechnoClass * techno, TechnoClass * target) {
			DebugString("AUTOTEST   inrange %s -> %s at %d leptons: %d fire error %d turret %d wants %d\n", techno->TClass->Name(), target->TClass->Name(), (int)(Point2D(techno->Center_Coord()) - Point2D(target->Center_Coord())).Length(), (int)techno->In_Range(target, 0), (int)techno->Can_Fire(target, 0), (int)techno->SecondaryFacing.Current().As_Dir256(), (int)techno->SecondaryFacing.Desired().As_Dir256());
		});
}


// elevation <TypeID>: the elevation range bonus each of the player's objects of that type has against each other one.
static void Elevation_Step(StepType const & step)
{
	For_Techno_Pairs(
		[&](TechnoClass * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass *, TechnoClass * target) {return(Is_Player_Object_Named(target, step.Argument));},
		[](TechnoClass * techno, TechnoClass * target) {
			DebugString("AUTOTEST   elevation %d,%d height %d -> %d,%d height %d bonus %d\n", techno->Get_Cell().X, techno->Get_Cell().Y, Map[techno->Get_Cell()].Height, target->Get_Cell().X, target->Get_Cell().Y, Map[target->Get_Cell()].Height, techno->Elevation_Range_Bonus(target));
		});
}


// types <prefix>: every structure type whose ID starts with the prefix.
static void Types_Step(StepType const & step)
{
	for (int index = 0; index < BuildingTypes.Count(); index++) {
		if (strnicmp(BuildingTypes[index]->Name(), step.Argument.c_str(), step.Argument.size()) == 0) {
			DebugString("AUTOTEST   type %d %s\n", index, BuildingTypes[index]->Name());
		}
	}
}


// Writes each type whose ID holds a comma, semicolon or space.
template<class T>
static void Note_Stray_Types(DynamicVectorClass<T *> const & types, char const * kind)
{
	for (int index = 0; index < types.Count(); index++) {
		if (std::strpbrk(types[index]->Name(), ",; ") != NULL) DebugString("AUTOTEST   stray %s %d %s\n", kind, index, types[index]->Name());
	}
}


// typecounts: how many types of each kind there are, and any whose ID is not a plain name (a list read as one name).
static void Typecounts_Step(StepType const &)
{
	DebugString("AUTOTEST   typecounts structures %d units %d infantry %d aircraft %d\n", BuildingTypes.Count(), UnitTypes.Count(), InfantryTypes.Count(), AircraftTypes.Count());
	Note_Stray_Types(BuildingTypes, "structure");
	Note_Stray_Types(UnitTypes, "unit");
	Note_Stray_Types(InfantryTypes, "infantry");
	Note_Stray_Types(AircraftTypes, "aircraft");
}


// capture <TypeID> x y [count] [control]: sends the player's objects of that type that are not already capturing into the structure on
// that cell, or only the first count of them, as a player who clicks the structure with one selected soldier does. A trailing
// "control" also orders the objects of a house the map marks PlayerControl=yes, as a player's click does.
static void Capture_Step(StepType const & step)
{
	int remaining = -1;
	bool control = false;
	for (size_t word = 5; word < step.Words.size(); word++) {
		if (stricmp(step.Words[word].c_str(), "control") == 0) {
			control = true;
		} else {
			remaining = std::atoi(step.Words[word].c_str());
		}
	}
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	DebugString("AUTOTEST capture %s -> %s\n", step.Argument.c_str(), building != NULL ? building->Class->Name() : "(none)");
	for (int index = 0; building != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		bool const ours = control ? Is_Player_Or_Control_Object(techno) : Is_Player_Object(techno);
		if (remaining != 0 && techno->Is_Foot() && ours && !techno->IsInLimbo && techno->Get_Mission() != MISSION_CAPTURE && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			remaining--;
			techno->Assign_Mission(MISSION_CAPTURE);
			techno->Assign_Destination(building);
		}
	}
}


// aiscan: each foot object no player owns, with its mission, queued mission, team, the target it holds,
// the target its range scan picks now, and the nearest player object with whether that object is in its
// weapon range and can be fired at, and the mission-level flags a threat check reads.
static void Aiscan_Step(StepType const &)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr || techno->IsInLimbo || !techno->Is_Foot()) continue;
		FootClass * foot = static_cast<FootClass *>(techno);
		ObjectClass const * tarobject = dynamic_cast<ObjectClass const *>(techno->TarCom);
		bool const tarcell = techno->TarCom != NULL && tarobject == NULL;
		// A scan clears IsScanLimited when it finds nothing. Restoring the flag keeps the dump from changing the unit's
		// state or the scan that follows.
		bool const scan_limited = foot->IsScanLimited;
		AbstractClass * scan = techno->Greatest_Threat(THREAT_RANGE, techno->Center_Coord(), false);
		foot->IsScanLimited = scan_limited;
		ObjectClass const * scanobject = dynamic_cast<ObjectClass const *>(scan);
		Cell const scancell = Cell_Or_None(scan);
		TechnoClass * nearest = NULL;
		int nearest_dist = 0;
		for (int other = 0; other < Technos.Count(); other++) {
			TechnoClass * target = Technos[other];
			if (target->House != PlayerPtr || target->IsInLimbo) continue;
			int const dist = (int)(Point2D(techno->Center_Coord()) - Point2D(target->Center_Coord())).Length();
			if (nearest == NULL || dist < nearest_dist) {
				nearest = target;
				nearest_dist = dist;
			}
		}
		int inrange = -1;
		int fire = -1;
		int nothreat = -1;
		int locked = -1;
		if (nearest != NULL) {
			int const weapon = techno->What_Weapon_Should_I_Use(nearest);
			inrange = (int)techno->In_Range(nearest, weapon);
			fire = (int)techno->Can_Fire(nearest, weapon);
			nothreat = (int)nearest->Current_Mission_Control().IsNoThreat;
			locked = (int)nearest->IsLocked;
		}
		AbstractClass * home = techno->ArchiveTarget;
		Coord const home_coord = home != NULL ? home->Center_Coord() : techno->Center_Coord();
		AbstractClass * area = techno->Greatest_Threat(THREAT_AREA, home_coord, false);
		foot->IsScanLimited = scan_limited;
		ObjectClass const * areaobject = dynamic_cast<ObjectClass const *>(area);
		Cell const areacell = Cell_Or_None(area);
		Cell const homecell = Cell_Or_None(home);
		DebugString("AUTOTEST   aiscan %s of %s cell %d,%d mission %s queued %d team %s tarcom %s tarcell %d,%d scan %s scancell %d,%d passive %d slave %d near %s dist %d inrange %d fire %d nearnothreat %d nearlocked %d home %d,%d navcom %d firing %d area %s areacell %d,%d\n",
			techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()), (int)foot->MissionQueue,
			foot->Team != NULL ? foot->Team->Class->Name() : "-", tarobject != NULL ? tarobject->Class_Of()->Name() : (tarcell ? "cell" : "-"),
			techno->TarCom != NULL ? techno->TarCom->Center_Coord().As_Cell().X : -1, techno->TarCom != NULL ? techno->TarCom->Center_Coord().As_Cell().Y : -1,
			scanobject != NULL ? scanobject->Class_Of()->Name() : (scan != NULL ? "cell" : "-"), scancell.X, scancell.Y,
			(int)techno->TClass->IsCanPassiveAquire, (int)(techno->SlaveOwner != NULL), nearest != NULL ? nearest->TClass->Name() : "-", nearest_dist, inrange, fire, nothreat, locked,
			homecell.X, homecell.Y, (int)(foot->NavCom != NULL), (int)foot->IsFiring,
			areaobject != NULL ? areaobject->Class_Of()->Name() : (area != NULL ? "cell" : "-"), areacell.X, areacell.Y);
	}
}


// lockscan: each object outside limbo whose IsLocked flag is clear, whoever owns it, with its cell, whether that cell
// is in the local radar now (a flag that stayed clear there would be stale), its mission and its strength.
static void Lockscan_Step(StepType const &)
{
	int unlocked = 0;
	int stale = 0;
	For_Technos(
		[&](TechnoClass const * techno) {return(!techno->IsInLimbo && !techno->IsLocked);},
		[&](TechnoClass const * techno) {
			bool const inlocal = Map.In_Local_Radar(techno->PositionCell);
			unlocked++;
			stale += (int)inlocal;
			DebugString("AUTOTEST   lockscan %s of %s cell %d,%d mission %s inlocal %d strength %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()), (int)inlocal, (int)techno->Strength);
		});
	DebugString("AUTOTEST   lockscan frame %d unlocked %d stale %d\n", (int)Frame, unlocked, stale);
}


// gattling <TypeID>: the state a gattling structure's draw and fire code read, for each object of that type.
static void Gattling_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			Cell const tar = Cell_Or_None(techno->TarCom);
			int const aim = techno->TarCom != NULL && techno->RTTI == RTTI_BUILDING ? (int)static_cast<BuildingClass const *>(techno)->Aim_Direction(techno->TarCom).As_Int() : -1;
			int const center = techno->TarCom != NULL ? (int)::Direction(techno->Center_Coord(), techno->TarCom->Center_Coord()).As_Int() : -1;
			int const fire = techno->RTTI == RTTI_BUILDING && techno->TarCom != NULL ? (int)static_cast<BuildingClass const *>(techno)->Can_Fire(techno->TarCom, 0) : -1;
			int turret_frames = -1;
			int barrel_frames = -1;
			if (techno->RTTI == RTTI_BUILDING) {
				BuildingTypeClass const * btype = static_cast<BuildingClass const *>(techno)->Class;
				turret_frames = btype->AuxVoxel.MotLib != NULL ? btype->AuxVoxel.MotLib->Get_Frame_Count() : -1;
				barrel_frames = btype->AuxVoxel2.MotLib != NULL ? btype->AuxVoxel2.MotLib->Get_Frame_Count() : -1;
			}
			DebugString("AUTOTEST   gattling %s of %s cell %d,%d mission %s facing %d desired %d dir32 %d aim %d center %d fire %d pitch %d spin %d stage %d frame %d target %d,%d at %d hva %d %d\n",
				techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()),
				(int)techno->PrimaryFacing.Current().As_Int(), (int)techno->PrimaryFacing.Desired().As_Int(), (int)techno->PrimaryFacing.Current().As_Dir32(), aim, center, fire,
				(int)techno->BarrelPitch.Current().As_Int(), techno->GattlingValue, techno->CurrentGattlingStage, techno->TurretAnimFrame, tar.X, tar.Y, (int)Frame, turret_frames, barrel_frames);
			Coord const turret = techno->Turret_Coord();
			Coord const lead = techno->Predict_Target_Coord();
			DebugString("AUTOTEST   barrelstate %s barrel desired %d current %d center z %d tarz %d turret %d,%d,%d lead %d,%d,%d\n",
				techno->TClass->Name(), (int)techno->BarrelPitch.Desired().As_Int(), (int)techno->BarrelPitch.Current().As_Int(), techno->Center_Coord().Z,
				techno->TarCom != NULL ? techno->TarCom->Center_Coord().Z : -1, turret.X, turret.Y, turret.Z, lead.X, lead.Y, lead.Z);
		});
}


// animlog <TypeID>: the animation state of each object of that type, whoever owns it. The body draws the voxel frame
// TotalFramesWalked modulo its frame count (UnitClass::Unit_Draw_Voxel, AircraftClass::Draw_It), the turret animates from its facing and
// TurretAnimFrame, and a DiskLaser ring is drawn while DiskLaser is active.
static void Animlog_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			FootClass const * foot = techno->Is_Foot() ? static_cast<FootClass const *>(techno) : NULL;
			int const walked = foot != NULL ? foot->TotalFramesWalked : -1;
			int body_frames = -1;
			int secondary = -1;
			int secondary_desired = -1;
			if (techno->RTTI == RTTI_UNIT) {
				UnitClass const * vehicle = static_cast<UnitClass const *>(techno);
				body_frames = vehicle->Class->Voxel.MotLib != NULL ? vehicle->Class->Voxel.MotLib->Get_Frame_Count() : -1;
				secondary = (int)vehicle->SecondaryFacing.Current().As_Int();
				secondary_desired = (int)vehicle->SecondaryFacing.Desired().As_Int();
			} else if (techno->RTTI == RTTI_AIRCRAFT) {
				AircraftClass const * aircraft = static_cast<AircraftClass const *>(techno);
				body_frames = aircraft->Class->Voxel.MotLib != NULL ? aircraft->Class->Voxel.MotLib->Get_Frame_Count() : -1;
			}
			int const body_frame = body_frames > 0 && walked >= 0 ? walked % body_frames : -1;
			ObjectClass const * tarobject = dynamic_cast<ObjectClass const *>(techno->TarCom);
			char tar[48] = "none";
			if (tarobject != NULL) {
				std::snprintf(tar, sizeof(tar), "object %s", tarobject->Class_Of()->Name());
			} else if (techno->TarCom != NULL) {
				Cell const cell = techno->TarCom->Center_Coord().As_Cell();
				std::snprintf(tar, sizeof(tar), "cell %d,%d", cell.X, cell.Y);
			}
			bool const moving = foot != NULL && foot->Locomotion != NULL && foot->Locomotion->Is_Moving();
			bool const moving_now = foot != NULL && foot->Locomotion != NULL && foot->Locomotion->Is_Moving_Now();
			DebugString("AUTOTEST   anim %s of %s frame %d cell %d,%d mission %s walked %d body %d/%d turretframe %d secondary %d desired %d primary %d moving %d now %d firing %d target %s laser %d height %d strength %d\n",
				techno->TClass->Name(), techno->House->Class->Name(), (int)Frame, techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()),
				walked, body_frame, body_frames, techno->TurretAnimFrame, secondary, secondary_desired, (int)techno->PrimaryFacing.Current().As_Int(),
				(int)moving, (int)moving_now, foot != NULL ? (int)foot->IsFiring : -1, tar, (int)techno->DiskLaser.Is_Active(), foot != NULL ? foot->HeightAGL : -1, (int)techno->Strength);
		});
}


// The window pixel the clickable list of the last render draws an object at, or -1,-1 when the list does not hold it.
static Point2D Clickable_Window_Pixel(ObjectClass const * object)
{
	for (Tactical::Selectable const & entry : Tactical::SelectableObjects) {
		if (entry.Object == object) {
			return(View_To_Screen_Point(entry.Position - Point2D(TacticalMap->TacPixelX, TacticalMap->TacPixelY)));
		}
	}
	return(Point2D(-1, -1));
}


// windowobject <TypeID>: windowclick at the pixel the first listed object of that type the player owns is drawn at.
static void Windowobject_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		Point2D const window = Is_Player_Object_Named(techno, step.Argument) ? Clickable_Window_Pixel(techno) : Point2D(-1, -1);
		if (window != Point2D(-1, -1)) {
			StepType at = step;
			at.Argument = std::to_string(window.X);
			at.X = window.Y;
			DebugString("AUTOTEST   windowobject %s at window %d,%d\n", techno->TClass->Name(), window.X, window.Y);
			Window_Click(at, 1);
			return;
		}
	}
	DebugString("AUTOTEST   windowobject %s: none listed\n", step.Argument.c_str());
}


// pickable <TypeID>: each object of that type the player owns, and whether the clickable list
// holds it. The list is the one the last render built, which the on-screen type select reads.
static void Pickable_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Player_Object_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			Point2D const window = Clickable_Window_Pixel(techno);
			bool const listed = window != Point2D(-1, -1);
			DebugString("AUTOTEST   pickable %s cell %d,%d selected %d listed %d window %d,%d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->IsSelected, (int)listed, window.X, window.Y);
		});
}


// helptext <id>: the tooltip text the map gives for the mouse position now, as the tooltip manager asks for it.
static void Helptext_Step(StepType const & step)
{
	char const * text = Map.Help_Text(step.Argument_Int());
	DebugString("AUTOTEST   helptext %d: %s\n", step.Argument_Int(), text != NULL ? text : "(none)");
}


// sidebarstate: the classic sidebar's own state: the tab shown, whether the radar is up, the credits readout, and each
// strip's scroll position, cameo count, building flag, flashing cameo and the disabled state of its tab and arrows.
static void Sidebarstate_Step(StepType const &)
{
	DebugString("AUTOTEST   sidebarstate tab %d radar active %d existing %d tactical %d credits shown %d wanted %d\n", Map.ActiveTab,
		(int)Map.Is_Radar_Active(), (int)Map.Is_Radar_Existing(), (int)Map.Is_Radar_Tactical(), Map.Credits.Current, Map.Credits.Credits);
	for (int column = 0; column < SidebarClass::COLUMNS; column++) {
		SidebarClass::StripClass const & strip = Map.Column[column];
		DebugString("AUTOTEST   sidebarstate strip %d count %d top %d slid %d scrolling %d building %d flasher %u tab disabled %d up disabled %d down disabled %d\n", column, strip.BuildableCount, strip.TopIndex,
			strip.Slid, (int)strip.IsScrolling, (int)strip.IsBuilding, strip.Flasher, (int)Map.TabButton[column].Is_Disabled(),
			(int)SidebarClass::StripClass::UpButton[column].Is_Disabled(), (int)SidebarClass::StripClass::DownButton[column].Is_Disabled());
	}
}


// powerbar: the pips of each colour the power bar shows now, with the player's power and drain. The pips step toward
// their level on the system clock, so a test reads them only well after the power last changed.
static void Powerbar_Step(StepType const &)
{
	int green = 0;
	int yellow = 0;
	int red = 0;
	Map.Shown_Pips(green, yellow, red);
	DebugString("AUTOTEST   powerbar pips %d %d %d power %d drain %d\n", green, yellow, red, PlayerPtr->Power, PlayerPtr->Drain);
}


// A tooltip text with each line break shown as a bar, so a log line holds the whole text.
static std::string One_Line_Text(char const * text)
{
	std::string line = text != NULL ? text : "(none)";
	std::replace(line.begin(), line.end(), '\n', '|');
	return(line);
}


// tooltip, tooltip <x> <y> or tooltip <part>: brings up the tooltip of the region at that window pixel, or at the centre of
// a part of the modern build panel that panelparts names, as a rested pointer does, and writes its gadget id, region and
// text, then the box the manager placed it in, in frame pixels. Writes `none` where no tooltip region lies. The tooltip stays
// up, for hudtexts to list, until a tooltip step with no argument takes it down.
static void Tooltip_Step(StepType const & step)
{
	if (ToolTips == NULL) {
		return;
	}
	if (step.Argument.empty()) {
		ToolTips->Reset_Current();
		DebugString("AUTOTEST   tooltip cleared\n");
		return;
	}
	Point2D point(0, 0);
	std::string label = step.Argument + "," + std::to_string(step.X);
	if (std::isdigit((unsigned char)step.Argument[0])) {
		point = Point2D(step.Argument_Int(), step.X);
		Window_Point_To_Game(point);
	} else {
		label = step.Argument;
		bool found = false;
		for (PanelPart const & part : Pointer_Parts()) {
			if (part.Name == step.Argument) {
				point = Point2D(part.Box.X + part.Box.Width / 2, part.Box.Y + part.Box.Height / 2);
				found = true;
				break;
			}
		}
		if (!found) {
			DebugString("AUTOTEST   tooltip %s: no such part\n", label.c_str());
			return;
		}
	}
	Point2D panel_point = Hud_Panel_Input_Point(point);
	ToolTip const * const tip = ToolTips->Find_From_Pos(panel_point);
	if (tip == NULL || !ToolTips->Show_At(point)) {
		ToolTips->Reset_Current();
		DebugString("AUTOTEST   tooltip %s none\n", label.c_str());
		return;
	}
	ToolTipText const * const shown = ToolTips->Current();
	// The manager places the box in the panel's own place; a moved or scaled panel shows it elsewhere.
	Rect const box = Hud_Tooltip_Shown_Rect(tip->ID, Rect(shown->Pos.X, shown->Pos.Y, shown->TextWidth, shown->TextHeight));
	DebugString("AUTOTEST   tooltip %s id %u region %d,%d %dx%d text '%s' box %d,%d %dx%d\n", label.c_str(), tip->ID,
		tip->Region.X, tip->Region.Y, tip->Region.Width, tip->Region.Height, One_Line_Text(shown->Text).c_str(),
		box.X, box.Y, box.Width, box.Height);
}


// tooltips: every tooltip region the manager holds, in the order they were added, with the text each gives now.
static void Tooltips_Step(StepType const &)
{
	int const count = ToolTips != NULL ? ToolTips->Get_Count() : 0;
	for (int index = 0; index < count; index++) {
		ToolTip const * const tip = ToolTips->Get_Entry(index);
		char const * const text = tip->Text == 0 ? ToolTips->ToolTip_Text(tip->ID) : Fetch_String(tip->Text);
		DebugString("AUTOTEST   tooltips id %u region %d,%d %dx%d text '%s'\n", tip->ID, tip->Region.X, tip->Region.Y, tip->Region.Width, tip->Region.Height, One_Line_Text(text).c_str());
	}
	DebugString("AUTOTEST   tooltips %d\n", count);
}


// cellpixel x y: the window pixel of the centre of that cell under the current view, for windowclick.
static void Cellpixel_Step(StepType const & step)
{
	Point2D const window = Cell_Window_Pixel(step.Argument_Cell());
	DebugString("AUTOTEST   cellpixel %d,%d at window %d,%d\n", step.Argument_Int(), step.X, window.X, window.Y);
}


// previewcell x y: the overlay on that cell with its RadarColor, and the two pixels the cell gets on a map preview drawn now.
static void Previewcell_Step(StepType const & step)
{
	CellClass const & cell = Map[step.Argument_Cell()];
	OverlayTypeClass const * overlay = cell.Overlay != OVERLAY_NONE ? OverlayTypes[cell.Overlay] : NULL;
	RGBClass const radarcolor = overlay != NULL ? overlay->RadarColor : RGBClass(0, 0, 0);
	int lowcolor;
	int highcolor;
	MapPreviewClass::Cell_Preview_Colors(cell, lowcolor, highcolor);
	RGBClass const low = DSurface::Deconstruct_Hicolor_Pixel(lowcolor);
	RGBClass const high = DSurface::Deconstruct_Hicolor_Pixel(highcolor);
	DebugString("AUTOTEST   previewcell %d,%d overlay %s data %d radarcolor %d,%d,%d pixels %d,%d,%d %d,%d,%d\n", step.Argument_Int(), step.X,
		overlay != NULL ? overlay->Name() : "-", (int)cell.OverlayData, radarcolor.Get_Red(), radarcolor.Get_Green(), radarcolor.Get_Blue(),
		low.Get_Red(), low.Get_Green(), low.Get_Blue(), high.Get_Red(), high.Get_Green(), high.Get_Blue());
}


// radarcell x y: the overlay on that cell and the colour the in-game radar gives the cell.
static void Radarcell_Step(StepType const & step)
{
	CellClass const & cell = Map[step.Argument_Cell()];
	RGBClass const color = cell.Cell_Color();
	DebugString("AUTOTEST   radarcell %d,%d overlay %s data %d color %d,%d,%d\n", step.Argument_Int(), step.X,
		cell.Overlay != OVERLAY_NONE ? OverlayTypes[cell.Overlay]->Name() : "-", (int)cell.OverlayData, color.Get_Red(), color.Get_Green(), color.Get_Blue());
}


// overlayradarcolors: each overlay type that sets a RadarColor, and how many do.
static void Overlayradarcolors_Step(StepType const &)
{
	int count = 0;
	for (int index = 0; index < OverlayTypes.Count(); index++) {
		RGBClass const & color = OverlayTypes[index]->RadarColor;
		if (color.Get_Red() != 0 || color.Get_Green() != 0 || color.Get_Blue() != 0) {
			DebugString("AUTOTEST   overlayradarcolor %s %d,%d,%d\n", OverlayTypes[index]->Name(), color.Get_Red(), color.Get_Green(), color.Get_Blue());
			count++;
		}
	}
	DebugString("AUTOTEST   overlayradarcolors %d of %d\n", count, OverlayTypes.Count());
}


// The software's tile layer, or NULL with a line in the log when there is none or it misses draws the GPU made.
static Surface * Software_Tile_Layer(std::string const & step)
{
	Surface * const tiles = (MapTileSurface != NULL) ? MapTileSurface : TileSurface;
	if (TacticalMap == NULL || tiles == NULL) {
		DebugString("AUTOTEST %s FAILED no map view\n", step.c_str());
		return(NULL);
	}
	if (!GpuLayer_Software_Is_Whole()) {
		DebugString("AUTOTEST %s FAILED only the GPU holds the tile layer; run layerkeep 1 first\n", step.c_str());
		return(NULL);
	}
	return(tiles);
}


// shroudholes <name>: logs how many cells of the map view lie in solid shroud (the cell and those of its eight neighbours that
// are on the map fully shrouded for the player) and how many of them show ground in the cached tile layer through
// their corners or across the seams with their neighbours, which the shroud should cover in black.
// The tile layer holds the same picture whichever way it was drawn, so this sees shroud missing from both a strip and a full draw.
static void Shroudholes_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : step.Argument;
	Surface const * const tiles = Software_Tile_Layer("shroudholes " + name);
	if (tiles == NULL) {
		return;
	}
	auto solid = [](Cell const & cell) {
		for (int dy = -1; dy <= 1; dy++) {
			for (int dx = -1; dx <= 1; dx++) {
				Cell const next = cell + Cell(dx, dy);
				if (Map.In_Radar(next) && TacticalMap->Cell_Shadow(next, false, PlayerPtr) != -2) {
					return(false);
				}
			}
		}
		return(true);
	};
	int shrouded = 0;
	int open = 0;
	int left = TacticalRect.Width, right = -1, top = TacticalRect.Height, bottom = -1;
	Map.Reset_Iterator();
	for (CellClass const * cellptr = Map.Iterate(); cellptr != NULL; cellptr = Map.Iterate()) {
		Cell const cell = cellptr->Fetch_CellID();
		Point2D pixel;
		TacticalMap->Coord_To_Pixel(Coord_Whole(Coord(cell)), pixel);
		// The middle of the flat diamond that Draw_Shroud covers for the cell.
		Point2D const middle(pixel.X, pixel.Y + ISO_TILE_PIXEL_H / 2);
		if (middle.X < 0 || middle.Y < 0 || middle.X >= TacticalRect.Width || middle.Y >= TacticalRect.Height || !Map.In_Radar(cell) || !solid(cell)) {
			continue;
		}
		shrouded++;
		// A column through the cell's top and bottom corners and rows through its side corners, reaching half a cell into the
		// neighbours, which are shrouded too or off the map: a seam between the cell and its neighbour shows there.
		auto ground = [&](int x, int y) {
			return(x >= 0 && y >= 0 && x < TacticalRect.Width && y < TacticalRect.Height && tiles->Get_Pixel(Point2D(x, y) + TacticalRect.Top_Left()) != 0);
		};
		bool bare = false;
		for (int y = pixel.Y - ISO_TILE_PIXEL_H / 2; y < pixel.Y + ISO_TILE_PIXEL_H * 3 / 2 && !bare; y++) {
			bare = ground(pixel.X, y);
		}
		for (int row : { pixel.Y, middle.Y }) {
			for (int x = pixel.X - ISO_TILE_PIXEL_W * 3 / 4; x <= pixel.X + ISO_TILE_PIXEL_W * 3 / 4 && !bare; x++) {
				bare = ground(x, row);
			}
		}
		if (bare) {
			open++;
			left = std::min(left, middle.X);
			right = std::max(right, middle.X);
			top = std::min(top, middle.Y);
			bottom = std::max(bottom, middle.Y);
		}
	}
	// The cells under the view's top corners, in leptons over 256, show how far the view reaches past the map's cells.
	Point2D const topleft = TacticalMap->Pixel_To_Lepton(Point2D(TacticalMap->TacPixelX, TacticalMap->TacPixelY));
	Point2D const topright = TacticalMap->Pixel_To_Lepton(Point2D(TacticalMap->TacPixelX + TacticalRect.Width, TacticalMap->TacPixelY));
	DebugString("AUTOTEST shroudholes %s shrouded %d open %d corners %.1f,%.1f %.1f,%.1f\n", name.c_str(), shrouded, open,
		topleft.X / 256.0, topleft.Y / 256.0, topright.X / 256.0, topright.Y / 256.0);
	if (open != 0) {
		DebugString("AUTOTEST   shroudholes %s open cells lie in x %d-%d y %d-%d of the view\n", name.c_str(), left, right, top, bottom);
	}
}


// The colour layerpaint fills the tile layer with, a magenta no ground picture holds.
static int const LAYER_PAINT = 0xF81F;


// Where the view lay when layerpaint filled the tile layer, in map pixels.
static Point2D _LayerPaintedAt;


// Where the view lay when the tile layer was last drawn. A mission can have moved it since.
static Point2D Layer_Drawn_At(void)
{
	return(Point2D(TacticalMap->TacPixelX, TacticalMap->TacPixelY) + TacticalMap->Drawn_Picture_Offset());
}


// layerpaint: fills the tile layer with magenta, so that layerpainted finds what the next draws leave undrawn.
static void Layerpaint_Step(StepType const &)
{
	if (Surface * const tiles = Software_Tile_Layer("layerpaint")) {
		tiles->Fill_Rect(TacticalRect, LAYER_PAINT);
		_LayerPaintedAt = Layer_Drawn_At();
		DebugString("AUTOTEST   layerpaint\n");
	}
}


// layerpainted <name>: looks at the part of the map view that came into it since layerpaint, which the draws since then had
// to cover, and logs how many of its pixels still hold the paint, the rectangle they lie in and the first of them.
static void Layerpainted_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : step.Argument;
	Surface * const tiles = Software_Tile_Layer("layerpainted " + name);
	if (tiles == NULL) {
		return;
	}
	Point2D const moved = _LayerPaintedAt - Layer_Drawn_At();
	Rect const kept(moved.X, moved.Y, TacticalRect.Width, TacticalRect.Height);
	int looked = 0;
	int painted = 0;
	Point2D first;
	Point2D least(TacticalRect.Width, TacticalRect.Height);
	Point2D most;
	for (int y = 0; y < TacticalRect.Height; y++) {
		for (int x = 0; x < TacticalRect.Width; x++) {
			if (kept.Is_Point_Within(Point2D(x, y))) {
				continue;
			}
			looked++;
			if ((tiles->Get_Pixel(Point2D(x, y) + TacticalRect.Top_Left()) & 0xFFFF) == LAYER_PAINT) {
				if (painted++ == 0) {
					first = Point2D(x, y);
				}
				least = Point2D(std::min(least.X, x), std::min(least.Y, y));
				most = Point2D(std::max(most.X, x), std::max(most.Y, y));
			}
		}
	}
	DebugString("AUTOTEST layerpainted %s moved %d,%d new pixels %d undrawn %d", name.c_str(), -moved.X, -moved.Y, looked, painted);
	if (painted != 0) {
		DebugString(" within %dx%d at %d,%d first %d,%d", most.X - least.X + 1, most.Y - least.Y + 1, least.X, least.Y, first.X, first.Y);
	}
	DebugString("\n");
}


// dirtyarea <x> <y> <w> <h>: asks for that rectangle of the map view to be redrawn into the tile layer, in view pixels as the last
// drawn frame placed them, as a change to the ground there does.
static void Dirtyarea_Step(StepType const & step)
{
	Rect const area(Number(step.Words, 2, 0), Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0));
	TacticalMap->Add_Dirty_Area(area, false);
	DebugString("AUTOTEST   dirtyarea %d,%d %dx%d\n", area.X, area.Y, area.Width, area.Height);
}


// tilecheck [tile ...]: logs how the map's tiles stand once it is loaded: the cells the playing area holds, how many of
// them hold a tile type with no artwork, how many the map lets ice grow on, and whether the theater's ice behavior is
// on. Each tile number after the command also gets the count of cells that hold it. A map tile that was rewritten
// during the load shows as a change in those counts.
static void Tilecheck_Step(StepType const & step)
{
	std::map<int, int> counts;
	int cells = 0;
	int imageless = 0;
	int ice_flagged = 0;
	Map.Reset_Iterator();
	for (CellClass const * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		cells++;
		counts[(int)cell->ITType]++;
		if (cell->ITType != ISOTILE_NONE && cell->ITType < IsometricTileTypes.Count() && IsometricTileTypes[cell->ITType]->Get_Image_Data() == NULL) {
			imageless++;
		}
		if (cell->IsIceGrowthAllowed) {
			ice_flagged++;
		}
	}
	DebugString("AUTOTEST   tilecheck cells %d imageless %d ice-flagged %d ice-behavior %d tile-types %d\n", cells, imageless, ice_flagged,
		(int)TheaterClass::As_Reference(Scen->Theater).IsIceGrowth, IsometricTileTypes.Count());
	for (std::size_t word = 2; word < step.Words.size(); word++) {
		int const tile = std::atoi(step.Words[word].c_str());
		DebugString("AUTOTEST   tilecheck tile %d cells %d\n", tile, counts[tile]);
	}
}


// settile <x> <y> <tile> [ice]: gives the cell that tile, sub-tile 0, and works out the cell's attributes again. With ice,
// the cell is also one the map lets ice grow on.
static void Settile_Step(StepType const & step)
{
	CellClass & cell = Map[step.Argument_Cell()];
	std::vector<std::string> const & words = step.Words;
	if (words.size() < 5) {
		DebugString("AUTOTEST   settile needs x y tile\n");
		return;
	}
	int const tile = std::atoi(words[4].c_str());
	if (tile < 0 || tile >= IsometricTileTypes.Count()) {
		DebugString("AUTOTEST   settile %d: no such tile\n", tile);
		return;
	}
	cell.ITType = (IsometricTileType)tile;
	cell.SubTile = 0;
	cell.IsIceGrowthAllowed = words.size() > 5 && words[5] == "ice";
	cell.Recalc_Attributes();
	DebugString("AUTOTEST   settile %d,%d tile %d ice %d\n", step.Argument_Int(), step.X, tile, (int)cell.IsIceGrowthAllowed);
}


// hoverat x y: moves the pointer to the centre pixel of that cell, as windowmove does, so the object there hovers from the next frame.
static void Hoverat_Step(StepType const & step)
{
	Point2D const window = Cell_Window_Pixel(step.Argument_Cell());
	Move_Pointer(window.X, window.Y);
	DebugString("AUTOTEST   hoverat %d,%d pointer %d,%d\n", step.Argument_Int(), step.X, window.X, window.Y);
}


// pips <TypeID> x y: the inputs of the occupant-pip gate for the building of that type on that cell, and whether the pointer hovers it.
static void Pips_Step(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	if (building == NULL || stricmp(building->Class->Name(), step.Argument.c_str()) != 0) {
		DebugString("AUTOTEST   pips %s at %d,%d: no such building\n", step.Argument.c_str(), step.X, step.Y);
	} else {
		bool const visible = building->Pips_Visible_To_Player();
		bool const occupant_pips = visible && building->Class->IsShowOccupantPips && building->Class->MaxNumberOccupants > 0;
		DebugString("AUTOTEST   pips %s at %d,%d house %s passive %d allied %d pipsforall %d canoccupy %d showpips %d max %d occupants %d hover %d selected %d visible %d occupant pips %d\n",
			building->Class->Name(), step.X, step.Y, building->House->Class->Name(), (int)building->House->Class->IsMultiplayPassive,
			(int)(building->House->Shares_View_With(PlayerPtr) || building->SpiedBy[PlayerPtr]), (int)building->TClass->IsPipsDrawForAll,
			(int)building->Class->IsCanBeOccupied, (int)building->Class->IsShowOccupantPips, building->Class->MaxNumberOccupants,
			building->Occupants.Count(), (int)(Map.HoverObject == building), (int)building->IsSelected, (int)visible, (int)occupant_pips);
	}
}


// pickat x y: the object a click at that window pixel would pick, and the cell under it. Selection is left alone.
static void Pickat_Step(StepType const & step)
{
	Point2D const view = Screen_To_View_Point(Point2D(step.Argument_Int(), step.X));
	ObjectClass * object = TacticalMap->Get_Selectable_Object(view);
	Cell const cell = TacticalMap->Pixel_To_Cell(view + TacticalRect.Top_Left());
	DebugString("AUTOTEST   pickat %d,%d picks %s cell %d,%d\n", step.Argument_Int(), step.X,
		object != NULL ? object->Class_Of()->Name() : "-", cell.X, cell.Y);
}


// rallyof <TypeID>: the rally point (ArchiveTarget) of each of the player's structures of that type.
static void Rallyof_Step(StepType const & step)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House != PlayerPtr || stricmp(building->Class->Name(), step.Argument.c_str()) != 0) continue;
		Cell const rally = Cell_Or_None(building->ArchiveTarget);
		DebugString("AUTOTEST   rallyof %s cell %d,%d rally %d,%d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y, rally.X, rally.Y);
	}
}


// lift <TypeID>: each object of the type with its height above the ground, its locomotor, its jumpjet state
// and the state of its magnetron hold (IsAttackedByLocomotor, IsLetGoByLocomotor, IsCrashing).
static void Lift_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			char const * state = "-";
			char const * locomotor = "-";
			if (techno->Is_Foot()) {
				FootClass const * foot = static_cast<FootClass const *>(techno);
				if (foot->Locomotion != NULL) {
					locomotor = Locomotion_Class_ID(foot->Locomotion.get()) == ClassID_JumpjetLocomotion ? "jumpjet" : (Locomotion_Class_ID(foot->Locomotion.get()) == ClassID_DriveLocomotion ? "drive" : "other");
					JumpjetLocomotionClass const * jump = dynamic_cast<JumpjetLocomotionClass const *>(foot->Locomotion.get());
					if (jump != NULL) {
						state = jump->State_Name();
					}
				}
			}
			DebugString("AUTOTEST   lift %s cell %d,%d height %d loco %s jump %s attacked %d letgo %d crashing %d source %s target %s strength %d limbo %d weight %d layer %d ironcurtain %d sinking %d facing %d onbridge %d z %d doing %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, techno->HeightAGL, locomotor, state, (int)techno->IsAttackedByLocomotor, (int)techno->IsLetGoByLocomotor, (int)techno->IsCrashing, techno->LocomotorSource != NULL ? techno->LocomotorSource->TClass->Name() : "-", techno->LocomotorTarget != NULL ? techno->LocomotorTarget->TClass->Name() : "-", (int)techno->Strength, (int)techno->IsInLimbo, (int)techno->TClass->Weight, (int)(techno->Is_Foot() ? static_cast<FootClass const *>(techno)->In_Which_Layer() : LAYER_NONE), (int)techno->Is_Iron_Curtained(), (int)techno->IsSinking, static_cast<int>(techno->PrimaryFacing.Current().As_Dir256()), (int)techno->IsOnBridge, techno->PositionCoord.Z, techno->RTTI == RTTI_INFANTRY ? (int)static_cast<InfantryClass const *>(techno)->Doing : -1);
		});
}


// spots <TypeID>: each live object of that type, whoever owns it, with its cell, the sub-cell spot its
// coordinate falls in (CellClass::Spot_Index) and its lepton offset inside the cell. Then the pairs of
// them within 32 leptons of each other, which is what two objects sharing a spot looks like.
static void Spots_Step(StepType const & step)
{
	std::vector<TechnoClass const *> found;
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {found.push_back(techno);});
	int pairs = 0;
	for (size_t first = 0; first < found.size(); first++) {
		Coord const at = found[first]->Get_Coord();
		DebugString("AUTOTEST   spot %s of %s cell %d,%d spot %d offset %d,%d mission %s\n", found[first]->TClass->Name(), found[first]->House->Class->Name(), at.As_Cell().X, at.As_Cell().Y, CellClass::Spot_Index(at), at.X & (CELL_LEPTON_W - 1), at.Y & (CELL_LEPTON_H - 1), MissionClass::Mission_Name(found[first]->Get_Mission()));
		for (size_t second = first + 1; second < found.size(); second++) {
			Coord const other = found[second]->Get_Coord();
			long long const dx = (long long)at.X - (long long)other.X;
			long long const dy = (long long)at.Y - (long long)other.Y;
			if (dx * dx + dy * dy < 32 * 32) {
				pairs++;
				DebugString("AUTOTEST   spot overlap %s %d,%d and %d,%d\n", found[first]->TClass->Name(), at.X, at.Y, other.X, other.Y);
			}
		}
	}
	DebugString("AUTOTEST spots %s count %d overlapping %d\n", step.Argument.c_str(), (int)found.size(), pairs);
}


// airstrike <TypeID>: each object of that type, whoever owns it, with the frame its next strike is ready, and each
// plane that strike still has out, with its cell, mission, ammunition and target. A structure a strike attacks also
// gets the stage of its brightness pulse and the brightness 1000 is drawn at.
static void Airstrike_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			DebugString("AUTOTEST   airstrike %s of %s cell %d,%d ready %d frame %d planes %d marked by %s\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, techno->AirstrikeReadyFrame, Frame, (int)techno->AirstrikePlanes.size(), techno->AirstrikeMarkedBy != NULL ? techno->AirstrikeMarkedBy->TClass->Name() : "-");
			if (techno->Is_Airstrike_Tinted()) {
				DebugString("AUTOTEST   airstrike tint stage %d light %d\n", techno->AirstrikeTintStage, techno->Apparent_Brightness(1000));
			}
			{
				// The weapon chosen for the target, its range, and whether it reaches and can fire at the target now.
				int const which = techno->What_Weapon_Should_I_Use(techno->TarCom);
				WeaponTypeClass const * weapon = techno->Get_Class_Weapon_Data(which)->Weapon;
				bool const airstrike = weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsAirstrike;
				DebugString("AUTOTEST   airstrike weapon %d %s airstrike %d range %d tarcom %s closeenough %d inrange %d fire %d\n", which, weapon != NULL ? weapon->Name() : "none", (int)airstrike, techno->Weapon_Range(which), dynamic_cast<ObjectClass const *>(techno->TarCom) != NULL ? dynamic_cast<ObjectClass const *>(techno->TarCom)->Class_Of()->Name() : "-", techno->TarCom != NULL ? (int)techno->Is_Close_Enough(techno->TarCom, which) : -1, techno->TarCom != NULL ? (int)techno->In_Range(techno->TarCom, which) : -1, techno->TarCom != NULL ? (int)techno->Can_Fire(techno->TarCom, which) : -1);
			}
			for (AircraftClass const * plane : techno->AirstrikePlanes) {
				ObjectClass const * tarobject = dynamic_cast<ObjectClass const *>(plane->TarCom);
				DebugString("AUTOTEST   airstrike plane %s cell %d,%d mission %s ammo %d target %s at %d,%d limbo %d\n", plane->TClass->Name(), plane->Get_Cell().X, plane->Get_Cell().Y, MissionClass::Mission_Name(plane->Get_Mission()), plane->Ammo, tarobject != NULL ? tarobject->Class_Of()->Name() : "-", tarobject != NULL ? tarobject->Get_Cell().X : -1, tarobject != NULL ? tarobject->Get_Cell().Y : -1, (int)plane->IsInLimbo);
			}
		});
}


static void For_Path_Foot(StepType const & step, bool player_owned, std::function<void(FootClass *)> const & action)
{
	For_Technos(
		[&](TechnoClass const * techno) {
			return(techno->Is_Foot() && (player_owned ? Is_Player_Techno_Named(techno, step.Argument)
				: (!techno->IsInLimbo && Is_Techno_Named(techno, step.Argument) && !Is_Player_Object(techno))));
		},
		[&](TechnoClass * techno) {action(static_cast<FootClass *>(techno));});
}


static void Find_Path_For_Owner(StepType const & step, bool player_owned)
{
	For_Path_Foot(step, player_owned, [&](FootClass * foot) {
			FacingType moves[PATH_LENGTH_MAX + 1];
			PathStruct * path = Search.Find_Path(foot->Get_Cell(), Cell(step.X, step.Y), foot, moves, -1, MZONE_NONE, AStarClass::AVOIDANCE_NONE);
			DebugString("AUTOTEST   findpath %s from %d,%d to %d,%d: %s\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, step.X, step.Y, path != NULL ? "found" : "none");
		});
}


// cellwalk <TypeID> x y: for each of the player's objects of that type, the walking distance Test_Cell_Walk estimates from its cell to the
// cell (`none` when there is no route), and the slot the cell has in the zone tables, the record the game reads for it and the number of records.
static void Cellwalk_Step(StepType const & step)
{
	For_Path_Foot(step, true, [&](FootClass * foot) {
		Cell const to(step.X, step.Y);
		int const walk = Search.Test_Cell_Walk(foot->Get_Cell(), to, foot, false, false, MZONE_NONE);
		if (walk == INT_MAX) {
			DebugString("AUTOTEST   cellwalk %s from %d,%d to %d,%d: none, slot %d record %d of %d\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, step.X, step.Y, Map.Cell_Zone_Slot(to), Map.Get_Cell_Zone_Index(to), Map.CellZoneCount);
		} else {
			DebugString("AUTOTEST   cellwalk %s from %d,%d to %d,%d: %d, slot %d record %d of %d\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, step.X, step.Y, walk, Map.Cell_Zone_Slot(to), Map.Get_Cell_Zone_Index(to), Map.CellZoneCount);
		}
	});
}


// Searches a path for each of the player's objects of that type, from the cell it is on to the cell, and writes
// whether one was found. The search runs directly, so a cell outside the cell grid reaches it as a path to there.
static void Findpath_Step(StepType const & step)
{
	Find_Path_For_Owner(step, true);
}


// cellthreat x y [house]: writes the threat value the house, or the player's, has for the cell. A cell off the map has no region and so no threat.
static void Cellthreat_Step(StepType const & step)
{
	Cell const cell = step.Argument_Cell();
	std::string const name = Word(step.Words, 4);
	HouseClass const * house = name.empty() ? PlayerPtr : Named_House(name);
	if (house == NULL) {
		DebugString("AUTOTEST   cellthreat: no such house %s\n", name.c_str());
		return;
	}
	DebugString("AUTOTEST   cellthreat %d,%d: %d\n", cell.X, cell.Y, Map.Cell_Threat(cell, *house));
}


// enemyfindpath <TypeID> x y: findpath for the foot objects of that type that the player does not own. A computer
// house's infantry treats a crate as a wall, which a player's does not.
static void Enemy_Findpath_Step(StepType const & step)
{
	Find_Path_For_Owner(step, false);
}


// removecrate x y: takes the crate off the cell as a pick-up does, without a unit entering it.
static void Remove_Crate_Step(StepType const & step)
{
	Cell const cell = step.Argument_Cell();
	Map.Remove_Crate(cell);
	DebugString("AUTOTEST removecrate at %d,%d: overlay %d\n", cell.X, cell.Y, (int)Map[cell].Overlay);
}


// entergrid <TypeID> x0 y0 x1 y1 [at x y] [height]: for the first live foot object of that type, whoever owns it, or the
// one on cell x,y, one line per row of the box: '+' for a cell it can reach by stepping from cell to cell as the regular
// path search does, with no corridor, no length limit and no bridge decks or tunnels, '.' for one it could enter but
// cannot reach, otherwise the MoveType number Can_Enter_Cell gives for the cell on its own. With "height" each row is
// followed by the cells' heights.
static void Enter_Grid_Step(StepType const & step)
{
	bool heights = false;
	Cell at = CELL_NONE;
	for (std::size_t word = 7; word < step.Words.size(); word++) {
		if (step.Words[word] == "height") {
			heights = true;
		} else if (step.Words[word] == "at") {
			at = Cell(Number(step.Words, word + 1, 0), Number(step.Words, word + 2, 0));
			word += 2;
		}
	}
	FootClass * foot = NULL;
	For_Technos(
		[&](TechnoClass const * techno) {return(foot == NULL && techno->Is_Foot() && !techno->IsInLimbo && Is_Techno_Named(techno, step.Argument) && (at == CELL_NONE || techno->Get_Cell() == at));},
		[&](TechnoClass * techno) {foot = static_cast<FootClass *>(techno);});
	if (foot == NULL) {
		DebugString("AUTOTEST   entergrid %s: none\n", step.Argument.c_str());
		return;
	}
	std::vector<bool> reached(MAP_CELL_TOTAL, false);
	std::vector<Cell> open;
	open.push_back(foot->Get_Cell());
	reached[foot->Get_Cell().X + MAP_CELL_W * foot->Get_Cell().Y] = true;
	while (!open.empty()) {
		Cell const from = open.back();
		open.pop_back();
		CellClass const & fromcell = Map[from];
		for (int facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
			FacingType const face = (FacingType)facing;
			Cell const to = Adjacent_Cell(from, face);
			if (!Map.Is_Valid(to) || !Map.In_Local_Radar(to) || reached[to.X + MAP_CELL_W * to.Y]) {
				continue;
			}
			if (foot->Can_Enter_Cell(&Map[to], face, fromcell.Height, &fromcell) < MOVE_NO) {
				reached[to.X + MAP_CELL_W * to.Y] = true;
				open.push_back(to);
			}
		}
	}
	int const x0 = step.X;
	int const y0 = Number(step.Words, 4, 0);
	int const x1 = Number(step.Words, 5, 0);
	int const y1 = Number(step.Words, 6, 0);
	DebugString("AUTOTEST   entergrid %s of %s at %d,%d x %d..%d\n", foot->TClass->Name(), foot->House->Class->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, x0, x1);
	for (int y = y0; y <= y1; y++) {
		std::string row;
		for (int x = x0; x <= x1; x++) {
			Cell const cell(x, y);
			if (!Map.Is_Valid(cell)) {
				row += ' ';
			} else if (reached[x + MAP_CELL_W * y]) {
				row += '+';
			} else {
				MoveType const move = foot->Can_Enter_Cell(&Map[cell]);
				row += move == MOVE_OK ? '.' : (char)('0' + move);
			}
		}
		DebugString("AUTOTEST   entergrid %3d %s\n", y, row.c_str());
		if (heights) {
			std::string levels;
			for (int x = x0; x <= x1; x++) {
				Cell const cell(x, y);
				levels += Map.Is_Valid(cell) ? "0123456789abcdefghijklmnopqrstuv"[Map[cell].Height & 31] : ' ';
			}
			DebugString("AUTOTEST   entergrid %3d %s height\n", y, levels.c_str());
		}
	}
}


// queued <TypeID>: one line per object of that type with its cell, mission, whether it is inside a transport (limbo) and the object it is queued up to
// enter (TechnoClass::NearbyObject, gamemd's QueueUpToEnter), so a script can show who waits beside a busy transport, depot or helipad.
static void Queued_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			ObjectClass const * queued = techno->NearbyObject;
			DebugString("AUTOTEST   queued %s cell %d,%d mission %s limbo %d queued-to %s at %d,%d contact %s cargo %d archive %s nav %s\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				MissionClass::Mission_Name(techno->Get_Mission()), (int)techno->IsInLimbo, queued != NULL ? queued->Class_Of()->Name() : "-",
				queued != NULL ? queued->Get_Cell().X : -1, queued != NULL ? queued->Get_Cell().Y : -1, techno->In_Radio_Contact() ? techno->Contact_With_Whom()->TClass->Name() : "-",
				techno->Cargo.How_Many(), techno->ArchiveTarget != NULL ? "yes" : "-", techno->Is_Foot() && static_cast<FootClass const *>(techno)->NavCom != NULL ? "yes" : "-");
		});
}


// canload <TypeID> x y: every on-map foot object of that type, whoever owns it, asks the structure on that cell "may I become a passenger"
// (RADIO_CAN_LOAD) and the answer is written, so a script can show what each kind of structure answers to each kind of sender.
static void Canload_Step(StepType const & step)
{
	BuildingClass * building = Map[Cell(step.X, step.Y)].Cell_Building();
	DebugString("AUTOTEST canload %s -> %s\n", step.Argument.c_str(), building != NULL ? building->TClass->Name() : "(none)");
	if (building == NULL) return;
	char const * const names[] = {"static", "roger", "hello", "over-out", "pick-up", "attach", "delivery", "hold-still", "unloaded", "unload", "negative"};
	For_Technos(
		[&](TechnoClass const * techno) {return(techno->Is_Foot() && Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			RadioMessageType const answer = techno->Transmit_Message(RADIO_CAN_LOAD, building);
			DebugString("AUTOTEST   canload %s of %s at %d,%d answer %s\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)answer < 11 ? names[answer] : "other");
		});
}


// where <TypeID>: each object of that type, whoever owns it, with its cell, mission, destination and target.
static void Where_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			Cell const nav = techno->Is_Foot() && static_cast<FootClass const *>(techno)->NavCom != NULL ? static_cast<FootClass const *>(techno)->NavCom->Center_Coord().As_Cell() : Cell(-1, -1);
			Cell const tar = Cell_Or_None(techno->TarCom);
			ObjectClass const * tarobject = dynamic_cast<ObjectClass const *>(techno->TarCom);
			// An attack-mover also shows its order's destination and target cells and whether it has taken a threat on the way.
			char attackmove[64] = "";
			if (techno->Is_Attack_Moving()) {
				FootClass const * foot = static_cast<FootClass const *>(techno);
				Cell const dest = Cell_Or_None(foot->MegaDestination);
				Cell const goal = Cell_Or_None(foot->MegaTarget);
				std::snprintf(attackmove, sizeof(attackmove), " attackmove to %d,%d at %d,%d taken %d", dest.X, dest.Y, goal.X, goal.Y, (int)foot->IsAttackMoveTargetTaken);
			}
			DebugString("AUTOTEST   where %s of %s cell %d,%d mission %s nav %d,%d target %d,%d strength %d limbo %d tarcom %s tarlimbo %d warped %d%s\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y, tar.X, tar.Y, (int)techno->Strength, (int)techno->IsInLimbo, tarobject != NULL ? tarobject->Class_Of()->Name() : "-", tarobject != NULL ? (int)tarobject->IsInLimbo : -1, (int)techno->IsBeingWarpedOut, attackmove);
			DebugString("AUTOTEST   slaveof %s owner %s\n", techno->TClass->Name(), techno->SlaveOwner != NULL ? techno->SlaveOwner->TClass->Name() : "-");
			DebugString("AUTOTEST   usable %s cell %d,%d inlocal %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)Map.In_Local_Radar(techno->Get_Cell()));
			DebugString("AUTOTEST   rank %s %d\n", techno->TClass->Name(), Rank_Of(techno->Veterancy));
			if (techno->RTTI == RTTI_UNIT) {
				UnitClass const * vehicle = static_cast<UnitClass const *>(techno);
				DebugString("AUTOTEST   mirage look %s blink %d owner %d ally %d cycle %d terrain for player %d shimmer %d\n", vehicle->MirageType != NULL ? vehicle->MirageType->Name() : "none", (int)vehicle->Is_Blinking_Disguise(), (int)vehicle->House->Is_Player_Control(), (int)vehicle->House->Is_Ally(PlayerPtr), vehicle->Mirage_Cycle(), (int)vehicle->Is_Shown_As_Terrain_To(PlayerPtr), vehicle->Mirage_Shimmer_Flags());
			}
			if (techno->RTTI == RTTI_AIRCRAFT) {
				AircraftClass const * plane = static_cast<AircraftClass const *>(techno);
				DebugString("AUTOTEST   flight %s straight %d loaner %d flyby %d flyback %d entered %d inlocal %d legal %d\n", techno->TClass->Name(), (int)plane->IsLockedStraight, (int)plane->IsALoaner, (int)plane->Class->IsFlyBy, (int)plane->Class->IsFlyBack, (int)plane->IsLocked, (int)Map.In_Local_Radar(plane->PositionCell), (int)Map.In_Radar(plane->PositionCell));
				Cell yard = CELL_NONE;
				int yards = 0;
				for (int index = 0; index < Buildings.Count(); index++) {
					BuildingClass const * building = Buildings[index];
					if (building->House == plane->House && building->Class->IsConstructionYard && !building->IsInLimbo) {
						if (yards == 0) yard = building->Get_Cell();
						yards++;
					}
				}
				DebugString("AUTOTEST   edges start %d base %d entry %d exit %d yards %d first %d,%d local %d,%d,%d,%d\n", (int)plane->House->Control.Edge, (int)plane->House->Base_Edge, (int)plane->House->Entry_Edge(), (int)plane->House->Opposite_Base_Edge(), yards, (int)yard.X, (int)yard.Y, Map.LocalRect.X, Map.LocalRect.Y, Map.LocalRect.Width, Map.LocalRect.Height);
			}
			{
				bool const firing = techno->Is_Foot() && static_cast<FootClass const *>(techno)->IsFiring;
				int const which = techno->What_Weapon_Should_I_Use(techno->TarCom);
				bool const inrange = techno->TarCom != NULL && techno->In_Range(techno->TarCom, which);
				int const fire = techno->TarCom != NULL ? (int)techno->Can_Fire(techno->TarCom, which) : -1;
				DebugString("AUTOTEST   cloak %s cloak %d firing %d inrange %d fire %d\n", techno->TClass->Name(), (int)techno->Cloak, (int)firing, (int)inrange, fire);
				// visual: how the local player is shown the object (VISUAL_*: 0 normal, 1 indistinct, 2 darken, 3 shadowy, 4 ripple, 5 hidden),
				// with the cloak facts that decide it.
				DebugString("AUTOTEST   visual %s character %d raw %d sensed %d height %d locked %d cloakable %d recloak %d ready %d delay %d stage %d owned %d\n",
					techno->TClass->Name(), (int)techno->Visual_Character(false), (int)techno->Visual_Character(true), (int)techno->Is_Sensed_By_Player(),
					(int)techno->HeightAGL, (int)techno->IsLocked, (int)techno->IsCloakable, (int)techno->Is_Allowed_To_Recloak(), (int)techno->Is_Ready_To_Cloak(), (int)techno->CloakDelay, techno->CloakingDevice.Fetch_Stage(), (int)techno->IsOwnedByPlayer);
				// radar: whether the local player's radar plots the object, and how it counts as detected when it only shows because
				// the player senses it (the DetectedType).
				DetectedType detected = DETECTED_NONE;
				bool const plotted = techno->Is_Radar_Visible(detected);
				DebugString("AUTOTEST   radar %s plotted %d detected %d\n", techno->TClass->Name(), (int)plotted, (int)detected);
				DebugString("AUTOTEST   sight %s range %d increase %d\n", techno->TClass->Name(), techno->TClass->SightRange, (int)techno->SightIncrease);
				DebugString("AUTOTEST   facing %s body %d desired %d turret %d desired %d rotating %d paralysis %d moving %d\n", techno->TClass->Name(), (int)techno->PrimaryFacing.Current().As_Dir256(), (int)techno->PrimaryFacing.Desired().As_Dir256(),
					(int)techno->SecondaryFacing.Current().As_Dir256(), (int)techno->SecondaryFacing.Desired().As_Dir256(), (int)techno->PrimaryFacing.Is_Rotating(), techno->Is_Foot() ? (int)static_cast<FootClass const *>(techno)->ParalysisTimer : -1,
					techno->Is_Foot() ? (int)static_cast<FootClass const *>(techno)->Locomotion->Is_Moving() : -1);
				DebugString("AUTOTEST   recloak %s arm %d immobilized %d stun %d deactivated %d locomotor %d radio %d tarcom %d closeenough %d\n", techno->TClass->Name(), (int)techno->Arm, (int)techno->Is_Immobilized(), (int)techno->StunDuration, (int)techno->IsDeactivated, (int)techno->IsAttackedByLocomotor,
					techno->Contact_With_Whom() != NULL ? 1 : 0, techno->TarCom != NULL ? 1 : 0, techno->TarCom != NULL ? (int)techno->Is_Close_Enough_With_Selected_Weapon(techno->TarCom) : -1);
			}
			if (techno->ParasiteImUsing) {
				ParasiteClass const & parasite = *techno->ParasiteImUsing;
				DebugString("AUTOTEST   grapple stage %d frame %d delay %d anim %d victim %s angle %.4f\n", (int)parasite.GrappleState, parasite.GrappleAnimFrame, parasite.GrappleAnimDelay, parasite.GrappleAnim != NULL ? 1 : 0,
					parasite.Victim != NULL ? parasite.Victim->TClass->Name() : "-", parasite.Victim != NULL ? (double)parasite.Victim->AngleRotatedSideways : 0.0);
			}
			if (techno->RTTI == RTTI_INFANTRY) {
				InfantryClass const * soldier = static_cast<InfantryClass const *>(techno);
				DebugString("AUTOTEST   soldier %s do %d deployed %d\n", soldier->Class->Name(), (int)soldier->Doing, (int)soldier->Is_Deployed());
			}
			if (techno->Is_Foot()) {
				FootClass const * foot = static_cast<FootClass const *>(techno);
				TeleportLocomotionClass const * teleport = dynamic_cast<TeleportLocomotionClass const *>(foot->Locomotion.get());
				if (teleport != NULL) {
					DebugString("AUTOTEST   warp %s phase %d end %d warping %d chrono %d selected %d\n", techno->TClass->Name(), (int)teleport->Warp_Phase(), teleport->Warp_End(), (int)techno->IsBeingWarpedOut, (int)foot->Is_Chrono_Warping(), (int)techno->IsSelected);
				}
			}
		});
}


// wherewalk <TypeID>: each foot object of that type, whoever owns it, with its current and queued mission, the destination and next
// cell its locomotor holds, whether it is really stepping, its current speed with the bias and the attached effects' multiplier, and the frames left on its path delays. For a unit that stands still on a move.
static void Wherewalk_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(techno->Is_Foot() && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			Coord const dest = foot->Locomotion->Destination();
			Coord const head = foot->Locomotion->Head_To_Coord();
			DebugString("AUTOTEST   wherewalk %s of %s cell %d,%d mission %s queued %s moving %d really %d dest %d,%d head %d,%d speed %d current %d bias %.3f effects %.3f pathdelay %d blockage %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				MissionClass::Mission_Name(foot->CurrentMission), MissionClass::Mission_Name(foot->MissionQueue), (int)foot->Locomotion->Is_Moving(), (int)foot->Locomotion->Is_Really_Moving_Now(),
				dest == COORD_NONE ? -1 : dest.As_Cell().X, dest == COORD_NONE ? -1 : dest.As_Cell().Y, head == COORD_NONE ? -1 : head.As_Cell().X, head == COORD_NONE ? -1 : head.As_Cell().Y,
				(int)foot->Speed, const_cast<FootClass *>(foot)->Current_Speed(), (double)foot->SpeedBias, (double)foot->AttachedEffects.Speed_Multiplier(), (int)foot->PathDelay, (int)foot->BlockagePathDelay);
		});
}


// turretcoord <TypeID>: the body and turret facings, TurretOffset and mounting that Turret_Coord(0) is built from.
static void Turretcoord_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			TPoint3D<int> const flh = techno->Weapon_FLH(0);
			Coord const render = techno->Render_Coord();
			Coord const mount = techno->Turret_Coord(0);
			DebugString("AUTOTEST   turretcoord %s of %s cell %d,%d body %d turret %d offset %d flh %d,%d,%d relative %d,%d,%d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, (int)techno->PrimaryFacing.Current().As_Dir256(), (int)techno->Turret_Facing().As_Dir256(), (int)techno->TClass->TurretOffset, flh.X, flh.Y, flh.Z, mount.X - render.X, mount.Y - render.Y, mount.Z - render.Z);
			if (techno->Is_Foot()) {
				FootClass const * foot = static_cast<FootClass const *>(techno);
				Matrix3D const draw = foot->Locomotion->Draw_Matrix(NULL);
				DebugString("AUTOTEST   turretcoord draw %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n", (double)draw[0].X, (double)draw[0].Y, (double)draw[0].Z, (double)draw[0].W, (double)draw[1].X, (double)draw[1].Y, (double)draw[1].Z, (double)draw[1].W, (double)draw[2].X, (double)draw[2].Y, (double)draw[2].Z, (double)draw[2].W);
			}
		});
}


// Logs the turret and barrel recoil of each object of the named type in a list, on a line that starts with label.
template<typename T>
void Log_Recoil(char const * label, DynamicVectorClass<T *> & list, std::string const & name)
{
	for (int index = 0; index < list.Count(); index++) {
		T const * object = list[index];
		if (object->IsInLimbo || stricmp(object->Class->Name(), name.c_str()) != 0) continue;
		DebugString("AUTOTEST   %s %s at %d,%d turret phase %d left %d travel %.3f barrel phase %d left %d travel %.3f\n", label, object->Class->Name(), object->Get_Cell().X, object->Get_Cell().Y,
			(int)object->TurretRecoil.CurrentPhase, object->TurretRecoil.FramesLeft, (double)object->TurretRecoil.TravelSoFar,
			(int)object->BarrelRecoil.CurrentPhase, object->BarrelRecoil.FramesLeft, (double)object->BarrelRecoil.TravelSoFar);
	}
}


// recoil <TypeID>: the recoil phase, frames left and travel of the turret body and barrel of each building of that type.
static void Recoil_Step(StepType const & step)
{
	Log_Recoil("recoil", Buildings, step.Argument);
}


// unitrecoil <TypeID>: the recoil phase, frames left and travel of the turret body and barrel of each vehicle of that type.
static void Unitrecoil_Step(StepType const & step)
{
	Log_Recoil("unitrecoil", Units, step.Argument);
}


// heights <TypeID>: the height above the ground of each object of that type, whoever owns it, with its cell.
static void Heights_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			DebugString("AUTOTEST   height %s frame %d at %d,%d agl %d\n", techno->TClass->Name(), Frame, techno->Get_Cell().X, techno->Get_Cell().Y, techno->Get_Height_AGL());
		});
}


// rock <TypeID>: the sideways and forwards tilt of each object of that type, the tilt per frame still to come, its facing and strength, and whether a parasite is inside it.
static void Rock_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			DebugString("AUTOTEST   rock %s frame %d at %d,%d sideways %.5f forwards %.5f sideways per frame %.5f forwards per frame %.5f facing %d strength %d parasite %d\n", techno->TClass->Name(), Frame, techno->Get_Cell().X, techno->Get_Cell().Y,
				(double)techno->AngleRotatedSideways, (double)techno->AngleRotatedForwards, (double)techno->RockingSidewaysPerFrame, (double)techno->RockingForwardsPerFrame, (int)techno->PrimaryFacing.Current().Facing, (int)techno->Strength, (int)(techno->ParasiteEatingMe != NULL));
		});
}


// settilt <TypeID> <degrees> <thousandths>: tips each object of that type sideways by that angle with that rocking rate per frame, as a blast that rocked it past the limit would leave it.
static void Settilt_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			techno->AngleRotatedSideways = (float)DEG_TO_RAD(step.X);
			techno->RockingSidewaysPerFrame = step.Y / 1000.0f;
		});
}


// statics: how many positioned sounds a trigger started are still going.
static void Statics_Step(StepType const &)
{
	DebugString("AUTOTEST   statics %d\n", Static_Sounds_Active(STATIC_SOUND_TRIGGER));
}


// enterprobe: each vehicle on the enter mission, with the building it heads for, its dock cell and the radio state.
static void Enterprobe_Step(StepType const &)
{
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * unit = Units[index];
		if (unit->IsInLimbo || unit->CurrentMission != MISSION_ENTER) continue;
		BuildingClass * target = unit->NavCom != NULL ? dynamic_cast<BuildingClass *>(unit->NavCom) : NULL;
		TechnoClass * contact = unit->Contact_With_Whom();
		DebugString("AUTOTEST   enterprobe %s %s cell %d,%d nav %s contact %s tethered %d moving %d mzone %d naval %d\n", unit->House->Class->Name(), unit->Class->Name(),
			unit->Get_Cell().X, unit->Get_Cell().Y, unit->NavCom != NULL ? "set" : "-", contact != NULL ? contact->TClass->Name() : "-", (int)unit->IsTethered,
			(int)unit->Locomotion->Is_Moving(), (int)unit->Class->MZone, (int)unit->Class->IsNaval);
		if (target != NULL) {
			Cell const dock = target->Destination_Coord_For(unit).As_Cell();
			DebugString("AUTOTEST     target %s cell %d,%d naval %d dock %d,%d land %d links %d\n", target->Class->Name(), target->Get_Cell().X, target->Get_Cell().Y,
				(int)target->Class->IsNaval, dock.X, dock.Y, (int)Map[dock].Land_Type(), (int)target->In_Radio_Contact());
		}
	}
}


// supers: each super weapon a house has, how much of its charge is left and the time it charges in.
static void Supers_Step(StepType const &)
{
	DebugString("AUTOTEST   super defense frames %d distance %d probability %d,%d,%d\n", Rule->AISuperDefenseFrames, (int)Rule->AISuperDefenseDistance, Rule->AISuperDefenseProbability.Count() > 0 ? Rule->AISuperDefenseProbability[0] : -1, Rule->AISuperDefenseProbability.Count() > 1 ? Rule->AISuperDefenseProbability[1] : -1, Rule->AISuperDefenseProbability.Count() > 2 ? Rule->AISuperDefenseProbability[2] : -1);
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		DebugString("AUTOTEST   aim house %s target %d,%d base center %d,%d defensive cell %d,%d since frame %d\n", house->Class->Name(), (int)house->PreferredTargetCell.X, (int)house->PreferredTargetCell.Y, (int)house->Center.As_Cell().X, (int)house->Center.As_Cell().Y, (int)house->PreferredDefensiveCell.X, (int)house->PreferredDefensiveCell.Y, house->PreferredDefensiveCellStartTime);
		for (int s = 0; s < house->SuperWeapon.Count(); s++) {
			SuperClass * super = house->SuperWeapon[s];
			if (super == NULL || (!super->Is_Present() && !super->Is_Virtual_Charging())) continue;
			DebugString("AUTOTEST   super house %s index %d %s ready %d left %d time %d custom %d flashtab %d suspended %d usable %d present %d virtual %d charged %d\n", house->Class->Name(), s, super->Class->Name(), (int)super->Is_Ready(), (int)super->Control.Value(), super->Get_Recharge_Time(), super->CustomRechargeTime, (int)super->Should_Flash_Tab(), (int)super->Is_Suspended(), (int)super->Can_Place(), (int)super->Is_Present(), (int)super->Is_Virtual_Charging(), (int)super->Is_Charged());
		}
	}
}


// tabflash: the tabs the modern sidebar panel flashes now, one bit per tab.
static void Tabflash_Step(StepType const &)
{
	DebugString("AUTOTEST   tabflash mask %u frame %d\n", SidebarClass::Tab_Flash_Mask(), Frame);
}


// ambient <TypeID>: the sound the ambient table keeps on each object of that type, and how many objects it serves.
static void Ambient_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			DebugString("AUTOTEST   ambient %s type sound %d attached %d limbo %d table %d frame %d\n", techno->TClass->Name(), (int)techno->TClass->AmbientSound, (int)AmbientSounds.Attached(techno), (int)techno->IsInLimbo, AmbientSounds.Count(), Frame);
		});
}


// trails: how many line trails exist and how many of their places still show.
static void Trails_Step(StepType const &)
{
	DebugString("AUTOTEST   trails lines %d lit %d frame %d\n", LineTrailClass::Count(), LineTrailClass::Lit_Places(), Frame);
}


// ammo <TypeID>: each vehicle or soldier of that type with its ammunition and the frames left before it regains a shot.
static void Ammo_Step(StepType const & step)
{
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * infantry = Infantry[index];
		if (stricmp(infantry->Class->Name(), step.Argument.c_str()) != 0) continue;
		DebugString("AUTOTEST   ammo %s of %s ammo %d of %d reload %d frame %d\n", infantry->Class->Name(), infantry->House->Class->Name(), infantry->Ammo, infantry->Class->MaxAmmo, (int)infantry->Reload, Frame);
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * unit = Units[index];
		if (stricmp(unit->Class->Name(), step.Argument.c_str()) != 0) continue;
		DebugString("AUTOTEST   ammo %s of %s ammo %d of %d reload %d trail type %d art %d graphic %s line %d frame %d\n", unit->Class->Name(), unit->House->Class->Name(), unit->Ammo, unit->Class->MaxAmmo, (int)unit->Reload, (int)unit->Class->IsUseLineTrail, (int)ArtINI.Get_Bool(unit->Class->Graphic_Name(), "UseLineTrail", false), unit->Class->Graphic_Name(), (int)(unit->LineTrailer != NULL), Frame);
	}
}


// setammo <TypeID> <count>: sets the ammunition of the first live object of that type the player owns.
static void Setammo_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Ammo = step.X;
			DebugString("AUTOTEST   setammo %s at %d,%d: ammo %d\n", techno->TClass->Name(), techno->Center_Coord().As_Cell().X, techno->Center_Coord().As_Cell().Y, techno->Ammo);
			return;
		}
	}
	DebugString("AUTOTEST   setammo %s: none\n", step.Argument.c_str());
}


// country <Name>: the country's side, the sides whose list holds it, and the country it is based on.
static void Country_Step(StepType const & step)
{
	HousesType const house = HouseTypeClass::From_Name(step.Argument.c_str());
	if (house == HOUSE_NONE) {
		DebugString("AUTOTEST   country %s: no such country\n", step.Argument.c_str());
		return;
	}
	HouseTypeClass const * type = HouseTypes[house];
	std::string listed;
	for (int side = 0; side < Sides.Count(); side++) {
		if (Sides[side]->Houses.Is_In_List((int)house)) {
			listed += std::string(listed.empty() ? "" : ",") + (char const *)Sides[side]->IniName;
		}
	}
	DebugString("AUTOTEST   country %s side %s listed %s parent %s\n", type->Name(),
		type->Side != SIDE_NONE ? (char const *)Sides[type->Side]->IniName : "<none>", listed.empty() ? "<none>" : listed.c_str(),
		type->ParentCountry != HOUSE_NONE ? HouseTypes[type->ParentCountry]->Name() : "<none>");
}


// killcounts: for each house with a kill, its number and the units and buildings it has killed of each other house, by that
// house's number.
static void Killcounts_Step(StepType const &)
{
	DebugString("AUTOTEST killcounts frame %d houses %d\n", Frame, Houses.Count());
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * const house = Houses[index];
		std::string kills;
		for (int victim = 0; victim < ARRAY_SIZE(house->UnitsKilled); victim++) {
			if (house->UnitsKilled[victim] != 0 || house->BuildingsKilled[victim] != 0) {
				kills += " " + std::to_string(victim) + ":" + std::to_string(house->UnitsKilled[victim]) + "/" + std::to_string(house->BuildingsKilled[victim]);
			}
		}
		if (!kills.empty()) {
			DebugString("AUTOTEST   killer %d %s kills%s\n", house->HeapID, house->Class->Name(), kills.c_str());
		}
	}
}


// houses: each house's money, power and spy effects, then a "seat" line for who plays it. The
// "who" line names the country the house acts as and counts the objects it owns.
// Each tech secret lab follows, with its owner, the item it offers and whether the owner lists it.
static void Houses_Step(StepType const &)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		int owned = 0;
		for (int object = 0; object < Technos.Count(); object++) {
			if (Technos[object]->House == house && !Technos[object]->IsInLimbo) {
				owned++;
			}
		}
		DebugString("AUTOTEST   who %s country %s player %d objects %d\n", house->Class->Name(), house->ActLike != HOUSE_NONE ? HouseTypes[house->ActLike]->Name() : "<none>", (int)(house == PlayerPtr), owned);
		int allies = 0;
		for (int other = 0; other < Houses.Count(); other++) {
			if (other != index && house->Is_Ally(Houses[other])) {
				allies |= 1 << other;
			}
		}
		DebugString("AUTOTEST   seat %d %s name %s human %d scheme %d start %d difficulty %d allies %x\n", index, house->Class->Name(), (char const *)house->IniName, (int)house->IsHuman, house->Scheme, house->SpawnWaypoint, (int)house->Difficulty, allies);
		DebugString("AUTOTEST   counts %s buildings %d units %d infantry %d aircraft %d lost %d/%d\n", house->Class->Name(), house->CurBuildings, house->CurUnits, house->CurInfantry, house->CurAircraft, house->BuildingsLost, house->UnitsLost);
		DebugString("AUTOTEST   house %s money %d power %d drain %d blackout %d stolen %d%d%d barracks %d factory %d fraction %.2f credits %d stored %d\n", house->Class->Name(), house->Available_Money(), house->Power, house->Drain,
			(int)house->PowerBlackout, (int)house->IsSide0TechStolen, (int)house->IsSide1TechStolen, (int)house->IsSide2TechStolen, (int)house->IsBarracksInfiltrated, (int)house->IsWarFactoryInfiltrated, house->Power_Fraction(), house->Credits, house->Tiberium.Get_Total_Value());
		DebugString("AUTOTEST   spied %s stolen techs %08x naval %d aircraft %d building %d reversed %d\n", house->Class->Name(), house->StolenTechs, (int)house->IsNavalSpied, (int)house->IsAircraftSpied, (int)house->IsBuildingSpied, (int)house->ReversedTypes.size());
		DebugString("AUTOTEST   gatherers %s %d powered %d\n", house->Class->Name(), house->Count_Resource_Gatherers(), house->PoweredUnitCenters);
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * lab = Buildings[index];
		if (!lab->Class->IsSecretLab) continue;
		TechnoTypeClass const * item = lab->Secret_Item();
		DebugString("AUTOTEST   lab %s of %s cell %d,%d limbo %d offers %s listed %d\n", lab->Class->Name(), lab->House->Class->Name(), lab->Get_Cell().X, lab->Get_Cell().Y, (int)lab->IsInLimbo, item != NULL ? item->Name() : "-", (int)(lab->House->SecretLabs.ID(lab) != -1));
	}
}


// census: per house, how many structures, vehicles, infantry and aircraft it owns, how many of the
// mobile ones are moving or have a target, and the size of the object lists, for watching long games.
// census ore writes the tiberium report of Log_Ore instead.
static void Census_Step(StepType const & step)
{
	if (step.Argument == "ore") {
		Log_Ore();
		return;
	}
	if (step.Argument == "cells") {
		// "census cells <x> <y>" lists the 32 nearest to that cell instead.
		Cell const from(std::atoi(Word(step.Words, 3).c_str()), std::atoi(Word(step.Words, 4).c_str()));
		if (step.Words.size() > 4) {
			Log_Ore_Cells(32, &from);
		} else {
			Log_Ore_Cells(8, NULL);
		}
		return;
	}
	DebugString("AUTOTEST   census frame %d technos %d anims %d bullets %d waves %d teams %d\n", Frame, Technos.Count(), Anims.Count(), Bullets.Count(), Waves.Count(), Teams.Count());
	for (int house = 0; house < Houses.Count(); house++) {
		int buildings = 0, units = 0, infantry = 0, aircraft = 0, busy = 0, harvesters = 0;
		int destinations = 0, gatherers_on_map = 0, slave_miners = 0;
		std::string types;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->House != Houses[house] || techno->IsInLimbo || techno->Strength <= 0) {
				continue;
			}
			if (techno->TClass->IsResourceDestination) destinations++;
			if (techno->TClass->IsResourceGatherer) gatherers_on_map++;
			if (stricmp(techno->TClass->Name(), "SMIN") == 0) slave_miners++;
			if (techno->What_Am_I() == RTTI_BUILDING) {
				buildings++;
				types += std::string(" ") + techno->TClass->Name();
				continue;
			}
			if (techno->What_Am_I() == RTTI_INFANTRY) infantry++;
			else if (techno->What_Am_I() == RTTI_AIRCRAFT) aircraft++;
			else units++;
			if (step.Argument == "units" && (techno->What_Am_I() != RTTI_INFANTRY || stricmp(techno->TClass->Name(), "SLAV") == 0)) {
				FootClass const * foot = static_cast<FootClass const *>(techno);
				Cell const nav = Cell_Or_None(foot->NavCom);
				DebugString("AUTOTEST     %s %s cell %d,%d mission %s nav %d,%d strength %d\n", Houses[house]->Class->Name(), techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y, (int)techno->Strength);
			}
			if (techno->Is_Foot()) {
				FootClass * foot = static_cast<FootClass *>(techno);
				if (foot->NavCom != NULL || foot->TarCom != NULL) {
					busy++;
				}
				if (techno->What_Am_I() == RTTI_UNIT && static_cast<UnitClass *>(techno)->Class->IsToHarvest) {
					harvesters++;
				}
			}
		}
		if (buildings + units + infantry + aircraft > 0 && Houses[house]->Class->IsMultiplayPassive == false) {
			DebugString("AUTOTEST   census %s money %d power %d/%d defeated %d: buildings %d units %d (harvesters %d) infantry %d aircraft %d busy %d |%s\n", Houses[house]->Class->Name(), Houses[house]->Available_Money(),
				Houses[house]->Power, Houses[house]->Drain, (int)Houses[house]->IsDefeated, buildings, units, harvesters, infantry, aircraft, busy, types.c_str());
			HouseClass const * owner = Houses[house];
			if (!owner->Is_Human_Player()) {
				DebugString("AUTOTEST     builds struct %s unit %s infantry %s aircraft %s state %d mode %d tiberiumshort %d tech %d\n",
					owner->BuildStructure != STRUCT_NONE ? BuildingTypes[owner->BuildStructure]->Name() : "-", owner->BuildUnit != UNIT_NONE ? UnitTypes[owner->BuildUnit]->Name() : "-",
					owner->BuildInfantry != INFANTRY_NONE ? InfantryTypes[owner->BuildInfantry]->Name() : "-", owner->BuildAircraft != AIRCRAFT_NONE ? AircraftTypes[owner->BuildAircraft]->Name() : "-",
					(int)owner->State, (int)owner->ProductionMode, (int)owner->IsTiberiumShort, owner->Control.TechLevel);
				ProducedTallyStruct const produced = Produced_Tally[owner];
				DebugString("AUTOTEST     economy difficulty %d gatherers %d on map %d slave miners %d destinations %d produced units %d infantry %d aircraft %d structures %d factories units %d infantry %d aircraft %d\n",
					(int)owner->Difficulty, owner->Count_Resource_Gatherers(), gatherers_on_map, slave_miners, destinations, produced.Count[0], produced.Count[1], produced.Count[2], produced.Count[3],
					owner->Factory_Count(RTTI_UNIT), owner->Factory_Count(RTTI_INFANTRY), owner->Factory_Count(RTTI_AIRCRAFT));
			}
			for (int f = 0; f < Factories.Count(); f++) {
				FactoryClass * factory = Factories[f];
				if (factory->Get_Object() == NULL || factory->Get_Object()->House != owner) continue;
				DebugString("AUTOTEST     factory %s complete %d building %d suspended %d\n", factory->Get_Object()->TClass->Name(), factory->Completion(), (int)factory->Is_Building(), (int)factory->Is_Suspended());
			}
		}
	}
}


// count <TypeID>: the number of live objects of the type on the map, per owner.
static void Count_Step(StepType const & step)
{
	for (int house = 0; house < Houses.Count(); house++) {
		int count = 0;
		For_Technos(
			[&](TechnoClass const * techno) {return(techno->House == Houses[house] && !techno->IsInLimbo && techno->Strength > 0 && Is_Techno_Named(techno, step.Argument));},
			[&](TechnoClass const *) {count++;});
		if (count > 0) {
			DebugString("AUTOTEST   count %s house %s: %d\n", step.Argument.c_str(), Houses[house]->Class->Name(), count);
		}
	}
}


// owns <House> <TypeID> [count]: whether the house has at least that many of the type on the map, one when no count is given.
static void Owns_Step(StepType const & step)
{
	HouseClass const * house = Named_House(Word(step.Words, 2));
	TechnoTypeClass const * type = Find_Type(Word(step.Words, 3));
	if (house == NULL || type == NULL) {
		DebugString("AUTOTEST   owns: no such house or type: %s\n", step.Argument.c_str());
		return;
	}
	int const wanted = Number(step.Words, 4, 1);
	DebugString("AUTOTEST   owns %s %s %d: %s\n", house->Class->Name(), type->Name(), wanted, Placed_Count(house, type) >= wanted ? "yes" : "no");
}


// sensors: each vehicle, soldier or aircraft laying down SensorsSight coverage, with the cell and radius it
// last laid it for and whether its own cell counts as sensed for its owner.
static void Sensors_Step(StepType const &)
{
	int total = 0;
	For_Technos(
		[&](TechnoClass const * techno) {return(techno->Is_Foot() && techno->TClass->SensorsSight > 0);},
		[&](TechnoClass const * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			bool const sensed = foot->SensorCell != CELL_NONE && foot->SensorHouse != NULL && Map[foot->SensorCell].Is_Sensed(foot->SensorHouse);
			total += foot->SensorCell != CELL_NONE;
			DebugString("AUTOTEST   sensor frame %d %s of %s cell %d,%d sensor cell %d,%d radius %d of %d sensed %d\n", Frame, techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				foot->SensorCell.X, foot->SensorCell.Y, foot->SensorRadius, techno->TClass->SensorsSight, (int)sensed);
		});
	int sensed_cells = 0;
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		sensed_cells += cell->Is_Sensed(PlayerPtr);
	}
	DebugString("AUTOTEST   sensors frame %d laying coverage %d, cells sensed for the player %d\n", Frame, total, sensed_cells);
}


// partsys: each live particle system, with the object it rides on.
static void Partsys_Step(StepType const &)
{
	for (int index = 0; index < ParticleSystems.Count(); index++) {
		ParticleSystemClass const * system = ParticleSystems[index];
		AbstractClass const * source = system->Source_Object();
		ObjectClass const * object = source != NULL ? source->As_ObjectClass() : NULL;
		DebugString("AUTOTEST   partsys frame %d %s lifetime %d at %d,%d,%d on %s\n", Frame, system->Class != NULL ? system->Class->Name() : "-", system->Lifetime,
			system->Get_Coord().X, system->Get_Coord().Y, system->Get_Coord().Z, object != NULL ? object->Class_Of()->Name() : "-");
	}
}


// bullets: each live projectile.
static void Bullets_Step(StepType const &)
{
	for (int index = 0; index < Bullets.Count(); index++) {
		BulletClass const * bullet = Bullets[index];
		if (bullet->Class != NULL) {
			DebugString("AUTOTEST   bullet frame %d %s firerhouse %d scalable %d firerspalette %d spawndelay %d scaled %d target %d,%d\n", Frame, bullet->Class->Name(), bullet->FirerHouse,
				(int)bullet->Class->IsScalable, (int)bullet->Class->IsFirersPalette, bullet->Class->SpawnDelay, bullet->Class->ScaledSpawnDelay,
				bullet->TarCom != NULL ? bullet->TarCom->Center_Coord().As_Cell().X : -1, bullet->TarCom != NULL ? bullet->TarCom->Center_Coord().As_Cell().Y : -1);
		}
	}
}


// bulletpalette: each live projectile with the CustomPalette of its image, whether that palette's converter draws it, and its type's Shadow flag.
static void Bulletpalette_Step(StepType const &)
{
	for (int index = 0; index < Bullets.Count(); index++) {
		BulletClass const * bullet = Bullets[index];
		if (bullet->Class == NULL) continue;
		AnimTypeClass const * image = bullet->Class->Image_Anim();
		std::string const palette = image != NULL ? image->CustomPalette : std::string();
		ConvertClass const * custom = Custom_Palette_Drawer(palette);
		DebugString("AUTOTEST   bulletpalette frame %d %s palette [%s] custom %d shadow %d\n", Frame, bullet->Class->Name(), palette.c_str(),
			custom != NULL && bullet->Body_Drawer() == custom ? 1 : 0, (int)bullet->Class->IsShadow);
	}
}


// bulletrange: each live projectile with its position, how far it has flown from where it was fired and its weapon's ProjectileRange, all in leptons.
static void Bulletrange_Step(StepType const &)
{
	for (int index = 0; index < Bullets.Count(); index++) {
		BulletClass const * bullet = Bullets[index];
		if (bullet->Class == NULL || bullet->Weapon == NULL) continue;
		Coord const here = bullet->Center_Coord();
		DebugString("AUTOTEST   bulletrange frame %d %s at %d,%d,%d flown %d range %d\n", Frame, bullet->Class->Name(), here.X, here.Y, here.Z,
			(int)bullet->Launch_Coord().Gamemd_Distance_To(TPoint2D<int>(here.X, here.Y)), (int)bullet->Weapon->ProjectileRange);
	}
}


// radbeams: how many beams of each kind are live.
static void Radbeams_Step(StepType const &)
{
	DebugString("AUTOTEST   radbeams frame %d wave %d eruption %d visible %d\n", Frame, RadBeamClass::Count(false), RadBeamClass::Count(true), RadBeamClass::Count_Visible_Eruptions());
}


// radlevel x y: the radiation level of that cell, on a line of its own so the cell line's length does not cut it off.
static void Radlevel_Step(StepType const & step)
{
	int const x = step.Argument_Int();
	DebugString("AUTOTEST   radlevel %d,%d level %.3f\n", x, step.X, Map[Cell(x, step.X)].RadLevel);
}


// quantity <TypeID>: how many of that type each house is counted as having, owned and active. A
// structure uses the building counts, and a unit, infantry or aircraft type its own counts.
static void Quantity_Step(StepType const & step)
{
	TechnoTypeClass const * ttype = Find_Type(step.Argument);
	if (ttype != NULL) {
		int const id = ttype->Fetch_Heap_ID();
		RTTIType const kind = ttype->Fetch_RTTI();
		bool const building = kind == RTTI_BUILDINGTYPE;
		bool const aircraft = kind == RTTI_AIRCRAFTTYPE;
		bool const infantry = kind == RTTI_INFANTRYTYPE;
		for (int house = 0; house < Houses.Count(); house++) {
			HouseClass * owner = Houses[house];
			CounterClass const & owned = building ? owner->BQuantity : aircraft ? owner->AQuantity : infantry ? owner->IQuantity : owner->UQuantity;
			CounterClass const & active = building ? owner->ABQuantity : aircraft ? owner->AAQuantity : infantry ? owner->AIQuantity : owner->AUQuantity;
			if (owned.Value(id) != 0 || active.Value(id) != 0) DebugString("AUTOTEST   quantity %s (%d) house %s owned %d active %d\n", step.Argument.c_str(), id, owner->Class->Name(), owned.Value(id), active.Value(id));
		}
	}
}


static void Effects_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Strength > 0 && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			AttachedEffectsClass const & effects = techno->AttachedEffects;
			int const speed = techno->Is_Foot() ? static_cast<FootClass *>(techno)->Current_Speed() : 0;
			DebugString("AUTOTEST   effects %s of %s: count %d speed x%.3f armor x%.3f firepower x%.3f rof x%.3f cloakable %d | bias armor %.3f speed %.3f firepower %.3f | speed %d strength %d arm %d limbo %d from %s\n",
				techno->TClass->Name(), techno->House->Class->Name(), effects.Count(), effects.Speed_Multiplier(), effects.Armor_Multiplier(),
				effects.Firepower_Multiplier(), effects.ROF_Multiplier(), (int)effects.Is_Cloakable(), techno->ArmorBias, techno->Is_Foot() ? static_cast<FootClass *>(techno)->SpeedBias : 1.0, techno->FirepowerBias, speed, (int)techno->Strength, (int)techno->Arm, (int)techno->IsInLimbo, effects.Describe().c_str());
		});
}


// effectheld <TypeID> <AttachEffectType>: for every live object of that type, whether it holds an active effect of that type (Phobos).
static void Effect_Held_Step(StepType const & step)
{
	std::string const effect = Word(step.Words, 3);
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Strength > 0 && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			DebugString("AUTOTEST   effectheld %s of %s %s %d limbo %d\n", techno->TClass->Name(), techno->House->Class->Name(), effect.c_str(),
				(int)techno->AttachedEffects.Phobos.Has_Active(effect.c_str()), (int)techno->IsInLimbo);
		});
}


// lobbycolors: the colors the lobbies offer, each with its name, swatch and the color scheme a player who picks it is drawn in.
static void Lobby_Colors_Step(StepType const &)
{
	DebugString("AUTOTEST   lobbycolors count %d\n", Lobby_Color_Count());
	for (int index = 0; index < Lobby_Color_Count(); index++) {
		RGBClass const swatch = Lobby_Color_RGB(index);
		int const scheme = Session.Color_Index_To_Scheme(index);
		DebugString("AUTOTEST   lobbycolor %d name %s swatch %d,%d,%d scheme %d %s\n", index, Lobby_Color_Name(index).c_str(), swatch.Get_Red(),
			swatch.Get_Green(), swatch.Get_Blue(), scheme, scheme >= 0 && scheme < ColorSchemes.Count() ? ColorSchemes[scheme]->Name : "-");
	}
}


// schemes: every color scheme by list position, then the scheme each house draws with.
static void Schemes_Step(StepType const &)
{
	for (int index = 0; index < ColorSchemes.Count(); index++) {
		DebugString("AUTOTEST   scheme %d %s\n", index, ColorSchemes[index]->Name != NULL ? ColorSchemes[index]->Name : "-");
	}
	for (int index = 0; index < Houses.Count(); index++) {
		DebugString("AUTOTEST   house %s scheme %d\n", Houses[index]->Class->Name(), Houses[index]->Scheme);
	}
}


// seq <InfantryTypeID>: the art sequences the type has, by DoType number.
static void Seq_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL && type->Fetch_RTTI() == RTTI_INFANTRYTYPE && ((InfantryTypeClass const *)type)->DoControls != NULL) {
		DoInfoStruct const * controls = ((InfantryTypeClass const *)type)->DoControls;
		for (int index = 0; index < DO_COUNT; index++) {
			if (controls[index].Count > 0) {
				DebugString("AUTOTEST   seq %s %d frame %d count %d jump %d\n", type->Name(), index, controls[index].Frame, controls[index].Count, controls[index].Jump);
			}
		}
	}
}


// plan: each computer house's base plan, node by node; a negative type is a placeholder.
static void Plan_Step(StepType const &)
{
	for (int house = 0; house < Houses.Count(); house++) {
		HouseClass * owner = Houses[house];
		if (owner == PlayerPtr || owner->Base.Nodes.Count() == 0) {
			continue;
		}
		std::string line;
		for (int index = 0; index < owner->Base.Nodes.Count(); index++) {
			int type = owner->Base.Nodes[index].Type;
			line += (type >= 0 && type < BuildingTypes.Count()) ? BuildingTypes[type]->Name() : std::to_string(type);
			line += " ";
		}
		DebugString("AUTOTEST   plan %s difficulty %d: %s\n", owner->Class->Name(), (int)owner->Difficulty, line.c_str());
	}
}


// startcheck: one line per playing house with its start cell and land, whether it holds a construction yard and a
// refinery, and its structure count; then the number of houses with each, for the more-than-eight-players tests.
static void Startcheck_Step(StepType const &)
{
	int houses = 0, yards = 0, refineries = 0, wet = 0, sat_out = 0;
	for (int house = 0; house < Houses.Count(); house++) {
		HouseClass * owner = Houses[house];
		if (owner->Class->IsMultiplayPassive) {
			continue;
		}
		if (owner->IsObserver) {
			sat_out++;
			continue;
		}
		bool yard = false, refinery = false;
		int buildings = 0;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass const * techno = Technos[index];
			if (techno->House != owner || techno->IsInLimbo || techno->Strength <= 0 || techno->What_Am_I() != RTTI_BUILDING) {
				continue;
			}
			BuildingTypeClass const * type = static_cast<BuildingClass const *>(techno)->Class;
			buildings++;
			yard = yard || type->IsConstructionYard;
			refinery = refinery || type->IsRefinery;
		}
		Cell const start = owner->BaseSpawnCell;
		LandType const land = Map.In_Radar(start) ? Map[start].Land_Type() : LAND_CLEAR;
		bool const water = land == LAND_WATER || land == LAND_ROCK;
		houses++;
		yards += yard;
		refineries += refinery;
		wet += water;
		DebugString("AUTOTEST   startcheck %s waypoint %d cell %d,%d land %d yard %d refinery %d buildings %d\n",
			(char const *)owner->IniName, owner->SpawnWaypoint, start.X, start.Y, (int)land, (int)yard, (int)refinery, buildings);
	}
	DebugString("AUTOTEST   startcheck total houses %d yards %d refineries %d onwater %d sitout %d\n", houses, yards, refineries, wet, sat_out);
}


// What a house has on the map: its structures, its harvesters, and its other vehicles, soldiers and aircraft.
struct HouseTallyType {
	int Buildings = 0;
	int Harvesters = 0;
	int Army = 0;
};


static HouseTallyType Tally_House(HouseClass const * owner)
{
	HouseTallyType tally;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House != owner || techno->IsInLimbo || techno->Strength <= 0) {
			continue;
		}
		if (techno->What_Am_I() == RTTI_BUILDING) {
			tally.Buildings++;
		} else if (techno->TClass->IsResourceGatherer) {
			tally.Harvesters++;
		} else {
			tally.Army++;
		}
	}
	return(tally);
}


static int Total_Kills(HouseClass const * owner)
{
	return(std::accumulate(std::begin(owner->UnitsKilled), std::end(owner->UnitsKilled), 0)
		+ std::accumulate(std::begin(owner->BuildingsKilled), std::end(owner->BuildingsKilled), 0));
}


// aisummary: one line per computer house with its base, power, harvesters, army, kills, losses and the structure it builds.
static void Aisummary_Step(StepType const &)
{
	for (int house = 0; house < Houses.Count(); house++) {
		HouseClass * owner = Houses[house];
		if (owner->Is_Human_Player() || owner->Class->IsMultiplayPassive || owner->Base.Nodes.Count() == 0) {
			continue;
		}
		HouseTallyType const tally = Tally_House(owner);
		int const next = owner->Base.Next_Buildable_Index(STRUCT_NONE);
		int const nexttype = next >= 0 ? owner->Base.Nodes[next].Type : STRUCT_NONE;
		DebugString("AUTOTEST   aisummary %s defeated %d buildings %d power %d/%d harvesters %d army %d kills %d lost %d builds %s next %s of %d nodes\n",
			owner->Class->Name(), (int)owner->IsDefeated, tally.Buildings, owner->Power, owner->Drain, tally.Harvesters, tally.Army, Total_Kills(owner), owner->UnitsLost + owner->BuildingsLost,
			owner->BuildStructure != STRUCT_NONE ? BuildingTypes[owner->BuildStructure]->Name() : "-",
			nexttype >= STRUCT_FIRST ? BuildingTypes[nexttype]->Name() : (next >= 0 ? std::to_string(nexttype).c_str() : "-"), owner->Base.Nodes.Count());
	}
}


// aiscore: the frame with the milliseconds this run has taken, then one line per computer house with its Computer AI and what
// a match runner counts. Earned is what the house has spent and still holds, so it includes its starting credits.
static void Aiscore_Step(StepType const &)
{
	DebugString("AUTOTEST aiscore frame %d ms %u\n", Frame, timeGetTime());
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * owner = Houses[index];
		if (owner->Is_Human_Player() || owner->Class->IsMultiplayPassive) {
			continue;
		}
		HouseTallyType const tally = Tally_House(owner);
		DebugString("AUTOTEST aiscore house %d %s %s defeated %d buildings %d harvesters %d army %d kills %d lost %d earned %d\n", index,
			owner->Class->Name(), Computer_AI_Key(owner->ComputerAI), (int)owner->IsDefeated, tally.Buildings, tally.Harvesters, tally.Army,
			Total_Kills(owner), owner->UnitsLost + owner->BuildingsLost, (int)owner->CreditsSpent + owner->Available_Money());
	}
}


// aiunits: one line per vehicle, ship, soldier and aircraft of a computer house that has somewhere to go or something to attack, and per
// harvester in any case, with its number, so a match runner can follow each one from step to step.
static void Aiunits_Step(StepType const &)
{
	DebugString("AUTOTEST aiunits frame %d\n", Frame);
	For_Technos(
		[&](TechnoClass const * techno) {
			return(techno->Is_Foot() && !techno->IsInLimbo && techno->Strength > 0 && !techno->House->Is_Human_Player() && !techno->House->Class->IsMultiplayPassive
				&& (static_cast<FootClass const *>(techno)->NavCom != NULL || techno->TarCom != NULL || techno->TClass->IsResourceGatherer));},
		[&](TechnoClass const * techno) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			Cell const cell = techno->Get_Cell();
			Cell const nav = Cell_Or_None(foot->NavCom);
			Cell const target = Cell_Or_None(foot->TarCom);
			DebugString("AUTOTEST aiunit %d %d %s %d,%d %s nav %d,%d target %d,%d fire %d moving %d team %s\n", Houses.ID(techno->House), techno->ID, techno->TClass->Name(), cell.X, cell.Y,
				MissionClass::Mission_Name(techno->Get_Mission()), nav.X, nav.Y, target.X, target.Y,
				foot->TarCom != NULL ? (int)foot->Can_Fire(foot->TarCom, foot->What_Weapon_Should_I_Use(foot->TarCom)) : -1, (int)foot->Locomotion->Is_Moving(), foot->Team != NULL ? foot->Team->Class->Name() : "-");
		});
}


static std::map<HouseClass const *, int> StanceChanges;
static std::map<HouseClass const *, int> OwnDamage;


// aiorder: one line per computer house with how its army stands: the ground soldiers outside teams, those on ore, the average number of
// others within one cell of each, those out in a fight with fewer than four others near, and the harvesters that have somewhere to
// go but stand where they stood at the last aiorder. Then the soldiers that can fire dug in, those with an enemy in reach of that
// weapon and how many of these are dug in; a weapon that strikes the ground around its soldier is left out. Last, how often its
// soldiers dug in or packed up and what damage its ground units took from their own side and from radiation since the match began.
static void Aiorder_Step(StepType const &)
{
	constexpr int OUTSIDE = 20;
	constexpr int FIGHT = 12;
	constexpr int BESIDE = 8;
	static std::map<int, Cell> _harvesters;

	std::map<int, Cell> harvesters;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & house = *Houses[index];
		if (house.Is_Human_Player() || house.Class->IsMultiplayPassive || house.IsDefeated) {
			continue;
		}
		std::vector<Cell> soldiers;
		std::vector<Cell> enemies;
		std::vector<InfantryClass const *> diggers;
		std::vector<TechnoClass *> targets;
		int gatherers = 0;
		int stuck = 0;
		for (int techno = 0; techno < Technos.Count(); techno++) {
			TechnoClass const & object = *Technos[techno];
			if (object.IsInLimbo || object.Strength <= 0 || object.House->Class->IsMultiplayPassive) {
				continue;
			}
			Cell const cell = object.Get_Cell();
			if (object.House != &house) {
				if (!house.Is_Ally(object.House) && object.Is_Weapon_Equipped()) {
					enemies.push_back(cell);
				}
				if (!house.Is_Ally(object.House) && object.Cloak != CLOAKED && (object.Is_Weapon_Equipped() || object.RTTI == RTTI_BUILDING)) {
					targets.push_back(Technos[techno]);
				}
			} else if (object.TClass->IsResourceGatherer && object.RTTI == RTTI_UNIT) {
				gatherers++;
				harvesters[object.ID] = cell;
				auto const before = _harvesters.find(object.ID);
				stuck += before != _harvesters.end() && before->second == cell && static_cast<FootClass const &>(object).NavCom != NULL ? 1 : 0;
			} else if (object.RTTI == RTTI_UNIT || object.RTTI == RTTI_INFANTRY) {
				if (object.Is_Weapon_Equipped() && !object.TClass->Is_Flyer()) {
					soldiers.push_back(cell);
				}
				if (object.RTTI == RTTI_INFANTRY) {
					InfantryClass const & soldier = static_cast<InfantryClass const &>(object);
					WeaponTypeClass const * const weapon = soldier.Class->IsDeployer && soldier.Class->IsDeployFire && soldier.Class->UndeployDelay < 0 ? soldier.Get_Class_Weapon_Data(soldier.Class->DeployFireWeapon)->Weapon : NULL;
					if (weapon != NULL && !weapon->IsAreaFire && weapon->Bullet != NULL && weapon->WarheadPtr != NULL) {
						diggers.push_back(&soldier);
					}
				}
			}
		}
		auto const count_near = [](std::vector<Cell> const & cells, Cell const & cell, int radius) {
			return(static_cast<int>(std::count_if(cells.begin(), cells.end(), [&](Cell const & other) { return(AdvancedAIRules::Cells_Between(other, cell) <= radius); })));
		};
		int on_ore = 0;
		int crowd = 0;
		int fighting = 0;
		int alone = 0;
		for (Cell const & cell : soldiers) {
			on_ore += Map[cell].Tiberium_Value() > 0 ? 1 : 0;
			crowd += count_near(soldiers, cell, 1) - 1;
			if (AdvancedAIRules::Cells_Between(cell, house.Base.PlacementCenter) > OUTSIDE && count_near(enemies, cell, FIGHT) > 0) {
				fighting++;
				alone += count_near(soldiers, cell, BESIDE) <= 4 ? 1 : 0;
			}
		}
		int in_reach = 0;
		int dug_in = 0;
		for (InfantryClass const * soldier : diggers) {
			int const slot = soldier->Class->DeployFireWeapon;
			WeaponTypeClass const & weapon = *soldier->Get_Class_Weapon_Data(slot)->Weapon;
			bool const has_target = std::any_of(targets.begin(), targets.end(), [&](TechnoClass * target) {
				return((target->In_Air() ? weapon.Bullet->IsAntiAircraft : weapon.Bullet->IsAntiGround) && weapon.WarheadPtr->Versus(target->TClass->Armor) > 0.0 && soldier->Is_Close_Enough(target, slot));
			});
			in_reach += has_target ? 1 : 0;
			dug_in += has_target && soldier->Is_Deployed() ? 1 : 0;
		}
		DebugString("AUTOTEST aiorder house %d %s soldiers %d ore %d crowd %d fighting %d alone %d harvesters %d stuck %d diggers %d reach %d dugin %d changes %d owndamage %d frame %d\n", index, Computer_AI_Key(house.ComputerAI),
			(int)soldiers.size(), on_ore, crowd * 100 / std::max(1, (int)soldiers.size()), fighting, alone, gatherers, stuck, (int)diggers.size(), in_reach, dug_in, StanceChanges[&house], OwnDamage[&house], Frame);
	}
	_harvesters = harvesters;
}


// team <TeamTypeID>: makes a team of that type for the first computer house and puts in every unit of that house no team holds.
// With "player" last, the team is the player's house's instead.
static void Team_Step(StepType const & step)
{
	bool const for_player = step.Line.size() > 7 && step.Line.compare(step.Line.size() - 7, 7, " player") == 0;
	HouseClass * enemy = for_player ? PlayerPtr : First_Computer_House(false);
	TeamTypeClass * type = TeamTypeClass::From_Name(step.Argument.c_str());
	TeamClass * team = enemy != NULL && type != NULL ? type->Create_One_Of(enemy) : NULL;
	int added = 0;
	if (team != NULL && step.Line.size() > 6 && step.Line.compare(step.Line.size() - 6, 6, " plane") == 0) {
		// The first free aircraft joins with Team::Add, not Recruit, which would clear its target (TeamClass::Recruit, 0x6EAA90).
		AircraftClass * plane = NULL;
		for (int index = 0; plane == NULL && index < Aircraft.Count(); index++) {
			if (Aircraft[index]->House == enemy && !Aircraft[index]->IsInLimbo && Aircraft[index]->Team == NULL) {
				plane = Aircraft[index];
			}
		}
		if (plane != NULL && team->Add(plane)) {
			added++;
		}
		DebugString("AUTOTEST team %s plane: %s, %d members, heap %d\n", step.Argument.c_str(), plane != NULL ? plane->TClass->Name() : "no free aircraft", added, type->Fetch_Heap_ID());
	} else {
		if (team != NULL) {
			team->IsForcedActive = true;
			For_Technos(
				[&](TechnoClass * techno) {return(techno->House == enemy && techno->Is_Foot() && !techno->IsInLimbo && ((FootClass *)techno)->Team == NULL && techno->RTTI != RTTI_AIRCRAFT);},
				[&](TechnoClass * techno) {
					if (team->Add((FootClass *)techno)) {
						added++;
					}
				});
		}
		DebugString("AUTOTEST team %s: %s, %d members, heap %d\n", step.Argument.c_str(), team != NULL ? "made" : "not made", added, type != NULL ? type->Fetch_Heap_ID() : -1);
	}
}


// teamtrace <0|1>: logs each team script line a team starts, as TEAMTRACE lines.
static void Teamtrace_Step(StepType const & step)
{
	TeamClass::TraceScripts = step.Argument_Int() != 0;
}


// detaillog <0|1> [lines]: turns the AUTOTEST lines that game code writes on its own, such as blasts and shots, off or on.
// Turning them on also starts a new line budget, of the given number of lines or the default.
static void Detaillog_Step(StepType const & step)
{
	DetailLogging = step.Argument_Int() != 0;
	if (DetailLogging) {
		DetailLineBudget = step.X > 0 ? step.X : DETAIL_LINE_BUDGET;
		DetailLinesLeft = DetailLineBudget;
	}
}


// damagetrace <TypeID|*|->: logs each hit an object of that type (`*` for any type) takes, as DAMAGETRACE lines; `-` stops them.
static void Damagetrace_Step(StepType const & step)
{
	TechnoClass::TraceAllDamage = step.Argument == "*";
	TechnoClass::TraceDamageType = step.Argument == "-" || step.Argument == "*" ? NULL : Find_Type(step.Argument);
	DebugString("AUTOTEST damagetrace %s\n", TechnoClass::TraceAllDamage ? "*" : TechnoClass::TraceDamageType != NULL ? TechnoClass::TraceDamageType->Name() : "off");
}


// animtrace <0|1>: logs each animation that is made, with its frame, type, position and delay.
static void Animtrace_Step(StepType const & step)
{
	AnimClass::TraceNew = step.Argument_Int() != 0;
}


// Whether the techno is on the map no more than `radius` cells from the cell a `field...` step names: <x> <y> <radius>.
static bool Is_In_Field(TechnoClass const * techno, StepType const & step)
{
	Cell const at = techno->Center_Coord().As_Cell();
	int const radius = Number(step.Words, 4, 0);
	return(!techno->IsInLimbo && std::abs(at.X - step.Argument_Int()) <= radius && std::abs(at.Y - step.X) <= radius);
}


// fieldclear x y radius: takes every object within that many cells of the cell off the map, without killing it, and the projectiles too.
static void Fieldclear_Step(StepType const & step)
{
	int removed = 0;
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		if (index < Technos.Count() && Is_In_Field(Technos[index], step)) {
			Technos[index]->Delete_Me();
			removed++;
		}
	}
	for (int index = Bullets.Count() - 1; index >= 0; index--) {
		Bullets[index]->Delete_Me();
	}
	DebugString("AUTOTEST   fieldclear %d\n", removed);
}


// fielddisarm x y radius: keeps the weapons of the objects there that are not the player's from firing, so a target stands still under fire.
static void Fielddisarm_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(techno->House != PlayerPtr && Is_In_Field(techno, step));},
		[](TechnoClass * techno) {techno->WeaponsDisabledFrames = INT_MAX;});
}


// fieldstrike x y radius TypeID [friend]: the player's objects there attack the nearest object of the type there, with `friend` one of the
// player's or of an ally. Writes what a click on it would do, the weapon each picks and its Can_Fire answer.
static void Fieldstrike_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 5);
	TechnoClass * target = Strike_Target(name, step.Argument_Int(), step.X, Number(step.Words, 4, 0), Word(step.Words, 6) == "friend");
	if (target == NULL) {
		DebugString("AUTOTEST   fieldstrike %s: none\n", name.c_str());
		return;
	}
	For_Technos(
		[&](TechnoClass const * techno) {return(techno->House == PlayerPtr && techno != target && Is_In_Field(techno, step));},
		[&](TechnoClass * techno) {
			int const which = techno->What_Weapon_Should_I_Use(target);
			WeaponTypeClass const * weapon = which >= 0 && techno->Get_Class_Weapon_Data(which) != NULL ? techno->Get_Class_Weapon_Data(which)->Weapon : NULL;
			DebugString("AUTOTEST   fieldstrike %s at %s: action %d weapon %d %s canfire %d\n", techno->TClass->Name(), target->TClass->Name(), (int)techno->What_Action(target),
				which, weapon != NULL ? weapon->Name() : "-", (int)techno->Can_Fire(target, which));
			// The order goes through the event queue, as a click does, so an open-topped transport's passengers get the target too.
			Give_Attack_Order(techno, target, true);
		});
}


// fieldstate x y radius: writes one line per object within that many cells of the cell with the state a weapon or an ability can change.
static void Fieldstate_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_In_Field(techno, step));},
		[&](TechnoClass * techno) {
			AttachedEffectsClass const & effects = techno->AttachedEffects;
			FootClass * foot = techno->Is_Foot() ? static_cast<FootClass *>(techno) : NULL;
			ObjectClass const * target = techno->TarCom != NULL ? techno->TarCom->As_ObjectClass() : NULL;
			Coord const at = techno->Center_Coord();
			DebugString("AUTOTEST   field frame %d id %d %s of %s at %d,%d height %d strength %d/%d mission %s target %s rank %d ammo %d gattling %d weapon %d passengers %d cloak %d disguise %s emp %d disabled %d berserk %d curtain %d warped %d warpedby %s controlledby %s perma %d parasite %s bomb %d paralysis %d drained %s magnet %d speed %d effects %d speed x%.3f armor x%.3f firepower x%.3f rof x%.3f cloakable %d from %s\n",
				Frame, techno->ID, techno->TClass->Name(), techno->House->Class->Name(), at.As_Cell().X, at.As_Cell().Y, techno->HeightAGL, (int)techno->Strength, techno->TClass->MaxStrength,
				MissionClass::Mission_Name(techno->Get_Mission()), target != NULL ? target->Class_Of()->Name() : (techno->TarCom != NULL ? "cell" : "-"), techno->Veterancy.Rank(), techno->Ammo,
				techno->CurrentGattlingStage, techno->CurrentWeaponNumber, techno->Cargo.How_Many(), (int)techno->Cloak, techno->DisguiseType != NULL ? techno->DisguiseType->Name() : "-",
				techno->StunDuration, techno->WeaponsDisabledFrames, techno->IsBerzerk ? techno->BerzerkDuration : 0, (int)techno->IronCurtainTimer, (int)techno->IsBeingWarpedOut,
				techno->WarpedBy != NULL ? techno->WarpedBy->TClass->Name() : "-", techno->MindControlledBy != NULL ? techno->MindControlledBy->TClass->Name() : "-", (int)techno->IsPermaControlled,
				techno->ParasiteEatingMe != NULL ? techno->ParasiteEatingMe->TClass->Name() : "-", (int)(techno->BombDetonateFrame != 0 && techno->BombHouse != NULL), foot != NULL ? (int)foot->ParalysisTimer : 0,
				techno->DrainingMe != NULL ? techno->DrainingMe->TClass->Name() : "-", (int)techno->IsAttackedByLocomotor, foot != NULL ? foot->Current_Speed() : 0,
				effects.Count(), effects.Speed_Multiplier(), effects.Armor_Multiplier(), effects.Firepower_Multiplier(), effects.ROF_Multiplier(), (int)effects.Is_Cloakable(), effects.Describe().c_str());
		});
}


// shotlog <0|1>: logs each projectile that bursts, as SHOTTRACE lines (BulletClass::Trace_Shot).
static void Shotlog_Step(StepType const & step)
{
	BulletClass::TraceShots = step.Argument_Int() != 0;
	DebugString("AUTOTEST shotlog %d\n", (int)BulletClass::TraceShots);
}


// landscan x y width height: writes one line per row of the block, two characters per cell: its land type as a digit and
// its height level as a letter from a, or ## for a cell with a structure or terrain object. A script uses it to find open
// ground to build a test on.
static void Landscan_Step(StepType const & step)
{
	int const left = step.Argument_Int();
	int const top = step.X;
	int const width = Number(step.Words, 4, 0);
	int const height = Number(step.Words, 5, 0);
	for (int y = top; y < top + height; y++) {
		std::string row;
		for (int x = left; x < left + width; x++) {
			Cell const cell(x, y);
			if (!Map.Is_Valid(cell)) {
				row += "..";
				continue;
			}
			CellClass const & cellptr = Map[cell];
			if (cellptr.Cell_Building() != NULL || cellptr.Cell_Terrain() != NULL) {
				row += "##";
				continue;
			}
			row += (char)('0' + (int)cellptr.Land_Type() % 10);
			row += (char)('a' + std::clamp((int)cellptr.Height, 0, 25));
		}
		DebugString("AUTOTEST   landscan %d,%d %s\n", left, y, row.c_str());
	}
}


// buildtrace <0|1>: logs each structure a computer house starts and places, as BUILDTRACE lines.
static void Buildtrace_Step(StepType const & step)
{
	HouseClass::TraceBuilding = step.Argument_Int() != 0;
}


// takeover: hands the player's house to the computer, as the event for a player who left a network match does.
static void Takeover_Step(StepType const &)
{
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::REMOVEPLAYER, PlayerPtr->HeapID));
}


// basenodecell <TypeID> x y: gives each unbuilt node of that structure in the first computer house's base plan the cell, as
// the plan of a structure that was built there and lost has.
static void Basenodecell_Step(StepType const & step)
{
	HouseClass * house = First_Computer_House(false);
	TechnoTypeClass const * type = Find_Type(step.Argument);
	int nodes = 0;
	for (int index = 0; house != NULL && type != NULL && type->RTTI == RTTI_BUILDINGTYPE && index < house->Base.Nodes.Count(); index++) {
		if (house->Base.Nodes[index].Type == type->Fetch_Heap_ID() && !house->Base.Is_Built(index)) {
			house->Base.Nodes[index].CellID = Cell(step.X, step.Y);
			nodes++;
		}
	}
	DebugString("AUTOTEST basenodecell %s: %d nodes at %d,%d\n", step.Argument.c_str(), nodes, step.X, step.Y);
}


static void Teams_Step(StepType const &)
{
	for (int index = 0; index < Teams.Count(); index++) {
		TeamClass * team = Teams[index];
		int members = 0;
		for (FootClass * member = team->Get_Member(); member != NULL; member = member->Member) {
			members++;
		}
		TeamMissionClass mission = team->Script != NULL ? team->Script->Get_Current_Mission() : TeamMissionClass(TMISSION_NONE, 0);
		ScriptTypeClass const * script = team->Script != NULL ? team->Script->Get_Type() : NULL;
		DebugString("AUTOTEST   team %s house %s members %d mission %d data %d moving %d hasbeen %d full %d under %d script %s line %d/%d\n",
			team->Class->Name(), team->House->Class->Name(), members, (int)mission.Mission, mission.Data.Value,
			(int)team->IsMoving, (int)team->IsHasBeen, (int)team->IsFullStrength, (int)team->IsUnderStrength,
			script != NULL ? script->Name() : "-", team->Script != NULL ? team->Script->Get_Line() : -1, script != NULL ? script->MissionCount : 0);
		if (team->IsUnderStrength || !team->IsFullStrength) {
			TEAM_MEMBER_LIST missing;
			team->Team_Members(missing);
			std::string names;
			for (int m = 0; m < missing.Count(); m++) {
				names += std::string(" ") + missing[m]->Name() + (team->House->Can_Build(missing[m], false, false) == 0 ? ("(cannot lvl" + std::to_string(missing[m]->Level) + " req" + std::to_string(missing[m]->RequiredHouses) + " forb" + std::to_string(missing[m]->ForbiddenHouses) + " unb" + std::to_string((int)missing[m]->IsUnbuildable) + " own" + std::to_string(missing[m]->Ownable) + " mask" + std::to_string(team->House->Own_Mask()) + ")") : std::string(""));
			}
			DebugString("AUTOTEST     team %s missing%s\n", team->Class->Name(), names.c_str());
			DebugString("AUTOTEST     team %s group %d recruiter %d priority %d\n", team->Class->Name(), team->Class->Get_Group(), (int)team->Class->IsRecruiter, (int)team->Class->RecruitPriority);
			for (int t = 0; t < team->Class->TaskForce->ClassCount; t++) {
				DebugString("AUTOTEST       force %d %s want %d have %d\n", t, team->Class->TaskForce->Members[t].Class->Name(), team->Class->TaskForce->Members[t].Quantity, team->Quantity[t]);
			}
			for (int i = 0; i < Infantry.Count(); i++) {
				InfantryClass * soldier = Infantry[i];
				if (soldier->House != team->House) continue;
				bool wanted = false;
				for (int t = 0; t < team->Class->TaskForce->ClassCount; t++) {
					if (team->Class->TaskForce->Members[t].Class == soldier->Class_Of()) wanted = true;
				}
				if (!wanted) continue;
				int typeindex = 0;
				DebugString("AUTOTEST       cand %s cell %d,%d group %d team %s mission %d radio %d recruitable %d limbo %d canadd %d\n", soldier->Class->Name(),
					soldier->Get_Cell().X, soldier->Get_Cell().Y, soldier->Group, soldier->Team != NULL ? soldier->Team->Class->Name() : "-", (int)soldier->Mission, (int)soldier->In_Radio_Contact(),
					(int)soldier->IsTeamRecruitable, (int)soldier->IsInLimbo, (int)team->Can_Add(soldier, typeindex));
			}
		}
	}
}


static void Banims_Step(StepType const &)
{
	for (int slot = 0; slot < BANIM_COUNT; slot++) {
		int count = 0;
		int garrisoned = 0;
		int effect = 0;
		char const * example = "";
		for (int index = 0; index < BuildingTypes.Count(); index++) {
			BuildingTypeClass::AnimDataType const & data = BuildingTypes[index]->AnimData[slot];
			if (data.Anim[0] != '\0') {
				count++;
				example = BuildingTypes[index]->Name();
			}
			if (std::strcmp(data.AnimGarrisoned, data.Anim) != 0) garrisoned++;
			if (data.PoweredEffect || data.PoweredSpecial) effect++;
		}
		DebugString("AUTOTEST   banim slot %d used %d garrisoned %d effect %d e.g. %s\n", slot, count, garrisoned, effect, example);
	}
}


// poweronline <TypeID>: for each building of that type, whether it is in service (Is_Powered_On, BuildingClass::IsPowerOnline 0x4555D0),
// its mission and building state, whether its gap field runs and whether its sensor array is switched on.
static void Poweronline_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		DebugString("AUTOTEST   poweronline %s at %d,%d mission %d bstate %d online %d gap %d sensing %d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			(int)building->Mission, (int)building->BState, (int)building->Is_Powered_On(), (int)building->IsGeneratingGap, (int)building->IsSensing);
	});
}


// powerreadout <TypeID>: for each building of that type, its mission and what it adds to its house (Power_Output, Power_Drain, whether it is in service),
// then the house's power, drain and whether the house is short of power. Reads the totals gamemd's HouseClass::UpdatePower (0x508C30) sums.
static void Powerreadout_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		HouseClass const * house = building->House;
		DebugString("AUTOTEST   powerreadout %s frame %d mission %d bstate %d output %d drain %d online %d house power %d drain %d low %d\n", building->Class->Name(), (int)Frame, (int)building->Mission, (int)building->BState, building->Power_Output(), building->Power_Drain(), (int)building->Is_Powered_On(), house->Power, house->Drain, (int)(house->Power_Fraction() < 1.0));
	});
}


// banimstate <TypeID>: for each building of that type, the animation in each slot with its stage, rate and whether it is held still.
static void Banimstate_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		DebugString("AUTOTEST   banimstate %s at %d,%d health %d/%d bstate %d stage %d rate %d power %d house %s\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			(int)building->Strength, (int)building->Class->MaxStrength, (int)building->BState, building->Fetch_Stage(), building->Fetch_Rate(), (int)building->Is_Powered_On(), building->House->Class->Name());
		DebugString("AUTOTEST     buildup start %d count %d rate %d ready %d mission %d queue %d\n", building->Class->Anims[BSTATE_CONSTRUCTION].Start, building->Class->Anims[BSTATE_CONSTRUCTION].Count,
			building->Class->Anims[BSTATE_CONSTRUCTION].Rate, (int)building->IsReadyToCommence, (int)building->Mission, (int)building->MissionQueue);
		for (int slot = 0; slot < BANIM_COUNT; slot++) {
			AnimClass const * anim = building->Anims[slot];
			char const * wanted = building->Class->AnimData[slot].Anim;
			if (anim == NULL && wanted[0] == '\0') continue;
			DebugString("AUTOTEST     slot %d wants %s damaged %s: %s stage %d rate %d disabled %d\n", slot, wanted, building->Class->AnimData[slot].AnimDamaged,
				anim != NULL ? anim->Class->Name() : "(none)", anim != NULL ? anim->Fetch_Stage() : -1, anim != NULL ? anim->Fetch_Rate() : -1, anim != NULL ? (int)anim->Is_Disabled() : -1);
		}
	});
}


// bshape <TypeID>: for each building of that type, its health, state and mission, whether its animations are the damaged forms, and the body frame drawn, as BuildingClass::Body_Frame gives it for the image's frame count.
static void Bshape_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		ShapeSet const * image = (ShapeSet const *)building->Get_Image_Data();
		int shape = building->Shape_Number();
		int frames = image != NULL ? image->Get_Count() : 0;
		int drawn = frames > 0 ? building->Body_Frame(frames) : shape;
		DebugString("AUTOTEST   bshape %s at %d,%d health %.3f yellow %.3f bstate %d mission %d shape %d drawn %d frames %d damaged anims %d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			building->HealthRatio, Rule->ConditionYellow, (int)building->BState, (int)building->Mission, shape, drawn, frames, (int)building->IsDamagedAnims);
	});
}


// bshadow <TypeID>: for each building of that type, the frame its body is drawn from, the frame its shadow is drawn from (half the image's frames further on), and how many pixels that shadow frame sets.
static void Bshadow_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [&](BuildingClass const * building) {
		ShapeSet const * image = (ShapeSet const *)building->Get_Image_Data();
		int const frames = image != NULL ? image->Get_Count() : 0;
		if (frames == 0) return;

		int const body = building->Body_Frame(frames);
		int const shadow = body + frames / 2;
		Rect const rect = image->Get_Rect(shadow);
		int pixels = 0;
		unsigned char const * data = (unsigned char const *)image->Get_Data(shadow);
		if (data != NULL && image->Is_RLE_Compressed(shadow)) {
			// Each row is a 16-bit length that counts itself, then pixels where a zero byte is followed by the length of a transparent run.
			for (int row = 0; row < rect.Height; row++) {
				int const length = data[0] | (data[1] << 8);
				for (unsigned char const * at = data + 2; at < data + length; at += (*at == 0 ? 2 : 1)) {
					pixels += (*at != 0);
				}
				data += length;
			}
		} else if (data != NULL) {
			for (int at = 0; at < rect.Width * rect.Height; at++) {
				pixels += (data[at] != 0);
			}
		}
		DebugString("AUTOTEST   bshadow %s at %d,%d body frame %d shadow frame %d of %d is %dx%d with %d pixels\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			body, shadow, frames, rect.Width, rect.Height, pixels);
	});
}


// infstate <TypeID>: for each soldier of that type, the sequence it plays with its stage, the shape drawn, its facing and where it is.
static void Infstate_Step(StepType const & step)
{
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * soldier = Infantry[index];
		if (soldier->IsInLimbo || stricmp(soldier->Class->Name(), step.Argument.c_str()) != 0) continue;
		DebugString("AUTOTEST   infstate %s at %d,%d doing %d stage %d shape %d facing %d prone %d mission %d height %d fear %d jjturn %d tardir %d\n", soldier->Class->Name(), soldier->Get_Cell().X, soldier->Get_Cell().Y,
			(int)soldier->Doing, soldier->Fetch_Stage(), soldier->Shape_Number(), (int)soldier->PrimaryFacing.Current().As_Dir8(), (int)soldier->IsProne, (int)soldier->Mission, (int)soldier->HeightAGL, (int)soldier->Fear, (int)soldier->Class->IsJumpJetTurn, soldier->TarCom != NULL ? (int)soldier->Direction(soldier->TarCom).As_Dir8() : -1);
	}
}


// unitstate <TypeID>: for each vehicle of that type, its house, cell, mission, team and whether its DeploysInto structure fits where it stands.
static void Unitstate_Step(StepType const & step)
{
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * unit = Units[index];
		if (unit->IsInLimbo || stricmp(unit->Class->Name(), step.Argument.c_str()) != 0) continue;
		int fits = -1;
		if (unit->Class->DeploysInto != NULL) {
			fits = unit->Class->DeploysInto->Legal_Placement(unit->PositionCell, NULL) ? 1 : 0;
		}
		DebugString("AUTOTEST   unitstate %s house %s at %d,%d mission %d queued %d team %s navcom %d strength %d deployfits %d\n", unit->Class->Name(), unit->House->Class->Name(), unit->Get_Cell().X, unit->Get_Cell().Y,
			(int)unit->Mission, (int)unit->MissionQueue, unit->Team != NULL ? unit->Team->Class->Name() : "-", unit->NavCom != NULL ? 1 : 0, (int)unit->Strength, fits);
			DebugString("AUTOTEST   rank %s %d\n", unit->Class->Name(), Rank_Of(unit->Veterancy));
	}
}


// rockerlink <TypeID>: for each object of that type, the house and cell of the unit it is DirectRocker-linked to (or "-"), and whether its type is Pushy.
static void Rockerlink_Step(StepType const & step)
{
	For_Technos(
		[&](TechnoClass const * techno) {return(Is_Techno_On_Map_Named(techno, step.Argument));},
		[&](TechnoClass const * techno) {
			TechnoClass const * partner = techno->DirectRockerLinkedUnit;
			DebugString("AUTOTEST   rockerlink %s house %s at %d,%d linked %s house %s at %d,%d pushy %d\n", techno->TClass->Name(), techno->House->Class->Name(), techno->Get_Cell().X, techno->Get_Cell().Y,
				partner != NULL ? partner->TClass->Name() : "-", partner != NULL ? partner->House->Class->Name() : "-", partner != NULL ? partner->Get_Cell().X : -1, partner != NULL ? partner->Get_Cell().Y : -1, techno->TClass->IsPushy ? 1 : 0);
		});
}


// forgetarmors: drops the armor types and cursors the rules declare, as in a game that has just been started, and logs how many
// armor types are left.
static void Forgetarmors_Step(StepType const &)
{
	Clear_Armor_Types();
	MouseClass::Forget_Cursors();
	DebugString("AUTOTEST   forgetarmors: %d armor types, Ares rules %d\n", Armor_Type_Count(), Are_Ares_Rules() ? 1 : 0);
}


// oldsave <file>: rewrites a saved game as a build before Beta 38 wrote it, without the listing fields added since.
static void Oldsave_Step(StepType const & step)
{
	std::string const path = Saved_Game_Name(step.Argument.c_str());
	SaveFileClass file;
	SaveVersionInfo info;
	bool written = false;
	if (file.Read(path.c_str()) == SaveFileClass::RESULT_OK && info.Load(file)) {
		info.Set_Armor_Types(std::nullopt);
		info.Set_Campaign_Name(std::nullopt);
		file.Clear_Fields();
		info.Save(file);
		written = file.Write(path.c_str()) == SaveFileClass::RESULT_OK;
	}
	DebugString("AUTOTEST   oldsave %s: %s\n", step.Argument.c_str(), written ? "written" : "failed");
}


// smudgeline <value>: reads a [Smudge] line with that value as a map's is read, and logs that the read came back.
static void Smudgeline_Step(StepType const & step)
{
	std::string const text = "[Smudge]\r\n1=" + step.Argument + "\r\n";
	BufferStraw straw(text.data(), (int)text.size());
	CCINIClass ini;
	ini.Load(straw, false, false, "smudgeline");
	SmudgeClass::Read_INI(ini);
	DebugString("AUTOTEST   smudgeline %s: read\n", step.Argument.c_str());
}


// timedsave: asks for a timed save at once, as the interval running out does.
static void Timedsave_Step(StepType const &)
{
	SaveManager.Autosave.Arm();
}


// matchsave: asks every machine of a network match to save it on the same frame, as Save in the game menu does.
static void Matchsave_Step(StepType const &)
{
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SAVEGAME));
}


// matchload [place]: asks every machine to load a save of the network match, as the host's pick in the load list does. The saves
// offered are counted from the newest, which is 0 and the one without a place. "matchload wait" is for the machines that did not
// ask. The lines after either one run in the loaded game.
static void Matchload_Step(StepType const & step)
{
	if (step.Argument == "wait") {
		IsMatchLoadAwaited = true;
		return;
	}
	SaveManager.Finish_Match_Save();
	std::vector<MatchSaveType> const saves = SaveManager.Loadable_Match_Saves();
	int const place = step.Argument_Int();
	bool const asked = place >= 0 && place < (int)saves.size() && SaveManager.Multiplayer_Load_Request(saves[place].Slot);
	IsMatchLoadAwaited = asked;
	DebugString("AUTOTEST matchload %d: %d saves offered, %s\n", place, (int)saves.size(), asked ? "asked" : "refused");
}


// campaign [turn]: logs the running mission's campaign. With "turn" the first campaign of the list goes to its end before that,
// so every other one has a new number, as when a mission pack is switched on or off. The mission keeps its campaign, and a load
// reads the list again in its own order.
static void Campaign_Step(StepType const & step)
{
	if (step.Argument == "turn" && Campaigns.Count() > 0) {
		CampaignClass * const first = Campaigns[0];
		Campaigns.Delete(first);
		Campaigns.Add(first);
		if (Scen->Campaign != CAMPAIGN_NONE) {
			Scen->Campaign = CampaignType(Scen->Campaign == 0 ? Campaigns.Count() - 1 : Scen->Campaign - 1);
		}
	}
	DebugString("AUTOTEST   campaign %s of %s, number %s the list\n", Campaign_Save_Name(Scen->Campaign).c_str(), Scen->ScenarioName,
		Scen->Campaign >= 0 && Scen->Campaign < Campaigns.Count() ? "in" : "outside");
}


// loadfile <file>: loads that saved game, and logs whether it loaded and whether the scenario's input is locked.
static void Loadfile_Step(StepType const & step)
{
	bool const loaded = LoadOptionsClass().Load_File(step.Argument.c_str());
	DebugString("AUTOTEST   loadfile %s: %s, input locked %d\n", step.Argument.c_str(), loaded ? "loaded" : "failed", Scen->IsInputLocked ? 1 : 0);
}


// missionsave [load]: logs the save the lost mission window offers now, and loads it with "load".
static void Missionsave_Step(StepType const & step)
{
	FileEntryClass save;
	if (!SaveManager.Find_Mission_Save(save)) {
		DebugString("AUTOTEST missionsave: none\n");
		return;
	}
	DebugString("AUTOTEST missionsave: %s [%s]\n", save.Filename, save.Descr);
	if (step.Argument == "load") {
		bool const loaded = LoadOptionsClass().Load_File(save.Filename);
		DebugString("AUTOTEST missionsave: %s on frame %d\n", loaded ? "loaded" : "failed", Frame);
	}
}


// savetrip <name> <frame> <frames> [dump frame]: saves on that frame or the first one after it on which a player could save, plays the frames,
// loads the save, takes the script back to where it stood, and plays the same frames again. Logs whether each had the same state hash.
// savetrip <name> resume: plays them in a new process from the files the first one left, with the same script lines.
// savetrip quit: ends the run once every savetrip is done.
static void Savetrip_Step(StepType const & step)
{
	if (step.Argument == "quit") {
		QuitAfterSaveTrips = true;
		return;
	}
	SaveTripType trip;
	trip.Name = step.Argument;
	if (Word(step.Words, 3) != "resume") {
		trip.Frame = std::max(Number(step.Words, 3, 0), Frame);
		trip.Span = std::max(Number(step.Words, 4, 1), 1);
		trip.ExtraDump = Number(step.Words, 5, 0);
		SaveTrips.push_back(trip);
		return;
	}
	trip.IsResumed = true;
	if (!Read_Save_Trip(trip)) {
		DebugString("AUTOTEST savetrip %s: no files of a first process\n", trip.Name.c_str());
		return;
	}
	trip.ExtraDump = Number(step.Words, 4, 0);
	Load_Save_Trip(trip);
	SaveTrips.push_front(trip);
}


// refusedload: loads a copy of the quick save with one byte of its content changed, and logs whether the running game still
// takes input after it was refused.
static void Refusedload_Step(StepType const &)
{
	static char const * const NAME = "DAMAGED.SAV";
	std::string const path = Saved_Game_Name(NAME);
	CopyFileA(Saved_Game_Name(SaveManager.Quick_Save_File().c_str()).c_str(), path.c_str(), FALSE);
	std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
	file.seekg(-100, std::ios::end);
	std::streamoff const at = file.tellg();
	char const changed = (char)~file.get();
	file.seekp(at);
	file.put(changed);
	file.close();
	bool const loaded = LoadOptionsClass().Load_File(NAME);
	DebugString("AUTOTEST refusedload: %s, unplayable %d, scenario active %d, map active %d\n", loaded ? "loaded" : "refused",
		Load_Left_Game_Unplayable() ? 1 : 0, ScenarioActive ? 1 : 0, TacticalActive ? 1 : 0);
	DeleteFileA(path.c_str());
}


// playanim <AnimTypeID> x y [house]: plays one loop of that animation over the cell, owned by the house when one is named.
static void Playanim_Step(StepType const & step)
{
	AnimTypeClass const * type = AnimTypeClass::Find_Or_Make(step.Argument.c_str());
	if (type != NULL) {
		AnimClass * anim = new AnimClass(type, Map[Cell(step.X, step.Y)].Center_Coord());
		HouseClass const * owner = step.Words.size() > 5 ? Named_House(step.Words[5]) : NULL;
		if (owner != NULL) {
			anim->OwnerHouse = (HousesType)owner->HeapID;
		}
	}
}

// alphashapes: how many light shapes exist. The shape of an animation with an alpha image must go when the animation does.
static void Alphashapes_Step(StepType const &)
{
	DebugString("AUTOTEST alphashapes %d\n", AlphaShapes.Count());
}




// blackout <frames>: a spy's power blackout of that many frames on the player's house.
static void Blackout_Step(StepType const & step)
{
	PlayerPtr->Start_Power_Blackout(step.Argument_Int());
}


// emp <duration> x y: an EM pulse of radius 2 and that duration on the cell, from no source.
static void Emp_Step(StepType const & step)
{
	new EMPulseClass(Cell(step.X, step.Y), 2, step.Argument_Int(), NULL);
}


// cameos: each sidebar strip's cameos in display order, with the type and whether the player may build it now.
static void Cameos_Step(StepType const &)
{
	for (int column = 0; column < SidebarClass::COLUMNS; column++) {
		for (int index = 0; index < Map.Column[column].BuildableCount; index++) {
			SidebarClass::StripClass::BuildType const & entry = Map.Column[column].Buildables[index];
			TechnoTypeClass const * tech = Fetch_Techno_Type(entry.BuildableType, entry.BuildableID);
			DebugString("AUTOTEST   cameo column %d slot %d %s id %d can %d\n", column, index, tech != NULL ? tech->Name() : "(superweapon)",
				entry.BuildableID, tech != NULL ? PlayerPtr->Can_Build(tech, false, true) : -2);
		}
	}
}


// Presses the type's visible cameo through the cameo's own action, so the Shift state the script holds decides what the
// press does, as it does for a player. Returns false when no strip shows the cameo.
static bool Press_Cameo(TechnoTypeClass const * type, bool right)
{
	for (int column = 0; type != NULL && column < SidebarClass::COLUMNS; column++) {
		SidebarClass::StripClass & strip = Map.Column[column];
		for (int index = 0; index < strip.BuildableCount; index++) {
			if (Fetch_Techno_Type(strip.Buildables[index].BuildableType, strip.Buildables[index].BuildableID) != type) {
				continue;
			}
			int const slot = index - strip.TopIndex;
			if (slot < 0 || slot >= Map.Max_Visible()) {
				continue;
			}
			SidebarClass::StripClass::SelectClass & cameo = SidebarClass::StripClass::SelectButton[column][slot];
			cameo.Set_Owner(strip, slot);
			if (right) {
				cameo.Press_Right();
			} else {
				cameo.Press_Left();
			}
			return(true);
		}
	}
	return(false);
}


// clickcameo <TypeID>: left-clicks the type's visible cameo, which starts, resumes or places its production as a click does.
static void Clickcameo_Step(StepType const & step)
{
	bool const offered = Press_Cameo(Find_Type(step.Argument), false);
	DebugString("AUTOTEST   clickcameo %s: %s\n", step.Argument.c_str(), offered ? "offered" : "no cameo");
}


// cameopress <TypeID> left|right: presses the type's visible cameo, as clickcameo does for the left button.
static void Cameopress_Step(StepType const & step)
{
	std::string after_name;
	std::string const name = Split_Argument(step.Argument, 1, after_name).front();
	bool const right = after_name.find("right") != std::string::npos;
	SuperWeaponType const super = SuperWeaponTypeClass::From_Name(name.c_str());
	if (super != SUPER_NONE) {
		SidebarClass::Press_Super_Weapon(super, right);
		DebugString("AUTOTEST   cameopress %s %s: pressed\n", name.c_str(), right ? "right" : "left");
		return;
	}
	TechnoTypeClass const * type = Find_Type(name);
	bool const pressed = Press_Cameo(type, right);
	DebugString("AUTOTEST   cameopress %s %s: %s\n", name.c_str(), right ? "right" : "left",
		type == NULL ? "no such type" : (pressed ? "pressed" : "no visible cameo"));
}


// queuestate <TypeID>: how many of the type the player's factory holds, in production and queued, how many
// are queued behind the one in production, and the player's credits.
static void Queuestate_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		RTTIType const rtti = type->Fetch_RTTI();
		FactoryClass * factory = PlayerPtr->Fetch_Factory(rtti, type->Fetch_Heap_ID());
		DebugString("AUTOTEST   queuestate %s: pending %d queued %d credits %d\n", type->Name(),
			factory != NULL ? factory->Total(type) : 0, factory != NULL ? factory->Queued_Count() : 0, PlayerPtr->Available_Money());
	}
}


// prereqs <TypeID>: the prerequisites the type lists, then each type of any kind whose Prerequisite list names it.
static void Prereqs_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		for (int index = 0; index < type->Prerequisite.Count(); index++) {
			int const pre = type->Prerequisite[index];
			DebugString("AUTOTEST   prereq of %s: %d %s\n", type->Name(), pre, pre >= 0 && pre < BuildingTypes.Count() ? BuildingTypes[pre]->Name() : "(group)");
		}
		// Prerequisite entries name structures by heap ID, so only a structure can be named by another type.
		if (type->Fetch_RTTI() == RTTI_BUILDINGTYPE) {
			int const id = type->Fetch_Heap_ID();
			Note_Gated_Types(BuildingTypes, id, type->Name());
			Note_Gated_Types(UnitTypes, id, type->Name());
			Note_Gated_Types(InfantryTypes, id, type->Name());
			Note_Gated_Types(AircraftTypes, id, type->Name());
		}
	}
}


// selected: the number of selected objects and their types.
static void Selected_Step(StepType const &)
{
	std::string types;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		types += " ";
		types += CurrentObject[index]->Class_Of()->Name();
	}
	DebugString("AUTOTEST   selected %d:%s\n", CurrentObject.Count(), types.c_str());
}


// defeat <house>: runs the defeat HouseClass::AI runs once a house has nothing left, on the named
// house ("player" or a house name as the waits name one). Every copy of a network game must run it on the same frame.
static void Defeat_Step(StepType const & step)
{
	HouseClass * house = Named_House(step.Argument);
	if (house == NULL || house->IsDefeated) {
		DebugString("AUTOTEST defeat %s: %s\n", step.Argument.c_str(), house == NULL ? "no such house" : "already defeated");
	} else {
		house->Defeat_Now("autotest step");
		DebugString("AUTOTEST defeat %s: defeated frame %d, local %d\n", house->Class->Name(), Frame, (int)(house == PlayerPtr));
	}
}


// giveup: the event the player's surrender sends in a network game.
static void Giveup_Step(StepType const &)
{
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::DESTRUCT));
	DebugString("AUTOTEST giveup %s: sent frame %d\n", PlayerPtr->Class->Name(), Frame);
}


// houseobjects <house>: the objects the house owns, by kind, and the ones it originally owns.
static void Houseobjects_Step(StepType const & step)
{
	HouseClass * house = Named_House(step.Argument);
	if (house == NULL) {
		DebugString("AUTOTEST houseobjects %s: no such house\n", step.Argument.c_str());
	} else {
		int units = 0;
		int infantry = 0;
		int aircraft = 0;
		int buildings = 0;
		int limbo = 0;
		int original = 0;
		int living_units = 0;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->Original_Owner() == house) {
				original++;
			}
			if (techno->House != house) {
				continue;
			}
			if (techno->IsInLimbo) {
				limbo++;
				continue;
			}
			switch (techno->RTTI) {
				case RTTI_UNIT: units++; break;
				case RTTI_INFANTRY: infantry++; break;
				case RTTI_AIRCRAFT: aircraft++; break;
				case RTTI_BUILDING: buildings++; break;
				default: break;
			}
		}
		for (int index = 0; index < Units.Count(); index++) {
			if (Units[index]->House == house && Units[index]->IsActive) {
				living_units++;
			}
		}
		DebugString("AUTOTEST houseobjects %s frame %d: units %d infantry %d aircraft %d buildings %d limbo %d original %d living units %d defeated %d\n",
			house->Class->Name(), Frame, units, infantry, aircraft, buildings, limbo, original, living_units, (int)house->IsDefeated);
	}
}


// shortgame <0|1>: the Short Game option on this copy.
static void Shortgame_Step(StepType const & step)
{
	Session.Options.ShortGame = step.Argument_Int() != 0;
	DebugString("AUTOTEST shortgame %d frame %d\n", (int)Session.Options.ShortGame, Frame);
}


// aiknows [list]: one line for each computer house that plays the advanced AI, with the enemy objects it has a record of and how
// many of those are gone from the map or stand elsewhere; with list, one more line for each object.
static void Aiknows_Step(StepType const & step)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & house = *Houses[index];
		if (house.AdvancedAI == nullptr) {
			continue;
		}
		int buildings = 0;
		int lost = 0;
		int stale = 0;
		int worth = 0;
		for (SightingType const & sighting : house.AdvancedAI->What_It_Knows().Sightings()) {
			TechnoClass const * real = NULL;
			for (int techno = 0; techno < Technos.Count() && real == NULL; techno++) {
				real = Technos[techno]->ID == sighting.ID ? Technos[techno] : NULL;
			}
			buildings += sighting.Is_Building() ? 1 : 0;
			lost += sighting.IsPlaceKnown ? 0 : 1;
			stale += real == NULL || real->Get_Cell() != sighting.Place ? 1 : 0;
			worth += sighting.Worth();
			if (step.Argument == "list") {
				DebugString("AUTOTEST   aiknows %s of %s at %d,%d seen %d health %d known %d\n", sighting.Type->Name(), sighting.Owner->Class->Name(), sighting.Place.X, sighting.Place.Y,
					sighting.SeenFrame, sighting.Health, (int)sighting.IsPlaceKnown);
			}
		}
		DebugString("AUTOTEST aiknows house %d %s objects %d buildings %d lost %d stale %d worth %d frame %d\n", index, house.Class->Name(),
			(int)house.AdvancedAI->What_It_Knows().Sightings().size(), buildings, lost, stale, worth, Frame);
	}
}


// computerai [Classic|Improved|Advanced]: sets how the computer players think on this copy, and writes the match's setting and each computer house's.
static void Computerai_Step(StepType const & step)
{
	bool const change = !step.Argument.empty();
	if (change) {
		Session.Options.ComputerAI = Computer_AI_From_Key(step.Argument, Session.Options.ComputerAI.All);
	}
	DebugString("AUTOTEST computerai %s frame %d\n", Session.Options.ComputerAI.Describe().c_str(), Frame);
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass & house = *Houses[index];
		if (house.Is_Human_Player() || house.Class->IsMultiplayPassive) {
			continue;
		}
		if (change) {
			house.ComputerAI = Session.Options.ComputerAI.All;
		}
		DebugString("AUTOTEST computerai house %d %s %s\n", index, house.Class->Name(), Computer_AI_Key(house.ComputerAI));
	}
}


// housenames: writes the name each house shows to the players.
static void Housenames_Step(StepType const &)
{
	for (int index = 0; index < Houses.Count(); index++) {
		DebugString("AUTOTEST   house %d %s is named %s\n", index, Houses[index]->Class->Name(), (char const *)Houses[index]->IniName);
	}
}


// aistyle <house> <style>: the style of an advanced computer player: Balanced, Rusher, Defender or Raider. Every copy of a network match has to
// set the same one in the same frame.
static void Aistyle_Step(StepType const & step)
{
	HouseClass * house = Named_House(step.Argument);
	if (house == NULL) return;
	house->PlayStyle = Play_Style_From_Key(Word(step.Words, 3), house->PlayStyle);
	DebugString("AUTOTEST aistyle %s %s frame %d\n", house->Class->Name(), Play_Style_Weights(house->PlayStyle).Key, Frame);
}


static std::vector<int> AirTeamHouses;		// The houses airteams steps named.
static std::vector<int> GroundTeamHouses;	// The houses groundteams steps named.


// airteams <house>: that computer house picks no team with a member that does not fly, so its army is aircraft.
static void Airteams_Step(StepType const & step)
{
	HouseClass const * house = Named_House(step.Argument);
	if (house == NULL) return;
	AirTeamHouses.push_back(house->HeapID);
	DebugString("AUTOTEST airteams %s\n", house->Class->Name());
}


// groundteams <house>: that computer house picks no team with a member that flies.
static void Groundteams_Step(StepType const & step)
{
	HouseClass const * house = Named_House(step.Argument);
	if (house == NULL) return;
	GroundTeamHouses.push_back(house->HeapID);
	DebugString("AUTOTEST groundteams %s\n", house->Class->Name());
}


// aidefense: for each computer house, what it expects of its enemies and the base defenses it has planned and built.
static void Aidefense_Step(StepType const &)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (house->Is_Human_Player() || house->Class->IsMultiplayPassive || house->IsDefeated) continue;
		int planned = 0;
		int antiair = 0;
		for (int node = 0; node < house->Base.Nodes.Count(); node++) {
			int const type = house->Base.Nodes[node].Type;
			if (type == -1 || (type >= STRUCT_FIRST && BuildingTypes[type]->IsBaseDefense)) planned++;
			if (type >= STRUCT_FIRST && BuildingTypes[type]->IsBaseDefense && BuildingTypes[type]->AntiAirValue > 0) antiair++;
		}
		int built = 0;
		int antiair_built = 0;
		for (int building = 0; building < Buildings.Count(); building++) {
			BuildingClass * object = Buildings[building];
			if (object->House != house || object->IsInLimbo || !object->Class->IsBaseDefense) continue;
			built++;
			if (object->Anti_Air_Defense_Value() > 0) antiair_built++;
		}
		house->Calculate_Enemy_Predictions();
		DebugString("AUTOTEST aidefense %s expects infantry %.2f armor %.2f air %.2f, defenses planned %d built %d, against air planned %d built %d\n",
			house->Class->Name(), house->EnemyInfantryForcePrediction, house->EnemyArmorForcePrediction, house->EnemyAirForcePrediction, planned, built, antiair, antiair_built);
	}
}


// matchoptions: the match options the session holds, as a lobby or a launch file set them.
static void Matchoptions_Step(StepType const &)
{
	GameOptionsType const & options = Session.Options;
	DebugString("AUTOTEST matchoptions credits %d units %d techlevel %d speed %d bases %d crates %d shortgame %d redeploy %d buildoffally %d alliesallowed %d superweapons %d fog %d bridges %d engineers %d\n",
		options.Credits, options.UnitCount, BuildLevel, options.GameSpeed, (int)options.Bases, (int)options.Goodies, (int)options.ShortGame,
		(int)options.MCVRedeploy, (int)options.BuildOffAlly, (int)options.AlliesAllowed, (int)options.SWAllowed, (int)options.FogOfWar,
		(int)options.BridgeDestruction, (int)options.CrapEngineers);
}


// replayskip <seconds>|to <time>|cancel|state|forget|pass <count>: skips in a replay, as the spectator interface's buttons and the box
// for a time do, cancels the skip, or only writes how it stands. forget drops the snapshots, and pass has the run go on that many
// times when the recording ends.
static void Replayskip_Step(StepType const & step)
{
	std::string const & argument = step.Argument;
	std::string refusal;
	if (argument == "cancel") {
		Replay_Cancel_Skip();
	} else if (argument == "to") {
		std::optional<int> const seconds = Parse_Match_Time(step.Words.back());
		refusal = seconds ? Replay_Skip_To(*seconds) : "no match time";
	} else if (argument == "forget") {
		Replay_Forget_Snapshots();
	} else if (argument == "pass") {
		Replay_Pass_Ends(std::atoi(step.Words.back().c_str()));
	} else if (argument != "state") {
		refusal = Replay_Skip_Ahead(step.Argument_Int());
	}
	DebugString("AUTOTEST replayskip %s frame %d clock %s of %s skipping %d paused %d label '%s' %s\n", argument.c_str(), Frame,
		Watch_Clock_Text(Watch_Clock_Seconds()).c_str(), Watch_Clock_Text(Replay_End_Seconds()).c_str(), (int)Replay_Is_Skipping(), (int)Replay_Is_Paused(),
		Replay_Label_Text().c_str(), refusal.empty() ? "taken" : ("refused: " + refusal).c_str());
}


// watchpage <name>: shows that page of the spectator's table, as its picker does.
static void Watchpage_Step(StepType const & step)
{
	for (WatchPageType const & page : Watch_Pages()) {
		if (stricmp(page.Name, step.Argument.c_str()) == 0) {
			bool const shown = Watch_Hud_Set_Page(page.Page);
			DebugString("AUTOTEST watchpage %s %s\n", page.Name, shown ? "shown" : "refused");
			return;
		}
	}
	DebugString("AUTOTEST watchpage %s FAILED no such page\n", step.Argument.c_str());
}


// watchview <number>|whole: shows the view of that player of the spectator's table, counted from 0, or the whole map.
static void Watchview_Step(StepType const & step)
{
	HouseClass * house = NULL;
	if (step.Argument != "whole") {
		int wanted = step.Argument_Int();
		for (int index = 0; index < Houses.Count() && house == NULL; index++) {
			if (!Houses[index]->IsObserver && !Houses[index]->Class->IsMultiplayPassive && wanted-- == 0) {
				house = Houses[index];
			}
		}
	}
	bool const shown = Watch_Set_View(house);
	int mapped = 0;
	Map.Reset_Iterator();
	for (CellClass const * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		mapped += View_Has_Mapped(*cell) ? 1 : 0;
	}
	DebugString("AUTOTEST watchview %s %s, %d cells in view\n", house != NULL ? house->Class->Name() : "whole", shown ? "shown" : "refused", mapped);
}


// watchmenu pages|views|none: opens or closes a menu of the spectator interface.
static void Watchmenu_Step(StepType const & step)
{
	WatchMenu const wanted = step.Argument == "pages" ? WatchMenu::PAGES : step.Argument == "views" ? WatchMenu::VIEWS : WatchMenu::NONE;
	if (Watch_Hud_Menu() != wanted) {
		Watch_Hud_Toggle_Menu(wanted != WatchMenu::NONE ? wanted : Watch_Hud_Menu());
	}
}


// watchscroll <rows>: scrolls the spectator's table, as the wheel does.
static void Watchscroll_Step(StepType const & step)
{
	Watch_Hud_Scroll(step.Argument_Int());
	DebugString("AUTOTEST watchscroll top %d of %d, %d shown\n", Watch_Hud_Top_Row(), (int)Watch_Players().size(), Watch_Hud_Table().Rows);
}


// watchstats: reads the figures afresh and writes whether this machine watches the match and every page's figures for every player.
static void Watchstats_Step(StepType const &)
{
	auto const written = [](WatchPicture const & picture) {
		if (picture.Icon.empty()) {
			return(std::string("-"));
		}
		std::string text = picture.Icon;
		for (std::string const & part : {picture.Count.empty() ? std::string() : "x" + picture.Count, picture.State, picture.Behind}) {
			if (!part.empty()) {
				text += " " + part;
			}
		}
		return(text);
	};
	Watch_Stats_Update(true);
	DebugString("AUTOTEST watchstats frame %d watching %d view %d clock %s page %s players %d\n", Frame, (int)Is_Watching_Match(), (int)Spectator_View_On(),
		Watch_Clock_Text(Watch_Clock_Seconds()).c_str(), Watch_Page(Watch_Hud_Page()).Name, (int)Watch_Players().size());
	for (WatchPlayer const & player : Watch_Players()) {
		std::string line = player.Name + (player.Defeated ? " (defeated)" : "");
		for (WatchPageType const & page : Watch_Pages()) {
			for (WatchColumn const & column : page.Columns) {
				line += std::string("; ") + column.Heading + " " + (column.Text != nullptr ? column.Text(player.Figures) : written(column.Picture(player.Figures)));
			}
			if (page.Pictures != nullptr) {
				line += std::string("; ") + page.Name;
				for (WatchPicture const & picture : page.Pictures(player.Figures)) {
					line += " [" + written(picture) + "]";
				}
			}
		}
		DebugString("AUTOTEST   %s\n", line.c_str());
	}
	for (WatchSelectedValue const & value : Watch_Selected_Values()) {
		DebugString("AUTOTEST   selected %s: %d worth %s\n", value.Name.c_str(), value.Count, Watch_Money_Text(value.Value).c_str());
	}
	WatchCard const card = Watch_Selected_Card();
	if (!card.Name.empty()) {
		DebugString("AUTOTEST   card %s, %s, %s, %s, %s\n", card.Name.c_str(), card.Kind.c_str(), card.Cost.c_str(), card.Owner.c_str(), card.Health.c_str());
	}
}


// observer: the local player's defeat and observer state, what it owns and selects, and its beacon mode.
static void Observer_Step(StepType const & step)
{
	if (step.Argument[0] != '\0') {
		Session.ObiWan = step.Argument_Int();
	}
	int owned = 0;
	if (PlayerPtr != NULL) {
		for (int object = 0; object < Technos.Count(); object++) {
			if (Technos[object]->House == PlayerPtr && !Technos[object]->IsInLimbo) {
				owned++;
			}
		}
	}
	int alive = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != NULL && !Houses[index]->IsDefeated && !Houses[index]->Class->IsMultiplayPassive) {
			alive++;
		}
	}
	DebugString("AUTOTEST observer frame %d player %s defeated %d observer %d watching %d whole %d obiwan %d owned %d alive %d selected %d beacon %d planning %d\n",
		Frame, PlayerPtr != NULL ? PlayerPtr->Class->Name() : "none", PlayerPtr != NULL ? (int)PlayerPtr->IsDefeated : 0,
		PlayerPtr != NULL ? (int)PlayerPtr->IsObserver : 0, PlayerPtr != NULL ? (int)PlayerPtr->Is_Watching() : 0,
		PlayerPtr != NULL ? (int)PlayerPtr->Sees_Whole_Map() : 0, (int)Session.ObiWan, owned, alive, CurrentObject.Count(),
		(int)Map.IsPlaceBeaconMode, (int)Map.IsPlanningMode);
}


// fullname <TypeID>: the name players see for the type, and the string label it comes from.
static void Fullname_Step(StepType const & step)
{
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   fullname %s [%s] label [%s]\n", type->Name(), type->Full_Name(), type->UINameLabel.c_str());
	}
}


static void Anims_Step(StepType const &)
{
	for (int index = 0; index < 4 && index < AnimTypes.Count(); index++) {
		DebugString("AUTOTEST   anim %d %s\n", index, AnimTypes[index] != NULL ? AnimTypes[index]->Name() : "(null)");
	}
	DebugString("AUTOTEST   anim count %d\n", AnimTypes.Count());
}


// wall <OverlayType> x y: builds a section of that wall, owned by the player, on that cell.
static void Wall_Step(StepType const & step)
{
	OverlayType const type = OverlayTypeClass::From_Name(step.Argument.c_str());
	if (type != OVERLAY_NONE) {
		Map.PendingHouse = HousesType(PlayerPtr->HeapID);
		new OverlayClass(OverlayTypes[type], Cell(step.X, step.Y), HousesType(PlayerPtr->HeapID));
		DebugString("AUTOTEST wall %s at %d,%d: overlay %d\n", step.Argument.c_str(), step.X, step.Y, (int)Map[Cell(step.X, step.Y)].Overlay);
	}
}


// clearwalls [OverlayType]: destroys every wall overlay of that type on the map, or every wall when no type is given, as
// shells would, and writes how many cells it cleared. A test uses it to take away the walls a mission leaves between a
// soldier and its goal.
static void Clearwalls_Step(StepType const & step)
{
	int cleared = 0;
	for (int cell = 0; cell < MAP_CELL_TOTAL; cell++) {
		Cell const where(cell % MAP_CELL_W, cell / MAP_CELL_W);
		if (!Map.Is_Valid(where)) continue;
		CellClass & cellptr = Map[where];
		if (cellptr.Overlay == OVERLAY_NONE || !OverlayTypes[cellptr.Overlay]->IsWall) continue;
		if (!step.Argument.empty() && stricmp(OverlayTypes[cellptr.Overlay]->Name(), step.Argument.c_str()) != 0) continue;
		cellptr.Reduce_Wall(-1);
		cleared++;
	}
	DebugString("AUTOTEST   clearwalls %s: %d cells\n", step.Argument.c_str(), cleared);
}


// ewall <OverlayType> x y: builds a section of that wall on that cell, owned by the first computer house with a
// construction yard that the player is not allied with, as enemy does for a structure.
static void Ewall_Step(StepType const & step)
{
	OverlayType const type = OverlayTypeClass::From_Name(step.Argument.c_str());
	HouseClass * owner = First_Computer_House(true);
	if (type != OVERLAY_NONE && owner != NULL) {
		Map.PendingHouse = HousesType(owner->HeapID);
		new OverlayClass(OverlayTypes[type], Cell(step.X, step.Y), HousesType(owner->HeapID));
		DebugString("AUTOTEST ewall %s at %d,%d: overlay %d owner %s\n", step.Argument.c_str(), step.X, step.Y, (int)Map[Cell(step.X, step.Y)].Overlay, owner->Class->Name());
	} else {
		DebugString("AUTOTEST ewall %s: %s\n", step.Argument.c_str(), type == OVERLAY_NONE ? "no such overlay" : "no computer house");
	}
}


// holdmove 0|1: turns MissileLaunchHoldsMove off or on for the rest of the run.
static void Holdmove_Step(StepType const & step)
{
	Rule->IsMissileLaunchHoldsMove = step.Argument != "0";
	DebugString("AUTOTEST holdmove %d\n", (int)Rule->IsMissileLaunchHoldsMove);
}


static void Combatfirst_Step(StepType const & step)
{
	Options.CombatSelectionFirst = step.Argument != "0";
	DebugString("AUTOTEST combatfirst %d\n", (int)Options.CombatSelectionFirst);
}


static void Record_Step(StepType const & step)
{
	RecordInterval = std::max(0, step.Argument_Int());
}


// film <pictures> <name>: from this frame on, sends every game frame as that many pictures, evenly spaced on the way from the frame before, to
// the named pipe \\.\pipe\<name> as raw BGRA. A program such as ffmpeg reads them there. film off ends it.
static void Film_Step(StepType const & step)
{
	constexpr unsigned int READER_WAIT_MS = 120000;

	if (FilmPictures > 0) {
		DebugString("AUTOTEST film off after %u pictures\n", FilmCount);
		FilmPictures = 0;
		Frame_Pipe_Close();
	}
	int const pictures = std::clamp(step.Argument_Int(), 0, 16);
	if (pictures == 0) {
		return;
	}
	std::string const name = "\\\\.\\pipe\\" + (step.Words.size() > 3 ? step.Words[3] : std::string("openyr-film"));
	if (!Frame_Pipe_Open(name.c_str(), READER_WAIT_MS)) {
		DebugString("AUTOTEST film FAILED no reader on %s\n", name.c_str());
		return;
	}
	FilmPictures = pictures;
	FilmCount = 0;
	DebugString("AUTOTEST film %d pictures a frame to %s\n", pictures, name.c_str());
}


// fps: the game frames counted in the last whole second, which the game's FPS readout shows.
static void Fps_Step(StepType const &)
{
	DebugString("AUTOTEST fps frame %d %u\n", Frame, LastFramesPerSecond);
}


// sounds <0|1|2>: stops or starts writing every sound effect played to the log; 2 also writes the audio test log there.
static bool FireLogging = false;


static void Firelog_Step(StepType const & step)
{
	FireLogging = step.Argument_Int() != 0;
}


// losslog <0|1>: 1 writes "AUTOTEST loss" for each object that is destroyed, with its house and what destroyed it; 0 stops.
static bool LossLogging = false;


static void Losslog_Step(StepType const & step)
{
	LossLogging = step.Argument_Int() != 0;
}


// logicailog <0|1>: 1 writes "AUTOTEST logicai frame <n> <slot> <type>" for each object the logic list gives its AI to, in list order; 0 stops.
static bool LogicAILogging = false;


static void Logicailog_Step(StepType const & step)
{
	LogicAILogging = step.Argument_Int() != 0;
}


static void Sounds_Step(StepType const & step)
{
	LogSoundEffects = step.Argument_Int() != 0;
	AudioTrace.Set_Debug_Log(step.Argument_Int() >= 2);
	AudioEngine.Trace_Changed();
}


// The recording audiocapture started, by the name its files carry, or empty.
static std::string CaptureName;


// The game frames a second as num / den, from the frame length a skirmish or campaign is paced at.
static void Paced_Frame_Rate(unsigned & num, unsigned & den)
{
	NetTiming::FramePeriod const period = NetTiming::Solo_Frame_Period(Options.GameSpeed, Session.Type == GAME_NORMAL, Options.ClassicGameSpeeds);
	if (period.Nanoseconds <= 0) {
		num = 60;
		den = 1;
		return;
	}
	std::uint64_t const n = 1000000000ull * period.Frames;
	std::uint64_t const d = (std::uint64_t)period.Nanoseconds;
	std::uint64_t const g = std::gcd(n, d);
	num = (unsigned)(n / g);
	den = (unsigned)(d / g);
}


// audiocapture <name>|stop: records the mix and the audio test log as <name>.wav and <name>.log in the AudioTest
// folder, or ends the recording and writes the sounds it played, decoded, into <name>.sounds.
static void Audiocapture_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	if (name.empty() || name == "stop") {
		if (CaptureName.empty()) {
			DebugString("AUTOTEST   audiocapture stop: none running\n");
			return;
		}
		std::string const folder = Audio_Test_Name((CaptureName + ".sounds").c_str()) + (char)std::filesystem::path::preferred_separator;
		AudioEngine.Stop_Capture(folder);
		AudioTrace.Close_File();
		AudioEngine.Trace_Changed();
		DebugString("AUTOTEST   audiocapture %s stopped\n", CaptureName.c_str());
		CaptureName.clear();
		return;
	}
	if (!CaptureName.empty()) {
		DebugString("AUTOTEST   audiocapture %s: %s is still running\n", name.c_str(), CaptureName.c_str());
		return;
	}
	unsigned num = 0;
	unsigned den = 0;
	Paced_Frame_Rate(num, den);
	if (int const rate = std::atoi(Word(step.Words, 3).c_str()); rate > 0) {
		num = rate;
		den = 1;
	}
	AudioTrace.Open_File(Audio_Test_Name((name + ".log").c_str()));
	AudioEngine.Trace_Changed();
	if (!AudioEngine.Start_Capture(Audio_Test_Name((name + ".wav").c_str()), num, den)) {
		AudioTrace.Close_File();
		AudioEngine.Trace_Changed();
		DebugString("AUTOTEST   audiocapture %s: failed\n", name.c_str());
		return;
	}
	CaptureName = name;
	DebugString("AUTOTEST   audiocapture %s started, %u/%u frames a second\n", name.c_str(), num, den);
}


// volume <sound|voice|unitvoice|music|movie> <0..1>: sets that volume option, as its slider does.
static void Volume_Step(StepType const & step)
{
	struct VolumeType {
		char const * Name;
		void (OptionsClass::*Set)(float, bool);
	};
	static VolumeType const VOLUMES[] = {
		{"sound", &OptionsClass::Set_Sound_Volume},
		{"voice", &OptionsClass::Set_Voice_Volume},
		{"unitvoice", &OptionsClass::Set_Unit_Voice_Volume},
		{"music", &OptionsClass::Set_Score_Volume},
		{"movie", &OptionsClass::Set_Movie_Volume},
	};
	std::string const name = Word(step.Words, 2);
	float const level = (float)std::atof(Word(step.Words, 3).c_str());
	for (VolumeType const & volume : VOLUMES) {
		if (_stricmp(name.c_str(), volume.Name) == 0) {
			(Options.*volume.Set)(level, false);
			DebugString("AUTOTEST   volume %s %.2f\n", volume.Name, level);
			return;
		}
	}
	DebugString("AUTOTEST   volume %s: unknown\n", name.c_str());
}


// soundmix <modern|classic>: sets the player's sound mix option and writes the mix in force.
static void Soundmix_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	if (_stricmp(name.c_str(), "modern") == 0 || _stricmp(name.c_str(), "classic") == 0) {
		Options.SoundMix = (_stricmp(name.c_str(), "modern") == 0) ? SOUND_MIX_MODERN : SOUND_MIX_CLASSIC;
		Apply_Sound_Mix();
	}
	DebugString("AUTOTEST   soundmix %s: in force %s\n", name.c_str(), Modern_Sound_Mix_In_Force() ? "modern" : "classic");
}


// duckeffects <0|1>: sets the player's option that lowers effects under speech.
static void Duckeffects_Step(StepType const & step)
{
	Options.DuckEffects = step.Argument_Int() != 0;
	Apply_Sound_Mix();
	DebugString("AUTOTEST   duckeffects %d\n", (int)Options.DuckEffects);
}


// playsound <Sound> [x y]: plays that sound effect, at the cell when one is given, as a weapon or a building would.
static void Playsound_Step(StepType const & step)
{
	VocType const voc = VocClass::From_Name(Word(step.Words, 2).c_str());
	if (voc == VOC_NONE) {
		DebugString("AUTOTEST   playsound %s: no such sound\n", Word(step.Words, 2).c_str());
		return;
	}
	std::string const x = Word(step.Words, 3);
	if (x.empty()) {
		Sound_Effect(voc);
	} else {
		Sound_Effect(voc, Cell(std::atoi(x.c_str()), std::atoi(Word(step.Words, 4).c_str())).As_Coord());
	}
}


// music <theme>|<number>|stop: plays that score, named or by its place in the score list, from its start, or stops the music.
static void Music_Step(StepType const & step)
{
	std::string const name = Word(step.Words, 2);
	if (name == "stop") {
		Theme.Stop();
		return;
	}
	ThemeType const theme = !name.empty() && std::isdigit((unsigned char)name[0]) ? ThemeType(std::atoi(name.c_str())) : Theme.From_Name(name.c_str());
	if (theme == THEME_NONE) {
		DebugString("AUTOTEST   music %s: no such score\n", name.c_str());
		return;
	}
	Theme.Play_Song(theme);
}


// The sound names a dump step covers: every sound of the sound list, or those of the named entry.
static void Dump_Sound_Names(std::string const & name, std::set<std::string> & names)
{
	for (int index = 0; index < Voc_Count(); index++) {
		AudioEventTypeClass const * type = Voc_Type_Data((VocType)index);
		if (type == nullptr || (name != "*" && _stricmp(name.c_str(), Voc_Name((VocType)index)) != 0)) {
			continue;
		}
		for (unsigned sound = 0; sound < type->SoundCount; sound++) {
			names.insert(type->Sounds[sound]);
		}
	}
}


// audiodump <sound|eva|file> <name|*>: writes decoded copies of sounds into the AudioTest\library folder for the
// analysis tool: a sound list entry's sounds, an announcer line's sample in the current voice, or a stream file.
static void Audiodump_Step(StepType const & step)
{
	std::string const kind = Word(step.Words, 2);
	std::string const name = Word(step.Words, 3);
	std::string const folder = Audio_Test_Name("library") + (char)std::filesystem::path::preferred_separator;
	std::filesystem::create_directories(folder);
	int written = 0;
	int missing = 0;
	auto count = [&](bool ok) { ok ? written++ : missing++; };
	if (kind == "sound") {
		std::set<std::string> names;
		Dump_Sound_Names(name, names);
		for (std::string const & sound : names) {
			count(AudioEngine.Dump_Sound(sound.c_str(), folder + sound + ".wav"));
		}
	} else if (kind == "eva") {
		for (int index = 0; index < Eva_Line_Count(); index++) {
			std::string const line = Eva_Line_Name(index);
			std::string const file = Eva_Sample_File(line.c_str());
			if ((name == "*" || _stricmp(name.c_str(), line.c_str()) == 0) && !file.empty()) {
				count(AudioEngine.Dump_Stream(file.c_str(), folder + std::filesystem::path(file).stem().string() + ".wav", 600.0f));
			}
		}
	} else if (kind == "file") {
		count(AudioEngine.Dump_Stream(name.c_str(), folder + std::filesystem::path(name).stem().string() + ".wav", 600.0f));
	}
	DebugString("AUTOTEST   audiodump %s %s: %d written, %d not found\n", kind.c_str(), name.c_str(), written, missing);
}


// speaknow <EVA name>: queues that announcer line ahead of the waiting lines, as a line asked for at once is.
static void Speaknow_Step(StepType const & step)
{
	Speak_Eva(step.Argument.c_str(), true);
}


// movie <name>: plays that movie to its end, with its sound at the Movies option's level.
static void Movie_Step(StepType const & step)
{
	DebugString("AUTOTEST movie %s\n", step.Argument.c_str());
	Play_Movie(step.Argument.c_str());
	DebugString("AUTOTEST movie %s done\n", step.Argument.c_str());
}


// radarmovie <name> [hold]: plays that listed movie in the radar, as a mission's trigger does; with hold the game stands still for it.
static void Radarmovie_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : "";
	bool const hold = step.Words.size() > 3 && step.Words[3] == "hold";
	VQType const movie = VQ_From_Name(name.c_str());
	DebugString("AUTOTEST radarmovie %s: %s\n", name.c_str(), movie == VQ_NONE ? "not listed" : "asked for");
	Play_Ingame_Movie(movie, hold);
}


// ranking: the scenario's par times (easy, normal, hard, in seconds), its four rank labels and the elapsed mission time.
static void Ranking_Step(StepType const &)
{
	DebugString("AUTOTEST   ranking par %d %d %d elapsed %d under [%s] [%s] over [%s] [%s]\n", Scen->ParTime[0] / TIMER_SECOND, Scen->ParTime[1] / TIMER_SECOND, Scen->ParTime[2] / TIMER_SECOND, (int)Scen->ElapsedTimer / TIMER_SECOND, Scen->UnderParTitle, Scen->UnderParMessage, Scen->OverParTitle, Scen->OverParMessage);
}


// skipscore: a multiplayer or skirmish win passes over its score screen, as a launch file's
// SkipScoreScreen does, so the run reaches the lobby without a key press.
static void Skipscore_Step(StepType const &)
{
	Session.SkipScoreScreen = true;
	DebugString("AUTOTEST skipscore\n");
}


// lansession: marks the game as a network game, so steps can see the multiplayer limits.
static void Lansession_Step(StepType const &)
{
	Session.Type = GAME_IPX;
}


// zoomlevel: the current map view zoom.
static void Zoomlevel_Step(StepType const &)
{
	DebugString("AUTOTEST zoomlevel %.2f\n", ViewZoom * InterfaceScale);
}


// gpumemory <label>: logs the GPU memory the map passes and the presenter hold, and how many textures they have made so far.
static void Gpumemory_Step(StepType const & step)
{
	Backend_Log_Gpu_Memory(step.Argument.c_str());
}


// layercheck: compares the GPU's tile layer and its depths (GpuTerrain) with the software's when the next map pass
// goes to the GPU, and logs a GPU_LAYER line with the pixels that differ.
static void Layercheck_Step(StepType const &)
{
	// A present the render thread was too busy for leaves its pass waiting, and that pass would be compared before the
	// software's layer is made whole.
	GpuMap_Drop();
	GpuLayer_Request_Check();
}


// layerdrop: ends the record of the GPU's tile layer (GpuTerrain), so that the map passes read the software's layer
// from uploads until the next whole redraw.
static void Layerdrop_Step(StepType const &)
{
	// A present the render thread was too busy for leaves its pass waiting, and that pass draws from the record that ends here.
	GpuMap_Drop();
	GpuLayer_Invalidate("the layerdrop step");
}


// layerkeep <0|1>: 1 makes the software draw its tile layer beside the GPU's (GpuTerrain), as layercheck needs to compare
// every draw; without it the software's layer is redrawn whole for a layercheck.
static void Layerkeep_Step(StepType const & step)
{
	GpuLayer_Keep_Software(std::atoi(step.Argument.c_str()) != 0);
}


// devicelost [refusals]: the next present reports a lost graphics device, as a failed Direct3D 11 present would, and
// the next refusals restarts of the renderer fail.
static void Devicelost_Step(StepType const & step)
{
	int const refusals = std::atoi(step.Argument.c_str());
	DebugString("AUTOTEST devicelost simulated, %d restarts refused\n", refusals);
	Video_Simulate_Device_Loss(refusals);
}


static void Devicestate_Step(StepType const &)
{
	Video_Log_Device_State();
}


// minimised <0|1>: presents are skipped as for a minimised window while it is 1.
static void Minimised_Step(StepType const & step)
{
	bool const minimised = std::atoi(step.Argument.c_str()) != 0;
	DebugString("AUTOTEST minimised %d\n", minimised ? 1 : 0);
	Video_Pretend_Minimized(minimised);
}


static long long _TexturesAtStart = 0;

// texturecheck start | texturecheck <most> <label>: start remembers how many textures the map passes and the presenter have made; the
// second form logs `AUTOTEST texturecheck <label> ok` when they made at most that many since, and otherwise how many they made.
static void Texturecheck_Step(StepType const & step)
{
	if (step.Argument == "start") {
		_TexturesAtStart = Backend_Textures_Made();
		return;
	}
	long long const made = Backend_Textures_Made() - _TexturesAtStart;
	std::string const label = step.Words.size() > 3 ? step.Words[3] : "";
	if (made <= step.Argument_Int()) {
		DebugString("AUTOTEST texturecheck %s ok\n", label.c_str());
	} else {
		DebugString("AUTOTEST texturecheck %s made %lld textures, over %d\n", label.c_str(), made, step.Argument_Int());
	}
}


// mapbuffers: logs how many zoom changes there were, how many of them made map buffers, and how many they made.
static void Mapbuffers_Step(StepType const &)
{
	Log_Map_Buffer_Counts();
}


// Logs whether a surface has a mask plane bound and how many of its bytes are not zero.
static void Log_Mask(char const * name, EmissivePlane const * plane)
{
	if (plane == NULL) {
		DebugString("AUTOTEST spareplanes %s unbound\n", name);
		return;
	}
	std::size_t nonzero = 0;
	for (int row = 0; row < plane->Height; row++) {
		for (int column = 0; column < plane->Width; column++) {
			nonzero += (plane->Pixels[(std::size_t)row * plane->Pitch + column] != 0) ? 1 : 0;
		}
	}
	DebugString("AUTOTEST spareplanes %s %dx%d, %zu bytes not zero\n", name, plane->Width, plane->Height, nonzero);
}


// spareplanes: while the zoom is 1, logs the emissive masks bound to the spare map surfaces that wait for the next zoom
// out, which must be bound and zero so that the first step allocates and clears none.
static void Spareplanes_Step(StepType const &)
{
	Surface const * const composite = Map_Or_Spare_Composite();
	Surface const * const tiles = Map_Or_Spare_Tiles();
	Log_Mask("composite emissive", Emissive_Plane_For(composite));
	Log_Mask("tiles emissive", Emissive_Plane_For(tiles));
}


// interfacescale: the interface scale the game resolved, the frame it draws in and the zoom the view starts at.
static void Interfacescale_Step(StepType const &)
{
	DebugString("AUTOTEST interfacescale %g frame %dx%d native zoom %.4f\n", InterfaceScale, ScreenTacticalRect.Width, ScreenTacticalRect.Height, View_Zoom_Native());
}


// zoom <factor>: sets the map view zoom at once (0.5 shows twice as much), measured from the screen's own pixels.
static void Zoom_Step(StepType const & step)
{
	Set_View_Zoom(std::atof(step.Argument.c_str()));
	DebugString("AUTOTEST zoom %.2f view %dx%d on screen %dx%d\n", ViewZoom * InterfaceScale, TacticalRect.Width, TacticalRect.Height, ScreenTacticalRect.Width, ScreenTacticalRect.Height);
}


// viewstate: logs the map view zoom and size and the game speed, and whether the menu battle holds the player's zoom aside.
static void Viewstate_Step(StepType const &)
{
	Shellmap_Log_View();
}


// carriedover: logs what an earlier game or a lobby of this run could leave behind for the game that runs now.
static void Carriedover_Step(StepType const &)
{
	int unmeasured = 0;
	for (int index = 0; index < AnimTypes.Count(); index++) {
		AnimTypeClass const & type = *AnimTypes[index];
		if (type.IsNewTheater && type.ImageData != NULL && type.LoopEnd == 0) {
			unmeasured++;
		}
	}
	int misplaced = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (!building.IsInLimbo && building.RadarPos != Map.Coord_To_Radar_Pixel(building.PositionCoord, false)
			&& building.RadarPos != Map.Coord_To_Radar_Pixel(building.PositionCoord, true)) {
			misplaced++;
		}
	}
	DebugString("AUTOTEST carriedover frame %d: misplaced blips %d, order lines %d, unmeasured animations %d, chrono effect %d, superweapons %d, build off ally %d, "
		"bases %d, game speed %d\n", Frame, misplaced, std::max((int)TechnoClass::ActionLineTimer.Value(), 0), unmeasured, Chrono_Screen_Effect_Is_Running() ? 1 : 0,
		Session.Options.SWAllowed ? 1 : 0, Session.Options.BuildOffAlly ? 1 : 0, Session.Options.Bases ? 1 : 0, Options.GameSpeed);
}


// shellmaps: logs which listed maps the menu battle's automatic pick takes and which it rejects, and why.
static void Shellmaps_Step(StepType const &)
{
	Shellmap_Log_Map_Choices();
}


// wheel <step> [x y]: glides the zoom by that step around a screen point, as the mouse wheel
// does; without a point the zoom centers on the middle of the map view.
static void Wheel_Step(StepType const & step)
{
	Point2D point = ScreenTacticalRect.Top_Left() + Point2D(ScreenTacticalRect.Width / 2, ScreenTacticalRect.Height / 2);
	if (step.X != 0 || step.Y != 0) {
		point = Point2D(step.X, step.Y);
	}
	Request_View_Zoom_Step(std::atof(step.Argument.c_str()), point);
}


static void Options_Step(StepType const &)
{
	SpecialDialog = SDLG_OPTIONS;
}


// A window capture a step asked for. The script holds still until each one is written: AutoTest_Capture_Hold
// draws the game frame the step ran on, asks for the capture then, and runs no game frame until it arrives.
struct PendingCapture
{
	// A measure logs a windowdark line for Area; a shot saves Path.
	bool Measure;
	Rect Area;
	std::string Label;
	std::string Path;
	// The time the hold on this capture began, in milliseconds, or zero before its first hold frame.
	unsigned int Started;
	// A red measure logs a windowred line instead, from the view as the last frames left it, without a full redraw.
	bool Red = false;
	// A shot as the view stands is taken without a full redraw too.
	bool AsIs = false;
	// The second capture of a windowcompare holds the path of the first, which it is compared with once it is written.
	std::string ComparePath;
	// How far between two game frames the shot is drawn (RenderBlend); 1 is the current frame.
	double Blend = 1.0;
	// Asked for before the view is drawn, so it holds the first picture presented of that draw. Otherwise it may hold the second.
	bool First = false;
};
static std::deque<PendingCapture> PendingCaptures;

// How long a capture may take to arrive once it is asked for, in milliseconds.
static unsigned int const Capture_Timeout = 10000;


// The time the hold of a gpubatchcheck step began, in milliseconds, or zero while none holds the script.
static unsigned int BatchCheckStarted = 0;
// Says whether the check that holds the script still waits for a pass.
static bool (*BatchCheckPending)(void) = NULL;


// gpubatchcheck: holds the script while the GPU draws the scene as it stands twice, the second time with every voxel
// blit in draws of its own, and logs one GPU_BATCH line with the pixels in which the two pictures differ.
static void Gpubatchcheck_Step(StepType const & step)
{
	DebugString("AUTOTEST %s\n", step.Command.c_str());
	GpuMap_Check_Batching();
	BatchCheckStarted = std::max<unsigned int>(timeGetTime(), 1);
	BatchCheckPending = GpuMap_Batch_Check_Pending;
}


// keptdrawcheck: holds the script while the GPU draws the scene as it stands three times, the second time with the
// object draws kept from the first (GpuKeptDraws), and logs one GPU_KEPT line with what differs between the second
// and the third.
static void Keptdrawcheck_Step(StepType const & step)
{
	DebugString("AUTOTEST %s\n", step.Command.c_str());
	GpuDraw_Check_Kept_Draws();
	BatchCheckStarted = std::max<unsigned int>(timeGetTime(), 1);
	BatchCheckPending = GpuDraw_Kept_Check_Pending;
}


// framedump <fps|all|0> [name]: see AutoTest_Frame_Dump. A line on frame 1 or earlier takes effect when the script is read.
static void Framedump_Step(StepType const & step)
{
	AutoTest_Frame_Dump(step.Argument.c_str());
}


// windowshot <name> [asis]: saves what the window shows, map layer included, as <name>.tga in the screenshots folder.
// The view is drawn afresh first; with asis it is shown as the last frames left it, so a part of the tile layer
// that should have been redrawn and was not shows in the picture. The script holds until the file is written.
static void Windowshot_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : step.Argument;
	bool const asis = step.Words.size() > 3 && step.Words[3] == "asis";
	PendingCaptures.push_back({false, Rect(), name, Screenshot_Name((name + ".tga").c_str()), 0, false, asis});
}


// blendshot <name> <fraction>: a windowshot drawn as at that fraction of the way from the previous game frame to the
// current one, as the extra draws between game frames are (render frame rate above 0); 1 draws the current frame.
static void Blendshot_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : step.Argument;
	PendingCapture capture{false, Rect(), name, Screenshot_Name((name + ".tga").c_str()), 0, false, false};
	capture.Blend = step.Words.size() > 3 ? std::clamp(atof(step.Words[3].c_str()), 0.0, 1.0) : 1.0;
	PendingCaptures.push_back(capture);
}


// blendprobe <TypeID> <fraction>: logs, for each unit of the type, the pixels its draw is shifted by at that fraction of
// the way between game frames and the shift of each animation attached to it, which must be the same.
static void Blendprobe_Step(StepType const & step)
{
	double const saved = RenderBlend;
	RenderBlend = step.Words.size() > 3 ? std::clamp(atof(step.Words[3].c_str()), 0.0, 1.0) : 1.0;
	For_Technos(
		[&](TechnoClass * techno) {return(!techno->IsInLimbo && Is_Techno_Named(techno, step.Argument));},
		[&](TechnoClass * techno) {
			Point2D const owner = techno->Render_Blend_Offset();
			DebugString("AUTOTEST   blendprobe %s shift %d,%d\n", techno->TClass->Name(), owner.X, owner.Y);
			for (int index = 0; index < Anims.Count(); index++) {
				AnimClass const * anim = Anims[index];
				if (anim != NULL && anim->xObject == techno) {
					Point2D const shift = anim->Render_Blend_Offset();
					DebugString("AUTOTEST   blendprobe anim %s shift %d,%d same %d\n", anim->Class->Name(), shift.X, shift.Y, (int)(shift == owner));
				}
			}
		});
	RenderBlend = saved;
}


// The places the objects of one type are drawn at, over every map draw between two drawnpath steps.
struct DrawnPathType
{
	std::string Type;
	struct DrawnType
	{
		Point2D Place;
		// The body's and the turret's drawn facing, and the one each turns to.
		short Facing[2];
		short Wanted[2];
	};
	std::map<int, DrawnType> Last;
	int Draws = 0;
	int Turns = 0;
	int TurnedBack = 0;
	int Moves = 0;
	int Backward = 0;
	int Furthest = 0;
};
static DrawnPathType DrawnPath;


// drawnpath <TypeID|all>: starts following where the units of the type are drawn and which way they face. drawnpath end:
// logs how many draws there were, how many moved or turned a unit, and how many took one back against its way by 2 pixels
// or more, or against its turn by half a 256th of a circle or more.
static void Drawnpath_Step(StepType const & step)
{
	if (stricmp(step.Argument.c_str(), "end") == 0) {
		DebugString("AUTOTEST drawnpath %s draws %d moves %d backward %d furthest %d turns %d turned back %d\n",
			DrawnPath.Type.c_str(), DrawnPath.Draws, DrawnPath.Moves, DrawnPath.Backward, DrawnPath.Furthest, DrawnPath.Turns, DrawnPath.TurnedBack);
		DrawnPath = DrawnPathType();
		return;
	}
	DrawnPath = DrawnPathType();
	DrawnPath.Type = step.Argument;
}


// Reads an uncompressed true colour TGA, as the window capture writes it. False when the file is missing or of another kind.
static bool Read_Tga(std::string const & path, int & width, int & height, std::vector<unsigned char> & pixels)
{
	FILE * file = std::fopen(path.c_str(), "rb");
	if (file == NULL) {
		return(false);
	}
	unsigned char header[18];
	bool ok = std::fread(header, 1, sizeof(header), file) == sizeof(header) && header[2] == 2 && (header[16] == 24 || header[16] == 32);
	if (ok) {
		width = header[12] | (header[13] << 8);
		height = header[14] | (header[15] << 8);
		std::fseek(file, header[0], SEEK_CUR);
		pixels.resize((std::size_t)width * height * (header[16] / 8));
		ok = std::fread(pixels.data(), 1, pixels.size(), file) == pixels.size();
	}
	std::fclose(file);
	return(ok);
}


// Logs how the two captures of a windowcompare differ: the pixels that differ, and the rectangle and first column they cover.
static void Compare_Captures(std::string const & label, std::string const & first, std::string const & second, Rect const & area)
{
	int width = 0, height = 0, otherwidth = 0, otherheight = 0;
	std::vector<unsigned char> before, after;
	if (!Read_Tga(first, width, height, before) || !Read_Tga(second, otherwidth, otherheight, after) || width != otherwidth || height != otherheight || before.size() != after.size()) {
		DebugString("AUTOTEST windowcompare %s FAILED could not read two captures of one size\n", label.c_str());
		return;
	}
	std::size_t const bytes = before.size() / ((std::size_t)width * height);
	int differing = 0;
	std::vector<int> columns(width, 0);
	std::vector<int> rows(height, 0);
	int left = width, top = height, right = -1, bottom = -1;
	Rect const region = area.Is_Valid() ? Intersect(area, Rect(0, 0, width, height)) : Rect(0, 0, width, height);
	for (int y = region.Y; y < region.Y + region.Height; y++) {
		for (int x = region.X; x < region.X + region.Width; x++) {
			std::size_t const at = ((std::size_t)y * width + x) * bytes;
			if (std::memcmp(&before[at], &after[at], 3) != 0) {
				differing++;
				columns[x]++;
				rows[y]++;
				left = std::min(left, x);
				right = std::max(right, x);
				top = std::min(top, y);
				bottom = std::max(bottom, y);
			}
		}
	}
	// A strip a scroll left stale makes whole columns or rows differ, where an animation changes a few scattered pixels.
	int const stale_line = 48;
	int const stale_columns = (int)std::count_if(columns.begin(), columns.end(), [&](int count) {return(count >= stale_line);});
	int const stale_rows = (int)std::count_if(rows.begin(), rows.end(), [&](int count) {return(count >= stale_line);});
	DebugString("AUTOTEST windowcompare %s %dx%d differing %d stale columns %d stale rows %d\n", label.c_str(), width, height, differing, stale_columns, stale_rows);
	if (differing != 0) {
		DebugString("AUTOTEST   windowcompare %s differs in x %d-%d y %d-%d\n", label.c_str(), left, right, top, bottom);
	}
}


// windowcompare <name> [x y w h]: captures the window as the last frames left it, then drawn afresh, and logs one `AUTOTEST windowcompare` line
// with the number of pixels that differ and the rectangle they cover. A window rectangle limits the pixels compared. A part of the tile layer that a scroll left stale shows as a difference.
static void Windowcompare_Step(StepType const & step)
{
	std::string const name = step.Words.size() > 2 ? step.Words[2] : step.Argument;
	std::string const first = Screenshot_Name((name + "-asis.tga").c_str());
	std::string const second = Screenshot_Name((name + "-fresh.tga").c_str());
	Rect const area(Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0), Number(step.Words, 6, 0));
	PendingCaptures.push_back({false, area, name, first, 0, false, true});
	PendingCaptures.push_back({false, area, name, second, 0, false, false, first});
}


// The right button drag a rightdrag step is playing, one move of the pointer per game frame.
struct RightDrag
{
	bool Active = false;
	Point2D Start;
	Point2D Offset;
	int Ramp = 0;
	int Hold = 0;
	int Frame = 0;
};
static RightDrag Drag;


// rightdrag <dx> <dy> <ramp> [hold]: presses the right button in the middle of the map view, as a player starts a drag scroll, then
// moves the pointer toward that offset in equal steps over ramp game frames, one move a frame, keeps it there for hold frames
// and releases. The map scrolls through the coast scroll the mouse drives. The offset sets the speed: a few pixels past the
// drag threshold is slow, a few hundred is fast.
static void Rightdrag_Step(StepType const & step)
{
	Point2D centre = View_To_Screen_Point(Point2D(TacticalRect.Width / 2, TacticalRect.Height / 2));
	Game_Point_To_Window(centre);
	Drag.Start = centre;
	Drag.Offset = Point2D(Number(step.Words, 2, 0), Number(step.Words, 3, 0));
	Drag.Ramp = std::max(Number(step.Words, 4, 1), 1);
	Drag.Hold = std::max(Number(step.Words, 5, 0), 0);
	Drag.Frame = 0;
	Drag.Active = true;
	ScriptHeldKeys[VK_RBUTTON] = true;
	WindowEvent event = Move_Pointer(centre.X, centre.Y);
	event.Type = WINDOW_EVENT_MOUSE_DOWN;
	event.Button = WINDOW_BUTTON_RIGHT;
	event.Clicks = 1;
	Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
	DebugString("AUTOTEST   rightdrag start at window %d,%d offset %d,%d ramp %d hold %d view %d,%d\n", centre.X, centre.Y, Drag.Offset.X, Drag.Offset.Y, Drag.Ramp, Drag.Hold, TacticalMap->Get_Tactical_Position().X, TacticalMap->Get_Tactical_Position().Y);
}


// Moves the pointer of a rightdrag one step, and releases the button after the last.
static void Advance_Right_Drag(void)
{
	if (!Drag.Active) {
		return;
	}
	Drag.Frame++;
	int const along = std::min(Drag.Frame, Drag.Ramp);
	WindowEvent event = Move_Pointer(Drag.Start.X + Drag.Offset.X * along / Drag.Ramp, Drag.Start.Y + Drag.Offset.Y * along / Drag.Ramp);
	if (Drag.Frame >= Drag.Ramp + Drag.Hold) {
		event.Type = WINDOW_EVENT_MOUSE_UP;
		event.Button = WINDOW_BUTTON_RIGHT;
		event.Clicks = 1;
		ScriptHeldKeys[VK_RBUTTON] = false;
		Send_Window_Event(event, ScriptReceiver::GAME_WINDOW);
		Drag.Active = false;
		DebugString("AUTOTEST   rightdrag released view %d,%d\n", TacticalMap->Get_Tactical_Position().X, TacticalMap->Get_Tactical_Position().Y);
	}
}


// windowdark <name> <x> <y> <w> <h>: logs one `AUTOTEST windowdark` line with the mean and the darkest brightness (0 to 255) of
// that window rectangle, as a windowshot would show it. The script holds until the line is logged.
static void Windowdark_Step(StepType const & step)
{
	Rect const area(Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0), Number(step.Words, 6, 0));
	PendingCaptures.push_back({true, area, step.Argument, "", 0});
}


// windowred <name> <x> <y> <w> <h> [first]: logs one `AUTOTEST windowred` line with the mean red, green and blue of that window
// rectangle and the number of its pixels whose red is 192 or more and exceeds both green and blue by 64 or more. The
// view is not redrawn whole first, so the line shows what the player sees, stale parts of the cached map layer included.
// With first it measures the first picture presented of the draw.
static void Windowred_Step(StepType const & step)
{
	Rect const area(Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0), Number(step.Words, 6, 0));
	PendingCapture capture{true, area, step.Argument, "", 0, true};
	capture.First = step.Words.size() > 7 && step.Words[7] == "first";
	PendingCaptures.push_back(capture);
	if (capture.First) {
		// The draws between game frames would present the view before the next loop turn asks for the capture.
		AutoTest_Capture_Hold();
	}
}


static int LaserPinTick = -1;
static int LaserPinBrightness = 0;


// laserpin <tick> <brightness>: draws every airstrike laser line at that wall-clock tick (milliseconds / 128) and
// brightness (190 to 270) instead of the live ones, so a measurement of the line repeats; a negative tick ends the pin.
static void Laserpin_Step(StepType const & step)
{
	LaserPinTick = Number(step.Words, 2, -1);
	LaserPinBrightness = Number(step.Words, 3, 255);
	DebugString("AUTOTEST laserpin tick %d brightness %d\n", LaserPinTick, LaserPinBrightness);
}


// glideclock: times zoom glides by game frames, for recordings.
static void Glideclock_Step(StepType const &)
{
	ViewZoomGameClock = true;
}


// overlaypresent: marks the UI overlay changed, then runs the window message handler, which presents the frame when the refresh interval allows.
static void Overlay_Present_Step(StepType const &)
{
	Video_Mark_Overlay_Dirty();
	Windows_Message_Handler();
}


// scriptedzoom <0|1>: turns the scripted scene zoom option off or on.
static void Scriptedzoom_Step(StepType const & step)
{
	Options.ScriptedCameraZoom = step.Argument_Int() != 0;
	DebugString("AUTOTEST scriptedzoom %d\n", (int)Options.ScriptedCameraZoom);
}


// reducemotion <0|1>: turns the reduce motion option off or on.
static void Reducemotion_Step(StepType const & step)
{
	Options.ReduceMotion = step.Argument_Int() != 0;
	DebugString("AUTOTEST reducemotion %d\n", (int)Options.ReduceMotion);
}


// sceneheight <map pixels>: sets the rules' ScriptedCameraHeight, the height of map a scripted scene shows.
static void Sceneheight_Step(StepType const & step)
{
	Rule->ScriptedCameraHeight = step.Argument_Int();
	DebugString("AUTOTEST sceneheight %d\n", Rule->ScriptedCameraHeight);
}


// defencerange <0|1>: turns the Show defence range option off or on, as the options screen does, and writes the ring of each selected structure.
static void Defencerange_Step(StepType const & step)
{
	Options.ShowDefenceRange = step.Argument_Int() != 0;
	DebugString("AUTOTEST defencerange %d\n", (int)Options.ShowDefenceRange);
	for (int index = 0; index < CurrentObject.Count(); index++) {
		if (CurrentObject[index]->RTTI == RTTI_BUILDING) {
			BuildingClass const & building = *static_cast<BuildingClass const *>(CurrentObject[index]);
			DebugString("AUTOTEST defencerange ring of %s is %d cells\n", building.Class->Name(), building.Defence_Range_Radius());
		}
	}
}


// flyingtexts: writes the texts that rise over the map and whether the shroud hides them.
static void Flyingtexts_Step(StepType const &)
{
	Log_Flying_Texts();
}


// insignia <type>: the frame of the insignia that each object of the type shows at its rank, and whether it comes from a file of its own.
static void Insignia_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (techno.IsInLimbo || stricmp(techno.TClass->Name(), step.Argument.c_str()) != 0) {
			continue;
		}
		InsigniaPicture const picture = techno.Insignia_Shown(techno.Veterancy.Is_Elite() ? 2 : techno.Veterancy.Is_Veteran() ? 1 : 0);
		DebugString("AUTOTEST insignia %s weapon %d passengers %d: %s frame %d\n", techno.TClass->Name(), techno.CurrentWeaponNumber,
			techno.Cargo.How_Many(), picture.Shapes != NULL ? "own file" : "stock pips", picture.Frame);
	}
}


// objectpips <TypeID>: the pips and the rank insignia of each object of the type, with their frames and places from the
// object's own point, and how a disguised one is drawn.
static void Objectpips_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (techno.IsInLimbo || stricmp(techno.TClass->Name(), step.Argument.c_str()) != 0) {
			continue;
		}
		auto const list = [](auto && draw) {
			std::vector<PipDrawn> pips;
			PipsNoted = &pips;
			draw();
			PipsNoted = NULL;
			std::string text;
			for (PipDrawn const & pip : pips) {
				text += " " + std::to_string(pip.Frame) + "@" + std::to_string(pip.At.X) + "," + std::to_string(pip.At.Y);
			}
			return(text.empty() ? std::string(" none") : text);
		};
		std::string const pips = list([&] {techno.Draw_Pips(Point2D(0, 0), Point2D(0, 0), Rect(0, 0, 0, 0));});
		std::string const insignia = Is_Insignia_Wanted(techno) ? list([&] {techno.Draw_Insignia(Point2D(0, 0), Point2D(0, 0), Rect(0, 0, 0, 0));}) : std::string(" unwanted");
		DebugString("AUTOTEST objectpips %s of %s:%s insignia%s disguise %d cycle %d shimmer %d\n", techno.TClass->Name(), techno.House->Class->Name(), pips.c_str(),
			insignia.c_str(), (int)techno.Is_Shown_In_Disguise(), techno.DisguiseType != NULL ? techno.Disguise_Cycle() : -1, techno.Disguise_Shimmer_Flags());
	}
}


// objectdraw <TypeID>: what the drawing keys make of each vehicle and aircraft of the type: the type it is drawn as, its harvesting
// sparkles, its lean, the scale of its shadow, the turret of its next shot, and how far each turret and barrel has moved back.
static void Objectdraw_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		FootClass const * const foot = techno.As_FootClass();
		if (foot == NULL || techno.IsInLimbo || stricmp(techno.TClass->Name(), step.Argument.c_str()) != 0) {
			continue;
		}
		bool is_changing = false;
		double const scale = Air_Shadow_Scale(*foot, *techno.TClass, techno.HeightAGL, is_changing);
		DebugString("AUTOTEST objectdraw %s at %d,%d: height %d shadow %.3f keyed %d\n", techno.TClass->Name(), techno.Get_Cell().X, techno.Get_Cell().Y, techno.HeightAGL, scale,
			(int)foot->Is_Shadow_Keyed(*techno.TClass, techno.HeightAGL));
		UnitClass const * const unit = techno.As_UnitClass();
		if (unit == NULL) {
			continue;
		}
		UnitTypeClass const * const damaged = Damaged_Vehicle_Image(*unit);
		GatherPicture gather;
		bool const has_gather = Find_Gather_Picture(*unit, gather);
		DebugString("AUTOTEST   objectdraw image %s, sparkles %s with %d frames\n", damaged != NULL ? damaged->Name() : "-", !has_gather ? "-" : (gather.Shapes != NULL ? "own" : "stock"), gather.Frames);
		if (JumpjetLocomotionClass * const jumpjet = Locomotor_As<JumpjetLocomotionClass>(unit->Locomotion.get())) {
			DebugString("AUTOTEST   objectdraw speed %.2f lean %d,%d\n", jumpjet->Current_Speed(), jumpjet->Lean().Forwards, jumpjet->Lean().Sideways);
		}
		ExtraTurretKeys const & extra = unit->Class->DrawArt.Extra;
		if (extra.Is_Any()) {
			std::string text = std::to_string((int)unit->TurretRecoil.TravelSoFar);
			for (TechnoRecoilState const & part : unit->ExtraTurretRecoil) {
				text += "," + std::to_string((int)part.TravelSoFar);
			}
			text += " barrels " + std::to_string((int)unit->BarrelRecoil.TravelSoFar);
			for (TechnoRecoilState const & part : unit->ExtraBarrelRecoil) {
				text += "," + std::to_string((int)part.TravelSoFar);
			}
			DebugString("AUTOTEST   objectdraw burst %d turret %d back turrets %s\n", unit->BurstIndex,
				PhobosDrawRules::Turret_Of_Shot(unit->BurstIndex, extra.BurstPerTurret, (int)extra.Turrets.size()), text.c_str());
		}
	}
}


// sidebarcounters <0|1>: turns the Sidebar counters option off or on, as the options screen does.
static void Sidebarcounters_Step(StepType const & step)
{
	Options.ShowSidebarCounters = step.Argument_Int() != 0;
	DebugString("AUTOTEST sidebarcounters %d\n", (int)Options.ShowSidebarCounters);
}


// supportpowerstab <0|1>: turns the Support powers tab option off or on, as the options screen does.
static void Supportpowerstab_Step(StepType const & step)
{
	Options.SupportPowersTab = step.Argument_Int() != 0;
	DebugString("AUTOTEST supportpowerstab %d\n", (int)Options.SupportPowersTab);
}


// interfacestyle <modern|classic>: switches the in-game interface style in place, as choosing it in the options does, without a display change.
static void Interfacestyle_Step(StepType const & step)
{
	Options.ModernInterface = Options.IsModernInterfaceChosen = (step.Argument != "classic");
	Map.Reposition_Sidebar();
	DebugString("AUTOTEST interfacestyle %s\n", Options.ModernInterface ? "modern" : "classic");
}


// existflags [clear]: logs the flags that stand for "some type in the rules uses this" (interceptors, radar jammers, batteries), after clearing
// them when asked, which is the state of a game that starts and loads a save, as nothing has read the rules.
static void Existflags_Step(StepType const & step)
{
	if (step.Argument == "clear") {
		TechnoTypeClass::InterceptorsExist = false;
		TechnoTypeClass::RadarJammersExist = false;
		SuperWeaponTypeClass::BatteryTypesExist = false;
	}
	DebugString("AUTOTEST   existflags interceptors %d jammers %d batteries %d\n", (int)TechnoTypeClass::InterceptorsExist,
		(int)TechnoTypeClass::RadarJammersExist, (int)SuperWeaponTypeClass::BatteryTypesExist);
}


// cameoplates [0|1]: turns the Cameo label plates option off or on when given a value, as the options screen does, then writes
// the option and whether the sidebar draws the plates now, which a rule or uimd.ini key can force against the option.
static void Cameoplates_Step(StepType const & step)
{
	if (!step.Argument.empty()) {
		Options.CameoLabelPlates = step.Argument_Int() != 0;
	}
	DebugString("AUTOTEST cameoplates option %d wanted %d\n", (int)Options.CameoLabelPlates, (int)SidebarClass::Cameo_Plates_Wanted());
}


// supertab: whether the support powers tab is wanted and drawn, the tab shown, and the superweapons each tab lists in order
// (a tab with no superweapon prints none), with how many other cameos it holds.
static void Supertab_Step(StepType const &)
{
	DebugString("AUTOTEST   supertab wanted %d visible %d holds tab %d shown %d\n", (int)SidebarClass::Support_Tab_Wanted(),
		(int)SidebarClass::Tab_Visible(SidebarClass::SUPPORT_TAB), SidebarClass::Super_Tab(), Map.ActiveTab);
	for (int column = 0; column < SidebarClass::COLUMNS; column++) {
		std::string names;
		int others = 0;
		for (int index = 0; index < Map.Column[column].BuildableCount; index++) {
			SidebarClass::StripClass::BuildType const & entry = Map.Column[column].Buildables[index];
			if (entry.BuildableType == RTTI_SPECIAL && entry.BuildableID >= 0 && entry.BuildableID < SuperWeaponTypes.Count()) {
				names += std::string(" ") + SuperWeaponTypes[entry.BuildableID]->Name();
			} else {
				others++;
			}
		}
		DebugString("AUTOTEST   supertab column %d others %d supers%s\n", column, others, names.c_str());
	}
}


// tabfit: the modern panel's rows and whether its tabs stand in a column or a row, then each shown tab's rectangle in the panel and whether it
// lies inside the panel clear of the cameo grid and the scroll arrows, a total of the tabs that do, and whether the grid and the arrows lie inside the panel.
static void Tabfit_Step(StepType const &)
{
	HudLayout const layout = Hud_Layout();
	Rect const panel(0, 0, layout.Panel.Width, layout.Panel.Height);
	int shown = 0;
	int fitting = 0;
	for (int tab = 0; tab < SidebarClass::COLUMNS; tab++) {
		ShapeButtonClass const & button = SidebarClass::TabButton[tab];
		if (!SidebarClass::Tab_Visible(tab)) {
			continue;
		}
		Rect const rect(button.X + button.DrawOffsetX, button.Y + button.DrawOffsetY, button.Width, button.Height);
		bool const fits = rect.X >= panel.X && rect.Y >= panel.Y && rect.X + rect.Width <= panel.Width && rect.Y + rect.Height <= panel.Height
			&& !rect.Is_Overlapping(layout.Grid) && !rect.Is_Overlapping(layout.Arrows);
		DebugString("AUTOTEST   tabfit tab %d at %d,%d %dx%d fits %d\n", tab, rect.X, rect.Y, rect.Width, rect.Height, (int)fits);
		shown++;
		fitting += fits;
	}
	HudLayoutClass document(Hud_Current_Input(true));
	int const frame_height = document.Docked(HUD_BUILD_PANEL).Height;
	bool const holds = layout.Grid.Y + layout.Grid.Height <= frame_height && layout.Arrows.Y + layout.Arrows.Height <= frame_height;
	DebugString("AUTOTEST   tabfit rows %d layout %s panel %dx%d tabs %d fits %d grid and arrows inside %d\n", layout.Rows, layout.TabsAcross ? "row" : "column", panel.Width, panel.Height, shown, fitting, (int)holds);
}


// scriptzoom: the zoom on screen, the map pixels the view shows at it, and whether a scene holds the player's zoom.
static void Scriptzoom_Step(StepType const &)
{
	Point2D const centre = TacticalMap != NULL ? TacticalMap->Get_Tactical_Position() : Point2D(0, 0);
	DebugString("AUTOTEST scriptzoom frame %d drawn %.4f shown %.4f visible %.1fx%.1f centre %d,%d saved %d locked %d ignore %d\n", Frame, ViewZoom, DisplayZoom,
		ScreenTacticalRect.Width / DisplayZoom, ScreenTacticalRect.Height / DisplayZoom, centre.X, centre.Y, (int)Scripted_View_Zoom_Locked(),
		Scen != NULL ? (int)Scen->IsInputLocked : -1, (int)IgnoreInput);
}


// cinematic: whether a cinematic plays, whether the sidebar shows and whether the player's input is locked and the pointer hidden.
static void Cinematic_Step(StepType const &)
{
	DebugString("AUTOTEST cinematic frame %d active %d sidebar %d locked %d ignore %d pointer hidden %d scenario %s\n", Frame, (int)Cinematic_Active(),
		(int)Map.IsSidebarActive, Scen != NULL ? (int)Scen->IsInputLocked : -1, (int)IgnoreInput,
		MouseCursor != NULL ? (int)MouseCursor->Is_Hidden() : -1, Scen != NULL ? Scen->ScenarioName : "");
}


// statedump <path>: writes the state a save would hold, and an index of its records, for comparing two runs.
static void Statedump_Step(StepType const & step)
{
	DebugString("AUTOTEST statedump %s: %s\n", step.Argument.c_str(), Dump_Game_State(step.Argument.c_str()) ? "written" : "failed");
}


// globals <path>: writes the program's variables, as compare_globals.py reads them: the base address and the number of sections, then
// each writable section of the program file as its place, its size and its bytes. Two games that start the same hold the same values.
static void Globals_Step(StepType const & step)
{
	bool written = false;
#ifdef _WIN32
	std::uint8_t const * const base = reinterpret_cast<std::uint8_t const *>(GetModuleHandle(NULL));
	IMAGE_NT_HEADERS const * const headers = reinterpret_cast<IMAGE_NT_HEADERS const *>(base + reinterpret_cast<IMAGE_DOS_HEADER const *>(base)->e_lfanew);
	std::vector<IMAGE_SECTION_HEADER const *> sections;
	for (int index = 0; index < headers->FileHeader.NumberOfSections; index++) {
		IMAGE_SECTION_HEADER const * const section = IMAGE_FIRST_SECTION(headers) + index;
		if ((section->Characteristics & IMAGE_SCN_MEM_WRITE) != 0) {
			sections.push_back(section);
		}
	}
	std::ofstream out(step.Argument, std::ios::binary);
	std::uint64_t const head[] = {reinterpret_cast<std::uintptr_t>(base), sections.size()};
	out.write(reinterpret_cast<char const *>(head), sizeof(head));
	for (IMAGE_SECTION_HEADER const * section : sections) {
		std::uint64_t const place[] = {section->VirtualAddress, section->Misc.VirtualSize};
		out.write(reinterpret_cast<char const *>(place), sizeof(place));
		out.write(reinterpret_cast<char const *>(base + section->VirtualAddress), section->Misc.VirtualSize);
	}
	out.flush();
	written = out.good();
#endif
	DebugString("AUTOTEST globals frame %d %s: %s\n", Frame, step.Argument.c_str(), written ? "written" : "failed");
}


// Collects a save in parts and logs how long the game waited for it.
static void Time_Collected_Save(void)
{
	CollectedSave save;
	auto const start = std::chrono::steady_clock::now();
	Collect_Save(save, "Timed");
	auto const middle = std::chrono::steady_clock::now();
	save.Finish();
	auto const end = std::chrono::steady_clock::now();
	DebugString("AUTOTEST savetime frame %d in parts: %.2f ms, finished in %.2f ms\n", Frame, std::chrono::duration<double, std::milli>(middle - start).count(),
		std::chrono::duration<double, std::milli>(end - middle).count());
}


// saveparts: logs whether a save collected in parts has the bytes of one made in one pass.
static void Saveparts_Step(StepType const &)
{
	std::vector<SaveSectionTime> sections;
	SaveFileClass whole;
	// The first save of a frame clears the marks of the changed objects, which a save holds, so the second one is compared.
	Time_Save_File(whole, sections);
	whole = SaveFileClass();
	bool const built = Time_Save_File(whole, sections);

	CollectedSave save;
	bool const collected = Collect_Save(save, "Timed");
	SaveFileClass const file = save.Finish();

	// The scenario, the first section, tells the time of day, so its bytes may differ.
	std::size_t const clock = sections.empty() ? 0 : sections.front().Bytes;
	bool const same = built && collected && whole.Content.size() == file.Content.size() && whole.Content.size() >= clock
		&& std::equal(whole.Content.begin() + clock, whole.Content.end(), file.Content.begin() + clock);
	DebugString("AUTOTEST saveparts frame %d: the parts make %s\n", Frame, same ? "the same save" : "ANOTHER SAVE");
}


// savetime <count> [path]: builds that many saves on this frame without storing them as saved games, and logs the time of each
// and of the last one's parts. With a path the content of each goes to <path>.<number>. After each it times one collected in parts.
static void Savetime_Step(StepType const & step)
{
	int const count = std::clamp(std::atoi(step.Argument.c_str()), 1, 100);
	std::vector<SaveSectionTime> sections;
	for (int index = 0; index < count; index++) {
		SaveFileClass file;
		auto const start = std::chrono::steady_clock::now();
		bool const built = Time_Save_File(file, sections);
		std::chrono::duration<double, std::milli> const elapsed = std::chrono::steady_clock::now() - start;
		DebugString("AUTOTEST savetime frame %d save %d: %.2f ms, %u bytes, crc %08X%s\n", Frame, index + 1, elapsed.count(), (unsigned)file.Content.size(),
			CRC::Memory(file.Content.data(), (int)file.Content.size()), built ? "" : ", FAILED");
		if (step.Words.size() > 3) {
			std::ofstream out(step.Words[3] + "." + std::to_string(index + 1), std::ios::binary);
			out.write((char const *)file.Content.data(), (std::streamsize)file.Content.size());
		}
		Time_Collected_Save();
	}
	for (SaveSectionTime const & section : sections) {
		DebugString("AUTOTEST savetime part %s: %.2f ms, %u bytes\n", section.Name, section.Milliseconds, section.Bytes);
	}
}


// Logs the checksums of the rules and of each type list under the label, and with a reference, the lists
// whose checksum differs from it. Returns the checksums, or none when they could not be made.
static std::vector<std::pair<char const *, unsigned>> Log_Type_Checksums(char const * label, std::vector<std::pair<char const *, unsigned>> const * reference)
{
	std::vector<std::pair<char const *, unsigned>> const sums = Type_State_Checksums();
	if (sums.empty()) {
		DebugString("AUTOTEST %s failed\n", label);
		return(sums);
	}
	for (auto const & sum : sums) {
		DebugString("AUTOTEST %s %s %08x\n", label, sum.first, sum.second);
	}
	if (reference != nullptr) {
		std::string differ;
		bool syncsame = false;
		for (std::size_t index = 0; index < sums.size(); index++) {
			bool const same = index < reference->size() && (*reference)[index].second == sums[index].second;
			if (std::strcmp(sums[index].first, "Sync") == 0) {
				syncsame = same;
			} else if (!same) {
				differ += std::string(" ") + sums[index].first;
			}
		}
		DebugString("AUTOTEST %s sync %s\n", label, syncsame ? "same as the first" : "differs from the first");
		DebugString("AUTOTEST %s image %s%s\n", label, differ.empty() ? "same as the first" : "differs:", differ.c_str());
	}
	return(sums);
}


// typecrc: the checksum of the rules and of each type list as a save would hold them.
static void Typecrc_Step(StepType const &)
{
	Log_Type_Checksums("typecrc", nullptr);
}


// packstate [label]: the mission pack whose files count now, how many archives are searched, and the text the label has.
static void Packstate_Step(StepType const & step)
{
	int archives = 0;
	for (MFCD * mix = MFCD::First_Attached(); mix != NULL; mix = mix->Next_Attached()) {
		archives++;
	}
	std::string const & folder = Pack_Content_In_Use();
	DebugString("AUTOTEST packstate %s files %s archives %d text %s\n", folder.empty() ? "-" : Mod_Folder_Own_Name(folder).c_str(),
		Mission_Pack_In_Use().empty() ? "-" : Mod_Folder_Own_Name(Mission_Pack_In_Use()).c_str(), archives,
		step.Argument.empty() ? "-" : Fetch_String_UTF8(step.Argument.c_str()).c_str());
}


// perflog <0|1>: turns the once-a-second Perf lines on or off, as [Options] PerfLog does.
static void Perflog_Step(StepType const & step)
{
	Perf_Set_User(PERF_USER_LOG, step.Argument_Int() != 0);
	DebugString("AUTOTEST perflog %d\n", (int)Perf_Has_User(PERF_USER_LOG));
}


// slowdraws <ms>: logs a SLOW_DRAW line for each game frame, draw and present that takes at least that long; 0 stops them.
static void Slowdraws_Step(StepType const & step)
{
	Slow_Draw_Set_Limit(std::atof(step.Argument.c_str()));
	DebugString("AUTOTEST slowdraws %s\n", step.Argument.c_str());
}


// drawevents: logs the map passes drawn in software and the redraws of the whole tile layer since the step was last run.
static void Drawevents_Step(StepType const &)
{
	int const fallbacks = Slow_Draw_Events_Since(SLOW_DRAW_FALLBACK);
	DebugString("AUTOTEST drawevents fallback %d, layer redraw %d\n", fallbacks, Slow_Draw_Events_Since(SLOW_DRAW_LAYER_REDRAW));
}


// chatshow <word>: shows the word as a chat message from the player to everyone, as a received one is shown.
static void Chatshow_Step(StepType const & step)
{
	Chat_Show(PlayerPtr, ChatScopeType::Everyone, 0, step.Argument.c_str());
}


// drawstats <start|report> [name]: starts a window of the slow sample log, or logs the window's percentiles and events.
static void Drawstats_Step(StepType const & step)
{
	if (step.Argument == "start") {
		Slow_Draw_Window_Start();
		DebugString("AUTOTEST drawstats start\n");
		return;
	}
	Slow_Draw_Window_Report(step.Words.size() > 3 ? step.Words[3].c_str() : "window");
}


// perfoverlay <0|1|2|report>: sets the performance overlay's level as its key does, or logs the numbers it shows.
static void Perfoverlay_Step(StepType const & step)
{
	if (step.Argument == "report") {
		UIPerf_Overlay_Report();
		return;
	}
	Perf_Overlay_Set_Level(step.Argument_Int());
	DebugString("AUTOTEST perfoverlay %d recording %d\n", Options.PerfOverlay, (int)Perf_Enabled);
}


static double _PerfWindowStart = 0.0;

// perfwindow <start|report> [name]: marks the start of a timed window, or logs the game frame intervals and
// present gaps recorded since the mark. A mark turns the recording on for the rest of the run, so one window can be reported several times.
static void Perfwindow_Step(StepType const & step)
{
	double const now = Monotonic_Nanoseconds() / 1e6;
	if (step.Argument == "start") {
		Perf_Set_User(PERF_USER_WINDOW, true);
		_PerfWindowStart = now;
		DebugString("AUTOTEST perfwindow start\n");
		return;
	}
	int const frames = Perf_Newest_Since(Perf_Domain_Times(PERF_DOMAIN_FRAME), _PerfWindowStart);
	int const presents = Perf_Newest_Since(Perf_Domain_Times(PERF_DOMAIN_PRESENT), _PerfWindowStart);
	PerfWindowSummary const frame = Perf_Average_Worst(Perf_Frame_Intervals(), frames);
	PerfWindowSummary const gap = Perf_Average_Worst(Perf_Present_Gaps(), presents);
	DebugString("AUTOTEST perfwindow %s %.0f ms frames %d avg %.2f worst %.2f stall %.1f presents %d gap avg %.2f worst %.2f\n",
		step.Words.size() > 3 ? step.Words[3].c_str() : "", now - _PerfWindowStart, frames, frame.Average, frame.Worst,
		Perf_Excess_Over_Median(Perf_Frame_Intervals(), frames), presents, gap.Average, gap.Worst);
}


// The units that the crowd steps put on the map, by their ID, and what they were last ordered to do.
struct CrowdOrder {
	std::vector<int> Members;
	Cell Goal = CELL_NONE;
	int Frame = 0;
	double PerfMark = 0.0;
};
static CrowdOrder _Crowd;


static bool Is_In_Crowd(TechnoClass const * techno)
{
	return(techno->Is_Foot() && std::find(_Crowd.Members.begin(), _Crowd.Members.end(), techno->Fetch_ID()) != _Crowd.Members.end());
}


// crowd place x y <count> [types]: puts that many of the player's units on the free cells nearest to x,y that lead to it, one to a
// cell, taking the types of the comma-separated list in turn.
static void Crowd_Place(StepType const & step)
{
	Cell const center(step.X, step.Y);
	int const count = Number(step.Words, 5, 10);
	std::string const list = step.Words.size() > 6 ? step.Words[6] : "E1,MTNK,E2,HTNK,DOG,FV";
	std::vector<TechnoTypeClass const *> types;
	for (std::size_t at = 0; at <= list.size();) {
		std::size_t const end = std::min(list.find(',', at), list.size());
		if (TechnoTypeClass const * type = Find_Type(list.substr(at, end - at))) {
			types.push_back(type);
		}
		at = end + 1;
	}

	_Crowd.Members.clear();
	int const MAX_RADIUS = 40;
	for (int radius = 0; radius <= MAX_RADIUS && !types.empty(); radius++) {
		for (int y = -radius; y <= radius; y++) {
			for (int x = -radius; x <= radius; x += abs(y) == radius || radius == 0 ? 1 : 2 * radius) {
				if ((int)_Crowd.Members.size() >= count) break;
				Cell const cell(center.X + x, center.Y + y);
				TechnoTypeClass const * type = types[_Crowd.Members.size() % types.size()];
				if (!Map.In_Local_Radar(cell) || Map[cell].IsUnderBridge || Map[cell].Cell_Occupier() != NULL
					|| Ground[Map[cell].Land_Type()].Cost[type->Speed] == 0 || !Map.Is_Same_Cell_Zone(cell, center, type->MZone)) {
					continue;
				}
				TechnoClass * const unit = Place_New(type, PlayerPtr, cell);
				if (unit != NULL) {
					unit->Assign_Mission(MISSION_GUARD);
					_Crowd.Members.push_back(unit->Fetch_ID());
				}
			}
		}
	}
	DebugString("AUTOTEST   crowd place at %d,%d: %d of %d units\n", center.X, center.Y, (int)_Crowd.Members.size(), count);
}


// crowd report [radius]: counts the crowd's units that stand within the radius (cells) of the goal, those that move and those that
// stand elsewhere. crowd left [radius] also writes a line for each unit that has not arrived.
static void Crowd_Report(StepType const & step)
{
	int const radius = Number(step.Words, 3, 6);
	bool const is_listed = step.Argument == "left";
	int alive = 0;
	int arrived = 0;
	int moving = 0;
	int close = 0;
	For_Technos(Is_In_Crowd, [&](TechnoClass * techno) {
		FootClass * const foot = static_cast<FootClass *>(techno);
		Cell const cell = foot->Get_Cell();
		int const distance = std::max(abs(cell.X - _Crowd.Goal.X), abs(cell.Y - _Crowd.Goal.Y));
		bool const is_moving = foot->NavCom != NULL || foot->Locomotion->Is_Moving();
		alive++;
		close += distance <= radius;
		if (is_moving) {
			moving++;
		} else if (distance <= radius) {
			arrived++;
		}
		if (is_listed && (is_moving || distance > radius)) {
			Cell const nav = foot->NavCom != NULL ? foot->NavCom->Destination_Coord().As_Cell() : CELL_NONE;
			DebugString("AUTOTEST   crowd left %s at %d,%d distance %d mission %s nav %d,%d moving %d speed %d zone %d next %d retry %d wait %d blocked %d\n",
				foot->TClass->Name(), cell.X, cell.Y, distance, MissionClass::Mission_Name(foot->Get_Mission()), nav.X, nav.Y,
				(int)foot->Locomotion->Is_Moving(), (int)(foot->Speed * 100.0), (int)foot->Is_In_Same_Zone(_Crowd.Goal), (int)foot->Path[0],
				foot->TryTryAgain, (int)foot->PathDelay, (int)foot->IsToPathAroundBlockage);
		}
	});
	DebugString("AUTOTEST   crowd after %d: alive %d of %d, arrived %d, near %d, moving %d, stopped elsewhere %d\n", Frame - _Crowd.Frame, alive,
		(int)_Crowd.Members.size(), arrived, close, moving, alive - arrived - moving);

	int const frames = Perf_Newest_Since(Perf_Domain_Times(PERF_DOMAIN_FRAME), _Crowd.PerfMark);
	PerfWindowSummary const path = Perf_Average_Worst(Perf_Phase_History(PERF_FRAME_PATHFIND), frames);
	DebugString("AUTOTEST   crowdtime frames %d path search average %.3f ms worst %.3f ms\n", frames, path.Average, path.Worst);
	_Crowd.PerfMark = Monotonic_Nanoseconds() / 1e6;
}


// crowd <place|order|report|left>: moves a large group of units and says how it fares. crowd order x y sends each unit where a click on
// that cell would.
static void Crowd_Step(StepType const & step)
{
	if (step.Argument == "place") {
		Crowd_Place(step);
	} else if (step.Argument == "order") {
		Perf_Set_User(PERF_USER_WINDOW, true);
		_Crowd.Goal = Cell(step.X, step.Y);
		_Crowd.Frame = Frame;
		_Crowd.PerfMark = Monotonic_Nanoseconds() / 1e6;
		int orders = 0;
		For_Technos(Is_In_Crowd, [&](TechnoClass * techno) {
			Cell const cell = static_cast<FootClass *>(techno)->Move_Order(_Crowd.Goal, false);
			if (cell != CELL_NONE) {
				techno->Player_Assign_Mission(MISSION_MOVE, NULL, &Map[cell]);
				orders++;
			}
		});
		DebugString("AUTOTEST   crowd order to %d,%d: %d orders\n", _Crowd.Goal.X, _Crowd.Goal.Y, orders);
	} else {
		Crowd_Report(step);
	}
}


// gamespeed <0-6>: sets the game speed option, as the options slider does in a solo game. Only the pacing and the animation delay tables read it.
static void Gamespeed_Step(StepType const & step)
{
	Options.GameSpeed = NetSemantic::Clamp_Game_Speed(step.Argument_Int());
}


// speedorder <0-6>: sends the game speed to every player, as the in-game options do in a network game.
static void Speedorder_Step(StepType const & step)
{
	OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::GAMESPEED, NetSemantic::Clamp_Game_Speed(step.Argument_Int())));
}


// missiontext <text>: shows the text in the message list for ten seconds, as a mission's text action does.
static void Missiontext_Step(StepType const & step)
{
	DebugString("AUTOTEST missiontext \"%s\"\n", step.Argument.c_str());
	Post_Player_Message(step.Argument.c_str(), TICKS_PER_SECOND * 10);
}


// glyphs <text>: logs, for each character of the text, where the game font's glyph for it comes from (original, fallback or
// question) and the width it takes, then shows the text in the message list as a mission's text action does. The text is UTF-8.
static void Glyphs_Step(StepType const & step)
{
	BitFontClass const * font = dynamic_cast<BitFontClass const *>(Font6Ptr);
	if (font == NULL) {
		DebugString("AUTOTEST glyphs: the game font is not a bitmap font\n");
		return;
	}

	char const * text = step.Argument.c_str();
	while (*text != '\0') {
		char32_t const code = UTF8::Decode(text);
		DebugString("AUTOTEST glyphs U+%04X %s width %d\n", (unsigned)code, Glyph_Origin_Name(font->Glyph_Origin(code)), font->Char_Pixel_Width(code));
	}
	Post_Player_Message(step.Argument.c_str(), TICKS_PER_SECOND * 10);
}


// showfps <0|1>: sets the ShowFPS option, which draws the render and game rates at the top left.
static void Showfps_Step(StepType const & step)
{
	Options.ShowFPS = step.Argument_Int() != 0;
}


// fpslayout: logs the row where the ShowFPS counts start and the row below the message list, and whether they overlap.
static void Fpslayout_Step(StepType const &)
{
	int const messages = Session.Messages.Bottom_Y();
	int const counts = Frame_Rates_Top();
	DebugString("AUTOTEST fpslayout counts %d messages %d overlap %d\n", counts, messages, (int)(counts < messages));
}


// fpscolumn: logs the superweapon column's top row and right edge, the left edges of the messages and the ShowFPS counts,
// and whether the column overlaps either text. A right edge of -1 means the column draws nothing.
static void Fpscolumn_Step(StepType const &)
{
	int const right = Super_Bar_Right();
	int const messages = Session.Messages.Text_Left();
	int const counts = Frame_Rates_Left();
	DebugString("AUTOTEST fpscolumn top %d right %d messages %d counts %d overlap %d\n", Super_Bar_Top(), right, messages, counts,
		(int)(right >= 0 && (messages < right || counts < right)));
}


// msgedge: logs the rightmost pixel the message text would reach unclipped and the rightmost pixel a line may reach, and whether the text overruns it.
static void Msgedge_Step(StepType const &)
{
	int const right = Session.Messages.Text_Right();
	int const limit = Session.Messages.Text_Limit();
	DebugString("AUTOTEST msgedge right %d limit %d over %d\n", right, limit, (int)(right > limit));
}


// sidebarrows <n>: sets the Sidebar rows setting and lays the modern build panel out again at once, as the Display page does.
static void Sidebarrows_Step(StepType const & step)
{
	Options.SidebarRows = step.Argument_Int();
	Modern_Panel_Rows_Changed();
	DebugString("AUTOTEST sidebarrows %d shown %d\n", Options.SidebarRows, Hud_Rows());
}


// msgpanel: the screen column the build panel starts at while it floats over the view (the screen width when it does not), the rightmost
// pixel the message text would reach if drawn unclipped, and whether the text runs under the panel.
static void Msgpanel_Step(StepType const &)
{
	int const panel = Hud_Text_Right(ScreenTacticalRect.X + ScreenTacticalRect.Width);
	int const right = Session.Messages.Text_Right();
	DebugString("AUTOTEST msgpanel panel %d right %d lines %d under %d\n", panel, right, Session.Messages.Num_Messages(), (int)(right > panel));
}


// superlabel <place>: the rectangle of the name the superweapon column prints for the cameo at that place while the mouse is over it, the rows the
// messages and the ShowFPS counts take, and whether the name overlaps them.
static void Superlabel_Step(StepType const & step)
{
	Rect const label = Super_Bar_Label_Rect(step.Argument_Int());
	int const messages = Session.Messages.Bottom_Y();
	int const counts = Frame_Rates_Bottom();
	bool const over = label.Width > 0 && label.X + label.Width > Session.Messages.Text_Left() && label.Y < std::max(messages, counts) && label.Y + label.Height > ScreenTacticalRect.Y;
	DebugString("AUTOTEST superlabel %d at %d,%d %dx%d messages end %d counts end %d overlap %d\n", step.Argument_Int(), label.X, label.Y, label.Width, label.Height, messages, counts, (int)over);
}


// classicspeeds <0|1>: sets the ClassicGameSpeeds option, which picks gamemd's own solo frame lengths.
static void Classicspeeds_Step(StepType const & step)
{
	Options.ClassicGameSpeeds = step.Argument_Int() != 0;
}


// pace: logs the game frame length the pacer aims at, in milliseconds, with the game speed and the kind of game.
static void Pace_Step(StepType const &)
{
	double const ms = Pacing_Target_Milliseconds();
	DebugString("AUTOTEST pace speed %d %s %s target %.3f ms %.2f fps\n", Options.GameSpeed, Options.ClassicGameSpeeds ? "classic" : "standard",
		Session.Type == GAME_NORMAL ? "campaign" : Session.Type == GAME_SKIRMISH ? "skirmish" : "network", ms, ms > 0.0 ? 1000.0 / ms : 0.0);
}


// paceprobe <start|report> [name]: counts the game frame intervals that end early. See Pacing_Probe_Report.
static void Paceprobe_Step(StepType const & step)
{
	if (step.Argument == "start") {
		Pacing_Probe_Start();
		return;
	}
	Pacing_Probe_Report(step.Words.size() > 3 ? step.Words[3].c_str() : "");
}


// slowframe <ms>: makes this game frame take that much longer, as a spike in the game logic would.
static void Slowframe_Step(StepType const & step)
{
	Sleep((DWORD)std::max(0, step.Argument_Int()));
}


// keyrect <x> <y> <w> <h>: logs how many pixels of the last presented frame in that screen rectangle hold the map layer key.
static void Keyrect_Step(StepType const & step)
{
	Rect const area(Number(step.Words, 2, 0), Number(step.Words, 3, 0), Number(step.Words, 4, 0), Number(step.Words, 5, 0));
	DebugString("AUTOTEST keyrect %d,%d %dx%d keyed %llu of %d\n", area.X, area.Y, area.Width, area.Height, Video_Count_Keyed_Pixels(area), area.Width * area.Height);
}


// stretchprobe: stretches a 2x2 block pattern to 8x8 and shrinks it back for each pairing of ordinary and watched
// surfaces, and logs which pairings put every pixel where the sampling puts it. Each should read ok.
static void Stretchprobe_Step(StepType const &)
{
	for (int pairing = 0; pairing < 4; pairing++) {
		bool const watched_source = (pairing & 1) != 0;
		bool const watched_dest = (pairing & 2) != 0;
		DSurface source(16, 16, watched_source);
		DSurface dest(32, 32, watched_dest);
		for (int y = 0; y < 16; y++) {
			unsigned short * row = (unsigned short *)((char *)source.Get_Buffer() + y * source.Stride());
			for (int x = 0; x < 16; x++) {
				row[x] = (unsigned short)(1 + y * 16 + x);
			}
		}
		dest.Fill_Rect(dest.Get_Rect(), 0);
		// Source 4..11 (8 wide) to destination 10..25 (16 wide): each source pixel covers two destination pixels.
		bool const drawn = dest.Blit_From(Rect(10, 10, 16, 16), source, Rect(4, 4, 8, 8));
		int wrong = 0;
		for (int y = 0; y < 32; y++) {
			unsigned short const * row = (unsigned short const *)((char const *)dest.Get_Buffer() + y * dest.Stride());
			for (int x = 0; x < 32; x++) {
				bool const inside = x >= 10 && x < 26 && y >= 10 && y < 26;
				unsigned short const wanted = inside ? (unsigned short)(1 + (4 + (y - 10) / 2) * 16 + 4 + (x - 10) / 2) : 0;
				wrong += (row[x] != wanted);
			}
		}
		DebugString("AUTOTEST stretchprobe source %s dest %s drawn %d wrong %d %s\n", watched_source ? "watched" : "plain", watched_dest ? "watched" : "plain", drawn ? 1 : 0, wrong, (drawn && wrong == 0) ? "ok" : "FAIL");
	}
}


// uploadverify <0|1>: 1 checks, at every present, that the copy kept of each texture matches its picture; 0 logs the checks and mismatches so far.
static void Uploadverify_Step(StepType const & step)
{
	bool const on = step.Argument_Int() != 0;
	unsigned int checks = 0;
	unsigned int mismatches = 0;
	if (!on) {
		Backend_Upload_Verify_Totals(&checks, &mismatches);
		DebugString("AUTOTEST uploadverify checks %u mismatches %u\n", checks, mismatches);
	}
	Backend_Verify_Uploads(on);
}


// hash [interval]: logs the game-state hash now, and every interval frames after when one is given.
static void Hash_Step(StepType const & step)
{
	HashInterval = std::max(0, step.Argument_Int());
	Log_State_Hash();
}


// hashcheck [interval]: compares the state hash with the one taken at the same frame earlier in this process, now and every interval frames after.
// hashcheck total: logs how many frames were the same and how many were not.
static void Hashcheck_Step(StepType const & step)
{
	if (step.Argument == "total") {
		DebugString("AUTOTEST hashcheck total: %d same, %d different\n", CheckedSame, CheckedDiffering);
		return;
	}
	HashCheckInterval = std::max(0, step.Argument_Int());
	Log_Hash_Check();
}


// statecrc [interval]: logs the object and target checksums now, and every interval frames after when one is given.
static void Statecrc_Step(StepType const & step)
{
	StateCRCInterval = std::max(0, step.Argument_Int());
	Log_State_CRC();
}


// objectcrcs: logs the checksum of every game object on its own, named by heap and place in it, so two runs can be compared object by object.
static void Objectcrcs_Step(StepType const &)
{
	std::vector<std::string> names;
	std::vector<unsigned int> const sums = Object_CRC_List(&names);
	for (std::size_t index = 0; index < sums.size() && index < names.size(); index++) {
		DebugString("AUTOTEST objectcrc frame %d %s %08X\n", Frame, names[index].c_str(), sums[index]);
	}
}


static bool Write_Sync_Recording(char const * path)
{
	FILE * fp = std::fopen(path, "wt");
	if (fp == NULL) {
		return(false);
	}
	SyncRecorder.Print_All(fp, Sync_Engine_Names());
	std::fclose(fp);
	return(true);
}


// syncrec on|<path>: "on" starts the desync recorder's histories afresh and the outside-frame-logic check; a path writes the histories to that file.
static void Syncrec_Step(StepType const & step)
{
	if (step.Argument == "on") {
		SyncRecorder.Reset();
		SyncRecorder.Set_Recording(true);
		Sync_Check_Outside_Logic(true);
		DebugString("AUTOTEST syncrec on frame %d\n", Frame);
	} else {
		DebugString("AUTOTEST syncrec %s: %s\n", step.Argument.c_str(), Write_Sync_Recording(step.Argument.c_str()) ? "written" : "failed");
	}
}


// log writes nothing more than the step line every step writes. searchdir <path>, loadshot <name> and
// loadsteps [name] take effect when the script is read (AutoTest_Load).
static void No_Action_Step(StepType const &)
{
}


// skipids <count>: takes that many object identifiers on this copy, as objects made and freed would, so a network
// test can start its copies apart.
static void Skipids_Step(StepType const & step)
{
	for (int taken = 0; taken < step.Argument_Int(); taken++) {
		Scen->Get_Unique_ID();
	}
	DebugString("AUTOTEST skipids %d\n", step.Argument_Int());
}


// loseorders <house>: forgets the orders of that house scheduled for later frames on this copy, as if they had not
// arrived yet, so a network test can make its copies hold different orders.
static void Loseorders_Step(StepType const & step)
{
	DebugString("AUTOTEST loseorders %d: %d orders\n", step.Argument_Int(), Drop_Later_Orders(step.Argument_Int()));
}


static bool DesyncContinue = false;


// desynccontinue: the out-of-sync window chooses Continue by itself, three seconds after it opens, when this copy decides.
static void Desynccontinue_Step(StepType const &)
{
	DesyncContinue = true;
}


// desynctest: this copy's next sync check gives a wrong value, as -DESYNCTEST= does, so the players fall out of sync. The game state
// itself does not change.
static void Desynctest_Step(StepType const &)
{
	Session.ForceDesyncFrame = Frame;
}


// ordercount <count>: at frame 0 of a network match, starts every player's count of sent orders there, so a short test
// can pass the count's 16-bit limit. Every copy of the match needs the same line.
static void Ordercount_Step(StepType const & step)
{
	StartingOrderCount = static_cast<unsigned short>(step.Argument_Int());
	DebugString("AUTOTEST ordercount %d\n", (int)StartingOrderCount);
}


// stall <ms>: keeps the main thread busy without pumping messages, so the hang watchdog reports it.
static void Stall_Step(StepType const & step)
{
	DebugString("AUTOTEST stall %s\n", step.Argument.c_str());
	Hang_Watchdog_Test_Stall((unsigned int)std::max(0, step.Argument_Int()));
}


// stallbusy <ms>: a stall of the main thread while it and three helpers allocate memory and load a module without a pause, so that one of them
// nearly always holds the lock of the heap or the loader. The watchdog's report must not depend on those locks. The stall goes on past <ms>
// until the report is finished, for two minutes at most.
static void Stallbusy_Step(StepType const & step)
{
	DebugString("AUTOTEST stallbusy %s\n", step.Argument.c_str());
	unsigned int const reports = HangWatchReports.load();
	ULONGLONG const end = GetTickCount64() + std::max(0, step.Argument_Int());
	ULONGLONG const last = std::max(end, GetTickCount64() + 120000);
	auto const is_over = [=](void) {
		ULONGLONG const now = GetTickCount64();
		return(now >= last || (now >= end && HangWatchReports.load() != reports));
	};
	auto const work = [&is_over](void) {
		while (!is_over()) {
			std::vector<std::unique_ptr<char[]>> blocks;
			for (int index = 0; index < 200; index++) {
				blocks.push_back(std::make_unique<char[]>(16 + index * 200));
			}
			if (HMODULE const module = LoadLibraryA("cabinet.dll")) {
				FreeLibrary(module);
			}
		}
	};
	std::vector<std::thread> helpers;
	for (int index = 0; index < 3; index++) {
		helpers.emplace_back(work);
	}
	work();
	for (std::thread & helper : helpers) {
		helper.join();
	}
	DebugString("AUTOTEST stallbusy ends, the watchdog's report is %s\n", HangWatchReports.load() != reports ? "finished" : "not finished");
}


// loadstall <ms> <tail ms>: behaves as a scenario load that pumps no messages for <ms>, then keeps the main thread busy for
// <tail ms> more, as the start of the first frame does. A load that ends is a sign of life, so the watchdog must not report the tail.
static void Loadstall_Step(StepType const & step)
{
	DebugString("AUTOTEST loadstall %s %d\n", step.Argument.c_str(), Number(step.Words, 3, 0));
	{
		HangWatchLoadScope const loading;
		Hang_Watchdog_Test_Stall((unsigned int)std::max(0, step.Argument_Int()));
	}
	Hang_Watchdog_Test_Stall((unsigned int)std::max(0, Number(step.Words, 3, 0)));
}


// Holds the main thread at the very end of the program, after the exit handlers.
class ExitStallClass
{
	public:
		~ExitStallClass(void)
		{
			if (Milliseconds > 0) {
				Hang_Watchdog_Test_Stall(Milliseconds);
			}
		}

		unsigned int Milliseconds = 0;
};

static ExitStallClass ExitStall;


// exitstall <ms>: keeps the main thread busy for <ms> while the program closes. The hang watchdog must not report it.
static void Exitstall_Step(StepType const & step)
{
	DebugString("AUTOTEST exitstall %s\n", step.Argument.c_str());
	ExitStall.Milliseconds = (unsigned int)std::max(0, step.Argument_Int());
}


// orphanload [again|end]: loads the quick save, then loads it again with one pointer that nothing answers, as a save with an orphan has.
// With "again" it then loads the save a third time; with "end" it deletes what the failed load left, as closing the program does. Logs for each load whether it succeeded and whether the game was left unplayable (only the broken one must be), then exits.
static void Orphanload_Step(StepType const & step)
{
	std::string const file = SaveManager.Quick_Save_File();
	bool loaded = LoadOptionsClass().Load_File(file.c_str());
	DebugString("AUTOTEST orphanload: good load %s, unplayable %d\n", loaded ? "succeeded" : "failed", Load_Left_Game_Unplayable() ? 1 : 0);
	Swizzler.Fail_Next_Resolve();
	loaded = LoadOptionsClass().Load_File(file.c_str());
	DebugString("AUTOTEST orphanload: broken load %s, unplayable %d\n", loaded ? "succeeded" : "failed", Load_Left_Game_Unplayable() ? 1 : 0);
	// With "drawers", the animation drawers the broken load noted are counted. None may wait for the next load.
	if (step.Argument == "drawers") {
		DebugString("AUTOTEST orphanload: %d animation drawers left\n", AnimClass::Loaded_Drawer_Count());
	}
	// With "again", a third load must clear what the failed one left and succeed.
	if (step.Argument == "again") {
		loaded = LoadOptionsClass().Load_File(file.c_str());
		DebugString("AUTOTEST orphanload: reload %s, unplayable %d\n", loaded ? "succeeded" : "failed", Load_Left_Game_Unplayable() ? 1 : 0);
	} else if (step.Argument == "end") {
		Delete_All_Objects();
		DebugString("AUTOTEST orphanload: everything deleted\n");
	}
	// The rest of this frame would use what the load tore down, so the run ends here, without the exit handlers that would walk it.
	Debug_Log_Settle(LOG_SETTLE_WAIT_MILLISECONDS);
	_exit(0);
}


// rounding <near|chop|up|down|drift>: sets the game thread's rounding mode for the rest of the run, or with drift only until the next frame.
static void Rounding_Step(StepType const & step)
{
	DebugString("AUTOTEST rounding %s\n", step.Argument.c_str());
	Rounding_Test_Set(step.Argument.c_str());
}


static void Quit_Step(StepType const &)
{
	DebugString("AUTOTEST quit\n");
	std::exit(0);
}


static void Aistrike_Step(StepType const & step)
{
	// aistrike <TypeID> x y: the computer players' objects of that type attack what stands on that cell.
	TechnoClass * target = Map[Cell(step.X, step.Y)].Cell_Techno();
	DebugString("AUTOTEST aistrike %s -> %s\n", step.Argument.c_str(), target != NULL ? target->TClass->Name() : "(none)");
	for (int index = 0; target != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House != PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Assign_Target(target);
			techno->Assign_Mission(MISSION_ATTACK);
		}
	}
}


// The object on the ground of the cell, or else on the bridge deck over it.
static TechnoClass * Ground_Or_Deck_Techno(Cell const & cell)
{
	TechnoClass * techno = Map[cell].Cell_Techno();
	return(techno != NULL ? techno : Map[cell].Cell_Techno(Point2D(0, 0), true));
}


// pathahead <TypeID> <x> <y>: each foot object of that type, whoever owns it, keeps the first step of its path and searches on
// from there to the cell, as a driving object does before its path runs out.
static void Pathahead_Step(StepType const & step)
{
	Cell const cell(step.X, step.Y);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Foot() && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			FootClass * foot = static_cast<FootClass *>(techno);
			foot->Basic_Path(cell, 1);
			DebugString("AUTOTEST   pathahead %s at %d,%d to %d,%d: %s\n", foot->TClass->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, step.X, step.Y,
				foot->Path[0] == FACING_NONE ? "no first step" : foot->Path[1] == FACING_NONE ? "none" : "found");
		}
	}
}


// cellattack x y tx ty: the object on cell x,y, whoever owns it, attacks what stands on cell tx,ty, on the ground or else on
// a bridge deck. A test with several objects of one type gives each its own target this way.
static void Cellattack_Step(StepType const & step)
{
	TechnoClass * attacker = Ground_Or_Deck_Techno(Cell(step.Argument_Int(), step.X));
	TechnoClass * target = Ground_Or_Deck_Techno(Cell(Number(step.Words, 4, 0), Number(step.Words, 5, 0)));
	DebugString("AUTOTEST cellattack %s -> %s\n", attacker != NULL ? attacker->TClass->Name() : "(none)", target != NULL ? target->TClass->Name() : "(none)");
	if (attacker != NULL && target != NULL) {
		attacker->Assign_Target(target);
		attacker->Assign_Mission(MISSION_ATTACK);
	}
}


static void Cameopcx_Step(StepType const & step)
{
	// cameopcx <TypeID>: the PCX cameo name the sidebar draws for the type, and whether its alternate cameo is showing.
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   cameopcx %s name '%s' alternate %d\n", type->Name(), type->Get_Cameo_PCX().c_str(), (int)type->Is_Alt_Cameo_Shown());
	}
}


// attackvoice <TypeID> x y: the weapon-specific reply each of the player's objects of the type gives to an order to attack what
// stands on the cell, or none when its VoiceAttack answers.
static void Attackvoice_Step(StepType const & step)
{
	TechnoClass * target = Map[Cell(step.X, step.Y)].Cell_Techno();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			VocType const voice = techno->Weapon_Attack_Voice(target);
			DebugString("AUTOTEST   attackvoice %s target %s: %s\n", techno->TClass->Name(), target != NULL ? target->TClass->Name() : "-", voice != VOC_NONE ? Voc_Name(voice) : "none");
		}
	}
}


// wrench <TypeID> <House>: each structure of the type, whoever owns it, with whether it is repairing and whether the house
// sees its repair wrench, shroud aside.
static void Wrench_Step(StepType const & step)
{
	HouseClass const * viewer = Named_House(Word(step.Words, 3));
	if (viewer == NULL) {
		DebugString("AUTOTEST   wrench %s: no such house\n", Word(step.Words, 3).c_str());
		return;
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (!building->IsInLimbo && stricmp(building->Class->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   wrench %s at %d,%d owner %s repairing %d shown to %s %d\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
				building->House->Class->Name(), (int)building->IsRepairing, viewer->Class->Name(), (int)building->Is_Wrench_Shown_To(viewer));
		}
	}
}


// radial <TypeID>: writes each structure of that type with its owner and whether the player sees its radial indicator.
static void Radial_Step(StepType const & step)
{
	For_Placed_Buildings_Named(step.Argument, [](BuildingClass const * building) {
		DebugString("AUTOTEST   radial %s at %d,%d owner %s shown %d cells %.1f\n", building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y,
			building->House->Class->Name(), (int)building->Is_Radial_Indicator_Shown(), building->Radial_Indicator_Radius());
	});
}


// radialtype <TypeID>: writes the radius of the ring shown while a structure of that type is placed.
static void Radial_Type_Step(StepType const & step)
{
	StructType const index = BuildingTypeClass::From_Name(step.Argument.c_str());
	if (index != STRUCT_NONE) {
		BuildingTypeClass const * type = BuildingTypes[index];
		DebugString("AUTOTEST   radialtype %s cells %.1f\n", type->Name(), type->Radial_Indicator_Range());
	}
}


static void Exp_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   exp %s at %d,%d: %.4f\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, techno->Veterancy.Experience);
		}
	}
}


static void Fall_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			techno->Height = step.X;
			techno->IsFalling = true;
			techno->Riser.Z = 0;
			DebugString("AUTOTEST   fall %s from %d\n", techno->TClass->Name(), step.X);
		}
	}
}


static void Flash_Step(StepType const & step)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			DebugString("AUTOTEST   flash %s of %s count %u\n", techno->TClass->Name(), techno->House->Class->Name(), techno->FlashCount);
		}
	}
}


static void Forceshield_Step(StepType const & step)
{
	// forceshield <TypeID> <frames>: puts the objects of that type owned by the player or an ally under the Force Shield for that many
	// frames, as the superweapon does, and writes the frames each has left.
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if ((techno->House == PlayerPtr || techno->House->Is_Ally(PlayerPtr)) && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			if (techno->What_Am_I() == RTTI_INFANTRY) {
				// Gamemd's infantry Iron_Curtain destroys the soldier (0x522600), so a test shield is set directly.
				techno->IronCurtainTimer = step.X;
				techno->IronTintStage = 0;
				techno->IsForceShielded = true;
			} else {
				techno->Iron_Curtain(step.X, PlayerPtr, true);
			}
			DebugString("AUTOTEST   forceshield %s at %d,%d for %d: %d frames left, shielded %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, step.X, (int)techno->IronCurtainTimer, (int)techno->IsForceShielded);
		}
	}
}


static void Graphic_Step(StepType const & step)
{
	ObjectTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		DebugString("AUTOTEST   graphic %s art %s alternate %d has shape %d\n", type->Name(), type->Graphic_Name(), (int)type->IsAlternateTheaterArt, (int)(type->Get_Image_Data() != NULL));
	}
}


static void Paralyze_Step(StepType const & step)
{
	// paralyze <TypeID> <frames>: holds the player's foot objects of that type still for that many frames, as a Giant Squid's grip does, and writes the timer.
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && techno->Is_Foot() && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			static_cast<FootClass *>(techno)->ParalysisTimer = step.X;
			DebugString("AUTOTEST   paralyze %s at %d,%d for %d: timer %d\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, step.X, (int)static_cast<FootClass *>(techno)->ParalysisTimer);
		}
	}
}


static void Lighting_Step(StepType const & step)
{
	// lighting: the ambient light now and wanted, whether a lightning storm, a dominator blast or an ion storm is on, and the tint the first tile drawer wears.
	DebugString("AUTOTEST   lighting ambient %d wanted %d storm %d dominator %d ion %d tint %d,%d,%d special %d\n", Scen->CurrentAmbientLight, Scen->DesiredAmbientLight, (int)LightningStormClass::Is_Active(), (int)PsychicDominatorClass::Is_Lit(), (int)IonStormClass::Is_Ion_Storm_Active(),
		TileDrawers.Count() > 0 ? TileDrawers[0]->IonRedTint : -1, TileDrawers.Count() > 0 ? TileDrawers[0]->IonGreenTint : -1, TileDrawers.Count() > 0 ? TileDrawers[0]->IonBlueTint : -1, TileDrawers.Count() > 0 ? (int)TileDrawers[0]->UseIonLighting : -1);
}


static void Link_Step(StepType const & step)
{
	// link <kind>:<TypeA>:<TypeB>: see the list of commands above.
	std::string kind;
	std::string first;
	std::string second;
	{
		size_t const one = step.Argument.find(':');
		size_t const two = one != std::string::npos ? step.Argument.find(':', one + 1) : std::string::npos;
		if (two != std::string::npos) {
			kind = step.Argument.substr(0, one);
			first = step.Argument.substr(one + 1, two - one - 1);
			second = step.Argument.substr(two + 1);
		}
	}
	TechnoClass * a = NULL;
	TechnoClass * b = NULL;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->IsInLimbo || techno->House != PlayerPtr) continue;
		if (a == NULL && stricmp(techno->TClass->Name(), first.c_str()) == 0) a = techno;
		if (b == NULL && stricmp(techno->TClass->Name(), second.c_str()) == 0) b = techno;
	}
	if (a != NULL && b != NULL) {
		if (kind == "spawn") {
			Set_Ref(b, b->SpawnOwner, a);
		} else if (kind == "mindcontrol") {
			Set_Ref(b, b->MindControlledBy, a);
		} else if (kind == "passenger") {
			b->IsInOpenToppedTransport = true;
			Set_Ref(b, b->Transporter, a);
		} else if (kind == "airstrike" && b->RTTI == RTTI_AIRCRAFT) {
			a->AirstrikePlanes.push_back(static_cast<AircraftClass *>(b));
			Referrer_Added(a, b);
			TechnoClass::AirstrikesExist = true;
		}
		DebugString("AUTOTEST   link %s %s to %s\n", kind.c_str(), first.c_str(), second.c_str());
	} else {
		DebugString("AUTOTEST   link %s: %s %s, %s %s\n", kind.c_str(), first.c_str(), a != NULL ? "found" : "missing", second.c_str(), b != NULL ? "found" : "missing");
	}
}


static void Lose_Step(StepType const & step)
{
	// lose <TypeID>: gives the first live object of that type the player owns to a computer house through
	// TechnoClass::Set_Owning_House, as an enemy capture does.
	HouseClass * enemy = NULL;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != PlayerPtr && Houses[index]->ConYards.Count() > 0) {
			enemy = Houses[index];
			break;
		}
	}
	for (int index = 0; enemy != NULL && index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == PlayerPtr && !techno->IsInLimbo && techno->Strength > 0 && stricmp(techno->TClass->Name(), step.Argument.c_str()) == 0) {
			bool const given = techno->Set_Owning_House(enemy, true);
			DebugString("AUTOTEST lose %s at %d,%d to %s: %s\n", techno->TClass->Name(), techno->Get_Cell().X, techno->Get_Cell().Y, enemy->Class->Name(), given ? "given" : "refused");
			break;
		}
	}
	return;
}


static void Maphelp_Step(StepType const & step)
{
	char const * text = Map.Help_Text(600);
	DebugString("AUTOTEST   maphelp '%s'\n", text != NULL ? text : "(none)");
}


// Whether two map file names are one map's files for different game modes: equal but for the last two letters of the name, or one of them
// is the other with two letters added (XDustbowl and XDustbowlmw).
static bool Same_Map_Family(char const * left, char const * right)
{
	std::string first = std::filesystem::path(left).stem().string();
	std::string second = std::filesystem::path(right).stem().string();
	if (first.size() > second.size()) {
		first.swap(second);
	}
	if (first.size() < 3) {
		return(stricmp(first.c_str(), second.c_str()) == 0);
	}
	std::string const trimmed = second.substr(0, second.size() - 2);
	return(stricmp(first.c_str(), second.c_str()) == 0 || stricmp(first.c_str(), trimmed.c_str()) == 0
		|| (first.size() == second.size() && stricmp(first.substr(0, first.size() - 2).c_str(), trimmed.c_str()) == 0));
}


static void Scenarios_Step(StepType const & step)
{
	// scenarios: the multiplayer list the skirmish setup offers, with each file's description and availability, then each map the list
	// shows more than once (same name apart from its player count marks).
	// With "again" the list is read a second time first, as the lobby does when it opens again.
	if (Session.Scenarios.Count() == 0 || step.Argument == "again") {
		Session.Read_Scenario_Descriptions();
		if (step.Argument == "again") {
			Session.Read_Scenario_Descriptions();
		}
	}
	DebugString("AUTOTEST   scenarios: %d listed, number %d is selected\n", Session.Scenarios.Count(), Session.Options.ScenarioIndex);
	std::map<std::string, int> first;
	int duplicates = 0;
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		DebugString("AUTOTEST   scenario %d: %s \"%s\" official %d on hand %d\n", index, Session.Scenarios[index]->Get_Filename(), Session.Scenarios[index]->Description(), (int)Session.Scenarios[index]->Get_Official(), (int)CCFileClass(Session.Scenarios[index]->Get_Filename()).Is_Available());
		std::string const key = Map_Name_Key(Session.Scenarios[index]->Description());
		auto const found = first.emplace(key, index);
		// The stock list holds one file per game mode of a map (XMP05T4, XMP05DU, XMP05MW), told by the last two letters of the name; a map
		// under two other files (CrctBrd.MAP and circuitboard.map) is the same map twice.
		if (!found.second && !Same_Map_Family(Session.Scenarios[found.first->second]->Get_Filename(), Session.Scenarios[index]->Get_Filename())) {
			duplicates++;
			DebugString("AUTOTEST   scenario %d repeats %d: \"%s\"\n", index, found.first->second, Session.Scenarios[index]->Description());
		}
	}
	DebugString("AUTOTEST   scenarios repeated: %d\n", duplicates);
}


static void Seatflh_Step(StepType const & step)
{
	// seatflh <TypeID>: the passenger seat offsets the type reads from AlternateFLH0 on.
	TechnoTypeClass const * type = Find_Type(step.Argument);
	if (type != NULL) {
		for (size_t seat = 0; seat < type->AlternativeFLH.size(); seat++) {
			DebugString("AUTOTEST   seatflh %s seat %d (AlternateFLH%d) %d,%d,%d\n", type->Name(), (int)seat + 1, (int)seat, type->AlternativeFLH[seat].X, type->AlternativeFLH[seat].Y, type->AlternativeFLH[seat].Z);
		}
	}
}


// The handler for each script command name. The table is built on the first call.
static std::unordered_map<std::string_view, void (*)(StepType const &)> const & Step_Handlers(void)
{
	static std::unordered_map<std::string_view, void (*)(StepType const &)> const handlers = {
		{"aistrike", Aistrike_Step},
		{"pathahead", Pathahead_Step},
		{"cellattack", Cellattack_Step},
		{"cameopcx", Cameopcx_Step},
		{"wrench", Wrench_Step},
		{"radial", Radial_Step},
		{"radialtype", Radial_Type_Step},
		{"canmove", Canmove_Step},
		{"attackvoice", Attackvoice_Step},
		{"exp", Exp_Step},
		{"fall", Fall_Step},
		{"flash", Flash_Step},
		{"forceshield", Forceshield_Step},
		{"graphic", Graphic_Step},
		{"lighting", Lighting_Step},
		{"link", Link_Step},
		{"lose", Lose_Step},
		{"paralyze", Paralyze_Step},
		{"maphelp", Maphelp_Step},
		{"scenarios", Scenarios_Step},
		{"seatflh", Seatflh_Step},
		{"presentdigest", [](StepType const & step) {Draw_Check_Step(step, Video_Set_Present_Digest);}},
		{"drawdigest", Drawdigest_Step},
		{"tilecells", Tilecells_Step},
		{"gpureplay", [](StepType const & step) {Draw_Check_Step(step, GpuDraw_Set_Replay_Check);}},
		{"gpucheck", [](StepType const & step) {Draw_Check_Step(step, GpuDraw_Set_Gpu_Check);}},
		{"gpurefuse", [](StepType const & step) {Draw_Check_Step(step, GpuDraw_Set_Refuse_Translucent);}},
		{"drawkeycheck", [](StepType const & step) {Draw_Check_Step(step, DrawKey_Set_Check);}},
		{"drawpurecheck", Drawpurecheck_Step},
		{"renderitemcheck", [](StepType const & step) {Draw_Check_Step(step, RenderCheck_Set);}},
		{"renderscene", [](StepType const &) {RenderScene_Log();}},
		{"uploadcheck", [](StepType const & step) {GpuMap_Set_Upload_Check(step.Argument_Int() != 0);}},
		{"exactvoxelcheck", [](StepType const & step) {Exact_Voxel_Check_Set(step.Argument_Int() != 0);}},
		{"exactvoxels", Exactvoxels_Step},
		{"heldmessagescheck", [](StepType const & step) {Held_Messages_Check_Set(step.Argument_Int() != 0);}},
		{"heldmessages", Heldmessages_Step},
		{"keptgroundcheck", [](StepType const & step) {Kept_Ground_Check_Set(step.Argument_Int() != 0);}},
		{"keptground", Keptground_Step},
		{"maskcheck", [](StepType const & step) {GpuDraw_Set_Mask_Check(step.Argument_Int() != 0);}},
		{"maskprobe", [](StepType const & step) {Backend_Set_Mask_Probe(step.Argument_Int()); DebugString("AUTOTEST %s\n", step.Command.c_str());}},
		{"gpushadowcount", [](StepType const & step) {GpuMap_Count_Shadows(); DebugString("AUTOTEST %s\n", step.Command.c_str());}},
		{"gpudrawcount", [](StepType const & step) {DebugString("AUTOTEST %s\n", step.Command.c_str()); GpuMap_Log_Draws();}},
		{"gpuatlas", [](StepType const & step) {GpuDraw_Set_Atlas_Limit((std::size_t)step.Argument_Int()); DebugString("AUTOTEST %s %d\n", step.Command.c_str(), step.Argument_Int());}},
		{"gpuarena", [](StepType const & step) {DebugString("AUTOTEST %s\n", step.Command.c_str()); GpuDraw_Log_Arena();}},
		{"gpufallbacks", [](StepType const &) {GpuDraw_Log_Fallbacks();}},
		{"gpucullcheck", [](StepType const & step) {DebugString("AUTOTEST %s\n", step.Command.c_str()); GpuMap_Log_Cull_Check();}},
		{"gpubatchcheck", Gpubatchcheck_Step},
		{"keptdrawcheck", Keptdrawcheck_Step},
		{"drawprobe", [](StepType const & step) {Draw_Check_Step(step, Video_Set_Draw_Probe);}},
		{"shield", Shield_Step},
		{"bridge", Bridge_Cell_Step},
		{"bridgecensus", Bridge_Census_Step},
		{"wallcensus", Wall_Census_Step},
		{"bridgearea", Bridge_Area_Step},
		{"bridgeunit", Bridge_Unit_Step},
		{"bridgeobj", Bridge_Object_Step},
		{"repairbridge", Repair_Bridge_Step},
		{"bridgehit", Bridge_Hit_Step},
		{"bridgehut", Bridge_Hut_Step},
		{"bridgedecks", Bridge_Decks_Step},
		{"concretehit", Concrete_Hit_Step},
		{"bridgefix", Bridge_Fix_Step},
		{"passable", Passable_Step},
		{"targetaction", Target_Action_Step},
		{"enemystrike", Enemy_Strike_Step},
		{"enemymove", Enemy_Move_Step},
		{"hutaction", Hut_Action_Step},
		{"hutclick", Hut_Click_Step},
		{"cloudcheck", Cloud_Check_Step},
		{"crushcheck", Crush_Check_Step},
		{"settarget", Set_Target_Step},
		{"threat", Threat_Probe_Step},
		{"hutc4", Hut_C4_Step},
		{"c4watch", C4_Watch_Start},
		{"weapons", Weapons_Step},
		{"weaponkeys", Weapon_Keys_Step},
		{"weaponinfo", Weapon_Info_Step},
		{"weaponrange", Weapon_Range_Step},
		{"airborne", Airborne_Step},
		{"rocket", Rocket_Step},
		{"typedump", Type_Dump_Step},
		{"packstate", Packstate_Step},
		{"spawns", Spawn_Probe_Step},
		{"waypoint", Waypoint_Step},
		{"wpsend", Wpsend_Step},
		{"wpstate", Wpstate_Step},
		{"padstate", Padstate_Step},
		{"wpcell", Wpcell_Step},
		{"wpset", Wpset_Step},
		{"cursor", Cursor_Step},
		{"shape", Shape_Step},
		{"shapechanges", Shapechanges_Step},
		{"swaim", Swaim_Step},
		{"speed", Speed_Probe},
		{"sample", Sample_Step},
		{"samplechanges", Samplechanges_Step},
		{"sampletrace", Sampletrace_Step},
		{"sampletarget", Sampletarget_Step},
		{"samplevisible", Samplevisible_Step},
		{"spawntrack", Spawn_Track_Step},
		{"sampleprod", Sampleprod_Step},
		{"samplevet", Samplevet_Step},
		{"samplesuper", Samplesuper_Step},
		{"samplebullets", Samplebullets_Step},
		{"sampleslaves", Sampleslaves_Step},
		{"samplecrates", Samplecrates_Step},
		{"sampleai", Sampleai_Step},
		{"sampleharvest", Sampleharvest_Step},
		{"stop", Stop_Step},
		{"seat", Seat_Step},
		{"strikeobj", Strikeobj_Step},
		{"every", Every_Step},
		{"groupmove", Groupmove_Step},
		{"groupstrike", Groupstrike_Step},
		{"scatter", Scatter_Step},
		{"canbuild", Can_Build_Step},
		{"bridgeoptions", [](StepType const &) {AutoTest_Log_Bridge_Options();}},
		{"chrono", Chrono_Step},
		{"skiprender", Skiprender_Step},
		{"hotkey", Hotkey_Step},
		{"key", [](StepType const & step) {Send_Key(step, ScriptReceiver::KEYBOARD);}},
		{"hold", [](StepType const & step) {Hold_Key(step, true);}},
		{"release", [](StepType const & step) {Hold_Key(step, false);}},
		{"binding", Binding_Step},
		{"scheme", Scheme_Step},
		{"bind", Bind_Step},
		{"camera", Camera_Step},
		{"winkey", [](StepType const & step) {Send_Key(step, ScriptReceiver::GAME_WINDOW);}},
		{"wintype", Wintype_Step},
		{"alliance", Alliance_Step},
		{"tab", Tab_Step},
		{"modes", Modes_Step},
		{"sidebarbuttons", Sidebar_Buttons_Step},
		{"placement", Placement_Step},
		{"placementmarks", Placement_Marks_Step},
		{"modsig", Mod_Signature_Step},
		{"findscenario", Find_Scenario_Step},
		{"hostmap", Host_Map_Step},
		{"stockcheck", Stock_Check_Step},
		{"previewtime", Preview_Time_Step},
		{"liveanims", Liveanims_Step},
		{"animcolors", Animcolors_Step},
		{"typeart", Typeart_Step},
		{"killanims", Killanims_Step},
		{"psoffset", Psoffset_Step},
		{"landed", Landed_Step},
		{"vanims", Vanims_Step},
		{"movesounds", Movesounds_Step},
		{"particles", Particles_Step},
		{"particlepalette", Particle_Palette_Step},
		{"veinholes", Veinholes_Step},
		{"treehit", Treehit_Step},
		{"trees", Trees_Step},
		{"randommap", Randommap_Step},
		{"terrainonore", Terrainonore_Step},
		{"terrainat", Terrainat_Step},
		{"terrainstate", Terrainstate_Step},
		{"oreslopes", Oreslopes_Step},
		{"overlaypack", Overlaypack_Step},
		{"triggerlog", [](StepType const & step) {TriggerLog = step.Argument_Int() != 0;}},
		{"triggercoverage", Trigger_Coverage_Step},
		{"trigaction", Trigger_Action_Step},
		{"tagactions", Tag_Actions_Step},
		{"tagevent", Tag_Event_Step},
		{"tagtype", Tag_Type_Step},
		{"trigactionline", Trigger_Action_Line_Step},
		{"dumpfile", Dumpfile_Step},
		{"mixof", Mixof_Step},
		{"spyon", Spyon_Step},
		{"infiltrate", Infiltrate_Step},
		{"iq", Iq_Step},
		{"crate", Crate_Step},
		{"crateat", Crateat_Step},
		{"cratecensus", Cratecensus_Step},
		{"occupy", Occupy_Step},
		{"rank", Rank_Step},
		{"veterancy", Veterancy_Step},
		{"sell", Sell_Step},
		{"repairon", Repairon_Step},
		{"credits", Credits_Step},
		{"weeds", Weeds_Step},
		{"levellight", Levellight_Step},
		{"uimd", Uimd_Step},
		{"superbar", Superbar_Step},
		{"superbarclick", Superbarclick_Step},
		{"superbarfire", Superbarfire_Step},
		{"sidecounters", Sidecounters_Step},
		{"poweroff", Poweroff_Step},
		{"rally", Rally_Step},
		{"rallyclick", Rallyclick_Step},
		{"ally", Ally_Step},
		{"transfer", Transfer_Step},
		{"planning", Planning_Step},
		{"beacon", Beacon_Step},
		{"beacontext", Beacontext_Step},
		{"planstate", Planstate_Step},
		{"planplaces", Planplaces_Step},
		{"savefields", Savefields_Step},
		{"primary", Primary_Step},
		{"factories", Factories_Step},
		{"command", Command_Step},
		{"select", Select_Step},
		{"selectadd", Selectadd_Step},
		{"selectany", Selectany_Step},
		{"selectowners", Selectowners_Step},
		{"psychic", Psychic_Step},
		{"psychiclines", Psychiclines_Step},
		{"produce", Produce_Step},
		{"produceai", Produceai_Step},
		{"place", Place_Step},
		{"placeat", Placeat_Step},
		{"findpath", Findpath_Step},
		{"enemyfindpath", Enemy_Findpath_Step},
		{"cellthreat", Cellthreat_Step},
		{"cellwalk", Cellwalk_Step},
		{"removecrate", Remove_Crate_Step},
		{"entergrid", Enter_Grid_Step},
		{"move", [](StepType const & step) {Move(step.Argument, step.X, step.Y);}},
		{"moveonto", Moveonto_Step},
		{"order", [](StepType const & step) {Order(step.Argument, step.X, step.Y);}},
		{"cmove", [](StepType const & step) {Computer_Move(step.Argument, step.X, step.Y);}},
		{"hunt", Hunt_Step},
		{"idle", Idle_Step},
		{"givemission", Givemission_Step},
		{"repairmission", Repairmission_Step},
		{"harvestmission", Harvestmission_Step},
		{"attack", Attack_Step},
		{"strike", Strike_Step},
		{"attackmoveobject", Attackmoveobject_Step},
		{"attackmovecell", Attackmovecell_Step},
		{"planmove", Planmove_Step},
		{"plantbomb", Plantbomb_Step},
		{"bombseen", Bombseen_Step},
		{"enemybomb", Enemybomb_Step},
		{"plantbombany", Plantbombany_Step},
		{"planguard", Planguard_Step},
		{"forceattack", Forceattack_Step},
		{"lineoffire", Lineoffire_Step},
		{"embark", Embark_Step},
		{"counts", Counts_Step},
		{"kills", Kills_Step},
		{"missiontimer", Mission_Timer_Step},
		{"allies", Allies_Step},
		{"listhouse", Listhouse_Step},
		{"mapobjects", Mapobjects_Step},
		{"soldierwatch", Soldierwatch_Step},
		{"loadwatch", Loadwatch_Step},
		{"allhunt", Allhunt_Step},
		{"enemies", Enemies_Step},
		{"threatscan", Threatscan_Step},
		{"neutralstrike", Neutralstrike_Step},
		{"bunkers", Bunkers_Step},
		{"owners", Owners_Step},
		{"view", View_Step},
		{"panview", Panview_Step},
		{"click", Click_Step},
		{"windowmove", Windowmove_Step},
		{"windowwheel", Windowwheel_Step},
		{"windowresize", Windowresize_Step},
		{"windowclick", [](StepType const & step) {Window_Click(step, 1);}},
		{"windowrightclick", [](StepType const & step) {Window_Click(step, 1, WINDOW_BUTTON_RIGHT);}},
		{"commandbutton", Commandbutton_Step},
		{"commandbuttons", Commandbuttons_Step},
		{"commanddisable", Commanddisable_Step},
		{"beams", Beams_Step},
		{"lasers", Lasers_Step},
		{"animemissive", Animemissive_Step},
		{"animkeys", Animkeys_Step},
		{"animon", Animon_Step},
		{"animpalette", Animpalette_Step},
		{"buildingpalette", Buildingpalette_Step},
		{"objectpalette", Objectpalette_Step},
		{"voxelfile", Voxelfile_Step},
		{"windowdouble", [](StepType const & step) {Window_Click(step, 2);}},
		{"windowpress", [](StepType const & step) {Window_Press(step, true);}},
		{"windowrelease", [](StepType const & step) {Window_Press(step, false);}},
		{"windowcell", Windowcell_Step},
		{"windowobject", Windowobject_Step},
		{"xbutton", Xbutton_Step},
		{"mapclick", Mapclick_Step},
		{"cell", Cell_Step},
		{"radarscan", Radarscan_Step},
		{"shroudhash", Shroudhash_Step},
		{"gapcells", Gapcells_Step},
		{"offmapcell", Offmapcell_Step},
		{"water", Water_Step},
		{"terrain", Terrain_Step},
		{"raise", Raise_Step},
		{"landscan", Landscan_Step},
		{"shotlog", Shotlog_Step},
		{"follow", Follow_Step},
		{"enter", Enter_Step},
		{"grinder", Grinder_Step},
		{"spy", Spy_Step},
		{"teamspy", Teamspy_Step},
		{"unload", Unload_Step},
		{"garrisons", Garrisons_Step},
		{"radar", Radar_Step},
		{"radarall", Radarall_Step},
		{"minimap", Minimap_Step},
		{"radarwell", Radarwell_Step},
		{"radarbox", Radarbox_Step},
		{"radaranim", Radaranim_Step},
		{"radarping", Radarping_Step},
		{"hudframework", Hudframework_Step},
		{"radarblip", Radarblip_Step},
		{"stripfill", Stripfill_Step},
		{"spawn", [](StepType const & step) {Spawn_Object(step, false);}},
		{"grantunit", [](StepType const & step) {Spawn_Object(step, true);}},
		{"houseunit", Houseunit_Step},
		{"airraid", Airraid_Step},
		{"own", [](StepType const & step) {Own_Step(step, PlayerPtr, "no player house");}},
		{"neutral", [](StepType const & step) {Own_Step(step, Civilian_House(), "no civilian house");}},
		{"enemy", [](StepType const & step) {Own_Step(step, First_Computer_House(true), "no enemy house");}},
		{"face", Face_Step},
		{"turretface", Turretface_Step},
		{"pitch", Pitch_Step},
		{"barrelpitch", Barrelpitch_Step},
		{"voxelshade", Voxelshade_Step},
		{"hurt", Hurt_Step},
		{"hurtany", Hurt_Any_Step},
		{"hurtat", Hurt_At_Step},
		{"warpout", Warpout_Step},
		{"cover", Cover_Step},
		{"hiddenmarker", Hiddenmarker_Step},
		{"reveal", Reveal_Step},
		{"ini", Ini_Step},
		{"speak", Speak_Step},
		{"speaknow", Speaknow_Step},
		{"speakas", Speakas_Step},
		{"stopspeaking", [](StepType const &) {Stop_Speaking();}},
		{"evalines", [](StepType const &) {Log_Eva_Lines();}},
		{"evatypes", [](StepType const &) {Log_Eva_Types();}},
		{"evavoice", [](StepType const & step) {
			DebugString("AUTOTEST   evavoice %d: %s\n", step.Argument_Int(), Set_Eva_Voice(step.Argument_Int()) ? "set" : "refused");
		}},
		{"evafile", Evafile_Step},
		{"musicstage", Musicstage_Step},
		{"musicscan", Musicscan_Step},
		{"musicmode", Musicmode_Step},
		{"musiclist", Musiclist_Step},
		{"musicopen", Musicopen_Step},
		{"maps", Maps_Step},
		{"inifile", Inifile_Step},
		{"grant", Grant_Step},
		{"supercameo", Supercameo_Step},
		{"enable", Enable_Step},
		{"grantai", Grantai_Step},
		{"chargeai", Chargeai_Step},
		{"timers", Timers_Step},
		{"timerlines", Timerlines_Step},
		{"message", Message_Step},
		{"messageboard", Messageboard_Step},
		{"messageedit", Messageedit_Step},
		{"messageclose", Messageclose_Step},
		{"messagelines", Messagelines_Step},
		{"hudtexts", Hudtexts_Step},
		{"debugconsole", Debugconsole_Step},
		{"debugview", Debugview_Step},
		{"debugparts", Debugparts_Step},
		{"hudclasses", Hudclasses_Step},
		{"hudfont", Hudfont_Step},
		{"hudlayout", Hudlayout_Step},
		{"hudart", Hudart_Step},
		{"panelparts", Panelparts_Step},
		{"panelframes", Panelframes_Step},
		{"hudclick", Hudclick_Step},
		{"huddrag", Huddrag_Step},
		{"hudmove", Hudmove_Step},
		{"hudpreview", Hudpreview_Step},
		{"hudrevert", Hudrevert_Step},
		{"nukeflash", Nukeflash_Step},
		{"aimcell", Aimcell_Step},
		{"aimpick", Aimpick_Step},
		{"aimattacked", Aimattacked_Step},
		{"fire", Fire_Step},
		{"rules", Rules_Step},
		{"reload", Reload_Step},
		{"art", Art_Step},
		{"pcxcameo", Pcxcameo_Step},
		{"truecolour", Truecolour_Step},
		{"truecolourdir", Truecolourdir_Step},
		{"extract", Extract_Step},
		{"exportshape", Exportshape_Step},
		{"exportpal", Exportpal_Step},
		{"versus", Versus_Step},
		{"damage", Damage_Step},
		{"damageany", Damage_Any_Step},
		{"hollow", Hollow_Step},
		{"rule", Rule_Step},
		{"rulevalue", Rulevalue_Step},
		{"iniwait", Iniwait_Step},
		{"disguise", Disguise_Step},
		{"disguiseas", Disguiseas_Step},
		{"action", [](StepType const & step) {Action_Probe(step, false);}},
		{"clickon", [](StepType const & step) {Action_Probe(step, true);}},
		{"hit", Hit_Step},
		{"clickcell", Clickcell_Step},
		{"typesounds", Typesounds_Step},
		{"cratesounds", Cratesounds_Step},
		{"elite", Elite_Step},
		{"load", Load_Step},
		{"longsave", Longsave_Step},
		{"usersettings", Usersettings_Step},
		{"loadgems", Loadgems_Step},
		{"canrepair", Canrepair_Step},
		{"candemolish", Candemolish_Step},
		{"overpower", Overpower_Step},
		{"reaction", Reaction_Step},
		{"tickedoff", Tickedoff_Step},
		{"radarevents", Radarevents_Step},
		{"ruleanims", Ruleanims_Step},
		{"canfire", Canfire_Step},
		{"cloakcell", Cloakcell_Step},
		{"blast", Blast_Step},
		{"detonate", Detonate_Step},
		{"shake", Shake_Step},
		{"screen", Screen_Step},
		{"kill", Kill_Step},
		{"sinkrow", Sinkrow_Step},
		{"ironcurtain", Ironcurtain_Step},
		{"setlocal", [](StepType const & step) {Set_Scenario_Variable(step, false);}},
		{"setglobal", [](StepType const & step) {Set_Scenario_Variable(step, true);}},
		{"variables", Variables_Step},
		{"anger", Anger_Step},
		{"killhouse", Killhouse_Step},
		{"deleteinside", Deleteinside_Step},
		{"mpainodes", Mpainodes_Step},
		{"killtag", Killtag_Step},
		{"price", Price_Step},
		{"buildtime", Buildtime_Step},
		{"highcell", Highcell_Step},
		{"teamini", Teamini_Step},
		{"reinforce", Reinforce_Step},
		{"runtrigger", Runtrigger_Step},
		{"restart", Restart_Step},
		{"trackers", Trackers_Step},
		{"detachlists", Detachlists_Step},
		{"triggers", Triggers_Step},
		{"planes", Planes_Step},
		{"inrange", Inrange_Step},
		{"elevation", Elevation_Step},
		{"types", Types_Step},
		{"typecounts", Typecounts_Step},
		{"capture", Capture_Step},
		{"aiscan", Aiscan_Step},
		{"lockscan", Lockscan_Step},
		{"gattling", Gattling_Step},
		{"animlog", Animlog_Step},
		{"pickable", Pickable_Step},
		{"helptext", Helptext_Step},
		{"cameradir", Cameradir_Step},
		{"tooltip", Tooltip_Step},
		{"tooltips", Tooltips_Step},
		{"sidebarstate", Sidebarstate_Step},
		{"powerbar", Powerbar_Step},
		{"cellpixel", Cellpixel_Step},
		{"previewcell", Previewcell_Step},
		{"radarcell", Radarcell_Step},
		{"overlayradarcolors", Overlayradarcolors_Step},
		{"shroudholes", Shroudholes_Step},
		{"layerpaint", Layerpaint_Step},
		{"layerpainted", Layerpainted_Step},
		{"dirtyarea", Dirtyarea_Step},
		{"tilecheck", Tilecheck_Step},
		{"settile", Settile_Step},
		{"hoverat", Hoverat_Step},
		{"pips", Pips_Step},
		{"pickat", Pickat_Step},
		{"rallyof", Rallyof_Step},
		{"lift", Lift_Step},
		{"spots", Spots_Step},
		{"airstrike", Airstrike_Step},
		{"where", Where_Step},
		{"wherewalk", Wherewalk_Step},
		{"queued", Queued_Step},
		{"canload", Canload_Step},
		{"turretcoord", Turretcoord_Step},
		{"recoil", Recoil_Step},
		{"unitrecoil", Unitrecoil_Step},
		{"rock", Rock_Step},
		{"heights", Heights_Step},
		{"settilt", Settilt_Step},
		{"statics", Statics_Step},
		{"enterprobe", Enterprobe_Step},
		{"supers", Supers_Step},
		{"tabflash", Tabflash_Step},
		{"ambient", Ambient_Step},
		{"trails", Trails_Step},
		{"ammo", Ammo_Step},
		{"setammo", Setammo_Step},
		{"houses", Houses_Step},
		{"killcounts", Killcounts_Step},
		{"powerreadout", Powerreadout_Step},
		{"country", Country_Step},
		{"census", Census_Step},
		{"count", Count_Step},
		{"owns", Owns_Step},
		{"sensors", Sensors_Step},
		{"partsys", Partsys_Step},
		{"bullets", Bullets_Step},
		{"bulletpalette", Bulletpalette_Step},
		{"bulletrange", Bulletrange_Step},
		{"radbeams", Radbeams_Step},
		{"radlevel", Radlevel_Step},
		{"quantity", Quantity_Step},
		{"effects", Effects_Step},
		{"effectheld", Effect_Held_Step},
		{"schemes", Schemes_Step},
		{"textcolor", Text_Color_Step},
		{"lobbycolors", Lobby_Colors_Step},
		{"seq", Seq_Step},
		{"plan", Plan_Step},
		{"aisummary", Aisummary_Step},
		{"aiscore", Aiscore_Step},
		{"aiunits", Aiunits_Step},
		{"aiorder", Aiorder_Step},
		{"startcheck", Startcheck_Step},
		{"team", Team_Step},
		{"teamtrace", Teamtrace_Step},
		{"damagetrace", Damagetrace_Step},
		{"animtrace", Animtrace_Step},
		{"fieldclear", Fieldclear_Step},
		{"fielddisarm", Fielddisarm_Step},
		{"fieldstrike", Fieldstrike_Step},
		{"fieldstate", Fieldstate_Step},
		{"detaillog", Detaillog_Step},
		{"buildtrace", Buildtrace_Step},
		{"basenodecell", Basenodecell_Step},
		{"takeover", Takeover_Step},
		{"teams", Teams_Step},
		{"banims", Banims_Step},
		{"banimstate", Banimstate_Step},
		{"poweronline", Poweronline_Step},
		{"bshape", Bshape_Step},
		{"bshadow", Bshadow_Step},
		{"infstate", Infstate_Step},
		{"unitstate", Unitstate_Step},
		{"rockerlink", Rockerlink_Step},
		{"playanim", Playanim_Step},
		{"forgetarmors", Forgetarmors_Step},
		{"oldsave", Oldsave_Step},
		{"refusedload", Refusedload_Step},
		{"loadfile", Loadfile_Step},
		{"missionsave", Missionsave_Step},
		{"savetrip", Savetrip_Step},
		{"campaign", Campaign_Step},
		{"timedsave", Timedsave_Step},
		{"matchsave", Matchsave_Step},
		{"matchload", Matchload_Step},
		{"smudgeline", Smudgeline_Step},
		{"receivemap", Receive_Map_Step},
		{"alphashapes", Alphashapes_Step},
		{"leftovers", [](StepType const &) {AutoTest_Log_Leftovers();}},
		{"closewindow", [](StepType const &) {AutoTest_Close_Window();}},
		{"blackout", Blackout_Step},
		{"emp", Emp_Step},
		{"cameos", Cameos_Step},
		{"clickcameo", Clickcameo_Step},
		{"cameopress", Cameopress_Step},
		{"queuestate", Queuestate_Step},
		{"prereqs", Prereqs_Step},
		{"selected", Selected_Step},
		{"defeat", Defeat_Step},
		{"giveup", Giveup_Step},
		{"houseobjects", Houseobjects_Step},
		{"shortgame", Shortgame_Step},
		{"computerai", Computerai_Step},
		{"housenames", Housenames_Step},
		{"aiknows", Aiknows_Step},
		{"aistyle", Aistyle_Step},
		{"aidefense", Aidefense_Step},
		{"airteams", Airteams_Step},
		{"groundteams", Groundteams_Step},
		{"losslog", Losslog_Step},
		{"matchoptions", Matchoptions_Step},
		{"observer", Observer_Step},
		{"replayskip", Replayskip_Step},
		{"watchpage", Watchpage_Step},
		{"watchview", Watchview_Step},
		{"watchmenu", Watchmenu_Step},
		{"watchscroll", Watchscroll_Step},
		{"watchstats", Watchstats_Step},
		{"fullname", Fullname_Step},
		{"anims", Anims_Step},
		{"wall", Wall_Step},
		{"ewall", Ewall_Step},
		{"clearwalls", Clearwalls_Step},
		{"holdmove", Holdmove_Step},
		{"combatfirst", Combatfirst_Step},
		{"record", Record_Step},
		{"film", Film_Step},
		{"fps", Fps_Step},
		{"dump", Dump_Step},
		{"sounds", Sounds_Step},
		{"firelog", Firelog_Step},
		{"logicailog", Logicailog_Step},
		{"audiocapture", Audiocapture_Step},
		{"audiodump", Audiodump_Step},
		{"volume", Volume_Step},
		{"soundmix", Soundmix_Step},
		{"duckeffects", Duckeffects_Step},
		{"playsound", Playsound_Step},
		{"music", Music_Step},
		{"movie", Movie_Step},
		{"radarmovie", Radarmovie_Step},
		{"ranking", Ranking_Step},
		{"skipscore", Skipscore_Step},
		{"lansession", Lansession_Step},
		{"zoomlevel", Zoomlevel_Step},
		{"carriedover", Carriedover_Step},
		{"gpumemory", Gpumemory_Step},
		{"layercheck", Layercheck_Step},
		{"layerdrop", Layerdrop_Step},
		{"layerkeep", Layerkeep_Step},
		{"devicelost", Devicelost_Step},
		{"devicestate", Devicestate_Step},
		{"minimised", Minimised_Step},
		{"texturecheck", Texturecheck_Step},
		{"mapbuffers", Mapbuffers_Step},
		{"spareplanes", Spareplanes_Step},
		{"zoom", Zoom_Step},
		{"interfacescale", Interfacescale_Step},
		{"wheel", Wheel_Step},
		{"viewstate", Viewstate_Step},
		{"shellmaps", Shellmaps_Step},
		{"options", Options_Step},
		{"windowshot", Windowshot_Step},
		{"blendshot", Blendshot_Step},
		{"blendprobe", Blendprobe_Step},
		{"drawnpath", Drawnpath_Step},
		{"windowcompare", Windowcompare_Step},
		{"rightdrag", Rightdrag_Step},
		{"windowdark", Windowdark_Step},
		{"windowred", Windowred_Step},
		{"laserpin", Laserpin_Step},
		{"glideclock", Glideclock_Step},
		{"overlaypresent", Overlay_Present_Step},
		{"scriptedzoom", Scriptedzoom_Step},
		{"reducemotion", Reducemotion_Step},
		{"sceneheight", Sceneheight_Step},
		{"defencerange", Defencerange_Step},
		{"flyingtexts", Flyingtexts_Step},
		{"insignia", Insignia_Step},
		{"objectpips", Objectpips_Step},
		{"objectdraw", Objectdraw_Step},
		{"sidebarcounters", Sidebarcounters_Step},
		{"supportpowerstab", Supportpowerstab_Step},
		{"cameoplates", Cameoplates_Step},
		{"supertab", Supertab_Step},
		{"interfacestyle", Interfacestyle_Step},
		{"existflags", Existflags_Step},
		{"tabfit", Tabfit_Step},
		{"sidebarrows", Sidebarrows_Step},
		{"msgpanel", Msgpanel_Step},
		{"superlabel", Superlabel_Step},
		{"scriptzoom", Scriptzoom_Step},
		{"cinematic", Cinematic_Step},
		{"saveparts", Saveparts_Step},
		{"savetime", Savetime_Step},
		{"statedump", Statedump_Step},
		{"globals", Globals_Step},
		{"typecrc", Typecrc_Step},
		{"hashparts", Hashparts_Step},
		{"perflog", Perflog_Step},
		{"perfoverlay", Perfoverlay_Step},
		{"perfwindow", Perfwindow_Step},
		{"crowd", Crowd_Step},
		{"slowdraws", Slowdraws_Step},
		{"drawstats", Drawstats_Step},
		{"drawevents", Drawevents_Step},
		{"chatshow", Chatshow_Step},
		{"gamespeed", Gamespeed_Step},
		{"speedorder", Speedorder_Step},
		{"missiontext", Missiontext_Step},
		{"glyphs", Glyphs_Step},
		{"showfps", Showfps_Step},
		{"fpslayout", Fpslayout_Step},
		{"fpscolumn", Fpscolumn_Step},
		{"msgedge", Msgedge_Step},
		{"classicspeeds", Classicspeeds_Step},
		{"pace", Pace_Step},
		{"paceprobe", Paceprobe_Step},
		{"slowframe", Slowframe_Step},
		{"framelength", [](StepType const & step) {Pacing_Set_Extra(std::atof(step.Argument.c_str()));}},
		{"uploadverify", Uploadverify_Step},
		{"keyrect", Keyrect_Step},
		{"stretchprobe", Stretchprobe_Step},
		{"hash", Hash_Step},
		{"hashcheck", Hashcheck_Step},
		{"statecrc", Statecrc_Step},
		{"objectcrcs", Objectcrcs_Step},
		{"syncrec", Syncrec_Step},
		{"log", No_Action_Step},
		{"searchdir", No_Action_Step},
		{"loadshot", No_Action_Step},
		{"loadsteps", No_Action_Step},
		{"loadpace", No_Action_Step},
		{"framedump", Framedump_Step},
		{"typesread", No_Action_Step},
		{"skipids", Skipids_Step},
		{"ordercount", Ordercount_Step},
		{"loseorders", Loseorders_Step},
		{"desynccontinue", Desynccontinue_Step},
		{"desynctest", Desynctest_Step},
		{"stall", Stall_Step},
		{"stallbusy", Stallbusy_Step},
		{"loadstall", Loadstall_Step},
		{"exitstall", Exitstall_Step},
		{"orphanload", Orphanload_Step},
		{"rounding", Rounding_Step},
		{"quit", Quit_Step},
	};

	return(handlers);
}


void Run(StepType const & step)
{
	DebugString("AUTOTEST frame %d: %s %s\n", Frame, step.Command.c_str(), step.Argument.c_str());

	// A network game with no other player, such as one the lansession step makes or the replay of a match, cannot fall out of sync.
	bool const has_peers = Network_Game() && Session.Has_Peers() && Session.Players.Count() > 1;
	if (AutoTest_Step_Refused(step.Command, has_peers, Peers_Harness_Agreed())) {
		DebugString("AUTOTEST refused %s: it can change or show this copy only, and not every player of this network game runs the harness\n", step.Command.c_str());
		return;
	}

	auto const & handlers = Step_Handlers();
	auto const handler = handlers.find(std::string_view(step.Command));
	if (handler != handlers.end()) {
		SeatScope const scope;
		handler->second(step);
		return;
	}
	DebugString("AUTOTEST unknown command %s\n", step.Command.c_str());
}

}


void AutoTest_Close_Window(void)
{
	DebugString("AUTOTEST closewindow\n");
	WindowEvent event;
	event.Type = WINDOW_EVENT_CLOSE_REQUESTED;
	Game_Window_Handle_Event(event);
}


void AutoTest_Log_Leftovers(void)
{
	DebugString("AUTOTEST leftovers feet %d of %d units, soldiers and aircraft, voxel anims %d, ion blasts %d, waypoint held %d, button held %d\n",
		Feet.Count(), Units.Count() + Infantry.Count() + Aircraft.Count(), VoxelAnims.Count(), IonBlastClass::IonBlasts.Count(),
		Map.Is_Waypoint_Held() ? 1 : 0, Map.Is_Button_Held() ? 1 : 0);
}


bool AutoTest_Airstrike_Line_Pin(unsigned & tick, int & brightness)
{
	if (LaserPinTick < 0) {
		return(false);
	}
	tick = (unsigned)LaserPinTick;
	brightness = LaserPinBrightness;
	return(true);
}


void AutoTest_Cursor_Position(int & x, int & y)
{
	x = Pointer_X;
	y = Pointer_Y;
}


bool AutoTest_Fire_Logging(void)
{
	return(FireLogging);
}


bool AutoTest_Desync_Continue(void)
{
	return(DesyncContinue);
}


bool AutoTest_Refuses_Team(HouseClass const * house, TeamTypeClass const * team)
{
	auto named = [house](std::vector<int> const & houses) {return(std::find(houses.begin(), houses.end(), house->HeapID) != houses.end());};
	bool const air_only = named(AirTeamHouses);
	bool const ground_only = named(GroundTeamHouses);
	if (team == NULL || team->TaskForce == NULL || (!air_only && !ground_only)) {
		return(false);
	}
	for (int index = 0; index < team->TaskForce->ClassCount; index++) {
		if (team->TaskForce->Members[index].Class->Is_Flyer() ? ground_only : air_only) {
			return(true);
		}
	}
	return(false);
}


void AutoTest_Note_Stance_Change(HouseClass const * house)
{
	if (AutoTest_Active()) {
		StanceChanges[house]++;
	}
}


void AutoTest_Note_Own_Damage(HouseClass const * house, int damage)
{
	OwnDamage[house] += damage;
}


bool AutoTest_Loss_Logging(void)
{
	return(LossLogging);
}


bool AutoTest_Logic_AI_Logging(void)
{
	return(LogicAILogging);
}


bool AutoTest_Active(void)
{
	return(Active);
}


bool AutoTest_Box_Answer(void)
{
	return(BoxAnswer);
}


void AutoTest_Write_Line(char const * format, ...)
{
	char line[1024];
	va_list args;
	va_start(args, format);
	std::vsnprintf(line, sizeof(line), format, args);
	va_end(args);
	DebugString("AUTOTEST %s", line);
	if (!WaitText.empty() && std::strstr(line, WaitText.c_str()) != NULL) {
		IsWaitTextSeen = true;
	}
}


bool AutoTest_Detail_Logging(void)
{
	if (!DetailLogging) {
		return(false);
	}
	if (--DetailLinesLeft < 0) {
		DetailLogging = false;
		DebugString("AUTOTEST detail lines stop at frame %d after %d lines; a detaillog 1 step starts them again\n", (int)Frame, DetailLineBudget);
		return(false);
	}
	return(true);
}


void AutoTest_Set_Uncapped(void)
{
	Uncapped = true;
}


bool AutoTest_Uncapped(void)
{
	return(Active && Uncapped);
}


void AutoTest_Set_Stop_After_Steps(void)
{
	StopAfterSteps = true;
}


bool AutoTest_Key_Held(int virtualkey)
{
	return(virtualkey > 0 && virtualkey < 256 && ScriptHeldKeys[virtualkey]);
}


/// <summary>
/// Saves the window as the script's next loading screen capture, when it asked for them.
/// Call once the loading screen is drawn as it should be seen.
/// </summary>
static void Capture_Load_Shot(char const * command, std::string const & name, int & count)
{
	// The capture request keeps the path's address until a frame is shown.
	static std::string path;
	path = Screenshot_Name((name + "-" + std::to_string(++count) + ".tga").c_str());
	DebugString("AUTOTEST %s %s\n", command, path.c_str());
	if (!Backend_Request_Window_Capture(path.c_str())) {
		return;
	}
	// The renderer takes one capture at a time, so a request sent before this one is written would replace it.
	unsigned int const started = timeGetTime();
	do {
		Video_Present();
		Sleep(1);
	} while (Backend_Window_Capture_Pending() && timeGetTime() - started <= Capture_Timeout);
}


/// <summary>
/// Starts or stops the frame dump: "<fps> [name]" saves presented frames at that rate, "all [name]" every presented frame, and
/// "0" or "off" stops. Also logs "AUTOTEST framedump ..." lines. The name defaults to "frames".
/// </summary>
void AutoTest_Frame_Dump(char const * argument)
{
	if (!Active) {
		return;
	}
	char what[32] = "";
	char name[128] = "";
	std::sscanf(argument, "%31s %127s", what, name);
	if (FrameDumpFps >= 0) {
		DebugString("AUTOTEST framedump %s stopped after %d frames, %d skipped\n", FrameDumpName.c_str(), FrameDumpCount, FrameDumpSkipped);
		if (FrameDumpTimes != nullptr) {
			std::fclose(FrameDumpTimes);
			FrameDumpTimes = nullptr;
		}
		FrameDumpFps = -1;
	}
	bool const every = std::strcmp(what, "all") == 0;
	int const fps = every ? 0 : std::atoi(what);
	if (!every && (fps <= 0 || fps > 240)) {
		return;
	}
	FrameDumpName = name[0] != '\0' ? name : "frames";
	FrameDumpCount = 0;
	FrameDumpSkipped = 0;
	FrameDumpStart = timeGetTime();
	FrameDumpLast = 0;
	FrameDumpTimes = std::fopen(Screenshot_Name((FrameDumpName + "-times.txt").c_str()).c_str(), "w");
	FrameDumpFps = fps;
	DebugString("AUTOTEST framedump %s started %s\n", FrameDumpName.c_str(), every ? "at every present" : (std::string(what) + " fps").c_str());
}


/// <summary>
/// Called by each present just before the frame is handed over: saves it when the frame dump is on and it is due. A frame that is
/// due while the last one is still being written is left out, and the times file shows the gap.
/// </summary>
void AutoTest_Frame_Dump_Present(void)
{
	if (!Active || FrameDumpFps < 0) {
		return;
	}
	unsigned int const now = timeGetTime() - FrameDumpStart;
	if (FrameDumpCount > 0 && FrameDumpFps > 0 && now - FrameDumpLast < 1000u / (unsigned int)FrameDumpFps) {
		return;
	}
	if (Backend_Window_Capture_Pending()) {
		FrameDumpSkipped++;
		return;
	}
	// The request keeps the path's address until the frame is shown.
	static std::string path;
	char index[16];
	std::snprintf(index, sizeof(index), "%06d", FrameDumpCount);
	path = Screenshot_Name((FrameDumpName + "-" + index + ".tga").c_str());
	if (!Backend_Request_Window_Capture(path.c_str())) {
		return;
	}
	if (FrameDumpTimes != nullptr) {
		std::fprintf(FrameDumpTimes, "%d %u\n", FrameDumpCount, now);
		std::fflush(FrameDumpTimes);
	}
	FrameDumpCount++;
	FrameDumpLast = now;
}


bool AutoTest_Film_Frame(void)
{
	if (!Active || FilmPictures == 0) {
		return(false);
	}
	TacticalMap->AI();
	for (int picture = 1; picture <= FilmPictures; picture++) {
		RenderBlend = double(picture) / FilmPictures;
		Map.Render();
		RenderBlend = 1.0;
		if (!Backend_Request_Window_Capture(FRAME_PIPE_CAPTURE)) {
			return(false);
		}
		// The picture arrives a frame or two after it is shown, so it is shown again until the reader has it.
		unsigned int const started = timeGetTime();
		while (Backend_Window_Capture_Pending()) {
			Video_Present();
			if (timeGetTime() - started > Capture_Timeout) {
				DebugString("AUTOTEST film FAILED no picture in %u ms\n", Capture_Timeout);
				FilmPictures = 0;
				Frame_Pipe_Close();
				return(false);
			}
		}
		FilmCount++;
	}
	return(true);
}


// Whether the script asks for game frames without drawing (the skiprender step).
bool AutoTest_Skip_Render(void)
{
	return(SkipRenderWanted);
}


void AutoTest_Note_Map_Draw(void)
{
	if (!Active || DrawnPath.Type.empty()) {
		return;
	}
	DrawnPath.Draws++;
	For_Technos(
		[&](TechnoClass * techno) {return(techno->Is_Foot() && !techno->IsInLimbo && techno->RenderPrevCoord != COORD_NONE
			&& (DrawnPath.Type == "all" || Is_Techno_Named(techno, DrawnPath.Type)));},
		[&](TechnoClass * techno) {
			Point2D const current = TacticalMap->Coord_To_Pixel_Absolute(techno->Render_Coord());
			Point2D const way = current - TacticalMap->Coord_To_Pixel_Absolute(techno->RenderPrevCoord);
			DrawnPathType::DrawnType const drawn = {current + techno->Render_Blend_Offset(),
				{(short)techno->PrimaryFacing.Current().Facing, (short)techno->SecondaryFacing.Current().Facing},
				{(short)techno->PrimaryFacing.Desired().Facing, (short)techno->SecondaryFacing.Desired().Facing}};
			auto const found = DrawnPath.Last.find(techno->ID);
			if (found != DrawnPath.Last.end()) {
				DrawnPathType::DrawnType const & last = found->second;
				if (last.Place != drawn.Place) {
					Point2D const moved = drawn.Place - last.Place;
					DrawnPath.Moves++;
					int const length = (int)std::hypot(moved.X, moved.Y);
					if (moved.X * way.X + moved.Y * way.Y < 0 && length >= 2) {
						DrawnPath.Backward++;
						DrawnPath.Furthest = std::max(DrawnPath.Furthest, length);
					}
				}
				for (int part = 0; part < 2; part++) {
					int const turned = (short)(drawn.Facing[part] - last.Facing[part]);
					int const left = (short)(drawn.Wanted[part] - last.Facing[part]);
					if (turned != 0 && drawn.Wanted[part] == last.Wanted[part]) {
						DrawnPath.Turns++;
						DrawnPath.TurnedBack += std::abs(turned) >= 128 && (turned < 0) != (left < 0);
					}
				}
			}
			DrawnPath.Last[techno->ID] = drawn;
		});
}


/// <summary>
/// Holds the loading step just shown for the script's loadpace time, presenting frames, so the progress bar can be filmed.
/// </summary>
void AutoTest_Load_Pace(void)
{
	if (!Active || LoadPaceMs == 0) {
		return;
	}
	unsigned int const started = timeGetTime();
	while (timeGetTime() - started < LoadPaceMs) {
		Video_Present();
		Call_Back();
		Sleep(1);
	}
}


/// <summary>
/// Logs what fills the loading screen beside its layout: "AUTOTEST loadsides <kind> left=R,G,B right=R,G,B", each gun
/// of the average colour of the bar given in eighths (0 to 7), or "none" for a bar the screen does not have. Then logs
/// "AUTOTEST loadnative ...", how the title bar, progress bars and flags are drawn and where, at the screen's resolution.
/// </summary>
static void Log_Loading_Sides(void)
{
	static char const * const kinds[] = {"none", "black", "blurred", "widepicture"};
	char sides[2][16];
	for (int bar = 0; bar < 2; bar++) {
		int red;
		int green;
		int blue;
		if (LoadScreen.Sample_Side(bar == 0, red, green, blue)) {
			std::snprintf(sides[bar], sizeof(sides[bar]), "%d,%d,%d", red / 32, green / 32, blue / 32);
		} else {
			std::snprintf(sides[bar], sizeof(sides[bar]), "none");
		}
	}
	DebugString("AUTOTEST loadsides %s left=%s right=%s\n", kinds[(int)LoadScreen.Fill_Kind()], sides[0], sides[1]);
	// The notice's tint is logged only while a loading screen sets it: the menus' own tint may be drawn at random.
	UIMenuTintType const notice = UI_Theme_Forced_Tint();
	DebugString("AUTOTEST loadnative %s%s%s\n", LoadScreen.Native_Report().c_str(), notice >= 0 ? " notice=" : "", notice >= 0 ? UI_Theme_Tint_Info(notice).Id.c_str() : "");
}


/// <summary>
/// Logs whether the loading screen's picture is drawn from a high-resolution copy: "AUTOTEST loadhires <hires WxH|lowres> left=R,G,B
/// right=R,G,B", the colour of the picture near its bottom corners in eighths (0 to 7), or "none" when it is not drawn from a copy.
/// </summary>
static void Log_Loading_Hires(void)
{
	char corners[2][16];
	for (int corner = 0; corner < 2; corner++) {
		int red;
		int green;
		int blue;
		if (LoadScreen.Sample_Picture(corner == 0, red, green, blue)) {
			std::snprintf(corners[corner], sizeof(corners[corner]), "%d,%d,%d", red / 32, green / 32, blue / 32);
		} else {
			std::snprintf(corners[corner], sizeof(corners[corner]), "none");
		}
	}
	if (LoadScreen.Has_Hires_Picture()) {
		DebugString("AUTOTEST loadhires hires %dx%d left=%s right=%s\n", LoadScreen.Hires_Size().X, LoadScreen.Hires_Size().Y, corners[0], corners[1]);
	} else {
		DebugString("AUTOTEST loadhires lowres left=%s right=%s\n", corners[0], corners[1]);
	}
}


void AutoTest_Loading_Screen_Shown(void)
{
	if (Active && LogLoadHires) {
		Log_Loading_Hires();
	}
	if (Active && !LoadShotName.empty()) {
		Log_Loading_Sides();
		Capture_Load_Shot("loadshot", LoadShotName, LoadShotCount);
	}
}


AutoTestHiresStage::AutoTestHiresStage(void)
{
	std::vector<std::string> const folders = LoadScreenClass::Hires_Folders();
	if (!Active || folders.empty()) {
		return;
	}
	std::error_code error;
	std::filesystem::create_directories(folders.front(), error);
	for (HiresStageType const & stage : HiresStages) {
		std::vector<unsigned short> pixels((std::size_t)stage.Width * stage.Height);
		for (int y = 0; y < stage.Height; y++) {
			for (int x = 0; x < stage.Width; x++) {
				pixels[(std::size_t)y * stage.Width + x] = (x < stage.Width / 2) ? 0xF800 : 0x001F;
			}
		}
		std::string const path = folders.front() + stage.Stem + ".png";
		RawFileClass file(path.c_str());
		if (Write_PNG_File(file, stage.Width, stage.Height, stage.Width * 2, pixels.data())) {
			Files.push_back(path);
		} else {
			file.Delete();
		}
	}
}


AutoTestHiresStage::~AutoTestHiresStage(void)
{
	for (std::string const & path : Files) {
		RawFileClass(path.c_str()).Delete();
	}
}


/// <summary>
/// Logs a step of the loading notice, and saves the window as the script's next loading notice capture,
/// when the script asked for them. Call once the step is shown.
/// </summary>
void AutoTest_Load_Progress_Shown(char const * text, double fraction)
{
	if (!Active || !LogLoadSteps) {
		return;
	}
	DebugString("AUTOTEST loadstep %d%% %s\n", (int)std::lround(fraction * 100.0), text);
	if (!StepShotName.empty()) {
		Capture_Load_Shot("stepshot", StepShotName, StepShotCount);
	}
}


/// <summary>
/// Logs whether the loading notice shows a progress bar and which rows of the window its panel covers, as
/// "AUTOTEST loadnotice bar=<0|1> rows <top>-<bottom> of <height>", when the script asked for loadsteps.
/// </summary>
void AutoTest_Load_Notice_Shown(UIWaitBoxClass const & notice)
{
	int top = 0;
	int bottom = 0;
	int height = 0;
	bool bar = false;
	if (Active && LogLoadSteps && notice.Panel_Rows(top, bottom, height, bar)) {
		DebugString("AUTOTEST loadnotice bar=%d rows %d-%d of %d\n", bar ? 1 : 0, top, bottom, height);
	}
}


/// <summary>
/// Logs the checksums of the rules and of each type list once a scenario's rules are read, when the script
/// asked for them with typesread, and compares each later scenario's with the first one's.
/// </summary>
void AutoTest_Rules_Read(void)
{
	static std::vector<std::pair<char const *, unsigned>> first;
	static int loads = 0;
	if (!Active || !LogTypesRead) {
		return;
	}
	loads++;
	std::string const label = "typesread " + std::to_string(loads);
	std::vector<std::pair<char const *, unsigned>> sums = Log_Type_Checksums(label.c_str(), loads > 1 ? &first : nullptr);
	if (loads == 1) {
		first = std::move(sums);
	}
}


// Adds a "ui " line, which has no frame, to the menu script.
static void Add_UI_Script_Line(char const * line)
{
	std::string rest = line + 3;
	rest.resize(Trim_End_Chars(rest, TRIM_SPACE_TAB_EOL).size());
	std::string::size_type const space = rest.find(' ');
	UIScript_Add(rest.substr(0, space), space == std::string::npos ? std::string() : rest.substr(space + 1));
}


// Whether the command takes the rest of its script line as its argument, so the argument may hold spaces.
static bool Takes_Rest_Of_Line(char const * command)
{
	static std::set<std::string_view> const names = {"rules", "uimd", "art", "pcxcameo", "truecolourdir", "exportshape", "exportpal", "teamini",
		"searchdir", "statedump", "globals", "extract", "log", "beacontext", "wintype", "key", "winkey", "hold", "release", "cameopress",
		"binding", "scheme", "missiontext", "glyphs", "watchlive", "hirestage", "framedump"};
	return(names.contains(command));
}


// The frame of the script line being read.
static int ReadingFrame = 0;

// Applies a command that takes effect when the script is read. Returns true when the command needs no step.
static bool Apply_Load_Time_Command(char const * command, std::string const & text)
{
	// A search directory has to be in place before startup reads the files it holds, such
	// as the extra string tables, so it is added now rather than at its frame.
	if (std::strcmp(command, "searchdir") == 0 && !text.empty()) {
		std::string path = AutoTest_Input_Path(text);
		path = Terminate_Path(path);
		CDFileClass::Add_Search_Drive(path.c_str());
	}
	// boxanswer yes|no: the answer to the message boxes, the first of which may come before any step plays.
	if (std::strcmp(command, "boxanswer") == 0) {
		BoxAnswer = (text == "yes");
		return(true);
	}
	// hirestage <stem> <width> <height>: a test picture, red in its left half and blue in its right half, is put where the loading screen
	// looks for stem.png. loadhires: the check of the screen's high-resolution picture is logged.
	if (std::strcmp(command, "hirestage") == 0) {
		int width = 0;
		int height = 0;
		char stem[128] = "";
		if (std::sscanf(text.c_str(), "%127s %d %d", stem, &width, &height) == 3 && width > 0 && height > 0) {
			HiresStages.push_back(HiresStageType{stem, width, height});
		}
		return(true);
	}
	if (std::strcmp(command, "loadhires") == 0) {
		LogLoadHires = true;
		return(true);
	}
	// The first loading screen comes before any game frame.
	if (std::strcmp(command, "loadshot") == 0) {
		LoadShotName = text;
	}
	if (std::strcmp(command, "loadsteps") == 0) {
		LogLoadSteps = true;
		StepShotName = text;
	}
	if (std::strcmp(command, "typesread") == 0) {
		LogTypesRead = true;
		return(true);
	}
	// loadpace <ms>: each loading step is held that long. framedump on frame 1 or earlier starts before any game frame, so it covers
	// the menus and the loading screens.
	if (std::strcmp(command, "loadpace") == 0) {
		LoadPaceMs = (unsigned int)std::max(0, std::atoi(text.c_str()));
		return(true);
	}
	if (std::strcmp(command, "framedump") == 0 && ReadingFrame <= 1) {
		Active = true;
		AutoTest_Frame_Dump(text.c_str());
		return(true);
	}
	// recordreplay and playreplay take effect when the script is read, before the game starts.
	if (std::strcmp(command, "recordreplay") == 0) {
		Replay_Set_Recording(true, text.c_str());
		return(true);
	}
	if (std::strcmp(command, "playreplay") == 0) {
		Replay_Request_Playback(text.c_str());
		Spawner_Request();
		return(true);
	}
	// latespectators <seconds>: the next network match is served to late spectators with that delay. watchlive <address> <port>: the match
	// that runs there is watched instead of the launch file's.
	if (std::strcmp(command, "latespectators") == 0) {
		Watch_Live_Force(std::atoi(text.c_str()));
		return(true);
	}
	if (std::strcmp(command, "watchlive") == 0) {
		char host[64] = "";
		int port = 0;
		if (std::sscanf(text.c_str(), "%63s %d", host, &port) == 2 && port > 0 && port <= 0xFFFF) {
			Replay_Request_Live(host, static_cast<std::uint16_t>(port));
			Spawner_Request();
		}
		return(true);
	}
	// requirera2 is kept when the script is read, so it needs no step.
	if (std::strcmp(command, "requirera2") == 0) {
		RequireRA2 = true;
		return(true);
	}
	if (std::strcmp(command, "requirefile") == 0) {
		RequiredFiles.push_back(text);
		return(true);
	}
	// continuewin, continuelose and keepscore are kept when the script is read, so they need no step.
	if (std::strcmp(command, "continuewin") == 0) {
		ContinueAfterWin = true;
		return(true);
	}
	if (std::strcmp(command, "continuelose") == 0) {
		ContinueAfterLose = true;
		return(true);
	}
	if (std::strcmp(command, "keepscore") == 0) {
		KeepScore = true;
		return(true);
	}
	return(false);
}


// In the unnamed namespace, where the steps that run another step call it.
namespace {

/// <summary>
/// Reads one script line, a frame number and a command with its arguments, into a step.
/// </summary>
/// <returns>False for a line with no frame number or no command.</returns>
static bool Step_From_Line(char const * line, StepType & step)
{
	char command[64] = "";
	char argument[256] = "";
	int frame = 0;
	int x = 0;
	int y = 0;
	if (std::sscanf(line, "%d %63s %255s %d %d", &frame, command, argument, &x, &y) < 2) {
		return(false);
	}
	std::string text = argument;
	// A rules step's path and a log line's text are the rest of the line, so they may hold spaces.
	if (Takes_Rest_Of_Line(command)) {
		char const * rest = std::strstr(line, command) + std::strlen(command);
		text = rest + std::strspn(rest, " \t");
		text.resize(Trim_End_Chars(text, TRIM_SPACE_TAB_EOL).size());
	}
	std::string source = line;
	source.resize(Trim_End_Chars(source, TRIM_SPACE_TAB_EOL).size());
	step = StepType{frame, command, text, x, y, source, Line_Words(source)};
	return(true);
}

}


/// <summary>
/// Adds the steps of a script file, in file order. An include step adds the steps of the script it names, read as a
/// step's input path is, in its place; includes nest at most four deep.
/// </summary>
/// <returns>False when the file cannot be read.</returns>
static bool Read_Script(char const * filename, int depth)
{
	FILE * file = std::fopen(filename, "r");
	if (file == NULL) {
		return(false);
	}

	char line[512];
	while (std::fgets(line, sizeof(line), file) != NULL) {
		// A menu step has no frame, since the menus run before any game does.
		if (std::strncmp(line, "ui ", 3) == 0) {
			Add_UI_Script_Line(line);
			continue;
		}
		StepType step;
		if (line[0] == ';' || !Step_From_Line(line, step)) {
			continue;
		}
		if (step.Command == "include") {
			std::string const included = AutoTest_Input_Path(step.Argument);
			if (depth >= 4 || !Read_Script(included.c_str(), depth + 1)) {
				DebugString("AUTOTEST include %s: cannot be read\n", step.Argument.c_str());
			}
			continue;
		}
		ReadingFrame = step.Frame;
		if (Apply_Load_Time_Command(step.Command.c_str(), step.Argument)) {
			continue;
		}
		Steps.push_back(step);
	}
	std::fclose(file);
	return(true);
}


bool AutoTest_Run_Line(std::string const & line)
{
	StepType step;
	if (!Active || PlayerPtr == NULL || !Step_From_Line((std::to_string(Frame) + " " + line).c_str(), step) || Is_Wait_Command(step.Command)) {
		return(false);
	}
	Run(step);
	return(true);
}


// A failed assertion of a Debug build goes to stderr and into a crash report. The C runtime would show a message box and wait for an answer.
static void Report_Assertions_Without_A_Box(void)
{
	_set_error_mode(_OUT_TO_STDERR);
	for (int kind : {_CRT_ERROR, _CRT_ASSERT}) {
		_CrtSetReportMode(kind, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(kind, _CRTDBG_FILE_STDERR);
	}
}


/// <summary>
/// Reads a test script and turns unattended mode on. Steps are played in file order.
/// </summary>
/// <returns>False when the file cannot be read.</returns>
bool AutoTest_Load(char const * filename)
{
	AutoTest_Script_Folder = AutoTest_Folder_Of(filename);
	if (!Read_Script(filename, 0)) {
		return(false);
	}
	Active = true;
	Report_Assertions_Without_A_Box();
	return(true);
}


// The first player's object of the followed type in a list, or NULL when the list has none.
template<typename T>
T * First_Followed(DynamicVectorClass<T *> & list)
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		if (object->House == PlayerPtr && !object->IsInLimbo && stricmp(object->Class->Name(), FollowType.c_str()) == 0) {
			return(object);
		}
	}
	return(NULL);
}


/// <summary>
/// Holds the game while a capture a step asked for is on its way. The first call draws the frame the step ran on
/// and asks for the capture, and the calls after it present until the capture is written. A capture that takes more
/// than Capture_Timeout milliseconds is logged as failed and dropped.
/// </summary>
/// <returns>bool; Is a capture pending? The main loop runs no game frame then.</returns>
bool AutoTest_Capture_Hold(void)
{
	if (Active && BatchCheckStarted != 0) {
		if (!BatchCheckPending()) {
			BatchCheckStarted = 0;
		} else if (timeGetTime() - BatchCheckStarted > Capture_Timeout) {
			DebugString("AUTOTEST %s FAILED the GPU drew too few passes in %u ms\n", BatchCheckPending == GpuMap_Batch_Check_Pending ? "gpubatchcheck" : "keptdrawcheck", Capture_Timeout);
			BatchCheckStarted = 0;
		} else {
			// Each turn records the same scene as a new pass, since no game frame runs.
			RenderBlend = 1.0;
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
			Map.Render();
			Video_Present();
			Call_Back();
			Sleep(1);
			return(true);
		}
	}
	if (!Active || PendingCaptures.empty()) {
		return(false);
	}
	PendingCapture & capture = PendingCaptures.front();
	char const * const name = capture.Red ? "windowred" : (capture.Measure ? "windowdark" : "windowshot");
	if (capture.Started == 0) {
		capture.Started = std::max<unsigned int>(timeGetTime(), 1);
		RenderBlend = capture.Blend;
		if (!capture.Red && !capture.AsIs) {
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
		}
		auto const ask = [&capture]() {
			return(capture.Measure ? Backend_Request_Window_Measure(capture.Area, capture.Label.c_str(), capture.Red)
				: Backend_Request_Window_Capture(capture.Path.c_str()));
		};
		bool asked = capture.First && ask();
		Map.Render();
		if (!capture.First) {
			asked = ask();
		}
		if (!asked) {
			DebugString("AUTOTEST %s %s FAILED no renderer\n", name, capture.Label.c_str());
			PendingCaptures.pop_front();
			return(!PendingCaptures.empty());
		}
	} else if (!Backend_Window_Capture_Pending()) {
		if (!capture.ComparePath.empty()) {
			Compare_Captures(capture.Label, capture.ComparePath, capture.Path, capture.Area);
		}
		PendingCaptures.pop_front();
		return(!PendingCaptures.empty());
	} else if (timeGetTime() - capture.Started > Capture_Timeout) {
		DebugString("AUTOTEST %s %s FAILED no capture in %u ms\n", name, capture.Label.c_str(), Capture_Timeout);
		PendingCaptures.pop_front();
		return(!PendingCaptures.empty());
	}
	Video_Present();
	Call_Back();
	Sleep(1);
	return(true);
}


/// <summary>
/// Plays every step whose frame has been reached. Call once per game logic frame.
/// </summary>
void AutoTest_Frame(void)
{
	if (!Active || PlayerPtr == NULL) {
		return;
	}
	// A game that began with no loading screen, such as a debug map, leaves loadshot nothing to save; say so once.
	static bool warned_no_load_shot = false;
	if (!LoadShotName.empty() && LoadShotCount == 0 && !warned_no_load_shot) {
		warned_no_load_shot = true;
		DebugString("AUTOTEST loadshot: no loading screen was shown before the game began, so no picture is saved. Start a skirmish or a campaign mission, or use -Menus and a ui flow that plays one\n");
	}
	if (StopAfterSteps && Next >= Steps.size() && SaveTrips.empty() && !UIScript_Pending()) {
		DebugString("AUTOTEST steps done\n");
		std::exit(0);
	}
	Advance_Right_Drag();
	Save_Trip_Before_Steps();
	while (Next < Steps.size() && !IsMatchLoadAwaited && (Steps[Next].Frame + WaitShift <= Frame || Is_Next_Game_Awaited())) {
		StepType const & step = Steps[Next];
		if (Is_Wait_Command(step.Command)) {
			if (WaitChecked != Next) {
				WaitChecked = Next;
				WaitBegan = Frame;
				WaitText.clear();
				IsWaitTextSeen = false;
				if (step.Command == "waitlog") {
					Split_Argument(step.Line, 3, WaitText);
				}
				std::string const problem = Wait_Problem(step.Words);
				if (!problem.empty()) {
					DebugString("AUTOTEST wait problem: %s: %s\n", problem.c_str(), step.Line.c_str());
				}
			}
			if (!Wait_Over(step)) {
				break;
			}
		} else {
			Run(step);
		}
		Next++;
		// A capture step ends the frame's steps, so the capture shows the game as that step left it. A step that sends a replay back
		// or a quick load does too, so the next one runs where the replay or the game has gone.
		bool const is_load = stricmp(step.Command.c_str(), "command") == 0 && stricmp(step.Argument.c_str(), "QuickLoad") == 0;
		if (!PendingCaptures.empty() || Replay_Is_Jump_Waiting() || is_load) {
			break;
		}
	}
	Run_Repeated_Steps();
	Save_Trip_After_Steps();

	C4_Watch_Frame();
	if (!SoldierWatchType.empty()) {
		Log_Soldiers();
	}
	if (Frame <= LoadWatchLast) {
		Log_Load_Watch();
	}

	if (!FollowType.empty() && (Frame % 15) == 0) {
		// Each list with a match moves the view, so the last of these lists to match decides where it ends up.
		InfantryClass * infantry = First_Followed(Infantry);
		UnitClass * unit = First_Followed(Units);
		AircraftClass * aircraft = First_Followed(Aircraft);
		if (infantry != NULL) {
			TacticalMap->Set_Tactical_Position(infantry->Center_Coord());
		}
		if (unit != NULL) {
			TacticalMap->Set_Tactical_Position(unit->Center_Coord());
			if ((Frame % 300) == 0) {
				Point2D actual = TacticalMap->Get_Tactical_Position();
				DebugString("AUTOTEST   follow %s cell %d,%d view %d,%d\n", unit->Class->Name(), unit->Get_Cell().X, unit->Get_Cell().Y, actual.X, actual.Y);
			}
		}
		if (aircraft != NULL) {
			TacticalMap->Set_Tactical_Position(aircraft->Center_Coord());
		}
	}

	if (RecordInterval > 0 && (Frame % RecordInterval) == 0) {
		Execute_Command("ScreenCapture");
	}

	if (HashInterval > 0 && (Frame % HashInterval) == 0) {
		Log_State_Hash();
	}

	if (HashCheckInterval > 0 && (Frame % HashCheckInterval) == 0) {
		Log_Hash_Check();
	}

	if (StateCRCInterval > 0 && (Frame % StateCRCInterval) == 0) {
		Log_State_CRC();
	}

	if (SpeedProbeInterval > 0 && (Frame % SpeedProbeInterval) == 0) {
		Log_Speed_Probe();
	}

	if (SampleInterval > 0 && (Frame % SampleInterval) == 0) {
		Log_Samples();
	}

	if (ChangeSampleInterval > 0 && Frame % ChangeSampleInterval == 0) {
		Log_Sample_Changes();
	}

	if (TraceSampleInterval > 0 && (Frame % TraceSampleInterval) == 0) {
		Log_Trace();
	}

	if (TargetSampleInterval > 0 && (Frame % TargetSampleInterval) == 0) {
		Log_Targets();
	}

	if (VisibleSampleInterval > 0 && (Frame % VisibleSampleInterval) == 0) {
		Log_Visible();
	}

	if (!SpawnTrackTypes.empty()) {
		Log_Spawn_Track();
	}

	if (ProductionSampleInterval > 0 && (Frame % ProductionSampleInterval) == 0) {
		Log_Production();
	}

	if (VeterancySampleInterval > 0 && (Frame % VeterancySampleInterval) == 0) {
		Log_Veterancy();
	}

	if (HarvestSampleInterval > 0 && (Frame % HarvestSampleInterval) == 0) {
		Log_Harvest();
	}

	if (SuperSampleInterval > 0 && (Frame % SuperSampleInterval) == 0) {
		Log_Supers();
	}

	if (BulletSampleInterval > 0 && (Frame % BulletSampleInterval) == 0) {
		Log_Bullets();
	}

	if (SlaveSampleInterval > 0 && (Frame % SlaveSampleInterval) == 0) {
		Log_Slaves();
	}

	if (CrateSampleInterval > 0 && (Frame % CrateSampleInterval) == 0) {
		Log_Crates();
	}

	if (AiSampleInterval > 0 && (Frame % AiSampleInterval) == 0) {
		Log_Ai_Timers();
	}

	AgentBridge_Frame();
}


/// <summary>
/// Takes the script back to where it stood when the savetrip at the front was saved. Call once a saved game is in place.
/// </summary>
void AutoTest_Game_Loaded(void)
{
	IsMatchLoadAwaited = false;
	if (SaveTrips.empty() || SaveTrips.front().Phase != SaveTripType::PhaseType::LOADING) {
		return;
	}
	SaveTripType & trip = SaveTrips.front();
	Set_Script_Place(trip.Place);
	trip.Phase = SaveTripType::PhaseType::AGAIN;

	// A load switches the debug mode's cheats and the desync recorder off, so the lines that switched them are run again.
	static char const * const switches[] = {"DebugInfiniteMoney", "DebugUnlockAll", "DebugInstantBuild", "DebugRevealMap", "DebugFullPower", "DebugInvulnerable"};
	for (std::size_t index = 0; index < trip.Place.Next && index < Steps.size(); index++) {
		bool const is_switch = Steps[index].Command == "command" && std::ranges::find(switches, Steps[index].Argument) != std::end(switches);
		if (is_switch || (Steps[index].Command == "syncrec" && Steps[index].Argument == "on")) {
			Run(Steps[index]);
		}
	}
}


void AutoTest_Scenario_Cleared(void)
{
	TriggerSprings.clear();
	AgentBridge_Scenario_Cleared();
	Produced_Tally.clear();
	TaggedTrigger = NULL;
	TaggedObject = NULL;
}


/// <summary>
/// Counts a spring of a trigger type for triggerlog, triggercoverage and waittrigger. TriggerClass::Spring
/// calls it only while an autotest run is active.
/// </summary>
void AutoTest_Trigger_Sprung(TriggerTypeClass const * type)
{
	if (!Active || type == NULL) {
		return;
	}
	// A map can hold triggers that spring on every frame, whose lines alone would fill the log file.
	int const springs = ++TriggerSprings[type];
	AgentBridge_Trigger_Sprung(type);
	if (springs > MAX_LOGGED_SPRINGS) {
		return;
	}
	DebugString("AUTOTEST   sprung %s '%s' frame %d%s\n", (char const *)type->IniName, (char const *)type->GivenName, Frame, springs == MAX_LOGGED_SPRINGS ? ", not logged from here on" : "");
	if (TriggerLog) {
		DebugString("AUTOTEST trigger fired frame %d: %s %s house %s\n", Frame, (char const *)type->IniName, (char const *)type->GivenName, type->House != NULL ? type->House->Class->Name() : "NOHOUSE");
	}
}


void AutoTest_Score_Shown(void)
{
	if (!Active) {
		return;
	}
	DebugString("AUTOTEST score screen shown frame %d hud elements %d pointer %s\n", Frame, UIHud.Shown_Count(), MouseCursor->Is_Hidden() ? "hidden" : "shown");
	if (Backend_Request_Window_Capture(Screenshot_Name("score.tga").c_str())) {
		unsigned int const started = timeGetTime();
		do {
			Video_Present();
			Sleep(1);
		} while (Backend_Window_Capture_Pending() && timeGetTime() - started < Capture_Timeout);
	}
}


void AutoTest_Game_Over(bool won)
{
	if (!Active) {
		return;
	}
	DebugString("AUTOTEST game over frame %d: %s\n", Frame, won ? "won" : "lost");
	AgentBridge_Game_Over(won);
	if (won && ContinueAfterWin) {
		PostGameContinue = true;
		return;
	}
	if (!won && ContinueAfterLose) {
		PostGameContinue = true;
		return;
	}
	std::exit(0);
}


/// <summary>
/// Ends an unattended run whose script has requirera2 when the mission has no Red Alert 2 house numbering.
/// Call once the mission's INI is read, before any game frame runs.
/// </summary>
/// <param name="numbered">True when Red Alert 2 house numbers are converted for the mission.</param>
void AutoTest_Require_RA2_Numbering(bool numbered)
{
	if (!Active || !RequireRA2 || numbered) {
		return;
	}
	DebugString("AUTOTEST error: %s is a Red Alert 2 mission, but its house numbers were not converted (no Red Alert 2 campaign entry, or the RA2Rules file is missing); run with -Mods tests/autotest/ra2-campaigns\n", Scen->ScenarioName);
	std::exit(EXIT_FAILURE);
}


void AutoTest_Require_Files(void)
{
	if (!Active) {
		return;
	}
	for (std::string const & name : RequiredFiles) {
		if (!CCFileClass(name.c_str()).Is_Available()) {
			DebugString("AUTOTEST skipped: the file %s is not installed\n", name.c_str());
			std::exit(EXIT_SUCCESS);
		}
	}
}


bool AutoTest_Post_Win(void)
{
	return(Active && PostGameContinue);
}


bool AutoTest_Closes_Score(void)
{
	return(AutoTest_Post_Win() && !KeepScore);
}


std::string AutoTest_Place_For_Agent(std::string const & name, bool at_cell, int x, int y)
{
	TechnoTypeClass const * type = Find_Type(name);
	if (type == NULL) {
		return("no such type");
	}
	if (type->Fetch_RTTI() != RTTI_BUILDINGTYPE) {
		RTTIType const kind = type->Fetch_RTTI() == RTTI_UNITTYPE ? RTTI_UNIT : type->Fetch_RTTI() == RTTI_AIRCRAFTTYPE ? RTTI_AIRCRAFT : RTTI_INFANTRY;
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PLACE, kind, type->Fetch_Heap_ID(), CELL_NONE));
		return("ok");
	}
	BuildingTypeClass const * building = (BuildingTypeClass const *)type;
	Cell cell(x, y);
	if (!at_cell && !Near_Yard_Cell(building, cell)) {
		return("no legal cell near the construction yard");
	}
	if (at_cell && !Placement_Legal(building, cell)) {
		return("not legal there");
	}
	Queue_Place(building, cell);
	return("ok");
}


TechnoTypeClass const * AutoTest_Find_Type(std::string const & name)
{
	return(Find_Type(name));
}
