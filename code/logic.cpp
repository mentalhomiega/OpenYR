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

/* $Header: /CounterStrike/LOGIC.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : LOGIC.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 27, 1993                                           *
 *                                                                                             *
 *                  Last Update : July 30, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   LogicClass::AI -- Handles AI logic processing for game objects.                           *
 *   LogicClass::Debug_Dump -- Displays logic class status to the mono screen.                 *
 *   LogicClass::Detach -- Detatch the specified target from the logic system.                 *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "logic.h"

#include "_bench.h"
#include "pathahead.h"
#include "autodeath.h"
#include "_kamikaze.h"
#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "_vanim.h"
#include "aircraft.h"
#include "alphashp.h"
#include "anim.h"
#include "bench.h"
#include "blight.h"
#include "building.h"
#include "bullet.h"
#include "cell.h"
#include "ebolt.h"
#include "radbeam.h"
#include "radsite.h"
#include "empulse.h"
#include "factory.h"
#include "gapshroud.h"
#include "globals.h"
#include "incdec.h"
#include "infantry.h"
#include "ion.h"
#include "lstorm.h"
#include "ionblast.h"
#include "laser.h"
#include "light.h"
#include "mono.h"
#include "object.h"
#include "ovrlight.h"
#include "partsys.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "tactical.h"
#include "tag.h"
#include "autotest.h"
#include "dbgprint.h"
#include "techno.h"
#include "terrain.h"
#include "tiberium.h"
#include "unit.h"
#include "vanim.h"
#include "vein.h"
#include "wave.h"
#include "layerfade.h"

#include "bench.hh"
#include "tracker.h"

#include <xmmintrin.h>
#include "perfstat.h"
#include "psydom.h"

#include <algorithm>


unsigned FramesThisSecond=0;
unsigned LastFramesPerSecond=0;
unsigned GameTicksPerSecond=0;
unsigned TotalFrames=0;
unsigned SecondsPassed=0;

// gamemd.exe's ReducedEffects flag (0xABCD50): set while the frame count is below the detail minimum.
static bool ReducedEffects = false;


/// <summary>
/// Returns the frame count that detail-gated effects must reach to be drawn (Detail::GetMinFrameRate, 0x55AF60).
/// Once the count falls below the minimum, it must regain the minimum plus the buffer zone before the threshold drops back.
/// </summary>
/// <remarks>Each call may change the state. While LastFramesPerSecond keeps its value, every call returns the same count.
/// A negative rules value counts as 0, which disables the test.</remarks>
/// <returns>unsigned; The frame count an effect needs to be drawn.</returns>
unsigned Detail_Min_Frame_Rate(void)
{
	unsigned const minimum = Rule->DetailMinFrameRateNormal > 0 ? (unsigned)Rule->DetailMinFrameRateNormal : 0;
	unsigned const buffer = Rule->DetailBufferZoneWidth > 0 ? (unsigned)Rule->DetailBufferZoneWidth : 0;

	if (ReducedEffects) {
		if (minimum + buffer <= LastFramesPerSecond) {
			ReducedEffects = false;
			return(minimum);
		}
		return(minimum + buffer);
	}
	if (LastFramesPerSecond < minimum) {
		ReducedEffects = true;
		return(minimum + buffer);
	}
	return(minimum);
}


#ifdef _DEBUG
/***********************************************************************************************
 * LogicClass::Debug_Dump -- Displays logic class status to the mono screen.                   *
 *                                                                                             *
 *    This is a debugging support routine. It displays the current state of the logic class    *
 *    to the monochrome monitor. It assumes that it is being called once per second.           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Call this routine only once per second.                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   01/26/1996 JLB : Prints game time value.                                                  *
 *=============================================================================================*/
void LogicClass::Debug_Dump(MonoClass * mono) const
{
	#define RECORDCOUNT	40
	#define RECORDHEIGHT 21
	static int _framecounter = 0;

	static bool first = true;
	if (first) {
		first = false;
		mono->Set_Cursor(0, 0);
	}

	_framecounter++;
	mono->Set_Cursor(0, 0);mono->Printf("%d", AllowVoice);
	mono->Set_Cursor(1, 1);mono->Printf("%ld", (int)Scen->MissionTimer);
	mono->Set_Cursor(10, 1);mono->Printf("%3d", LastFramesPerSecond);
	mono->Set_Cursor(1, 3);mono->Printf("%02d:%02d:%02d", Scen->MissionTimer / TICKS_PER_HOUR, (Scen->MissionTimer % TICKS_PER_HOUR)/TICKS_PER_MINUTE, (Scen->MissionTimer % TICKS_PER_MINUTE)/TICKS_PER_SECOND);

	mono->Set_Cursor(1, 11);mono->Printf("%3d", Units.Count());
	mono->Set_Cursor(1, 12);mono->Printf("%3d", Infantry.Count());
	mono->Set_Cursor(1, 13);mono->Printf("%3d", Aircraft.Count());
	mono->Set_Cursor(1, 15);mono->Printf("%3d", Buildings.Count());
	mono->Set_Cursor(1, 16);mono->Printf("%3d", Terrains.Count());
	mono->Set_Cursor(1, 17);mono->Printf("%3d", Bullets.Count());
	mono->Set_Cursor(1, 18);mono->Printf("%3d", Anims.Count());
	mono->Set_Cursor(1, 19);mono->Printf("%3d", Teams.Count());
	mono->Set_Cursor(1, 20);mono->Printf("%3d", Triggers.Count());
	mono->Set_Cursor(1, 21);mono->Printf("%3d", TriggerTypes.Count());
	mono->Set_Cursor(1, 22);mono->Printf("%3d", Factories.Count());

	SpareTicks = std::min((int)SpareTicks, 1000);

	/*
	**	CPU utilization record.
	*/
	mono->Sub_Window(15, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);
	mono->Printf("%3d%%", ((1000-SpareTicks)*100) / 1000);

	/*
	**	Update the frame rate log.
	*/
	mono->Sub_Window(22, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);

	/*
	**	Update the findpath calc record.
	*/
	mono->Sub_Window(50, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);
	mono->Printf("%4d", PathCount);
	PathCount = 0;

	/*
	**	Update the cell redraw record.
	*/
	mono->Sub_Window(29, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);
	mono->Printf("%5d", CellCount);
	CellCount = 0;

	/*
	**	Update the target scan record.
	*/
	mono->Sub_Window(36, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);
	mono->Printf("%5d", TargetScan);
	TargetScan = 0;

	/*
	**	Sidebar redraw record.
	*/
	mono->Sub_Window(43, 1, 6, 11);
	mono->Scroll();
	mono->Set_Cursor(0, 10);
	mono->Printf("%5d", SidebarRedraws);
	SidebarRedraws = 0;

	/*
	**	Update the CPU utilization chart.
	*/
	mono->Sub_Window(15, 13, 63, 10);
	mono->Pan(1);
	mono->Sub_Window(15, 13, 64, 10);
	int graph = 0;//RECORDHEIGHT * fixed(TIMER_SECOND-SpareTicks, TIMER_SECOND);
	for (int row = 1; row < RECORDHEIGHT; row += 2) {
		static char _barchar[4] = {(char)' ', (char)220, (char)0, (char)219};
		char str[2];
		int index = 0;

		index |= (graph >= row) ? 0x01 : 0x00;
		index |= (graph >= row+1) ? 0x02: 0x00;

		str[1] = '\0';
		str[0] = _barchar[index];
		mono->Text_Print(str, 62, 9-(row/2));
	}
	mono->Sub_Window();

	SpareTicks = 0;
}
#endif


// The timing phase for one object's AI, by the object's kind.
static PerfPhase Perf_Object_AI_Phase(RTTIType rtti)
{
	switch (rtti) {
		case RTTI_INFANTRY:
			return(PERF_FRAME_AI_INFANTRY);
		case RTTI_UNIT:
			return(PERF_FRAME_AI_UNIT);
		case RTTI_BUILDING:
			return(PERF_FRAME_AI_BUILDING);
		case RTTI_AIRCRAFT:
			return(PERF_FRAME_AI_AIRCRAFT);
		default:
			return(PERF_FRAME_AI_OTHER);
	}
}


static void Process_Logic_Triggers(void)
{
	PerfScope triggers_scope(PERF_FRAME_TRIGGERS);
	for (LogicTriggerID = 0; LogicTriggerID < LogicTags.Count(); LogicTriggerID++) {
		TagClass * trig = LogicTags[LogicTriggerID];

		if (Scen->IsCrateBeenPickedUp) {
			if (trig->Spring(TEVENT_PICKUP_CRATE_ANY)) continue;
		}

		/*
		**	Global changed trigger event might be triggered.
		*/
		if (Scen->IsGlobalChanged) {
			if (trig->Spring(TEVENT_GLOBAL_SET)) continue;
			if (trig->Spring(TEVENT_GLOBAL_CLEAR)) continue;
			if (trig->Spring(TEVENT_LOCAL_SET)) continue;
			if (trig->Spring(TEVENT_LOCAL_CLEAR)) continue;
		}

		if (Scen->IsAmbientLightChanged) {
			if (trig->Spring(TEVENT_AMBIENT_LESS_THAN)) continue;
			if (trig->Spring(TEVENT_AMBIENT_GREATER_THAN)) continue;
		}

		/*
		**	General time expire trigger events can be sprung without warning.
		*/
		if (trig->Spring(TEVENT_TIME)) continue;
		if (trig->Spring(TEVENT_RANDOM_TIME)) continue;

		/*
		**	The mission timer expiration trigger event might spring if the timer is active
		**	but at a value of zero.
		*/
		if (Scen->MissionTimer.Is_Active() && Scen->MissionTimer == 0) {
			if (trig->Spring(TEVENT_MISSION_TIMER_EXPIRED)) continue;
		}
	}
}


// A nuclear flash or a chronoshift screen effect moves the light at the nuclear rate, a dominator blast at its own (LogicClass::Update, 0x55B330).
static int Pick_Ambient_Change_Timer(void)
{
	if (NukeFlashClass::Is_Fading_In() || NukeFlashClass::Is_Fading_Out() || Chrono_Screen_Effect_Is_Running()) {
		return(Scen->NukeAmbientChangeRate);
	}
	if (PsychicDominatorClass::Is_Active()) {
		return(Scen->DominatorAmbientChangeRate);
	}
	return(TICKS_PER_MINUTE * Rule->AmbientLightChangeRate);
}


// Asks the processor to load the cache lines of some memory, from a byte offset to the end, ahead of their use.
static void Prefetch_Lines(void const * memory, size_t from, size_t size)
{
	for (size_t offset = from; offset < size; offset += 64) {
		_mm_prefetch((char const *)memory + offset, _MM_HINT_T0);
	}
}


// The part of an object that Prefetch_Object_Start asks for: what tells its kind and where it is.
static size_t const OBJECT_START_BYTES = sizeof(ObjectClass);


/// <summary>
/// Starts the load of the first part of an object two turns before its AI.
/// </summary>
static void Prefetch_Object_Start(ObjectClass const * object)
{
	Prefetch_Lines(object, 0, OBJECT_START_BYTES);
}


/// <summary>
/// Starts the loads of the AI of the object whose turn is next: the rest of the object, and the cell it is in, which
/// the AI of every kind of object reads. These are loads only; the game computes nothing from them.
/// </summary>
static void Prefetch_Object_Rest(ObjectClass const * object)
{
	Prefetch_Lines(object, OBJECT_START_BYTES, Skipped_Holder_Size(object));
	int const slot = Map.Cell_Slot(object->Get_Coord().As_Cell());
	if (slot >= 0 && Map.Array[slot] != NULL) {
		Prefetch_Lines(Map.Array[slot], 0, sizeof(CellClass));
	}
}


/***********************************************************************************************
 * LogicClass::AI -- Handles AI logic processing for game objects.                             *
 *                                                                                             *
 *    This routine is used to perform the AI processing for all game objects. This includes    *
 *    all houses, factories, objects, and teams.                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/29/1994 JLB : Created.                                                                 *
 *   12/17/1994 JLB : Must perform one complete pass rather than bailing early.                *
 *   12/23/1994 JLB : Ensures that no object gets skipped if it was deleted.                   *
 *=============================================================================================*/
void LogicClass::AI(void)
{
	int index;

	FramesThisSecond++;
	TotalFrames++;

	/*
	**	Handle any general timer trigger events.
	*/
	Process_Logic_Triggers();

	/*
	**	Clean up any status values that were maintained only for logic trigger
	**	purposes.
	*/
	if (Scen->MissionTimer.Is_Active() && Scen->MissionTimer == 0) {
		Scen->MissionTimer.Stop();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);			// Used only to cause tabs to redraw in new state.
	}

	Scen->IsGlobalChanged = false;
	Scen->IsBridgeChanged = false;
	Scen->IsAmbientLightChanged = false;
	Scen->IsCrateBeenPickedUp = false;

	/*
	**	Shadow creeping back over time is handled here.
	*/
	if (Rule->IsShroudGrow && Rule->ShroudRate != 0 && Scen->ShroudTimer == 0) {
		Scen->ShroudTimer = TICKS_PER_MINUTE * Rule->ShroudRate;
		Map.Encroach_Shadow();
	}

	if (Frame % GAP_CLOSE_FRAMES == 0) {
		Close_Unwatched_Gap_Cells();
	}

	if (Scen->Special.IsFogOfWar && Rule->FogRate != 0 && Scen->FogTimer == 0) {
		Scen->FogTimer = TICKS_PER_MINUTE * Rule->FogRate;
		Map.Encroach_Fog();
	}

	if (Scen->DesiredAmbientLight != Scen->CurrentAmbientLight && Rule->AmbientLightChangeRate != 0 && Scen->AmbientChangeTimer == 0) {
		Scen->AmbientChangeTimer = Pick_Ambient_Change_Timer();

		Scen->DesiredAmbientLight = std::max(Scen->DesiredAmbientLight, 0);

		int const before = Scen->CurrentAmbientLight;
		int value = 100.0 * Rule->AmbientLightChangeStep;

		if (Scen->DesiredAmbientLight < Scen->CurrentAmbientLight) {
			Scen->CurrentAmbientLight -= value;
			Scen->CurrentAmbientLight = std::max(Scen->CurrentAmbientLight, Scen->DesiredAmbientLight);
		} else {
			Scen->CurrentAmbientLight += value;
			Scen->CurrentAmbientLight = std::min(Scen->CurrentAmbientLight, Scen->DesiredAmbientLight);
		}
		Scen->IsAmbientLightChanged = true;
		Map.Update_Cell_Colors();
		if (!LayerFade_Defer(before)) {
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
	LayerFade_AI();

	if (TheaterClass::As_Reference(Scen->Theater).IsIceGrowth && Rule->IceGrowthRate != 0 && Scen->IceGrowthTimer == 0) {
		Scen->IceGrowthTimer = TICKS_PER_MINUTE * Rule->IceGrowthRate;
		Map.DirtyIceCells.Clear();
		if (Map.Ice_Growth_AI()) {
			Map.Recalc_Ice_Cells();
		}
	}

	VeinholeMonsterClass::Update_All();
	TiberiumClass::Tiberium_Growth();
	TiberiumClass::Tiberium_Spread();
	Map.Ice_Solidification_AI();

	DynamicVectorClass<TeamClass *> teams;
	for (index = 0; index < Teams.Count(); index++) {
		teams.Add(Teams[index]);
	}

	/*
	**	Team AI is processed.
	*/
	{
		PerfScope teams_scope(PERF_FRAME_TEAMS);
		for (index = 0; index < teams.Count(); index++) {
			teams[index]->AI();
		}
	}

	SpotLightClass::Update_All();
	LaserDrawClass::Update_All();
	EBoltClass::Update_All();
	RadBeamClass::Update_All();
	RadSiteClass::Update_All();
	IonStormClass::AI();
	LightningStormClass::AI();
	PsychicDominatorClass::AI();
	LightSourceClass::Process_Lighting(6);
	EMPulseClass::Update_All();
	Map.Terrain_Deformation_AI();
	Kamikaze.Update();

	Path_Ahead_Frame();

	AutoDeath_Limbo_AI();

	/*
	**	AI for all sentient objects is processed.
	*/
	{
		PerfScope objects_scope(PERF_FRAME_OBJECTS);
		// One clock read per object: an object's time runs from the end of the object before it.
		bool const timed = Perf_Enabled;
		bool const traced = AutoTest_Active() && AutoTest_Logic_AI_Logging();
		std::int64_t lap = timed ? Perf_Ticks() : 0;
		for (index = 0; index < Count(); index++) {
			ObjectClass * obj = (*this)[index];
			if (index + 2 < Count()) {
				Prefetch_Object_Start((*this)[index + 2]);
			}
			if (index + 1 < Count()) {
				Prefetch_Object_Rest((*this)[index + 1]);
			}

			if (traced) {
				DebugString("AUTOTEST logicai frame %d %d %s\n", (int)Frame, index, obj->Is_Techno() ? ((TechnoClass *)obj)->TClass->Name() : "-");
			}
			BStart(BENCH_AI);
			PerfPhase const kind = Perf_Object_AI_Phase(obj->RTTI);
			Perf_Count(PERF_COUNT_OBJECT_AI);
			obj->AI();
			if (timed) {
				std::int64_t const now = Perf_Ticks();
				Perf_Add_Ticks(kind, now - lap);
				lap = now;
			}
			BEnd(BENCH_AI);

			// No index adjustment after obj->AI(), as in gamemd: its LogicClass::Update (0055afb0) walks the logic list with
			// i++ against a fresh Count each pass and never re-checks the slot, so an object that leaves the list during its own
			// AI (LogicClass::RemoveObject 0055bae0 shifts the tail down) makes the next object miss its AI this frame.
		}
		Path_Ahead_Late();
	}
//	HouseClass::Recalc_Attributes();

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		for (index = 0; index < MoveFlashes.Count(); index++) {
			MoveFlashes[index]->AI();
		}
	}

	IonBlastClass::Update_All();
	AlphaShapeClass::Update_All();

	/*
	**	Map related logic is performed.
	*/
	{
		PerfScope map_scope(PERF_FRAME_MAP);
		Map.Logic();
	}

	{
		PerfScope tactical_scope(PERF_FRAME_TACTICAL);
		TacticalMap->AI();
	}

	/*
	**	Factory processing is performed.
	*/
	{
		PerfScope factories_scope(PERF_FRAME_FACTORIES);
		for (index = 0; index < Factories.Count(); index++) {
			Factories[index]->AI();
		}
	}

	/*
	**	House processing is performed.
	*/
	{
		PerfScope houses_scope(PERF_FRAME_HOUSES);
		for (HousesType house = HOUSE_FIRST; house < Houses.Count(); house++) {
			HouseClass * hptr = Houses[house];
			if (hptr) {
				hptr->AI();
			}
		}
	}

	if (Map.Object_To_Follow() != NULL) {
		TacticalMap->Set_Tactical_Position(Map.Object_To_Follow()->PositionCoord);
	}
}


/// <summary>
/// Handles the environmental side of the game logic frame.
/// This routine paces shroud regrowth, fog of war spread and ice growth against their
/// rule driven timers, lets the map settle its ice and terrain deformation, and then
/// gives each foot object's locomotor its chance to process.
/// </summary>
void LogicClass::Environment_AI(void)
{
	if (Rule->IsShroudGrow && Rule->ShroudRate != 0 && Scen->ShroudTimer == 0) {
		Scen->ShroudTimer = TICKS_PER_MINUTE * Rule->ShroudRate;
		Map.Encroach_Shadow();
	}

	if (Scen->Special.IsFogOfWar && Rule->FogRate != 0 && Scen->FogTimer == 0) {
		Scen->FogTimer = TICKS_PER_MINUTE * Rule->FogRate;
		Map.Encroach_Fog();
	}

	if (TheaterClass::As_Reference(Scen->Theater).IsIceGrowth && Rule->IceGrowthRate != 0 && Scen->IceGrowthTimer == 0) {
		Scen->IceGrowthTimer = TICKS_PER_MINUTE * Rule->IceGrowthRate;
		Map.Ice_Growth_AI();
	}

	Map.Ice_Solidification_AI();
	Map.Terrain_Deformation_AI();

	for (int index = 0; index < Count(); index++) {
		FootClass *foot = (FootClass *)(*this)[index];
		if (foot->Is_Foot() && foot->Locomotion != NULL && !foot->IsSinking) {
			foot->Locomotion->Process();
		}
	}
}


/***********************************************************************************************
 * LogicClass::Detach -- Detatch the specified target from the logic system.                   *
 *                                                                                             *
 *    This routine is called when the specified target object is about to be removed from the  *
 *    game system and all references to it must be severed. The only thing that the logic      *
 *    system looks for in this case is to see if the target refers to a trigger and if so,     *
 *    it scans through the trigger list and removes all references to it.                      *
 *                                                                                             *
 * INPUT:   target   -- The target to remove from the sytem.                                   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void LogicClass::Detach(AbstractClass const * target, bool all)
{
	/*
	**	Remove any triggers from the logic trigger list.
	*/
	if (Is_Target_Tag(target)) {
		for (int index = 0; index < LogicTags.Count(); index++) {
			if (target == (AbstractClass *)LogicTags[index]) {
				LogicTags.Delete_Index(index);
				index--;
			}
		}
	}
}


/// <summary>
/// Performs the per object thinking for one game logic frame.
/// This routine gives every object that has been submitted to a layer -- animations,
/// lights, bullets, buildings, aircraft, infantry, units, particle systems, terrain,
/// voxel animations and waves -- its chance to act. It is the companion to
/// LogicClass::AI, which handles the trigger and scenario side of the same frame.
/// </summary>
void LogicClass_AI_Logic_507470(void)
{
	int index;
	for (index = Anims.Count() - 1; index >= 0; index--) {
		AnimClass * anim = Anims[index];
		if (anim->IsSubmittedToLayer) anim->AI();
	}

	for (index = BuildingLights.Count() - 1; index >= 0; index--) {
		BuildingLightClass * blight = BuildingLights[index];
		if (blight->IsSubmittedToLayer) blight->AI();
	}

	for (index = Bullets.Count() - 1; index >= 0; index--) {
		BulletClass * bullet = Bullets[index];
		if (bullet->IsSubmittedToLayer) bullet->AI();
	}

	for (index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building->IsSubmittedToLayer) building->AI();
	}

	for (index = Aircraft.Count() - 1; index >= 0; index--) {
		AircraftClass * aircraft = Aircraft[index];
		if (aircraft->IsSubmittedToLayer) aircraft->AI();
	}

	for (index = Infantry.Count() - 1; index >= 0; index--) {
		InfantryClass * infantry = Infantry[index];
		if (infantry->IsSubmittedToLayer) infantry->AI();
	}

	for (index = Units.Count() - 1; index >= 0; index--) {
		UnitClass * unit = Units[index];
		if (unit->IsSubmittedToLayer) unit->AI();
	}

	for (index = ParticleSystems.Count() - 1; index >= 0; index--) {
		ParticleSystemClass * partsys = ParticleSystems[index];
		if (partsys->IsSubmittedToLayer) partsys->AI();
	}

	for (index = Terrains.Count() - 1; index >= 0; index--) {
		TerrainClass * terrain = Terrains[index];
		if (terrain->IsSubmittedToLayer) terrain->AI();
	}

	for (index = VoxelAnims.Count() - 1; index >= 0; index--) {
		VoxelAnimClass * voxelanim = VoxelAnims[index];
		if (voxelanim->IsSubmittedToLayer) voxelanim->AI();
	}

	for (index = Waves.Count() - 1; index >= 0; index--) {
		WaveClass * wave = Waves[index];
		if (wave->IsSubmittedToLayer) wave->AI();
	}
}


/// <summary>
/// Submits the object to the logic system.
/// This routine is used to add an object to the list that the game logic ticks each
/// frame. An object that has already been submitted is accepted without complaint.
/// </summary>
/// <param name="sort">Should the object be inserted in sorted order?</param>
/// <returns>bool; Is the object now submitted to the logic system?</returns>
bool LogicClass::Submit(ObjectClass const * object, bool sort)
{
	if (object->IsSubmittedToLayer) {
		return(true);
	}

	if (BASECLASS::Submit(object, sort)) {
		((ObjectClass *)object)->IsSubmittedToLayer = true;
		return(true);
	}

	return(false);
}


/// <summary>
/// Removes the object from the logic system.
/// This routine is called when an object should no longer be given its chance to think.
/// An object that was never submitted is quietly left alone.
/// </summary>
void LogicClass::Remove(ObjectClass * object)
{
	if (object->IsSubmittedToLayer) {
		Delete(object);
		object->IsSubmittedToLayer = false;
	}
}
