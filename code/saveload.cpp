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

/* $Header: /counterstrike/SAVELOAD.CPP 9     3/17/97 1:04a Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : SAVELOAD.CPP                                                 *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : August 23, 1994                                              *
 *                                                                                             *
 *                  Last Update : July 8, 1996 [JLB]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Code_All_Pointers -- Code all pointers.                                                   *
 *   Decode_All_Pointers -- Decodes all pointers.                                              *
 *   Get_Savefile_Info -- gets description, scenario #, house                                  *
 *   Load_Game -- loads a saved game                                                           *
 *   Load_MPlayer_Values -- Loads multiplayer-specific values                                  *
 *   Load_Misc_Values -- loads miscellaneous variables                                         *
 *   MPlayer_Save_Message -- pops up a "saving..." message                                     *
 *   Put_All -- Store all save game data to the pipe.                                          *
 *   Reconcile_Players -- Reconciles loaded data with the 'Players' vector                     *
 *   Save_Game -- saves a game to disk                                                         *
 *   Save_MPlayer_Values -- Saves multiplayer-specific values                                  *
 *   Save_Misc_Values -- saves miscellaneous variables                                         *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "saveload.h"
#include "referrers.h"

#include "_deploymentconfig.h"
#include "_kamikaze.h"
#include "_logic.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_script.h"
#include "_tactica.h"
#include "_vanim.h"
#include "_warhead.h"
#include "_weapon.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "alphashp.h"
#include "anim.h"
#include "animtype.h"
#include "armortypes.h"
#include "autotest.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "classfactory.h"
#include "collectedsave.h"
#include "computerai.h"
#include "data.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "deploymentconfig.h"
#include "empulse.h"
#include "enviro.h"
#include "factory.h"
#include "fog.h"
#include "gamedirs.h"
#include "globals.h"
#include "hud.h"
#include "goptions.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "ion.h"
#include "lstorm.h"
#include "language/language.h"
#include "loaddlg.h"
#include "loadprogress.h"
#include "light.h"
#include "logic.h"
#include "campaign.h"
#include "mods.h"
#include "overlay.h"
#include "overtype.h"
#include "ovrlight.h"
#include "particle.h"
#include "partsys.h"
#include "pathahead.h"
#include "persist.h"
#include "psystype.h"
#include "ptype.h"
#include "revent.h"
#include "rules.h"
#include "savefile.h"
#include "savemgr.h"
#include "savestream.h"
#include "savever.h"
#include "scenario.h"
#include "script.h"
#include "session.h"
#include "side.h"
#include "sidebar.h"
#include "smudtype.h"
#include "spawner.h"
#include "stimer.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swizzle.h"
#include "syncrechook.h"
#include "syncreport.h"
#include "tracker.h"
#include "tactical.h"
#include "taction.h"
#include "tag.h"
#include "tagtype.h"
#include "taskforc.h"
#include "team.h"
#include "teamtype.h"
#include "terrain.h"
#include "terrtype.h"
#include "tevent.h"
#include "tiberium.h"
#include "trigger.h"
#include "trigtype.h"
#include "tube.h"
#include "tutorial.h"
#include "ui/uistats.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vanimtype.h"
#include "vein.h"
#include "vox.h"
#include "warhead.h"
#include "ambient.h"
#include "voc.h"
#include "wave.h"
#include "waypoint.h"
#include "weapon.h"

#include "objheaps.hh"
#include "psydom.h"
#include "radsite.h"
#include "rawfile.h"
#include <algorithm>
#include <chrono>

#include <cstdio>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

//#define	SAVE_BLOCK_SIZE	512
#define	SAVE_BLOCK_SIZE	4096
//#define	SAVE_BLOCK_SIZE	1024

/*
********************************** Defines **********************************
*/
unsigned int ExpectedGameVersion = LoadOptionsClass::GAMEVER_OPENTS;

// Where the loading notice's bar stands as each part of a saved game load starts, in step with the share
// of the time each part takes for a large mod's mission.
static double const SAVE_STEP_FILE = 0.0;
static double const SAVE_STEP_TERRAIN = 0.05;
static double const SAVE_STEP_RULES = 0.06;
static double const SAVE_STEP_MAP = 0.37;
static double const SAVE_STEP_OBJECTS = 0.68;
static double const SAVE_STEP_BATTLEFIELD = 0.99;

// The room set aside for the content of a save. A stock match takes 15 MB, a Mental Omega one 32 MB and a mission of Foehn
// Rising 54 MB; a larger save grows it.
static std::size_t const SAVE_ROOM = 64 << 20;

// The most threads that help the game's own to collect a save, and the cells that one of them takes at a time.
static int const SAVE_HELPERS = 4;
static std::size_t const SAVE_CELLS_PER_PART = 4096;

// A part of the save that is written by itself.
struct SaveSection
{
	char const * Name;
	std::function<bool(SaveStreamClass &)> Save;
};

// While Snapshot_Game_State runs, the parts and object records it writes.
static std::vector<SaveRecordMark> * DumpRecords = nullptr;

// While Time_Save_File runs, when each part of the save starts.
struct SectionStart
{
	char const * Name;
	unsigned int Offset;
	std::chrono::steady_clock::time_point Time;
};
static std::vector<SectionStart> * SectionStarts = nullptr;

// Whether the snapshot being taken keeps the save's section lines out of the log.
static bool QuietSnapshot = false;


/// <summary>
/// Names the part of the game state about to be written, so a state dump marks where it
/// starts. Does nothing outside Dump_Game_State.
/// </summary>
void Dump_Mark(SaveStreamClass const & stream, char const * name)
{
	if (DumpRecords != nullptr) {
		DumpRecords->push_back({stream.Offset(), 0, name, nullptr});
	}
	if (SectionStarts != nullptr) {
		SectionStarts->push_back({name, stream.Offset(), std::chrono::steady_clock::now()});
	}
}


/// <summary>
/// Logs and marks the section named, then writes it with save. A failed write logs the failure.
/// </summary>
/// <returns>bool; Was the section written?</returns>
template<class Save>
static bool Save_Section(SaveStreamClass & stream, char const * name, Save save)
{
	if (!QuietSnapshot) {
		DebugString("Saving %s\n", name);
	}
	Dump_Mark(stream, name);
	if (!save()) {
		DebugString("\t***** FAILED!\n");
		return(false);
	}
	return(true);
}


/// <summary>
/// Writes one object to the save stream as a record of its own. A reader that does not
/// consume exactly the record's length has read a record of another shape than was
/// written, and a missing object fails the stream rather than leaving a gap where the
/// reader expects one.
/// </summary>
/// <returns>bool; Was the record written whole?</returns>
bool Save_Object(SaveStreamClass & stream, IPersistent * persist)
{
	if (persist == nullptr) {
		stream.Fail();
		return(false);
	}

	if (DumpRecords != nullptr) {
		DumpRecords->push_back({stream.Offset(), 0, typeid(*persist).name(), persist});
	}
	std::size_t const mark = DumpRecords != nullptr ? DumpRecords->size() - 1 : 0;

	ClassID classid = persist->Class_ID();
	stream.Serialize_Bytes(&classid, sizeof(classid));
	unsigned int const lengthat = stream.Offset();
	unsigned int length = 0;
	stream.Serialize(length);
	unsigned int const start = stream.Offset();

	// A snapshot or a pointer inspection leaves the object as it found it.
	bool result = persist->Save(stream, !stream.Is_Steady() && !stream.Is_Inspecting());
	if (!result) {
		return(false);
	}

	length = stream.Offset() - start;
	stream.Overwrite_Bytes(lengthat, &length, sizeof(length));
	if (DumpRecords != nullptr) {
		(*DumpRecords)[mark].End = stream.Offset();
	}
	return(!stream.Was_Error());
}


bool Save_Object(SaveStreamClass & stream, ILocomotion * locomotion)
{
	IPersistent * const persist = dynamic_cast<IPersistent *>(locomotion);
	if (persist == nullptr) {
		stream.Fail();
		return(false);
	}
	return(Save_Object(stream, persist));
}


/// <summary>
/// Recreates one object from the save stream. It reattaches itself to its own heap as it
/// is constructed, so the caller is handed it only to keep or to refuse.
/// </summary>
/// <param name="accepts">Asked whether the object is of the class the caller expects, once
/// the record has been read and before the object takes its place. May be null when any
/// class will do.</param>
/// <returns>The object, owned by the caller, or nothing with the stream failed when the
/// identifier names no registered class, the object could not read its record, the record's
/// length does not match what the object consumed, or the class is not the one asked
/// for.</returns>
std::unique_ptr<IPersistent> Load_Object(SaveStreamClass & stream, bool (*accepts)(IPersistent const * object))
{
	ClassID classid;
	unsigned int length = 0;
	stream.Serialize_Bytes(&classid, sizeof(classid));
	stream.Serialize(length);
	if (stream.Was_Error()) {
		return(nullptr);
	}

	unsigned int const start = stream.Offset();
	if (length > stream.Size() - start) {
		DebugString("Save record at %u claims %u bytes, past the end of the save\n", start, length);
		stream.Fail();
		return(nullptr);
	}

	SwizzleManagerClass::MarkType const mark = Swizzler.Mark();
	std::unique_ptr<IPersistent> persist = Create_Object(classid);
	if (persist == nullptr) {
		DebugString("Save record at %u names a class this build does not register\n", start);
		stream.Fail();
		return(nullptr);
	}

	bool ok;
	{
		SaveStreamClass::BoundScope const bound(stream, start + length);
		ok = persist->Load(stream);
	}
	if (ok && stream.Offset() != start + length) {
		DebugString("Save record of %s at %u is %u bytes but %u were read\n",
			typeid(*persist).name(), start, length, stream.Offset() - start);
		ok = false;
	}
	if (ok && accepts != nullptr && !accepts(persist.get())) {
		DebugString("Save record of %s at %u is not the class expected there\n",
			typeid(*persist).name(), start);
		ok = false;
	}
	if (!ok) {
		Swizzler.Abandon(mark);
		stream.Fail();
		return(nullptr);
	}

	persist->Post_Load();
	return(persist);
}


/// <summary>
/// Loads a vector of persistent objects from the save game stream.
/// The objects are not handed back -- each one reattaches itself to its own heap as it is
/// constructed, which is what refills the game's vectors. A record naming any class other
/// than the heap's fails the load, since nothing else belongs in that heap.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
template<class T>
static bool Load_Vector(SaveStreamClass & stream)
{
	int count = 0;
	stream.Serialize(count);
	if (stream.Was_Error()) {
		return(false);
	}
	if (count < 0) {
		stream.Fail();
		return(false);
	}

	for (int index = 0; index < count; index++) {
		std::unique_ptr<T> object = Load_Object_As<T>(stream);
		if (object == nullptr) {
			return(false);
		}
		// The object attached itself to its own heap as it was constructed, and the heap
		// is what deletes it from here on.
		object.release();
	}
	return(true);
}


/// <summary>
/// Saves a vector of persistent objects to the save game stream.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
template<class T>
static bool Save_Vector(SaveStreamClass & stream, const DynamicVectorClass<T> &list)
{
	int count = list.Count();
	stream.Serialize(count);

	for (int index = 0; index < count; index++) {
		bool const result = Save_Object(stream, list[index]);
		if (!result) {
			return(false);
		}
	}
	return(!stream.Was_Error());
}


/// <summary>
/// Builds a checksum over the whole of the game object state.
/// This routine walks the scenario and every object and type heap, folding each one's own
/// contribution into a single engine. It is used to compare the state held by two
/// machines in a networked game, so that a desynchronization can be spotted.
/// </summary>
/// <returns>Returns with the checksum engine holding the accumulated state.</returns>
CRCEngine Object_CRCs(void)
{
	int i;
	CRCEngine crc;
	Scen->Compute_CRC(crc);

#define DO_OBJ_CRC(VECTOR) \
	for (i = 0; i < VECTOR.Count(); i++) { \
		VECTOR[i]->Compute_CRC(crc); \
	}

	OBJECT_HEAP_LIST(DO_OBJ_CRC)

#undef DO_OBJ_CRC

	if (PlayerPtr != NULL) {
		crc(PlayerPtr->HeapID);
	}
	crc((int)Frame);
	crc(CurrentObject.Count());
	return(crc);
}


/// <summary>
/// Lists the checksum of each object Object_CRCs covers, each on its own and in its order. The scenario is left
/// out, since its checksum follows the computer's clock. With names, it also receives each entry's heap and place
/// in it, and the type's name for a map object.
/// </summary>
std::vector<unsigned int> Object_CRC_List(std::vector<std::string> * names)
{
	std::vector<unsigned int> sums;
	if (names != nullptr) {
		names->clear();
	}

	auto add = [&](auto const & heap, char const * heapname) {
		for (int index = 0; index < heap.Count(); index++) {
			CRCEngine crc;
			heap[index]->Compute_CRC(crc);
			sums.push_back((unsigned int)crc());
			if (names != nullptr) {
				std::string name = std::string(heapname) + "[" + std::to_string(index) + "]";
				if constexpr (std::is_base_of_v<ObjectClass, std::remove_pointer_t<std::remove_cvref_t<decltype(heap[index])>>>) {
					ObjectTypeClass const * const type = heap[index]->Class_Of();
					name += std::string(" ") + (type != NULL ? type->Name() : "?");
				}
				names->push_back(name);
			}
		}
	};

#define ADD_HEAP_CRCS(VECTOR) add(VECTOR, #VECTOR);

	OBJECT_HEAP_LIST(ADD_HEAP_CRCS)

#undef ADD_HEAP_CRCS

	return(sums);
}


/// <summary>
/// Folds the checksum of every game object into one value, leaving out the object types, the
/// scenario's timers and the per-machine state that Object_CRCs adds. Two runs of the same game give
/// the same value, whether or not either was saved and loaded on the way.
/// </summary>
unsigned int Heap_CRCs(void)
{
	int i;
	CRCEngine crc;

#define DO_HEAP_CRC(VECTOR) \
	for (i = 0; i < VECTOR.Count(); i++) { \
		VECTOR[i]->Compute_CRC(crc); \
	}

	OBJECT_HEAP_LIST_INSTANCES(DO_HEAP_CRC)

#undef DO_HEAP_CRC

	return(crc());
}


/// <summary>
/// Writes a per-heap checksum table to the out-of-sync report: one summary line per heap, then
/// a row per live object keyed by its stable identifier. Unlike Object_CRCs this folds in no
/// per-machine state, so two peers' tables are directly comparable.
/// </summary>
void Print_Heap_CRCs(FILE * fp)
{
	int i;

	fprintf(fp, "\n----- Heap checksums -----\n");

#define HEAP_SUMMARY(VECTOR) \
	{ \
		CRCEngine heap_crc; \
		for (i = 0; i < VECTOR.Count(); i++) { \
			VECTOR[i]->Compute_CRC(heap_crc); \
		} \
		fprintf(fp, "%-28s count=%-5d crc=%08x\n", #VECTOR, VECTOR.Count(), heap_crc()); \
	}

	OBJECT_HEAP_LIST(HEAP_SUMMARY)

#undef HEAP_SUMMARY

#define HEAP_ROWS(VECTOR) \
	{ \
		CRCEngine heap_crc; \
		fprintf(fp, "\n--- %s ---\n", #VECTOR); \
		for (i = 0; i < VECTOR.Count(); i++) { \
			VECTOR[i]->Compute_CRC(heap_crc); \
			fprintf(fp, "%05d  ID:%-8d  %08x\n", i, VECTOR[i]->Fetch_ID(), heap_crc()); \
		} \
	}

	OBJECT_HEAP_LIST_INSTANCES(HEAP_ROWS)

#undef HEAP_ROWS
}

static bool Save_Session_Options(SaveStreamClass & stream)
{
	GameOptionsType options = Session.Options;
	// A skirmish goes on at the speed it was saved at, which its player may have changed since the lobby.
	if (Session.Type == GAME_SKIRMISH) {
		options.GameSpeed = Options.GameSpeed;
	}
	return(options.Save(stream));
}


/***********************************************************************************************
 * Put_All -- Store all save game data to the pipe.                                            *
 *                                                                                             *
 *    This is the bulk processor of the game related save game data. All the game object       *
 *    and state data is stored to the pipe specified.                                          *
 *                                                                                             *
 * INPUT:   pipe  -- Reference to the pipe that will receive the save game data.               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
static std::vector<SaveSection> Save_Sections(bool divide)
{
	std::vector<SaveSection> sections;

	/*
	**	Save the scenario global information.
	*/
	sections.push_back({"Scenario", [](SaveStreamClass & stream) {Scen->Save(stream); return(!stream.Was_Error());}});
	sections.push_back({"Environment", [](SaveStreamClass & stream) {Environment.Save(stream); return(!stream.Was_Error());}});
	sections.push_back({"Rules", [](SaveStreamClass & stream) {Rule->Save(stream); return(!stream.Was_Error());}});
	sections.push_back({"AnimTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, AnimTypes));}});

	/*
	**	Save the map.  The map must be saved first, since it saves the Theater.
	*/
	if (divide) {
		// The cells are half of a save, so several threads share them.
		auto const cells = std::make_shared<std::vector<CellClass *> const>(Map.Saved_Cells());
		std::size_t const count = cells->size();
		sections.push_back({"Map", [count](SaveStreamClass & stream) {return(Map.Save_Before_Cells(stream, (int)count));}});
		for (std::size_t first = 0; first < count; first += SAVE_CELLS_PER_PART) {
			sections.push_back({"Cells", [cells, first](SaveStreamClass & stream) {
				return(MouseClass::Save_Cells(stream, std::span(*cells).subspan(first, std::min(SAVE_CELLS_PER_PART, cells->size() - first))));
			}});
		}
	} else {
		sections.push_back({"Map", [](SaveStreamClass & stream) {return(Map.Save(stream));}});
	}
	sections.push_back({"Tunnels", [](SaveStreamClass & stream) {return(Save_Vector(stream, Tubes));}});

	/*
	**	Save miscellaneous variables.
	*/
	sections.push_back({"Misc. Values", [](SaveStreamClass & stream) {return(Save_Misc_Values(stream));}});

	/*
	**	Save the Logic & Map layers
	*/
	sections.push_back({"Logic", [](SaveStreamClass & stream) {return(Logic.Save(stream));}});
	sections.push_back({"TacticalMap", [](SaveStreamClass & stream) {return(Save_Object(stream, TacticalMap));}});

	/*
	**	Save all game objects.  This code saves every object that's stored in a
	**	TFixedIHeap class.
	*/
	sections.push_back({"HouseTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, HouseTypes));}});
	sections.push_back({"Houses", [](SaveStreamClass & stream) {return(Save_Vector(stream, Houses));}});
	sections.push_back({"Units", [](SaveStreamClass & stream) {return(Save_Vector(stream, Units));}});
	sections.push_back({"UnitTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, UnitTypes));}});
	sections.push_back({"InfantryTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, InfantryTypes));}});
	sections.push_back({"Infantry", [](SaveStreamClass & stream) {return(Save_Vector(stream, Infantry));}});
	sections.push_back({"BuildingTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, BuildingTypes));}});
	sections.push_back({"Buildings", [](SaveStreamClass & stream) {return(Save_Vector(stream, Buildings));}});
	sections.push_back({"AircraftTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, AircraftTypes));}});
	sections.push_back({"Aircraft", [](SaveStreamClass & stream) {return(Save_Vector(stream, Aircraft));}});
	sections.push_back({"Anims", [](SaveStreamClass & stream) {return(Save_Vector(stream, Anims));}});
	sections.push_back({"TaskForces", [](SaveStreamClass & stream) {return(Save_Vector(stream, TaskForces));}});
	sections.push_back({"TeamTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, TeamTypes));}});
	sections.push_back({"Teams", [](SaveStreamClass & stream) {return(Save_Vector(stream, Teams));}});
	sections.push_back({"ScriptTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, ScriptTypes));}});
	sections.push_back({"Scripts", [](SaveStreamClass & stream) {return(Save_Vector(stream, Scripts));}});
	sections.push_back({"TagTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, TagTypes));}});
	sections.push_back({"Tags", [](SaveStreamClass & stream) {return(Save_Vector(stream, Tags));}});
	sections.push_back({"TriggerTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, TriggerTypes));}});
	sections.push_back({"Triggers", [](SaveStreamClass & stream) {return(Save_Vector(stream, Triggers));}});
	sections.push_back({"AITriggerTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, AITriggerTypes));}});

	sections.push_back({"Actions", [](SaveStreamClass & stream) {return(Save_Vector(stream, Actions));}});
	sections.push_back({"Events", [](SaveStreamClass & stream) {return(Save_Vector(stream, Events));}});
	sections.push_back({"Factories", [](SaveStreamClass & stream) {return(Save_Vector(stream, Factories));}});
	sections.push_back({"VoxelAnimTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, VoxelAnimTypes));}});
	sections.push_back({"VoxelAnims", [](SaveStreamClass & stream) {return(Save_Vector(stream, VoxelAnims));}});
	sections.push_back({"Warheads", [](SaveStreamClass & stream) {return(Save_Vector(stream, Warheads));}});
	sections.push_back({"Weapons", [](SaveStreamClass & stream) {return(Save_Vector(stream, Weapons));}});
	sections.push_back({"ParticleTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, ParticleTypes));}});
	sections.push_back({"Particles", [](SaveStreamClass & stream) {return(Save_Vector(stream, Particles));}});
	sections.push_back({"ParticleSystemTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, ParticleSystemTypes));}});
	sections.push_back({"ParticleSystems", [](SaveStreamClass & stream) {return(Save_Vector(stream, ParticleSystems));}});
	sections.push_back({"BulletTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, BulletTypes));}});
	sections.push_back({"Bullets", [](SaveStreamClass & stream) {return(Save_Vector(stream, Bullets));}});
	sections.push_back({"WaypointPaths", [](SaveStreamClass & stream) {return(Save_Vector(stream, WaypointPaths));}});
	sections.push_back({"SmudgeTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, SmudgeTypes));}});
	sections.push_back({"OverlayTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, OverlayTypes));}});
	sections.push_back({"LightSources", [](SaveStreamClass & stream) {return(Save_Vector(stream, LightSources));}});
	sections.push_back({"BuildingLights", [](SaveStreamClass & stream) {return(Save_Vector(stream, BuildingLights));}});
	sections.push_back({"Sides", [](SaveStreamClass & stream) {return(Save_Vector(stream, Sides));}});
	sections.push_back({"Tiberiums", [](SaveStreamClass & stream) {return(Save_Vector(stream, Tiberiums));}});
	sections.push_back({"Empulses", [](SaveStreamClass & stream) {return(Save_Vector(stream, EMPulseClass::EMPulses));}});
	sections.push_back({"SuperWeaponTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, SuperWeaponTypes));}});
	sections.push_back({"SuperWeapons", [](SaveStreamClass & stream) {return(Save_Vector(stream, SuperWeapons));}});
	sections.push_back({"TerrianTypes", [](SaveStreamClass & stream) {return(Save_Vector(stream, TerrainTypes));}});
	sections.push_back({"Terrains", [](SaveStreamClass & stream) {return(Save_Vector(stream, Terrains));}});
	sections.push_back({"FoggedObjects", [](SaveStreamClass & stream) {return(Save_Vector(stream, FoggedObjectClass::FoggyObjects));}});
	sections.push_back({"AlphaShapes", [](SaveStreamClass & stream) {return(Save_Vector(stream, AlphaShapes));}});
	sections.push_back({"Waves", [](SaveStreamClass & stream) {return(Save_Vector(stream, Waves));}});
	sections.push_back({"VeinholeMonster", [](SaveStreamClass & stream) {return(VeinholeMonsterClass::Save_All(stream));}});
	sections.push_back({"RadarEvents", [](SaveStreamClass & stream) {return(RadarEventClass::Save(stream));}});

	/*
	 * A campaign takes its options from the mission. Every other kind is given them at setup, so
	 * the save is the only place a resume can find them.
	 */
	if (Session.Type != GAME_NORMAL) {
		sections.push_back({"Session.Options", Save_Session_Options});
	}

	sections.push_back({"Object order", [](SaveStreamClass & stream) {ObjectOrder order = Object_Order_Copy(); stream.Serialize(order); return(!stream.Was_Error());}});
	sections.push_back({"Subzones", [](SaveStreamClass & stream) {std::vector<int> subzones = Map.Copy_Subzones(); stream.Serialize(subzones); return(!stream.Was_Error());}});

	return(sections);
}


// Writes the whole game to the stream in one pass.
static bool Put_All(SaveStreamClass & stream)
{
	for (SaveSection const & section : Save_Sections(false)) {
		if (!Save_Section(stream, section.Name, [&]() {return(section.Save(stream));})) {
			return(false);
		}
	}
	return(!stream.Was_Error());
}


// The scenario's campaign number is a place in the list at the time of the save, which the mission packs in force decide.
// A campaign that is not in the list now leaves the mission without one.
static void Find_Saved_Campaign(SaveVersionInfo const & info)
{
	if (info.Get_Campaign_Name().has_value()) {
		CampaignType const found = Campaign_From_Save_Name(*info.Get_Campaign_Name());
		if (found != Scen->Campaign) {
			DebugString("The save's campaign \"%s\" was number %d and is number %d now\n", info.Get_Campaign_Name()->c_str(), (int)Scen->Campaign, (int)found);
		}
		Scen->Campaign = found;
	} else if (Scen->Campaign >= Campaigns.Count()) {
		Scen->Campaign = CAMPAIGN_NONE;
	}
}


// Puts back the declared armor types the saved objects number. A save from before saves recorded them gets those of the
// rules and of the map, in the order the start of the scenario read them.
static void Restore_Armor_Types(SaveVersionInfo const & info)
{
	if (info.Get_Armor_Types().has_value()) {
		Armor_Types_From_Text(*info.Get_Armor_Types());
		return;
	}
	Clear_Armor_Types();
	if (RuleINI != NULL) {
		Read_Armor_Types(*RuleINI);
	}
	CCINIClass map;
	if (Load_Running_Scenario_File(map)) {
		Read_Armor_Types(map);
	}
}


/// <summary>
/// Restores all of the save game data from the stream.
/// This routine is the counterpart of Put_All. It tears down the current scenario, puts
/// back the addon, theater and rules that the game was saved under, rebuilds the display
/// surfaces to suit the saved options, and then recreates every object heap in the same
/// order they were written out.
/// </summary>
/// <returns>bool; Was the game state restored?</returns>
static bool Get_All(SaveStreamClass & stream, SaveVersionInfo const & info)
{
	Clear_Scenario();
	Referrers_Are_Loading();
	Scen->Load(stream);
	Find_Saved_Campaign(info);
	Use_Campaign_Files_Of(Scen->Campaign);
	Restore_Armor_Types(info);
	// Types name their cursors, and otherwise only the start of a scenario reads what the names stand for.
	if (RuleINI != NULL) {
		MouseClass::Read_Cursors(*RuleINI);
	}

	// Building the objects for the load draws from the generator and takes identifiers from
	// the scenario's counter, so both are put back as the save holds them once every object is
	// in. Missiles weave and particles advance by their identifiers.
	Random2Class const random = Scen->RandomNumber;
	int const uniqueid = Scen->UniqueID;

	Disable_Addon(ADDON_ANY);
	Set_Required_Addon(Scen->RequiredAddOn);
	if (!Addon_Installed(Scen->RequiredAddOn)) {
		DebugString("The save needs add-on %d, which is not installed\n", (int)Scen->RequiredAddOn);
		return(false);
	}
	Enable_Addon(Scen->RequiredAddOn);

	if (Prep_For_Side_Or_First(Scen->PlayerSide) == SIDE_NONE) {
		DebugString("Neither side %d nor the first side could be prepared for the save\n", (int)Scen->PlayerSide);
		return(false);
	}

	Rect temp = Allocate_Tactical_Surfaces();

	Map.Set_View_Dimensions(temp);

	Environment.Load(stream);

	Load_Progress_Step("Preparing the terrain...", SAVE_STEP_TERRAIN);
	Init_Theater(Scen->Theater);

	Load_Progress_Step("Reading the rules...", SAVE_STEP_RULES);
	// Reading the types probes for thousands of art files, most of which no folder holds.
	std::optional<FileProbeScope> probes(std::in_place);

	RulesClass::Load_Art_INI();

	if (Addon_Enabled(ADDON_FIRESTORM) == true) {
		CCFileClass artfs(DeploymentConfig.ArtExpansionFile.c_str());
		if (artfs.Is_Available() == true) {
			ArtINI.Load(artfs, false);
		}
	}
	Load_Mod_Overlays(ModOverlayType::ART, ArtINI);

	Rule->Load(stream);

	SideType speech = Scen->SpeechSide != SIDE_NONE ? Scen->SpeechSide : Scen->PlayerSide;
	if (Prep_Speech_For_Side_Or_First(speech) == SIDE_NONE) {
		return(false);
	}

	if (!Load_Vector<AnimTypeClass>(stream)) {	/// AnimTypes
		return(false);
	}

	Load_Progress_Step("Reading the map...", SAVE_STEP_MAP);
	if (!Map.Load(stream)) {
		return(false);
	}

	if (!Load_Vector<TubeClass>(stream)) {	/// Tubes
		return(false);
	}

	if (!Load_Misc_Values(stream)) {
		return(false);
	}

	Map.Reset_All_Subzones();
	if (!Logic.Load(stream)) {
		return(false);
	}

	if (TacticalMap != NULL) {
		delete TacticalMap;
		TacticalMap = NULL;
	}
	std::unique_ptr<Tactical> tactical = Load_Object_As<Tactical>(stream);
	if (tactical == nullptr) {
		return(false);
	}
	// The map installed itself in TacticalMap as it was constructed, and that global is
	// what deletes it from here on.
	tactical.release();

	Load_Progress_Step("Placing objects...", SAVE_STEP_OBJECTS);
	if (!Load_Vector<HouseTypeClass>(stream)) {	/// HouseTypes
		return(false);
	}
	if (!Load_Vector<HouseClass>(stream)) {	/// Houses
		return(false);
	}
	if (!Load_Vector<UnitClass>(stream)) {	/// Units
		return(false);
	}
	if (!Load_Vector<UnitTypeClass>(stream)) {	/// UnitTypes
		return(false);
	}
	if (!Load_Vector<InfantryTypeClass>(stream)) {	/// InfantryTypes
		return(false);
	}
	if (!Load_Vector<InfantryClass>(stream)) {	/// Infantry
		return(false);
	}
	if (!Load_Vector<BuildingTypeClass>(stream)) {	/// BuildingTypes
		return(false);
	}
	if (!Load_Vector<BuildingClass>(stream)) {	/// Buildings
		return(false);
	}
	if (!Load_Vector<AircraftTypeClass>(stream)) {	/// AircraftTypes
		return(false);
	}
	if (!Load_Vector<AircraftClass>(stream)) {	/// Aircraft
		return(false);
	}
	if (!Load_Vector<AnimClass>(stream)) {	/// Anims
		return(false);
	}
	if (!Load_Vector<TaskForceClass>(stream)) {	/// TaskForces
		return(false);
	}
	if (!Load_Vector<TeamTypeClass>(stream)) {	/// TeamTypes
		return(false);
	}
	if (!Load_Vector<TeamClass>(stream)) {	/// Teams
		return(false);
	}
	if (!Load_Vector<ScriptTypeClass>(stream)) {	/// ScriptTypes
		return(false);
	}
	if (!Load_Vector<ScriptClass>(stream)) {	/// Scripts
		return(false);
	}
	if (!Load_Vector<TagTypeClass>(stream)) {	/// TagTypes
		return(false);
	}
	if (!Load_Vector<TagClass>(stream)) {	/// Tags
		return(false);
	}
	if (!Load_Vector<TriggerTypeClass>(stream)) {	/// TriggerTypes
		return(false);
	}
	if (!Load_Vector<TriggerClass>(stream)) {	/// Triggers
		return(false);
	}
	if (!Load_Vector<AITriggerTypeClass>(stream)) {	/// AITriggerTypes
		return(false);
	}
	if (!Load_Vector<TActionClass>(stream)) {	/// Actions
		return(false);
	}
	if (!Load_Vector<TEventClass>(stream)) {	/// Events
		return(false);
	}
	if (!Load_Vector<FactoryClass>(stream)) {	/// Factories
		return(false);
	}
	if (!Load_Vector<VoxelAnimTypeClass>(stream)) {	/// VoxelAnimTypes
		return(false);
	}
	if (!Load_Vector<VoxelAnimClass>(stream)) {	/// VoxelAnims
		return(false);
	}
	if (!Load_Vector<WarheadTypeClass>(stream)) {	/// Warheads
		return(false);
	}
	if (!Load_Vector<WeaponTypeClass>(stream)) {	/// Weapons
		return(false);
	}
	if (!Load_Vector<ParticleTypeClass>(stream)) {	/// ParticleTypes
		return(false);
	}
	if (!Load_Vector<ParticleClass>(stream)) {	/// Particles
		return(false);
	}
	if (!Load_Vector<ParticleSystemTypeClass>(stream)) {	/// ParticleSystemTypes
		return(false);
	}
	if (!Load_Vector<ParticleSystemClass>(stream)) {	/// ParticleSystems
		return(false);
	}
	if (!Load_Vector<BulletTypeClass>(stream)) {	/// BulletTypes
		return(false);
	}
	if (!Load_Vector<BulletClass>(stream)) {	/// Bullets
		return(false);
	}
	if (!Load_Vector<WaypointPathClass>(stream)) {	/// WaypointPaths
		return(false);
	}
	if (!Load_Vector<SmudgeTypeClass>(stream)) {	/// SmudgeTypes
		return(false);
	}
	if (!Load_Vector<OverlayTypeClass>(stream)) {	/// OverlayTypes
		return(false);
	}
	if (!Load_Vector<LightSourceClass>(stream)) {	/// LightSources
		return(false);
	}
	if (!Load_Vector<BuildingLightClass>(stream)) {	/// BuildingLights
		return(false);
	}
	if (!Load_Vector<SideClass>(stream)) {	/// Sides
		return(false);
	}
	if (!Load_Vector<TiberiumClass>(stream)) {	/// Tiberiums
		return(false);
	}
	if (!Load_Vector<EMPulseClass>(stream)) {	/// EMPulseClass::EMPulses
		return(false);
	}
	if (!Load_Vector<SuperWeaponTypeClass>(stream)) {	/// SuperWeaponTypes
		return(false);
	}
	if (!Load_Vector<SuperClass>(stream)) {	/// SuperWeapons
		return(false);
	}
	if (!Load_Vector<TerrainTypeClass>(stream)) {	/// TerrainTypes
		return(false);
	}
	if (!Load_Vector<TerrainClass>(stream)) {	/// Terrains
		return(false);
	}
	if (!Load_Vector<FoggedObjectClass>(stream)) {	/// FoggedObjectClass::FoggyObjects
		return(false);
	}
	if (!Load_Vector<AlphaShapeClass>(stream)) {	/// AlphaShapes
		return(false);
	}
	if (!Load_Vector<WaveClass>(stream)) {	/// Waves
		return(false);
	}
	if (!VeinholeMonsterClass::Load_All(stream)) {
		return(false);
	}
	if (!RadarEventClass::Load(stream)) {
		return(false);
	}

	if (Session.Type != GAME_NORMAL) {
		DebugString("Reading Session.Options\n");
		if (!Session.Options.Load(stream)) {
			DebugString("\t***** FAILED!\n");
			return(false);
		}
	}

	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		ObjectOrder order;
		stream.Serialize(order);
		if (stream.Was_Error()) {
			return(false);
		}
		Object_Order_Put_Back(order);

		// Reset_All_Subzones above numbers the subzones in another order than the changes of the terrain during the match did.
		std::vector<int> subzones;
		stream.Serialize(subzones);
		if (stream.Was_Error() || !Map.Put_Back_Subzones(subzones)) {
			return(false);
		}
	}

	// The types read their art as they load, so the probe listings stay until every record is in.
	probes.reset();

	Map.Flag_To_Redraw(GS_REDRAW_ALL);

	Scen->RandomNumber = random;
	Scen->UniqueID = uniqueid;

	return(!stream.Was_Error());
}

/***************************************************************************
 * Save_Game -- saves a game to disk                                       *
 *                                                                         *
 * Saving the Map:                                                         *
 *     DisplayClass::Save() invokes CellClass's Write() for every cell     *
 *     that needs to be saved.  A cell needs to be saved if it contains    *
 *     any special data at all, such as a TIcon, or an Occupier.           *
 *   The cell saves its own CellTrigger pointer, converted to a TARGET.    *
 *                                                                         *
 * Saving game objects:                                                    *
 *   - Any object stored in an ArrayOf class needs to be saved.  The ArrayOf*
 *     Save() routine invokes each object's Write() routine, if that       *
 *     object's IsActive is set.                                           *
 *                                                                         *
 * Saving the layers:                                                      *
 *   The Map's Layers (Ground, Air, etc) of things that are on the map,    *
 *     and the Logic's Layer of things to process both need to be saved.   *
 *     LayerClass::Save() writes the entire layer array to disk            *
 *                                                                         *
 * Saving the houses:                                                      *
 *   Each house needs to be saved, to record its Credits, Power, etc.      *
 *                                                                         *
 * Saving miscellaneous data:                                              *
 *   There are a lot of miscellaneous variables to save, such as the       *
 *     map's dimensions, the player's house, etc.                          *
 *                                                                         *
 * INPUT:                                                                  *
 *      id      numerical ID, for the file extension                       *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = OK, false = error                                           *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/28/1994 BR : Created.                                              *
 *   02/27/1996 JLB : Uses simpler game control value save operation.      *
 *=========================================================================*/
bool Save_Game(const char *file_name, char const * descr)
{
	DebugString("\nSAVING GAME [%s - %s]\n", file_name, descr);

	SaveFileClass file;
	bool const res = Build_Save_File(file, descr) && Write_Save_File(file, Saved_Game_Name(file_name));

	DebugString("SAVING GAME [%s - %s] - %s\n\n", file_name, descr, res ? "Complete" : "Failed");

	if (res) {
		SaveManager.Autosave.Schedule(Frame);
		SaveManager.Note_Mission_Save(file_name);
	}
	return(res);
}


// Fills in what the load list shows of the save.
static void Save_Listing(SaveFileClass & file, char const * descr)
{
	SaveVersionInfo info;
	info.Set_Internal_Version(ExpectedGameVersion);
	info.Set_Scenario_Description(descr);
	info.Set_Version(1);
	info.Set_Player_House(PlayerPtr->Class->GivenName);
	info.Set_Campaign_Number(Scen->Campaign);
	info.Set_Scenario_Number(Scen->Scenario);
	info.Set_Executable_Name("SUN.EXE");
	info.Set_Game_Type(Session.Type);
	info.Set_Mods(Active_Mod_List().c_str());
	info.Set_Revision(SaveVersionInfo::REVISION);
	info.Set_Armor_Types(Armor_Types_To_Text());
	info.Set_Campaign_Name(Campaign_Save_Name(Scen->Campaign));

	FILETIME FileTime;
	GetSystemTimeAsFileTime(&FileTime);
	info.Set_Last_Time(FileTime);
	info.Set_Start_Time(FileTime);
	info.Set_Play_Time(FileTime);

	info.Save(file);
}


/// <summary>
/// Puts the running game and its listing table into the file object, which can then be written at any time.
/// </summary>
/// <returns>bool; Was the whole game taken?</returns>
bool Build_Save_File(SaveFileClass & file, char const * descr)
{
	Swizzler.Begin_Save();
	Save_Listing(file, descr);

	DebugString("Calling Put_All()\n");
	SaveStreamClass stream(file.Content, SaveStreamClass::MODE_SAVE);
	stream.Begin_Block(SAVE_ROOM);
	bool const res = Put_All(stream);
	stream.End_Block();
	if (!res) {
		DebugString("\t***** FAILED!\n");
	}
	return(res);
}


/// <summary>
/// Takes the running game as Build_Save_File does, but in parts that several threads collect, so that the game waits for less
/// time. CollectedSave::Finish makes the same file of them.
/// </summary>
/// <returns>bool; Was the whole game taken?</returns>
bool Collect_Save(CollectedSave & save, char const * descr)
{
	// The bytes of each part of the last save, which this one is likely to need again.
	static std::vector<std::size_t> sizes;

	Save_Listing(save.File, descr);
	std::vector<SaveSection> sections = Save_Sections(true);
	sizes.resize(sections.size());
	for (std::size_t index = 0; index < sections.size(); index++) {
		save.Parts.Add([section = std::move(sections[index]), room = sizes[index]](SavePartClass & part, PointerIDTable & table) {
			SaveStreamClass stream(part.Bytes, SaveStreamClass::MODE_SAVE);
			stream.Number_For_Part(part, table);
			stream.Begin_Block(room);
			return(section.Save(stream) && !stream.Was_Error());
		});
	}

	int const helpers = std::clamp((int)std::thread::hardware_concurrency() - 1, 0, SAVE_HELPERS);
	bool const res = save.Parts.Collect(helpers);
	for (std::size_t index = 0; index < sizes.size(); index++) {
		sizes[index] = save.Parts.Size_Of(index);
	}
	DebugString("Collected the game in %u parts%s\n", (unsigned)sizes.size(), res ? "" : ", FAILED");
	return(res);
}


SaveFileClass CollectedSave::Finish(void)
{
	Parts.Join(File.Content);
	return(std::move(File));
}


/// <summary>
/// Builds a save as Build_Save_File does and tells how long each of its parts took, in the order they are saved.
/// </summary>
/// <returns>bool; Was the whole game taken?</returns>
bool Time_Save_File(SaveFileClass & file, std::vector<SaveSectionTime> & sections)
{
	std::vector<SectionStart> starts;
	starts.reserve(256);
	SectionStarts = &starts;
	QuietSnapshot = true;
	bool const result = Build_Save_File(file, "Timed");
	QuietSnapshot = false;
	SectionStarts = nullptr;

	starts.push_back({nullptr, (unsigned int)file.Content.size(), std::chrono::steady_clock::now()});
	sections.clear();
	for (std::size_t index = 0; index + 1 < starts.size(); index++) {
		std::chrono::duration<double, std::milli> const elapsed = starts[index + 1].Time - starts[index].Time;
		sections.push_back({starts[index].Name, starts[index + 1].Offset - starts[index].Offset, elapsed.count()});
	}
	return(result);
}


/// <summary>
/// Compresses a save and writes it to disk. It reads nothing of the running game, so any thread may call it.
/// </summary>
/// <returns>bool; Is the whole file on disk?</returns>
bool Write_Save_File(SaveFileClass const & file, std::string const & path)
{
	DebugString("Writing %s\n", path.c_str());
	SaveFileClass::ResultType const result = file.Write(path.c_str());
	if (result != SaveFileClass::RESULT_OK) {
		DebugString("\t***** FAILED! (%s)\n", SaveFileClass::Result_Text(result));
	}
	return(result == SaveFileClass::RESULT_OK);
}


/// <summary>
/// Checksums the rules and every type list as a save would hold them, one CRC per list in a fixed order,
/// then "All" over all of them and "Sync" over every type's Compute_CRC. Pointers count by the order a save
/// meets them, but a few saved members are never set, so the save image of a weapon or projectile list can
/// differ between two reads of the same rules; "Sync" covers less and does not. The game is left as it was.
/// </summary>
std::vector<std::pair<char const *, unsigned>> Type_State_Checksums(void)
{
	std::vector<std::pair<char const *, unsigned>> sums;
	std::vector<unsigned char> content;

	Swizzler.Begin_Save();
	SaveStreamClass stream(content, SaveStreamClass::MODE_SAVE);
	auto add = [&](char const * name, auto save) {
		unsigned const start = stream.Offset();
		save();
		sums.emplace_back(name, CRC::Memory(content.data() + start, stream.Offset() - start));
	};

	add("Rules", [&]() {Rule->Save(stream);});
	add("HouseTypes", [&]() {Save_Vector(stream, HouseTypes);});
	add("Sides", [&]() {Save_Vector(stream, Sides);});
	add("SuperWeaponTypes", [&]() {Save_Vector(stream, SuperWeaponTypes);});
	add("AnimTypes", [&]() {Save_Vector(stream, AnimTypes);});
	add("BuildingTypes", [&]() {Save_Vector(stream, BuildingTypes);});
	add("AircraftTypes", [&]() {Save_Vector(stream, AircraftTypes);});
	add("UnitTypes", [&]() {Save_Vector(stream, UnitTypes);});
	add("InfantryTypes", [&]() {Save_Vector(stream, InfantryTypes);});
	add("Weapons", [&]() {Save_Vector(stream, Weapons);});
	add("BulletTypes", [&]() {Save_Vector(stream, BulletTypes);});
	add("Warheads", [&]() {Save_Vector(stream, Warheads);});
	add("TerrainTypes", [&]() {Save_Vector(stream, TerrainTypes);});
	add("SmudgeTypes", [&]() {Save_Vector(stream, SmudgeTypes);});
	add("OverlayTypes", [&]() {Save_Vector(stream, OverlayTypes);});
	add("ParticleTypes", [&]() {Save_Vector(stream, ParticleTypes);});
	add("ParticleSystemTypes", [&]() {Save_Vector(stream, ParticleSystemTypes);});
	add("VoxelAnimTypes", [&]() {Save_Vector(stream, VoxelAnimTypes);});
	add("Tiberiums", [&]() {Save_Vector(stream, Tiberiums);});
	sums.emplace_back("All", CRC::Memory(content.data(), (unsigned)content.size()));

	CRCEngine sync;
	auto fold = [&](auto const & list) {
		for (int index = 0; index < list.Count(); index++) {
			list[index]->Compute_CRC(sync);
		}
	};
	fold(HouseTypes);
	fold(Sides);
	fold(SuperWeaponTypes);
	fold(AnimTypes);
	fold(BuildingTypes);
	fold(AircraftTypes);
	fold(UnitTypes);
	fold(InfantryTypes);
	fold(Weapons);
	fold(BulletTypes);
	fold(Warheads);
	fold(TerrainTypes);
	fold(SmudgeTypes);
	fold(OverlayTypes);
	fold(ParticleTypes);
	fold(ParticleSystemTypes);
	fold(VoxelAnimTypes);
	fold(Tiberiums);
	sums.emplace_back("Sync", sync());
	if (stream.Was_Error()) {
		sums.clear();
	}
	return(sums);
}


/// <summary>
/// Replaces content with the game state a save would hold, uncompressed, and records with where
/// each part and object record starts in it. Two snapshots of games in the same state are the
/// same bytes. With a trace, it also receives the source line of every value written. A quiet
/// snapshot logs nothing. The game itself is left as it was.
/// </summary>
/// <returns>bool; Was the whole state written?</returns>
bool Snapshot_Game_State(std::vector<unsigned char> & content, std::vector<SaveRecordMark> & records, std::vector<SaveTraceEntry> * trace, bool quiet)
{
	content.clear();
	records.clear();

	Swizzler.Begin_Save();
	DumpRecords = &records;
	QuietSnapshot = quiet;
	SaveStreamClass stream(content, SaveStreamClass::MODE_SAVE);
	stream.Set_Trace(trace);
	stream.Begin_Block(0);
	stream.Set_Steady(true);
	bool const result = Put_All(stream);
	QuietSnapshot = false;
	DumpRecords = nullptr;
	return(result);
}


/// <summary>
/// Writes the game state a save would hold, uncompressed, to the file named, and the offset
/// and class of each object record in it, one per line, to that name with .idx added. The name
/// with .trc added gets the offset of each value and the source line that saved it. Two
/// dumps of games in the same state are the same bytes, so comparing dumps taken at the same
/// frame shows which object differs. The game itself is left as it was.
/// </summary>
/// <param name="traced">Is the .trc file wanted? It is sixteen times as large as the state.</param>
/// <returns>bool; Were the files written?</returns>
bool Dump_Game_State(char const * path, bool traced)
{
	std::vector<unsigned char> content;
	std::vector<SaveRecordMark> records;
	std::vector<SaveTraceEntry> trace;

	if (!Snapshot_Game_State(content, records, traced ? &trace : nullptr)) {
		return(false);
	}

	FILE * file = std::fopen(path, "wb");
	if (file == nullptr) {
		return(false);
	}
	bool written = std::fwrite(content.data(), 1, content.size(), file) == content.size();
	std::fclose(file);

	std::string const indexpath = std::string(path) + ".idx";
	file = std::fopen(indexpath.c_str(), "w");
	if (file == nullptr) {
		return(false);
	}
	for (auto const & record : records) {
		std::fprintf(file, "%u %s%s\n", record.Offset, record.Object == nullptr ? "section " : "", record.Name);
	}
	std::fclose(file);

	if (!traced) {
		return(written);
	}
	std::string const tracepath = std::string(path) + ".trc";
	file = std::fopen(tracepath.c_str(), "w");
	if (file == nullptr) {
		return(false);
	}
	for (SaveTraceEntry const & entry : trace) {
		bool const part = entry.MemberFile != nullptr;
		std::fprintf(file, "%u %s:%u\n", entry.Offset, part ? entry.MemberFile : entry.File, part ? entry.MemberLine : entry.Line);
	}
	std::fclose(file);
	return(written);
}


// Where each record of a dumped state starts and ends, named by its class and its place among the records of that class.
static std::map<std::pair<std::string, int>, std::pair<std::size_t, std::size_t>> Dumped_Records(std::vector<std::pair<std::size_t, std::string>> const & starts, std::size_t size)
{
	std::map<std::pair<std::string, int>, std::pair<std::size_t, std::size_t>> records;
	std::map<std::string, int> counts;
	for (std::size_t index = 0; index < starts.size(); index++) {
		std::string const & name = starts[index].second;
		records[{name, counts[name]++}] = {starts[index].first, index + 1 < starts.size() ? starts[index + 1].first : size};
	}
	return(records);
}


static std::string Dump_Name(SaveRecordMark const & record)
{
	return((record.Object == nullptr ? "section " : "") + std::string(record.Name));
}


/// <summary>
/// Compares the game state with the one that Dump_Game_State wrote to the file at path. When they differ, the report gets
/// a line for each class and source line that saved a differing value: how many objects differ there, the class, the source line,
/// the first of those objects and the start of both values. An object whose record has another length is compared up to its first difference.
/// </summary>
/// <returns>bool; Is the state the same?</returns>
bool Compare_Game_State(char const * path, char const * report)
{
	std::vector<unsigned char> now;
	std::vector<SaveRecordMark> marks;
	std::ifstream file(path, std::ios::binary);
	std::vector<unsigned char> const then((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	if (!Snapshot_Game_State(now, marks, nullptr) || then == now) {
		return(then == now);
	}

	std::vector<SaveTraceEntry> trace;
	Snapshot_Game_State(now, marks, &trace);
	std::vector<std::pair<std::size_t, std::string>> starts;
	for (SaveRecordMark const & mark : marks) {
		starts.emplace_back(mark.Offset, Dump_Name(mark));
	}
	auto const new_records = Dumped_Records(starts, now.size());

	starts.clear();
	std::ifstream index_file(std::string(path) + ".idx");
	std::string line;
	while (std::getline(index_file, line)) {
		std::size_t const space = line.find(' ');
		if (space != std::string::npos) {
			starts.emplace_back(std::strtoull(line.c_str(), nullptr, 10), line.substr(space + 1));
		}
	}
	auto const old_records = Dumped_Records(starts, then.size());

	struct Difference
	{
		int Count = 0;
		std::string Sample;
	};
	std::map<std::string, Difference> differences;
	auto const note = [&differences](std::string const & where, std::string const & sample) {
		Difference & difference = differences[where];
		if (difference.Count++ == 0) {
			difference.Sample = sample;
		}
	};
	auto const hex = [](std::vector<unsigned char> const & bytes, std::size_t from, std::size_t to) {
		std::string text;
		char digits[4];
		for (std::size_t at = from; at < std::min({to, from + 12, bytes.size()}); at++) {
			std::snprintf(digits, sizeof(digits), "%02x", bytes[at]);
			text += digits;
		}
		return(text);
	};

	for (auto const & [key, span] : new_records) {
		std::string const number = "#" + std::to_string(key.second);
		auto const old = old_records.find(key);
		if (old == old_records.end()) {
			note(key.first + " | only after", number);
			continue;
		}
		auto const [start, end] = span;
		auto const [old_start, old_end] = old->second;
		bool const same_length = end - start == old_end - old_start;
		if (same_length && std::equal(now.begin() + start, now.begin() + end, then.begin() + old_start)) {
			continue;
		}
		auto entry = std::lower_bound(trace.begin(), trace.end(), start, [](SaveTraceEntry const & left, std::size_t offset) {return(left.Offset < offset);});
		for (; entry != trace.end() && entry->Offset < end; ++entry) {
			std::size_t const from = entry->Offset;
			std::size_t const to = std::next(entry) != trace.end() ? std::min<std::size_t>(std::next(entry)->Offset, end) : end;
			std::size_t const old_from = old_start + (from - start);
			std::size_t const old_to = old_from + (to - from);
			if (old_to <= then.size() && std::equal(now.begin() + from, now.begin() + to, then.begin() + old_from)) {
				continue;
			}
			bool const part = entry->MemberFile != nullptr;
			note(key.first + " | " + (part ? entry->MemberFile : entry->File) + ":" + std::to_string(part ? entry->MemberLine : entry->Line) + (same_length ? "" : " length"),
				number + " " + hex(then, old_from, old_to) + " / " + hex(now, from, to));
			// The record's own length comes first and always differs.
			if (!same_length && from >= start + sizeof(ClassID) + sizeof(unsigned int)) {
				break;
			}
		}
	}
	for (auto const & [key, span] : old_records) {
		if (new_records.find(key) == new_records.end()) {
			note(key.first + " | only before", "#" + std::to_string(key.second));
		}
	}

	std::ofstream out(report);
	for (auto const & [where, difference] : differences) {
		out << difference.Count << " | " << where << " | " << difference.Sample << '\n';
	}
	return(false);
}


/// Set when a load failed after it had torn the running game down: what is in the heaps is not a game to resume.
static bool LoadLeftGameUnplayable = false;

bool Load_Left_Game_Unplayable(void)
{
	return(LoadLeftGameUnplayable);
}

void Load_Forget_Unplayable(void)
{
	LoadLeftGameUnplayable = false;
}


/// <summary>
/// Takes the running game down and puts the one of a checked save in its place. Load_Left_Game_Unplayable is true after a failure.
/// </summary>
static bool Restore_State(SaveFileClass & file, SaveVersionInfo & info)
{
	LoadedSaveVersion = info.Get_Internal_Version();
	LoadedSaveRevision = info.Get_Revision();
	Session.Type = (GameType)info.Get_Game_Type();
	Debug_Cheats_Reset();

	Swizzler.Discard();
	AnimClass::Forget_Loaded_Drawers();
	// From here the running game is gone, so a failure leaves nothing to go back to.
	LoadLeftGameUnplayable = true;

	SaveStreamClass stream(file.Content, SaveStreamClass::MODE_LOAD);
	bool res = false;
	// The catch sits here rather than around the whole routine because what was already
	// loaded still has to be abandoned below. Both of the ways a count read from the file
	// can end an allocation are refused here; anything else still raises.
	try {
		res = Get_All(stream, info);
	} catch (std::bad_alloc const &) {
		DebugString("\t***** FAILED! (out of memory at %u of %u bytes)\n", stream.Offset(), stream.Size());
	} catch (std::length_error const &) {
		DebugString("\t***** FAILED! (a count no container can hold at %u of %u bytes)\n",
			stream.Offset(), stream.Size());
	}
	if (!res) {
		DebugString("\t***** FAILED! (at %u of %u bytes)\n", stream.Offset(), stream.Size());
		// What was loaded stays in the heaps until the next teardown, so the requests it
		// registered must not be answered into it once the game that follows has moved on.
		Swizzler.Discard();
		// Its objects were never given their pointers, so the next teardown must not run their destructors.
		Forget_Failed_Load_Objects();
		return(false);
	}
	if (stream.Offset() != stream.Size()) {
		DebugString("Save carries %u bytes past its last record\n", stream.Size() - stream.Offset());
	}

	Load_Progress_Step("Preparing the battlefield...", SAVE_STEP_BATTLEFIELD);
	std::string unresolved;
	if (!Swizzler.Try_Resolve(unresolved)) {
		DebugString("\t***** FAILED! (%s)\n", unresolved.c_str());
		Forget_Failed_Load_Objects();
		return(false);
	}

	// A mission's save has no lobby options, so they are set as when the mission began. A launch file and a replay set
	// their own.
	if (!Spawner_Is_Active() && !Session.Play) {
		if (Session.Type == GAME_NORMAL) {
			Session.Forget_Last_Match();
		} else if (Session.Type == GAME_SKIRMISH) {
			Options.Play_Match_At(Session.Options.GameSpeed);
		}
	}
	if (Session.Type == GAME_NORMAL) {
		Session.Set_Mission_Options();
		Path_Ahead_Choose_Rule();
	}

	/*
	**	Fixup any expediency data that can be inferred from the physical
	**	data loaded.
	*/
	Post_Load_Game();
	Rebuild_Referrers();

	// The next mission of a resumed campaign is played at the pair the save carries.
	Session.CampaignDifficulty = Scen->Difficulty;
	Session.CampaignCDifficulty = Scen->CDifficulty;

	// Planning mode is not saved, so the loaded game starts with it off. The orders the units hold are.
	Map.Reset_Planning_Mode();
	Map.Init_IO();
	Map.Activate(1);
	Map.Reposition_Sidebar();
	Map.Complete_Radar_Refresh();
	ScenarioActive = true;
	TacticalActive = true;
	Sync_Recorder_Arm();
	Sync_Report_Reset();
	LoadLeftGameUnplayable = false;
	return(true);
}


bool Restore_Save_File(SaveFileClass & file)
{
	SaveVersionInfo info;
	return(info.Load(file) && Restore_State(file, info));
}


/***************************************************************************
 * Load_Game -- loads a saved game                                         *
 *                                                                         *
 * This routine loads the data in the same way it was saved out.           *
 *                                                                         *
 * Loading the Map:                                                        *
 *   - DisplayClass::Load() invokes CellClass's Load() for every cell      *
 *     that was saved.                                                     *
 * - The cell loads its own CellTrigger pointer.                           *
 *                                                                         *
 * Loading game objects:                                                   *
 * - IHeap's Load() routine loads the # of objects stored, and loads       *
 *   each object.                                                          *
 * - Triggers: Add themselves to the HouseTriggers if they're associated   *
 *   with a house                                                          *
 *                                                                         *
 * Loading the layers:                                                     *
 *     LayerClass::Load() reads the entire layer array to disk             *
 *                                                                         *
 * Loading the houses:                                                     *
 *   Each house is loaded in its entirety.                                 *
 *                                                                         *
 * Loading miscellaneous data:                                             *
 *   There are a lot of miscellaneous variables to load, such as the       *
 *     map's dimensions, the player's house, etc.                          *
 *                                                                         *
 * INPUT:                                                                  *
 *      id         numerical ID, for the file extension                    *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = OK, false = error                                           *
 *                                                                         *
 * WARNINGS:                                                               *
 *      If this routine returns false, the entire game will be in an       *
 *      unknown state, so the scenario will have to be re-initialized.     *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/28/1994 BR : Created.                                              *
 *   1/20/97  V.Grippi Added expansion CD check                            *
 *=========================================================================*/
bool Load_Game(const char *file_name)
{
	LoadProgressScopeClass const notice("Loading...");
	auto const load_start = std::chrono::steady_clock::now();
	unsigned int const probes_before = File_Probe_Open_Count();
	Load_Progress_Step("Reading the saved game...", SAVE_STEP_FILE);
	Log_Sound_Counts(true);
	DebugString("\nLOADING GAME [%s]\n", file_name);

	// The whole file is checked before the running game is torn down, so a damaged
	// save costs nothing. The listing fields come back with it, so the version this
	// build will not read is judged on the same read rather than on a second one.
	SaveFileClass file;
	SaveFileClass::ResultType const result = file.Read(Saved_Game_Name(file_name).c_str());
	if (result != SaveFileClass::RESULT_OK) {
		DebugString("\t***** FAILED! (%s)\n", SaveFileClass::Result_Text(result));
		return(false);
	}

	SaveVersionInfo info;
	if (!info.Load(file)) {
		return(false);
	}
	if (!info.Is_Expected_Version(ExpectedGameVersion)) {
		return(false);
	}
	if (!info.Is_Readable_Revision()) {
		DebugString("\t***** REFUSED! (the save holds game state revision %d, and this build reads revision %d)\n",
			info.Get_Revision(), SaveVersionInfo::REVISION);
		return(false);
	}

	if (!Restore_State(file, info)) {
		return(false);
	}
	UI_Stats_Match_Started();
	SaveManager.Autosave.Schedule(Frame);
	SaveManager.Begin_Objective_Saves(false);

	// Only a save that records its mods is compared; a load under a different list goes
	// ahead and tells the player.
	if (info.Has_Mods()) {
		std::string const active = Active_Mod_List();
		if (_strnicmp(info.Get_Mods(), active.c_str(), SaveVersionInfo::MODS_LENGTH - 1) != 0) {
			DebugString("[Mods] The save was made with mods \"%s\"; the mods in force are \"%s\".\n",
				info.Get_Mods(), active.c_str());
			SaveManager.Note_Different_Mods(info.Get_Mods(), active.c_str());
		}
	}

	SaveManager.Note_Mission_Save(file_name);
	Spawner_Resume_Stock_Mode();

	DebugString("LOADING GAME [%s] - Complete\n", file_name);
	AutoTest_Game_Loaded();
	DebugString("Load took %lld ms with %u file probes opened\n\n",
		(long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - load_start).count(), File_Probe_Open_Count() - probes_before);
	return(true);
}


/***************************************************************************
 * Save_Misc_Values -- saves miscellaneous variables                       *
 *                                                                         *
 * INPUT:                                                                  *
 *      file      file to use for writing                                  *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = success, false = failure                                    *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/29/1994 BR : Created.                                              *
 *   03/12/1996 JLB : Simplified.                                          *
 *=========================================================================*/
static void Serialize_Misc_Values(SaveStreamClass & stream)
{
	stream.Serialize(GasSystem);
	stream.Serialize(PlayerPtr);
	stream.Serialize(Frame);
	stream.Serialize(CurrentObject);
	stream.Serialize(Ground);

	IonStormClass::Serialize(stream);
	LightningStormClass::Serialize(stream);
	PsychicDominatorClass::Serialize(stream);
	RadSiteClass::Serialize_All(stream);
	Kamikaze.Serialize(stream);

	stream.Serialize(LogicTags);
	stream.Serialize(MapTags);
	stream.Serialize(CrateShares);
	stream.Serialize(CrateAnims);
	stream.Serialize(CrateData);
	stream.Serialize(MissionControl);
	stream.Serialize(Session.ObiWan);

	/*
	 * Speech is reached through a pair of accessors rather than a variable of its own,
	 * so it travels through a local either way.
	 */
	int state = Get_Speech_State();
	int voice = Get_Eva_Voice_Choice();
	stream.Serialize(state);
	stream.Serialize(voice);
	if (stream.Is_Loading()) {
		if (voice >= 0) {
			Set_Eva_Voice(voice);
		}
		Set_Speech_State(state != 0);
	}

	// The ring positions travel with every save, so a load continues where the save left off.
	int campaign_slot = SaveManager.Autosave.Campaign_Slot();
	int skirmish_slot = SaveManager.Autosave.Skirmish_Slot();
	stream.Serialize(campaign_slot);
	stream.Serialize(skirmish_slot);
	if (stream.Is_Loading()) {
		SaveManager.Autosave.Seed_Slots(campaign_slot, skirmish_slot);
	}

	// The scenario's own tutorial lines travel here, since a load never re-reads the map.
	stream.Serialize(TutorialText);

	Serialize_Off_Map_Cell_Location(stream);

	// Placed sounds and the sounds attached to objects come back on the next
	// sound tick; the playing sounds themselves are not saved.
	Static_Sounds_Serialize(stream);
	AmbientSounds.Serialize(stream);
}


int Save_Misc_Values(SaveStreamClass & stream)
{
	Serialize_Misc_Values(stream);
	return(!stream.Was_Error());
}


/***********************************************************************************************
 * Load_Misc_Values -- Loads miscellaneous variables.                                          *
 *                                                                                             *
 * INPUT:   file  -- The file to load the misc values from.                                    *
 *                                                                                             *
 * OUTPUT:  Was the misc load process successful?                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/24/1995 BRR : Created.                                                                 *
 *   03/12/1996 JLB : Simplified.                                                              *
 *=============================================================================================*/
int Load_Misc_Values(SaveStreamClass & stream)
{
	stream.Set_Context("Load_Misc_Values");
	Serialize_Misc_Values(stream);
	return(!stream.Was_Error());
}


/***************************************************************************
 * Get_Savefile_Info -- gets description, scenario #, house                *
 *                                                                         *
 * INPUT:                                                                  *
 *      id         numerical ID, for the file extension                    *
 *      buf      buffer to store description in                            *
 *      scenp      ptr to variable to hold scenario                        *
 *      housep   ptr to variable to hold house                             *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      true = OK, false = error (save-game file invalid)                  *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   01/12/1995 BR : Created.                                              *
 *=========================================================================*/
bool Get_Savefile_Info(char const * name, SaveVersionInfo * info)
{
	if (name == nullptr || info == nullptr) {
		return(false);
	}

	SaveFileClass file;
	SaveFileClass::ResultType const result = file.Read_Fields(Saved_Game_Name(name).c_str());
	if (result != SaveFileClass::RESULT_OK) {
		if (result != SaveFileClass::RESULT_MISSING) {
			DebugString("Saved game %s: %s\n", name, SaveFileClass::Result_Text(result));
		}
		return(false);
	}

	return(info->Load(file));
}


/// <summary>
/// Gives each seated player the restored house carrying its name, so the connections formed
/// afterwards reach the right houses.
/// </summary>
/// <returns>bool; Do the seats and the saved houses agree?</returns>
bool Reconcile_Players(void)
{
	if (Session.Players.Count() == 0) {
		return(true);
	}

	for (int i = 0; i < Session.Players.Count(); i++) {
		HouseClass * found = NULL;

		for (int house = 0; house < Houses.Count(); house++) {
			if (Houses[house]->IsHuman && stricmp(Session.Players[i]->Name, Houses[house]->IniName) == 0) {
				found = Houses[house];
				break;
			}
		}

		if (found == NULL || found->IsObserver != Session.Players[i]->Player.IsObserver) {
			return(false);
		}

		Session.Players[i]->Player.ID = found->HeapID;
	}

	// The first seat is this machine, and PlayerPtr the house that wrote the save.
	if (Houses[Session.Players[0]->Player.ID] != PlayerPtr) {
		return(false);
	}

	for (int house = 0; house < Houses.Count(); house++) {
		HouseClass * housep = Houses[house];
		if (!housep->IsHuman) {
			continue;
		}

		bool seated = false;
		for (int i = 0; i < Session.Players.Count(); i++) {
			if (Session.Players[i]->Player.ID == housep->HeapID) {
				seated = true;
				break;
			}
		}

		// A player who did not return leaves their house fighting on under the computer. An
		// observer's house has nothing to hand over.
		if (!seated && !housep->IsObserver) {
			housep->IsHuman = false;
			housep->IsStarted = true;
			housep->IQ = Rule->MaxIQ;
		}
	}

	return(true);
}


/***************************************************************************
 * MPlayer_Save_Message -- pops up a "saving..." message                   *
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
 *   10/30/1995 BRR : Created.                                             *
 *=========================================================================*/
void MPlayer_Save_Message(void)
{
	//char *txt = Text_String(
}
